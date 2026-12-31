/* FW_FTGAM.CPP: the trivia game: questions, answers, scores and commands. */
#include "gcomm.h"
#include "majorbbs.h"
#include "gcspsrv.h"
#include "cvtapi.h"
#include "FTMSG.H"
#include "FW_FTVER.H"
#include "FW_LOG.H"
#include "FW_FTUTL.H"
#include "FW_MSG.H"
#include "FW_FTGAM.H"
#include "FW_FTRIV.H"

#define NAMELEN 24                  /* size of a category name             */
#define MAXCAT 250                  /* categories in one reply             */
#define TXTLEN 256                  /* text of a reply                     */
#define VBTRUE -1                   /* Visual Basic's TRUE                 */
#define NODETAIL -1L                /* report has one question only        */
#define PLACES (options.maxhgh/2*2) /* even size of the Top Player List    */
#define COLUMN (options.maxhgh/2)   /* players in one of its two columns   */

struct okmsg {                      /* reply: worked, or a text            */
     SHORT ok;                      /*   VBTRUE when it worked             */
     CHAR text[TXTLEN];  /* message text */
};

struct scoreline {                  /* one player of a list                */
     CHAR userid[UIDSIZ];  /* BBS account name */
     LONG score;                    /*   points, or credits for the place  */
};

struct scorelist {                  /* reply: a list of players            */
     SHORT count;  /* number of entries */
     struct scoreline line[NUMPAY];  /* entries in display order */
};

struct setupmsg {                   /* reply: what the user may do         */
     SHORT play;  /* player record */
     SHORT edit;  /* editing permission */
     SHORT error;  /* error indicator */
     SHORT trivop;  /* trivia operator permission */
     SHORT sysop;  /* system operator permission */
};

struct aboutmsg {                   /* reply: about this program           */
     CHAR product[32];  /* product name */
     CHAR vendor[32];  /* publisher name */
     CHAR version[8];  /* release string */
     CHAR serial[8];  /* serial number */
     CHAR years[16];  /* copyright years */
};

struct scoremsg {                   /* reply: scores of the user           */
     LONG session;                  /*   points since logon                */
     LONG score;                    /*   points since the last clearing    */
     LONG best;                     /*   personal best                     */
};

struct userline {                   /* one player in the game              */
     SHORT forgot;                  /*   user has forgotten them           */
     SHORT ignored;                 /*   user ignores their actions        */
     SHORT next;                    /*   wants the next question           */
     LONG score;                    /*   points since logon                */
     CHAR userid[UIDSIZ];  /* BBS account name */
};

struct userlist {                   /* reply: players in the game          */
     SHORT count;  /* number of entries */
     struct userline line[1];  /* entries in display order */
};

struct answermsg {                  /* reply: judgement of an answer       */
     SHORT right;                   /*   VBTRUE when it was right          */
     LONG session;                  /*   scores of the user                */
     LONG score;  /* points earned */
     LONG best;  /* personal best score */
     SHORT wrong;                   /*   VBTRUE when it was wrong          */
     CHAR text[TXTLEN];  /* message text */
};

struct cfgmsg {                     /* reply: the configuration            */
     SHORT ok;  /* success flag */
     CHAR text[3072];  /* message text */
};

struct stsmsg {                     /* reply: the statistics               */
     SHORT ok;  /* success flag */
     CHAR text[2048];  /* message text */
};

struct ansmsg {                     /* reply: the answer for the Sysop     */
     SHORT ok;  /* success flag */
     CHAR text[QANSSIZ];  /* message text */
};

struct catlist {                    /* reply: the categories               */
     SHORT count;  /* number of entries */
     CHAR current[NAMELEN];         /*   the one in use                    */
     CHAR name[MAXCAT][NAMELEN];  /* display name */
};

struct errormsg {                   /* request: report of an error         */
     LONG id;                       /*   number of the question            */
     CHAR text[80];                 /*   what is wrong with it             */
};

static struct flddef okmsgFDA[] = {  /* client field layout for okmsg */
     { CVTFLD_SHORT, 1,      fldoff(okmsg,ok),   NULL },
     { CVTFLD_CHAR,  TXTLEN, fldoff(okmsg,text), NULL },
     { CVTFLD_END,   0,      0,                  NULL }
};

static struct flddef questionFDA[] = {  /* client field layout for question */
     { CVTFLD_LONG, 2, fldoff(question,id), NULL },
     { CVTFLD_CHAR, QCATSIZ+QANSSIZ+QTXTSIZ, fldoff(question,category), NULL },
     { CVTFLD_END,  0, 0, NULL }
};

static struct flddef scorelineFDA[] = {  /* client field layout for scoreline */
     { CVTFLD_CHAR, UIDSIZ, fldoff(scoreline,userid), NULL },
     { CVTFLD_LONG, 1,      fldoff(scoreline,score),  NULL },
     { CVTFLD_END,  0,      0,                        NULL }
};

static struct flddef scorelistFDA[] = {  /* client field layout for scorelist */
     { CVTFLD_SHORT,  1,      fldoff(scorelist,count), NULL },
     { CVTFLD_STRUCT, NUMPAY, fldoff(scorelist,line),  scorelineFDA },
     { CVTFLD_END,    0,      0,                       NULL }
};

/* Build a database key from the user ID and suffix. */
struct saunam *make_dpk(const CHAR *userid,const CHAR *suffix)
{
     static struct saunam dpk;  /* client data key */

     stzcpy(dpk.sysid,msysid,SIDSIZ);
     stzcpy(dpk.usrid,userid,UIDSIZ);
     stzcpy(dpk.appid,MODULE,AIDSIZ);
     dpk.flags=0;
     stzcpy(dpk.suffix,suffix,SFXSIZ);
     return(&dpk);
}

/* Set up the trivia round and connect the room services. */
FW_FTGam::FW_FTGam(GTCInfo **info,FW_Out *room,FW_TPref *preferences)
{
     if (options.veraud) {
          usrnum=-1;
          if (!checker->check(keys.actcode)) {
               shocst("FW: " PRODUCT " v" VERSION " (Demo)","Initializing!");
          }
          else {
               shocst("FW: " PRODUCT " v" VERSION,"Initializing!");
          }
     }
     users=info;
     out=room;
     prefs=preferences;
     restart=1;
     finished=0;
     ticks=0;
     memset(&current,0,sizeof(current));
     memset(hint,0,sizeof(hint));
     previous_question=0;
     memset(previous_category,0,sizeof(previous_category));
     unavailable=0;
     scores=new FW_FTHgh("FW_FTHGH.DAT");
     random=new FW_Rnd;
     stats=new FW_FTSts("FW_FTSTS.STS");
     rounds=(struct ftround *)alczer(nterms*sizeof(struct ftround));
}

/* Set the category. */
VOID FW_FTGam::set_category()
{
     if (FW_qserv_category_exists(options.category)) {
          stzcpy(selected_category,options.category,sizeof(selected_category));
     }
     else {
          stzcpy(selected_category,"GENERAL",sizeof(selected_category));
          FW_msg_send_mailmsg("Sysop",PRODUCT,"Invalid Category",FT1BDCAT,PRODUCT,selected_category);
     }
}

#define LIST ((struct scorelist *)rsptmp)

/* Build the high-score list for the client. */
VOID FW_FTGam::high_list()
{
     struct ftscore *row;  /* screen row */
     INT i;

     memset(LIST,0,sizeof(struct scorelist));
     LIST->count=PLACES;
     if ((row=scores->get_first(1)) != NULL) {
          for (i=0 ; i < LIST->count ; i++) {
               if (row != NULL) {
                    stzcpy(LIST->line[i].userid,row->userid,UIDSIZ);
                    LIST->line[i].score=row->score;
               }
               else {
                    memset(&LIST->line[i],0,sizeof(struct scoreline));
               }
               row=scores->get_next();
          }
     }
     for (i=0 ; i < LIST->count ; i++) {
          c2bcvt(LIST->line[i].userid,UIDSIZ);
     }
     cvtDataIP(LIST,sizeof(struct scorelist),sizeof(struct scorelist),
               scorelistFDA,CVTSERVER,CVTCLIENT,usrnum);
     rsp2read(NULL,LIST->count*sizeof(struct scoreline)+sizeof(SHORT),LIST,NULL);
}

/* Build the best player list for the client. */
VOID FW_FTGam::best_list()
{
     struct ftscore *row;  /* screen row */
     INT i;

     memset(LIST,0,sizeof(struct scorelist));
     LIST->count=PLACES;
     if ((row=scores->get_first(2)) != NULL) {
          for (i=0 ; i < LIST->count ; i++) {
               if (row != NULL) {
                    stzcpy(LIST->line[i].userid,row->userid,UIDSIZ);
                    LIST->line[i].score=row->best;
               }
               else {
                    memset(&LIST->line[i],0,sizeof(struct scoreline));
               }
               row=scores->get_next();
          }
     }
     for (i=0 ; i < LIST->count ; i++) {
          c2bcvt(LIST->line[i].userid,UIDSIZ);
     }
     cvtDataIP(LIST,sizeof(struct scorelist),sizeof(struct scorelist),
               scorelistFDA,CVTSERVER,CVTCLIENT,usrnum);
     rsp2read(NULL,LIST->count*sizeof(struct scoreline)+sizeof(SHORT),LIST,NULL);
}

/* List the awards for each place. */
VOID FW_FTGam::prize_list()
{
     struct ftscore *row;  /* screen row */
     INT n=0;
     struct scorelist *reply=(struct scorelist *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct scorelist));
     if (options.pay[0] != 0 && (row=scores->get_first(1)) != NULL) {
          do {
               if (row->score != 0) {
                    stzcpy(reply->line[n].userid,row->userid,UIDSIZ);
                    c2bcvt(reply->line[n].userid,UIDSIZ);
                    reply->line[n].score=options.pay[n];
                    n++;
               }
          } while (n < NUMPAY && options.pay[n] != 0
             && (row=scores->get_next()) != NULL);
     }
     reply->count=n;
     struct flddef lineFDA[] = {  /* client field layout for line */
          { CVTFLD_CHAR, UIDSIZ, fldoff(scoreline,userid), NULL },
          { CVTFLD_LONG, 1,      fldoff(scoreline,score),  NULL },
          { CVTFLD_END,  0,      0,                        NULL }
     };
     struct flddef listFDA[] = {  /* client field layout for list */
          { CVTFLD_SHORT,  1,      fldoff(scorelist,count), NULL },
          { CVTFLD_STRUCT, NUMPAY, fldoff(scorelist,line),  lineFDA },
          { CVTFLD_END,    0,      0,                       NULL }
     };
     cvtDataIP(reply,sizeof(struct scorelist),sizeof(struct scorelist),
               listFDA,CVTSERVER,CVTCLIENT,usrnum);
     rsp2read(NULL,reply->count*sizeof(struct scoreline)+sizeof(SHORT),rsptmp,NULL);
}

/* Prepare the client settings. */
VOID FW_FTGam::setup()
{
     struct flddef setupFDA[] = {  /* client field layout for setup */
          { CVTFLD_SHORT, 5, fldoff(setupmsg,play), NULL },
          { CVTFLD_END,   0, 0,                     NULL }
     };
     struct setupmsg *reply=(struct setupmsg *)rsptmp;  /* client response */

     reply->play=haskey(keys.play) ? VBTRUE : 0;
     reply->edit=haskey(keys.edit) ? VBTRUE : 0;
     reply->error=haskey(keys.error) ? VBTRUE : 0;
     reply->trivop=haskey(keys.trivop) ? VBTRUE : 0;
     reply->sysop=haskey(keys.sysop) ? VBTRUE : 0;
     rsp2read(NULL,sizeof(struct setupmsg),rsptmp,setupFDA);
}

/* Return product and version information. */
VOID FW_FTGam::about()
{
     struct aboutmsg *reply=(struct aboutmsg *)rsptmp;  /* client response */

     stzcpy(reply->product,PRODUCT,sizeof(reply->product));
     stzcpy(reply->vendor,"Farwest BBS",sizeof(reply->vendor));
     stzcpy(reply->version,VERSION,sizeof(reply->version));
     stzcpy(reply->serial,"N/A",sizeof(reply->serial));
     stzcpy(reply->years,"1992-1997",sizeof(reply->years));
     c2bcvt(reply->product,sizeof(reply->product));
     c2bcvt(reply->vendor,sizeof(reply->vendor));
     c2bcvt(reply->version,sizeof(reply->version));
     c2bcvt(reply->serial,sizeof(reply->serial));
     c2bcvt(reply->years,sizeof(reply->years));
     rsp2read(NULL,sizeof(struct aboutmsg),rsptmp,NULL);
}

/* Get the score. */
VOID FW_FTGam::get_score()
{
     struct flddef scoreFDA[] = {  /* client field layout for score */
          { CVTFLD_LONG, 3, fldoff(scoremsg,session), NULL },
          { CVTFLD_END,  0, 0,                        NULL }
     };
     struct scoremsg *reply=(struct scoremsg *)rsptmp;  /* client response */
     struct ftscore *row;  /* screen row */

     if ((row=scores->find(usaptr->userid)) != NULL) {
          reply->session=rounds[usrnum].score;
          reply->score=row->score;
          reply->best=row->best;
     }
     else {
          reply->session=0;
          reply->score=0;
          reply->best=0;
     }
     rsp2read(NULL,sizeof(struct scoremsg),rsptmp,scoreFDA);
}

/* List the players for the client. */
VOID FW_FTGam::user_list()
{
     INT n=0;
     INT i;
     struct userlist *reply=(struct userlist *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct userlist));
     for (i=0 ; i < nterms ; i++) {
          if (!(usroff(i)->flags&INVISB) && (users[i]->status&GTCACTIVE)) {
               reply->line[n].forgot=(users[usrnum]->bits[i]&GTCFORGOT) ? VBTRUE : 0;
               reply->line[n].ignored=(users[usrnum]->bits[i]&GTCIGNORE) ? VBTRUE : 0;
               reply->line[n].next=(users[i]->status&GTCNEXT) ? VBTRUE : 0;
               reply->line[n].score=rounds[i].score;
               stzcpy(reply->line[n].userid,uacoff(i)->userid,UIDSIZ);
               c2bcvt(reply->line[n].userid,UIDSIZ);
               n++;
          }
     }
     reply->count=n;
     struct flddef lineFDA[] = {  /* client field layout for line */
          { CVTFLD_SHORT, 3,      fldoff(userline,forgot), NULL },
          { CVTFLD_LONG,  1,      fldoff(userline,score),  NULL },
          { CVTFLD_CHAR,  UIDSIZ, fldoff(userline,userid), NULL },
          { CVTFLD_END,   0,      0,                       NULL }
     };
     struct flddef listFDA[] = {  /* client field layout for list */
          { CVTFLD_SHORT,  1,      fldoff(userlist,count), NULL },
          { CVTFLD_STRUCT, nterms, fldoff(userlist,line),  lineFDA },
          { CVTFLD_END,    0,      0,                      NULL }
     };
     cvtDataIP(reply,reply->count*sizeof(struct userline)+sizeof(struct userlist),
               reply->count*sizeof(struct userline)+sizeof(struct userlist),
               listFDA,CVTSERVER,CVTCLIENT,usrnum);
     rsp2read(NULL,reply->count*sizeof(struct userline)+sizeof(struct userlist),rsptmp,NULL);
}

/* Retrieve the active question. */
VOID FW_FTGam::current_q()
{
     struct question *reply=(struct question *)rsptmp;  /* client response */

     *reply=current;
     stzcpy(reply->answer,hint,sizeof(reply->answer));
     c2bcvt(reply->category,sizeof(reply->category));
     c2bcvt(reply->answer,sizeof(reply->answer));
     c2bcvt(reply->prompt,sizeof(reply->prompt));
     rsp2read(NULL,sizeof(struct question),rsptmp,questionFDA);
}

/* Send the question. */
VOID FW_FTGam::send_question()
{
     INT i;
     struct question q;

     for (i=0 ; i < nterms ; i++) {
          if (users[i]->status&GTCACTIVE) {
               if (usroff(i)->flags&ISGCSU) {
                    if (qroom(i,3)) {
                         q=current;
                         stzcpy(q.answer,hint,sizeof(q.answer));
                         c2bcvt(q.category,sizeof(q.category));
                         c2bcvt(q.answer,sizeof(q.answer));
                         c2bcvt(q.prompt,sizeof(q.prompt));
                         senddpk(i,MODULE,3,make_dpk(uacoff(i)->userid,"new_q"),sizeof(q),&q,questionFDA);
                    }
               }
          }
     }
}

/* Send the hint. */
VOID FW_FTGam::send_hint(CHAR *text)
{
     INT i;
     CHAR msg[QANSSIZ];  /* queued message text */

     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE) && (usroff(i)->flags&ISGCSU)
             && qroom(i,3)) {
               c2bcpy(msg,text,sizeof(msg));
               senddpk(i,MODULE,3,make_dpk(uacoff(i)->userid,"new_hint"),sizeof(msg),msg,NULL);
          }
     }
}

/* Check the answer. */
GBOOL FW_FTGam::check_answer(const CHAR *text)
{
     return(!finished && sameas(text,current.answer));
}

/* Apply the result of a correct answer. */
VOID FW_FTGam::winner()
{
     add_score();
     stats->add_win(hint_count);
     prfmlt(FT1UGOT,usaptr->userid,current.answer);
     out->tell_others_cs();
     out->tell_others();
     prfmlt(FT1IGOT);
     previous_question=current.id;
     stzcpy(previous_category,current.category,sizeof(previous_category));
     memset(&current,0,sizeof(current));
     hint_count=0;
     finished=1;
     clear_votes();
}

/* Compare the player reply with the accepted answers. */
GBOOL FW_FTGam::try_answer(const CHAR *text)
{
     GBOOL right=FALSE;  /* answer accepted flag */

     if (!(usrptr->flags&INVISB)) {
          if (check_answer(text)) {
               if (haskey(keys.play)) {
                    if (!(users[usrnum]->status&GTCNEXT)) {
                         winner();
                         right=TRUE;
                    }
                    else {
                         prfmlt(FTNOANS);
                    }
               }
               else {
                    prfmlt(FT1NOPLY);
               }
          }
          else {
               prfmlt(FT1BDGSS);
          }
     }
     else {
          prfmlt(FTNOANSI);
     }
     return(right);
}

/* Check the proposed answer against the question. */
VOID FW_FTGam::chkans(UINT length,CHAR *value)
{
     struct flddef answerFDA[] = {  /* client field layout for answer */
          { CVTFLD_SHORT, 1,      fldoff(answermsg,right),   NULL },
          { CVTFLD_LONG,  3,      fldoff(answermsg,session), NULL },
          { CVTFLD_SHORT, 1,      fldoff(answermsg,wrong),   NULL },
          { CVTFLD_CHAR,  TXTLEN, fldoff(answermsg,text),    NULL },
          { CVTFLD_END,   0,      0,                         NULL }
     };
     struct answermsg *reply=(struct answermsg *)rsptmp;  /* client response */
     struct ftscore *row;  /* screen row */
     CHAR text[QANSSIZ];  /* message text */

     memset(reply,0,sizeof(struct answermsg));
     b2ccpy(text,value,length+1);
     if (try_answer(text)) {
          reply->right=VBTRUE;
     }
     else {
          reply->wrong=VBTRUE;
     }
     stzcpy(reply->text,(CHAR *)ptrblok(prfbuffers,clingo),TXTLEN);
     trim_right(stp4cs(reply->text));
     if ((row=scores->find(usaptr->userid)) != NULL) {
          reply->session=rounds[usrnum].score;
          reply->score=row->score;
          reply->best=row->best;
     }
     else {
          reply->session=0;
          reply->score=0;
          reply->best=0;
     }
     c2bcvt(reply->text,TXTLEN);
     rsp2write(TRUE,sizeof(struct answermsg),rsptmp,answerFDA);
}

/* Send the text to the client. */
INT FW_FTGam::sndtxt(UINT length,CHAR *value)
{
     INT answer=0;  /* answer text */
     CHAR text[QANSSIZ];  /* message text */

     if (length >= sizeof(text)) {
          length=sizeof(text)-1;
     }
     b2ccpy(text,value,length+1);
     if (check_answer(text)) {
          chkans(length,value);
          answer=1;
     }
     return(answer);
}

/* Process a request to skip this question. */
VOID FW_FTGam::req_next()
{
     struct flddef nextFDA[] = {  /* client field layout for next */
          { CVTFLD_SHORT, 1,      fldoff(okmsg,ok),   NULL },
          { CVTFLD_CHAR,  TXTLEN, fldoff(okmsg,text), NULL },
          { CVTFLD_END,   0,      0,                  NULL }
     };
     struct okmsg *reply=(struct okmsg *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct okmsg));
     if (!(usrptr->flags&INVISB)) {
          if (options.nxtone || count_players() > 1) {
               vote_next();
               memset(reply,0,sizeof(struct okmsg));
          }
          else {
               reply->ok=VBTRUE;
               prfmlt(FTNXTMOR);
               stzcpy(reply->text,(CHAR *)ptrblok(prfbuffers,clingo),TXTLEN);
               trim_right(stp4cs(reply->text));
          }
     }
     else {
          reply->ok=VBTRUE;
          prfmlt(FT1NNXTI);
          stzcpy(reply->text,(CHAR *)ptrblok(prfbuffers,clingo),TXTLEN);
          trim_right(stp4cs(reply->text));
     }
     c2bcvt(reply->text,TXTLEN);
     rsp2write(TRUE,sizeof(struct okmsg),rsptmp,nextFDA);
}

/* Handle the operator command for next. */
VOID FW_FTGam::sys_next()
{
     struct okmsg *reply=(struct okmsg *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct okmsg));
     reply->ok=VBTRUE;
     force_next();
     c2bcvt(reply->text,TXTLEN);
     rsp2write(TRUE,sizeof(struct okmsg),rsptmp,okmsgFDA);
}

/* Handle the operator command for clear. */
VOID FW_FTGam::sys_clear()
{
     struct okmsg *reply=(struct okmsg *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct okmsg));
     reply->ok=VBTRUE;
     clear();
     c2bcvt(reply->text,TXTLEN);
     rsp2write(TRUE,sizeof(struct okmsg),rsptmp,okmsgFDA);
}

/* Retrieve the preceding question. */
VOID FW_FTGam::prev_q()
{
     struct question *reply=(struct question *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct question));
     FW_qserv_get_question(reply,previous_question);
     memset(reply->answer,0,sizeof(reply->answer));
     rsp2read(NULL,sizeof(struct question),rsptmp,questionFDA);
}

/* Handle the operator command for answers. */
VOID FW_FTGam::sys_ans()
{
     struct flddef ansFDA[] = {  /* client field layout for ans */
          { CVTFLD_SHORT, 1,       fldoff(ansmsg,ok),   NULL },
          { CVTFLD_CHAR,  QANSSIZ, fldoff(ansmsg,text), NULL },
          { CVTFLD_END,   0,       0,                   NULL }
     };
     struct ansmsg *reply=(struct ansmsg *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct ansmsg));
     shocst("FW: Trivia: Sys Answer","Farwest Trivia: %s: Sysop Answer command used!",uacoff(usrnum)->userid);
     reply->ok=VBTRUE;
     c2bcpy(reply->text,current.answer,sizeof(reply->text));
     rsp2read(NULL,sizeof(struct ansmsg),rsptmp,ansFDA);
}

/* Handle the operator command for configuration. */
VOID FW_FTGam::sys_cfg()
{
     struct flddef cfgFDA[] = {  /* client field layout for cfg */
          { CVTFLD_SHORT, 1,    fldoff(cfgmsg,ok),   NULL },
          { CVTFLD_CHAR,  3072, fldoff(cfgmsg,text), NULL },
          { CVTFLD_END,   0,    0,                   NULL }
     };
     struct cfgmsg *reply=(struct cfgmsg *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct cfgmsg));
     reply->ok=VBTRUE;
     show_config();
     stzcpy(reply->text,(CHAR *)ptrblok(prfbuffers,clingo),3072);
     stp4cs(reply->text);
     c2bcvt(reply->text,3072);
     rsp2read(NULL,sizeof(struct cfgmsg),rsptmp,cfgFDA);
}

/* Handle the operator command for stats. */
VOID FW_FTGam::sys_stats()
{
     struct flddef stsFDA[] = {  /* client field layout for sts */
          { CVTFLD_SHORT, 1,    fldoff(stsmsg,ok),   NULL },
          { CVTFLD_CHAR,  2048, fldoff(stsmsg,text), NULL },
          { CVTFLD_END,   0,    0,                   NULL }
     };
     struct stsmsg *reply=(struct stsmsg *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct stsmsg));
     reply->ok=VBTRUE;
     show_stats();
     stzcpy(reply->text,(CHAR *)ptrblok(prfbuffers,clingo),3072);
     stp4cs(reply->text);
     c2bcvt(reply->text,3072);
     rsp2read(NULL,sizeof(struct stsmsg),rsptmp,stsFDA);
}

/* List the available question categories. */
VOID FW_FTGam::cat_list()
{
     struct catlist *reply=(struct catlist *)rsptmp;  /* client response */
     INT i,j;

     memset(reply,0,sizeof(struct catlist));
     c2bcpy(reply->current,selected_category,NAMELEN);
     i=0;
     stzcpy(reply->name[i],"GENERAL",NAMELEN);
     while (reply->name[i][0] != '\0') {
          i++;
          stzcpy(reply->name[i],FW_qserv_get_next_category(&reply->current[i*NAMELEN]),NAMELEN);
     }
     reply->count=i;
     for (i=0 ; i < reply->count ; i++) {
          for (j=0 ; reply->name[i][j] != '\0' ; j++) {
               if (reply->name[i][j] == 255) {
                    reply->name[i][j]=' ';
               }
          }
          c2bcvt(reply->name[i],NAMELEN);
     }
     struct flddef listFDA[] = {  /* client field layout for list */
          { CVTFLD_SHORT, 1,              fldoff(catlist,count),   NULL },
          { CVTFLD_CHAR,  NAMELEN,        fldoff(catlist,current), NULL },
          { CVTFLD_CHAR,  MAXCAT*NAMELEN, fldoff(catlist,name),    NULL },
          { CVTFLD_END,   0,              0,                       NULL }
     };
     cvtDataIP(reply,reply->count*NAMELEN+(NAMELEN+2*sizeof(SHORT)),
               reply->count*NAMELEN+(NAMELEN+2*sizeof(SHORT)),
               listFDA,CVTSERVER,CVTCLIENT,usrnum);
     rsp2read(NULL,reply->count*NAMELEN+(NAMELEN+2*sizeof(SHORT)),rsptmp,NULL);
}

/* Select another question category. */
VOID FW_FTGam::change_cat(CHAR *value)
{
     struct okmsg *reply=(struct okmsg *)rsptmp;  /* client response */
     CHAR category[NAMELEN];  /* question category */

     memset(reply,0,sizeof(struct okmsg));
     b2ccpy(category,value,sizeof(category));
     if (FW_qserv_category_exists(strupr(category))) {
          stzcpy(selected_category,category,sizeof(selected_category));
          reply->ok=VBTRUE;
     }
     else {
          prfmlt(FTNOCAT,category);
          stzcpy(reply->text,(CHAR *)ptrblok(prfbuffers,clingo),TXTLEN);
          stp4cs(reply->text);
          c2bcvt(reply->text,TXTLEN);
     }
     c2bcvt(reply->text,TXTLEN);
     rsp2write(TRUE,sizeof(struct okmsg),rsptmp,okmsgFDA);
}

/* Handle the operator command for score. */
VOID FW_FTGam::sys_score(CHAR *value)
{
     struct okmsg *reply=(struct okmsg *)rsptmp;  /* client response */
     CHAR userid[UIDSIZ];  /* BBS account name */

     memset(reply,0,sizeof(struct okmsg));
     b2ccpy(userid,value,sizeof(userid));
     if (valid_user(userid)) {
          prfmlt(FTSSCORE,userid);
          show_score(userid);
          reply->ok=VBTRUE;
     }
     else {
          prfmlt(GTCNOUSR,userid);
     }
     stzcpy(reply->text,(CHAR *)ptrblok(prfbuffers,clingo),TXTLEN);
     stp4cs(reply->text);
     c2bcvt(reply->text,TXTLEN);
     rsp2write(TRUE,sizeof(struct okmsg),rsptmp,okmsgFDA);
}

#line 1 "\wgdev\fw_ftriv\fw_ftgam.cpp"
/* Mail the question report to the configured recipient. */
VOID FW_FTGam::mail_error_report(LONG id,const CHAR *text)
{
     struct question q;

     FW_qserv_get_question(&q,id);
     if (q.id != 0 && options.errid[0] != '\0') {
          if (options.errid[0] == '/') {
               if (getfid(options.errid+1)) {
                    FW_msg_send_mailmsg(options.errid,PRODUCT,"Question Error Report",FTAERRP1,
                         l2as(q.id),q.category,q.prompt,q.answer,usaptr->userid,text,NULL);
                    shocst("FW: Trivia: Error Report","%s has reported an error in Trivia",usaptr->userid);
               }
               else {
#line 862
                    write_log(PRODUCT,VERSION,"%s FW_FTGam::mail_error_report(): line %d: %s not the name of a Forum on the system.",__FILE__,__LINE__,options.errid);
                    FW_msg_send_mailmsg("Sysop",PRODUCT,"Bad Error User-ID",FTBADID,options.errid,NULL);
                    shocst("FW: Trivia: Error Report","%1.18s tried to reported an error to userid: %s",usaptr->userid,options.errid);
               }
          }
          else if (valid_user(options.errid) || getfid(options.errid)) {
               FW_msg_send_mailmsg(options.errid,PRODUCT,"Question Error Report",FTAERRP1,
                    l2as(q.id),q.category,q.prompt,q.answer,usaptr->userid,text,NULL);
               shocst("FW: Trivia: Error Report","%s has reported an error in Trivia",usaptr->userid);
          }
          else {
#line 871
               write_log(PRODUCT,VERSION,"%s FW_FTGam::mail_error_report(): line %d: %s is not a valid ID or Forum name.",__FILE__,__LINE__,options.errid);
               FW_msg_send_mailmsg("Sysop",PRODUCT,"Bad Error User-ID",FTBADID,options.errid,NULL);
               shocst("FW: Trivia: Error Report","%1.18s tried to reported an error to userid: %s",usaptr->userid,options.errid);
          }
     }
}

/* Report a problem with the question. */
VOID FW_FTGam::q_error(UINT length,VOID *value)
{
     struct errormsg report;  /* question error report */
     struct okmsg *reply;  /* client response */

     report.id=((struct errormsg *)value)->id;
     b2ccpy(report.text,((struct errormsg *)value)->text,length-sizeof(LONG)+1);
     reply=(struct okmsg *)rsptmp;
     memset(reply,0,sizeof(struct okmsg));
     reply->ok=VBTRUE;
     mail_error_report(report.id,report.text);
     c2bcvt(reply->text,TXTLEN);
     rsp2write(TRUE,sizeof(struct okmsg),rsptmp,okmsgFDA);
}

/* Get the question number. */
VOID FW_FTGam::get_qnum(LONG *id)
{
     struct question *reply=(struct question *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct question));
     FW_qserv_get_question(reply,*id);
     memset(reply->answer,0,sizeof(reply->answer));
     rsp2write(TRUE,sizeof(struct question),rsptmp,questionFDA);
}

/* Serve a client data request for the game. */
INT FW_FTGam::read(INT reqid,struct saunam *dpk)
{
     INT handled=1;  /* request handled flag */

     if (reqid == 0) {
          if (sameas(dpk->suffix,"CURRENT_Q")) {
               current_q();
          }
          else if (sameas(dpk->suffix,"GET_SCORE")) {
               get_score();
          }
          else if (sameas(dpk->suffix,"SETUP")) {
               setup();
          }
          else if (sameas(dpk->suffix,"ABOUT")) {
               about();
          }
          else if (sameas(dpk->suffix,"HGH_SCORE")) {
               high_list();
          }
          else if (sameas(dpk->suffix,"BEST_LIST")) {
               best_list();
          }
          else if (sameas(dpk->suffix,"PRIZE_LIST")) {
               prize_list();
          }
          else if (sameas(dpk->suffix,"USER_LIST")) {
               user_list();
          }
          else if (sameas(dpk->suffix,"GETQ_PREV")) {
               prev_q();
          }
          else if (sameas(dpk->suffix,"SYS_ANS")) {
               sys_ans();
          }
          else if (sameas(dpk->suffix,"SYS_CFG")) {
               sys_cfg();
          }
          else if (sameas(dpk->suffix,"SYS_STATS")) {
               sys_stats();
          }
          else if (sameas(dpk->suffix,"CAT_LIST")) {
               cat_list();
          }
          else {
               handled=0;
          }
     }
     else {
          handled=0;
     }
     return(handled);
}

/* Dispatch incoming client data to the game. */
INT FW_FTGam::write(struct saunam *dpk,UINT length,VOID *value)
{
     INT handled=1;  /* request handled flag */

     if (sameas(dpk->suffix,"CHKANS")) {
          chkans(length,(CHAR *)value);
     }
     else if (sameas(dpk->suffix,"SNDTXT")) {
          handled=sndtxt(length,(CHAR *)value);
     }
     else if (sameas(dpk->suffix,"REQ_NEXT")) {
          req_next();
     }
     else if (sameas(dpk->suffix,"SYS_NEXT")) {
          sys_next();
     }
     else if (sameas(dpk->suffix,"SYS_CLEAR")) {
          sys_clear();
     }
     else if (sameas(dpk->suffix,"CHGCAT")) {
          change_cat((CHAR *)value);
     }
     else if (sameas(dpk->suffix,"SYS_SCORE")) {
          sys_score((CHAR *)value);
     }
     else if (sameas(dpk->suffix,"GET_QNUM")) {
          get_qnum((LONG *)value);
     }
     else if (sameas(dpk->suffix,"Q_ERROR")) {
          q_error(length,value);
     }
     else {
          handled=0;
     }
     return(handled);
}

/* Send a message to the participating players. */
VOID FW_FTGam::tell_players()
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if (users[i]->status&GTCACTIVE) {
               outmlt(i);
          }
     }
     clrmlt();
}

/* Clear the votes. */
VOID FW_FTGam::clear_votes()
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          users[i]->status&=~GTCNEXT;
     }
}

/* Get the question. */
VOID FW_FTGam::get_question()
{
     if (FW_qserv_active()) {
          if (checker->check(keys.actcode)) {
               FW_qserv_get_random_question(&current,selected_category);
          }
          else {
               FW_qserv_get_question(&current,(USHORT)random->next()%DEMOQS+1);
          }
          if (current.id == 0) {
               prfmlt(FTACNTFD);
               pmlt(options.prompt);
#line 1017
               write_log(PRODUCT,VERSION,"File: %s, Line %d: FW_FTGam::get_question(): Cannot find any question!",__FILE__,__LINE__);
          }
     }
     else {
          unavailable=1;
     }
}

/* Choose a fresh question for the room. */
VOID FW_FTGam::new_question()
{
     INT i;

     setmbk(msgbank);
     hint_count=0;
     if (current.id != 0) {
          previous_question=current.id;
          stzcpy(previous_category,current.category,sizeof(previous_category));
     }
     get_question();
     memset(hint,0,sizeof(hint));
     for (i=0 ; current.answer[i] != '\0' ; i++) {
          if (ispunct(current.answer[i]) || isspace(current.answer[i])) {
               hint[i]=current.answer[i];
          }
          else {
               hint[i]='.';
          }
     }
     prfmlt(FTQUEST,current.prompt,hint);
     pmlt(options.prompt);
     tell_players();
     send_question();
     stats->add_question();
     clear_votes();
}

/* Give the hint. */
VOID FW_FTGam::give_hint()
{
     INT i,pos;  /* scan index and position */

     setmbk(msgbank);
     if (hint_count == 3) {
          if (options.shansr) {
               prfmlt(FTANSWER,current.prompt,current.answer);
          }
          else {
               prfmlt(FTANSWNS);
          }
          new_question();
     }
     else {
          switch (options.diflvl) {
          case 1:
          case 2:
          case 3:
               pos=0;
               for (i=0 ; i <= hint_count ; i++) {
                    if (current.answer[pos] == ' ' || ispunct(current.answer[pos])) {
                         pos++;
                    }
                    pos++;
               }
               pos--;
               for (i=pos ; current.answer[i] != '\0' ; i++) {
                    if (current.answer[pos] == current.answer[i]) {
                         hint[i]=current.answer[i];
                    }
               }
               break;
          case 4:
               pos=0;
               for (i=0 ; i <= hint_count ; i++) {
                    if (current.answer[pos] == ' ' || ispunct(current.answer[pos])) {
                         pos++;
                    }
                    pos++;
               }
               for (i=0 ; i < pos ; i++) {
                    hint[i]=current.answer[i];
               }
               break;
          }
          prfmlt(FTANSIS,hint_count+1,current.prompt,hint);
          pmlt(options.prompt);
          tell_players();
          send_hint(hint);
          hint_count++;
     }
}

/* Advance the game clock and pending round events. */
VOID FW_FTGam::tick()
{
     if (!restart) {
          if (!finished) {
               if (options.hdelay > ticks) {
                    ticks++;
               }
               else {
                    ticks=0;
                    give_hint();
               }
          }
          else {
               restart++;
               if (options.qdelay == 0) {
                    tick();
               }
               else {
                    rtkick(options.qdelay,::tick);
               }
               return;
          }
     }
     else {
          ticks=0;
          finished=0;
          restart=0;
          new_question();
     }
     if (!unavailable) {
          rtkick(1,::tick);
     }
}

/* Display the personal best standings. */
VOID FW_FTGam::show_best()
{
     struct ftscore *row;  /* screen row */
     INT i;

     prfmlt(FTATOP,PLACES);
     if ((row=scores->get_first(2)) != NULL) {
          for (i=0 ; i < PLACES ; i++) {
               if (row != NULL) {
                    memcpy(&standings[i],row,sizeof(struct ftscore));
               }
               else {
                    memset(&standings[i],0,sizeof(struct ftscore));
               }
               row=scores->get_next();
          }
     }
     else {
          memset(standings,0,COLUMN*(2*sizeof(struct ftscore)));
     }
     for (i=0 ; i < COLUMN ; i++) {
          if (standings[i].userid[0] != '\0') {
               prfmlt(FTTOPSCR,i+1,standings[i].userid,spr("%ld",standings[i].best),
                    COLUMN+i+1,standings[COLUMN+i].userid,spr("%ld",standings[COLUMN+i].best));
          }
          else {
               prfmlt(FTTOPSCR,i+1," ","0",COLUMN+i+1," ","0");
          }
     }
     prfmlt(FTATPEND);
}

/* Display the high-score standings. */
VOID FW_FTGam::show_high()
{
     struct ftscore *row;  /* screen row */
     INT i;

     if ((row=scores->get_first(2)) != NULL) {
          prfmlt(FTTOPLST,row->userid,spr("%ld",row->best),PLACES);
     }
     else {
          prfmlt(FTTOPLST,"None","N/A",PLACES);
     }
     if ((row=scores->get_first(1)) != NULL) {
          for (i=0 ; i < PLACES ; i++) {
               if (row != NULL) {
                    memcpy(&standings[i],row,sizeof(struct ftscore));
               }
               else {
                    memset(&standings[i],0,sizeof(struct ftscore));
               }
               row=scores->get_next();
          }
     }
     else {
          memset(standings,0,COLUMN*(2*sizeof(struct ftscore)));
     }
     for (i=0 ; i < COLUMN ; i++) {
          if (standings[i].userid[0] != '\0' && standings[i].score != 0) {
               prfmlt(FTTOPSCR,i+1,standings[i].userid,spr("%ld",standings[i].score),
                    COLUMN+i+1,standings[COLUMN+i].score != 0 ? standings[COLUMN+i].userid : " ",
                    spr("%ld",standings[COLUMN+i].score));
          }
          else {
               prfmlt(FTTOPSCR,i+1," ","0",COLUMN+i+1," ","0");
          }
     }
     prfmlt(FTTOPEND,PLACES);
}

/* Count the connected players in the room. */
INT FW_FTGam::count_players()
{
     INT n=0;
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE) && !(usroff(i)->flags&INVISB)) {
               n++;
          }
     }
     return(n);
}

/* Scan the available entries. */
VOID FW_FTGam::scan()
{
     INT i;
     CHAR doing[50];  /* doing text */

     prfmlt(FTSCNHDR);
     for (i=0 ; i < nterms ; i++) {
          if ((!(usroff(i)->flags&INVISB) && (users[i]->status&GTCACTIVE))
             || (users[i]->status&GTCEDITOR) || (users[i]->status&GTCERROR)) {
               prfmlt(FTSCNLN1,
                    (users[usrnum]->bits[i]&GTCIGNORE) ? '+' : ' ',
                    (users[usrnum]->bits[i]&GTCFORGOT) ? '*' : ' ',
                    (users[i]->status&GTCNEXT) ? 'N' : ' ',
                    uacoff(i)->userid,spr("%4ld",rounds[i].score));
               if (users[i]->status&GTCEDITOR) {
                    stzcpy(doing,getmsg(FTACT1),sizeof(doing));
                    prfmlt(FTSCNLN2,doing);
               }
               else if (users[i]->status&GTCERROR) {
                    stzcpy(doing,getmsg(FTACT2),sizeof(doing));
                    prfmlt(FTSCNLN2,doing);
               }
               else {
                    stzcpy(doing,getmsg(FTACT3),sizeof(doing));
                    prfmlt(FTSCNLN2,doing);
               }
          }
     }
     prfmlt(FTSCNTLR);
     if (options.nxtavl) {
          prfmlt(FTSCNTL2);
     }
}

/* Display the available game commands. */
VOID FW_FTGam::help()
{
     prfmlt(FTHELP1);
     if (haskey(keys.error)) {
          prfmlt(FTHELP2);
     }
     prfmlt(FTHELP3);
     if (options.nxtavl) {
          prfmlt(FTHELP4);
     }
     if (options.payout) {
          prfmlt(FTHELP5);
     }
     prfmlt(FTHELP6);
     if (haskey(keys.error)) {
          prfmlt(FTHELP7);
     }
     if (haskey(keys.trivop)) {
          prfmlt(FT1HLP8);
     }
     if (haskey(keys.sysop)) {
          prfmlt(FT1HLP9);
     }
}

/* Show the game statistics. */
VOID FW_FTGam::show_stats()
{
     INT i;
     CHAR num[10][12];  /* entry number */

     for (i=0 ; i <= 9 ; i++) {
          stzcpy(num[i],l2as(((LONG *)stats)[i]),sizeof(num[i]));
     }
     prfmlt(FT1STS1,num[4],num[9],num[0],num[5],num[1],num[6],num[2],num[7],num[3],num[8],
          l2as(stats->won[0]+stats->won[1]+stats->won[2]+stats->won[3]),
          l2as(stats->totwon[0]+stats->totwon[1]+stats->totwon[2]+stats->totwon[3]),
          spr("%ld",scores->count()),
          l2as((mdstats[modnum].seconds+1800)/3600),l2as(mdstats[modnum].creds));
}

/* End the current question and advance the round. */
VOID FW_FTGam::force_next()
{
     hint_count=0;
     restart=1;
     previous_question=current.id;
     stzcpy(previous_category,current.category,sizeof(previous_category));
     memset(&current,0,sizeof(current));
     clear_votes();
     shocst("FW: Trivia: Sys Next","Farwest Trivia: %s: Sysop Next command used!",uacoff(usrnum)->userid);
}

/* Reset the stored state for the next use. */
VOID FW_FTGam::clear()
{
     INT i;

     write_high_scores();
     pay_credits();
     scores->clear_scores();
     stats->reset();
     shocst("FW: Trivia: Sys Clear",PRODUCT ": %s: High scores cleared!",uacoff(usrnum)->userid);
     for (i=0 ; i < nterms ; i++) {
          rounds[i].score=0;
     }
     prfmlt(FTHGHCLR);
}

/* Show the configuration. */
VOID FW_FTGam::show_config()
{
     CHAR *text;  /* message text */

     prfmlt(FT2SYSCF,keys.actcode,keys.crdrat,keys.agent,keys.enter,keys.talk,
          keys.play,keys.score,keys.edit,keys.error,keys.trivop,keys.sysop,
          keys.exempt,yes_no(keys.sysexm),options.prompt,yes_no(options.pfchk),
          options.maxhgh,yes_no(options.veraud),yes_no(options.logmsg),
          yes_no(options.dspetr),options.numusr,options.hdelay,options.qdelay,
          options.diflvl,yes_no(options.shansr),yes_no(options.nxtavl),
          options.nxtavl ? spr("One User Next\x1b[0;32m:\x1b[1;37m          %s",yes_no(options.nxtone)) : " ",
          options.clear_name(),
          options.clrtop == 2 ? spr("Week Day\x1b[0;32m:\x1b[1;37m               %s",options.day_name()) : " ",
          options.category,options.errid,yes_no(options.payout));
     if (options.payout) {
          text=(CHAR *)alczer(2048);
          sprintf(text,getmsg(FT3CFG2),options.pay[0],options.pay[1],
               options.pay[2],options.pay[3],options.pay[4],options.pay[5],
               options.pay[6],options.pay[7],options.pay[8],options.pay[9],
               options.pay[10],options.pay[11],options.pay[12],options.pay[13],
               options.pay[14],options.pay[15],options.pay[16],options.pay[17],
               options.pay[18],options.pay[19]);
          pmlt("%s",text);
          galfree(text);
     }
     prfmlt(FTCFG3);
}

/* Credit points for a correct reply. */
VOID FW_FTGam::add_score()
{
     if (count_players() >= options.numusr && haskey(keys.score)
        && (!keys.sysexm || !(usaptr->flags&HASMST))
        && (!haskey(keys.exempt) || (usaptr->flags&HASMST))) {
          scores->post(usaptr->userid,current.reward);
          rounds[usrnum].score+=current.reward;
     }
}

/* Count a vote to skip the current question. */
VOID FW_FTGam::vote_next()
{
     INT i;

     if (users[usrnum]->status&GTCNEXT) {
          prfmlt(FTNEXT);
          out->tell_self();
          return;
     }
     users[usrnum]->status|=GTCNEXT;
     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE) && !(usroff(i)->flags&INVISB)
             && !(users[i]->status&GTCNEXT)) {
               prfmlt(FTUSRNXT,usaptr->userid);
               out->say_others_cs();
               out->say_others();
               prfmlt(FTNEXT);
               out->tell_self();
               return;
          }
     }
     hint_count=0;
     restart=1;
     previous_question=current.id;
     stzcpy(previous_category,current.category,sizeof(previous_category));
     memset(&current,0,sizeof(current));
     clear_votes();
     prfmlt(FTNXTREQ);
     out->tell_room_cs();
     out->tell_room();
}

/* Show the score. */
VOID FW_FTGam::show_score(const CHAR *userid)
{
     struct ftscore *row;  /* screen row */

     if ((row=scores->find(userid)) != NULL) {
          if (onsysn(userid,TRUE)) {
               if (othusp->flags&INVISB) {
                    rounds[othusn].score=0;
                    prfmlt(FTSCORE,"0",spr("%ld",row->score),spr("%ld",row->best));
               }
               else {
                    prfmlt(FTSCORE,spr("%ld",rounds[othusn].score),spr("%ld",row->score),spr("%ld",row->best));
               }
          }
          else {
               prfmlt(FTSCORE,"0",spr("%ld",row->score),spr("%ld",row->best));
          }
     }
     else {
          prfmlt(FTSCORE,"0","0","0");
     }
}

/* Show the prizes. */
VOID FW_FTGam::show_prizes()
{
     struct ftscore *row;  /* screen row */
     INT n=0;

     prfmlt(FTPAYHDR);
     if (options.pay[0] != 0 && (row=scores->get_first(1)) != NULL) {
          do {
               if (row->score != 0) {
                    prfmlt(FTPAYLN,place_name(++n),row->userid,spr("%ld",options.pay[n]));
               }
          } while (n < NUMPAY && options.pay[n] != 0
             && (row=scores->get_next()) != NULL);
     }
     prfmlt(FTPAYTLR);
}

/* Handle the score command. */
VOID FW_FTGam::score_command()
{
     INT i;
     CHAR name[INPSIZ];  /* display name */

     memset(name,0,sizeof(name));
     for (i=2 ; i < margc ; i++) {
          stzcat(name,margv[i],sizeof(name));
          stzcat(name," ",sizeof(name));
     }
     trim_right(name);
     if (valid_user(name)) {
          prfmlt(FTSSCORE,name);
          show_score(name);
     }
     else {
          prfmlt(GTCNOUSR,name);
     }
}

/* Handle the category command. */
VOID FW_FTGam::category_command()
{
     INT i;
     CHAR category[NAMELEN];  /* question category */
     CHAR name[INPSIZ];  /* display name */

     memset(name,0,sizeof(name));
     for (i=2 ; i < margc ; i++) {
          stzcat(name,margv[i],sizeof(name));
          stzcat(name," ",sizeof(name));
     }
     trim_right(name);
     if (sameas(name,"LIST")) {
          prfmlt(FTCATLSH);
          stzcpy(category,"GENERAL",sizeof(category));
          while (category[0] != '\0') {
               prfmlt(FTCATLST,category);
               stzcpy(category,FW_qserv_get_next_category(category),sizeof(category));
          }
     }
     else if (FW_qserv_category_exists(strupr(name))) {
          stzcpy(selected_category,name,sizeof(selected_category));
          prfmlt(FTCATCHG,name);
     }
     else {
          prfmlt(FTNOCAT,name);
     }
}

/* Collect a report about a faulty question. */
VOID FW_FTGam::error_report(LONG question,LONG detail)
{
     struct question q;

     if (question != 0) {
          FW_qserv_get_question(&q,question);
          if (q.id != 0) {
               prfmlt(FTERRHDR);
               prfmlt(usrptr->substt=FTERRMSG,q.prompt);
               prfmlt(GTCEDLN);
               rounds[usrnum].question=question;
               rounds[usrnum].detail=detail;
               users[usrnum]->status&=~GTCACTIVE;
               users[usrnum]->status|=GTCERROR;
               usrptr->flags|=NOINJO;
               usrptr->flags|=NOGLOB;
               btumil(usrnum,78);
          }
          else {
#line 1539
               write_log(PRODUCT,VERSION,"%s: FW_GTGam::error_report(): line %d: No previous question!",__FILE__,__LINE__);
          }
     }
     else {
          prfmlt(FTNOEQ);
     }
}

/* Display question numbers. */
VOID FW_FTGam::show_numbers()
{
     prfmlt(FTAQNUMS,
          previous_question == 0 ? "none" : spr("%lu",previous_question),
          previous_question == 0 ? "N/A" : previous_category,
          current.id == 0 ? "none" : spr("%lu",current.id),
          current.id == 0 ? "N/A" : current.category);
}

/* Process entry into the game. */
VOID FW_FTGam::entry()
{
     if (options.nxtavl) {
          prfmlt(FTNXTBUT);
     }
     if (haskey(keys.error)) {
          prfmlt(FTERRBUT);
     }
     users[usrnum]->channel=0;
     if (options.dspetr) {
          show_high();
     }
}

/* Continue the suspended game. */
INT FW_FTGam::resume()
{
     INT handled=1;  /* request handled flag */
     struct question q;

     switch (usrptr->substt) {
     case FTERRMSG:
          FW_qserv_get_question(&q,rounds[usrnum].question);
          if (q.id != 0) {
               prfmlt(usrptr->substt=FTERRMSG,q.prompt);
               prfmlt(GTCEDLN);
          }
          break;
     default:
          handled=0;
          break;
     }
     return(handled);
}

/* Dispatch a trivia command. */
INT FW_FTGam::command()
{
     INT handled=1;  /* request handled flag */
     INT i;

     rstrin();
     if (check_answer(::input)) {
          if (!(usrptr->flags&INVISB)) {
               if (haskey(keys.play)) {
                    if (!(users[usrnum]->status&GTCNEXT)) {
                         winner();
                         handled=1;
                    }
                    else {
                         prfmlt(FTNOANS);
                    }
               }
               else {
                    prfmlt(FT1NOPLY);
               }
          }
          else {
               prfmlt(FTNOANSI);
          }
     }
     else {
          parsin();
          if (margc == 1) {
               if (sameas(margv[0],"D") || sameas(margv[0],"DISPLAY")) {
                    if (current.id != 0) {
                         prfmlt(FTANSIS,hint_count,current.prompt,hint);
                    }
                    else {
                         prfmlt(FTNOQ);
                    }
               }
               else if (sameas(margv[0],"H") || sameas(margv[0],"HIGH")) {
                    show_high();
               }
               else if (sameas(margv[0],"B") || sameas(margv[0],"BEST")) {
                    show_best();
               }
               else if (sameas(margv[0],"SCAN") || sameas(margv[0],"/S")) {
                    scan();
               }
               else if (sameas(margv[0],"N") || sameas(margv[0],"NEXT")) {
                    if (options.nxtavl) {
                         if (!(usrptr->flags&INVISB)) {
                              if (options.nxtone || count_players() > 1) {
                                   vote_next();
                              }
                              else {
                                   prfmlt(FTNXTMOR);
                              }
                         }
                         else {
                              prfmlt(FT1NNXTI);
                         }
                    }
                    else {
                         handled=0;
                    }
               }
               else if (sameas(margv[0],"E") || sameas(margv[0],"ERROR")) {
                    if (haskey(keys.error)) {
                         error_report(current.id,previous_question);
                    }
                    else {
                         handled=0;
                    }
               }
               else if (sameas(margv[0],"S") || sameas(margv[0],"SCORE")) {
                    show_score(usaptr->userid);
               }
               else if (sameas(margv[0],"P") || sameas(margv[0],"PRIZES")) {
                    if (options.payout) {
                         show_prizes();
                    }
                    else {
                         handled=0;
                    }
               }
               else if (sameas(margv[0],"Q") || sameas(margv[0],"Q#")) {
                    show_numbers();
               }
               else if (sameas(margv[0],"?") || sameas(margv[0],"HELP")) {
                    help();
               }
               else if (sameas(margv[0],"HELP2")) {
                    prfmlt(FTAHELP9);
               }
               else if (sameas(margv[0],"V") || sameas(margv[0],"VERSION")) {
                    show_version();
               }
               else {
                    handled=0;
               }
          }
          else if (margc == 2) {
               if (sameas(margv[0],"E") || sameas(margv[0],"ERROR")) {
                    if (haskey(keys.error)) {
                         if (checker->check(keys.actcode)) {
                              if (sameas(margv[1],"CURRENT") || sameas(margv[1],"C")) {
                                   error_report(current.id,previous_question);
                              }
                              else if (sameas(margv[1],"PREVIOUS") || sameas(margv[1],"P")) {
                                   error_report(previous_question,NODETAIL);
                              }
                              else if (all_digits(margv[1])) {
                                   error_report(atol(margv[1]),NODETAIL);
                              }
                              else if (sameas(margv[1],"HELP") || sameas(margv[1],"?")) {
                                   prfmlt(FTEHELP,options.errid);
                              }
                              else {
                                   handled=0;
                              }
                         }
                         else {
                              prfmlt(FTNOERR);
                         }
                    }
                    else {
                         handled=0;
                    }
               }
               else if (sameas(margv[0],"SYS")) {
                    if (haskey(keys.sysop)) {
                         if (sameas(margv[1],"?") || sameas(margv[1],"HELP")) {
                              prfmlt(FTASYSHP);
                         }
                         else if (checker->check(keys.actcode)) {
                              if (sameas(margv[1],"ANSWER")) {
                                   pmlt("%s\n",current.answer);
                                   shocst("FW: Trivia: Sys Answer","Farwest Trivia: %s: Sysop Answer command used!",uacoff(usrnum)->userid);
                              }
                              else if (sameas(margv[1],"STATS")) {
                                   show_stats();
                              }
                              else if (sameas(margv[1],"NEXT")) {
                                   force_next();
                              }
                              else if (sameas(margv[1],"CLEAR")) {
                                   clear();
                              }
                              else if (sameas(margv[1],"CONFIG")) {
                                   show_config();
                              }
                              else if (sameas(margv[1],"CATEGORY")) {
                                   prfmlt(FTCURCAT,selected_category);
                              }
                              else {
                                   handled=0;
                              }
                         }
                         else {
                              prfmlt(FT1NOSRG);
                         }
                    }
                    else {
                         handled=0;
                    }
               }
               else if (sameas(margv[0],"TOP")) {
                    if (haskey(keys.trivop)) {
                         if (sameas(margv[1],"?") || sameas(margv[1],"HELP")) {
                              prfmlt(FT1TOPHP);
                         }
                         else if (checker->check(keys.actcode)) {
                              if (sameas(margv[1],"NEXT")) {
                                   hint_count=0;
                                   restart=1;
                                   previous_question=current.id;
                                   stzcpy(previous_category,current.category,sizeof(previous_category));
                                   memset(&current,0,sizeof(current));
                                   clear_votes();
                                   shocst("FW: Trivia: TOp Next","Farwest Trivia: %s: Triv-Op Next command used!",uacoff(usrnum)->userid);
                              }
                              else if (sameas(margv[1],"CATEGORY")) {
                                   prfmlt(FTCURCAT,selected_category);
                              }
                              else {
                                   handled=0;
                              }
                         }
                         else {
                              prfmlt(FT1NOTRG);
                         }
                    }
                    else {
                         handled=0;
                    }
               }
               else {
                    handled=0;
               }
          }
          else if (margc >= 3) {
               if (sameas(margv[0],"SYS")) {
                    if (haskey(keys.sysop)) {
                         if (checker->check(keys.actcode)) {
                              if (sameas(margv[1],"SCORE")) {
                                   score_command();
                              }
                              else if (sameas(margv[1],"CATEGORY")) {
                                   category_command();
                              }
                              else {
                                   handled=0;
                              }
                         }
                         else {
                              prfmlt(FT1NOSRG);
                         }
                    }
                    else {
                         handled=0;
                    }
               }
               else if (sameas(margv[0],"TOP")) {
                    if (haskey(keys.trivop)) {
                         if (checker->check(keys.actcode)) {
                              if (sameas(margv[1],"CATEGORY")) {
                                   category_command();
                              }
                              else {
                                   handled=0;
                              }
                         }
                         else {
                              prfmlt(FT1NOTRG);
                         }
                    }
                    else {
                         handled=0;
                    }
               }
               else {
                    handled=0;
               }
          }
          else {
               handled=0;
          }
          if (!handled) {
               rstrin();
               if (!finished && (options.diflvl == 1 || options.diflvl == 2)) {
                    for (i=0 ; current.answer[i] != '\0' ; i++) {
                         if (toupper(::input[i]) == toupper(current.answer[i])) {
                              hint[i]=current.answer[i];
                         }
                         else if (options.diflvl == 2) {
                              break;
                         }
                    }
               }
               parsin();
          }
     }
     return(handled);
}

/* Dispatch the incoming client message by state. */
INT FW_FTGam::mstate()
{
     INT handled=1;  /* request handled flag */
     struct question q;
     struct question before;  /* prior value */

     switch (usrptr->substt) {
     case FTERRMSG:
          if (margc == 1 && sameas(margv[0],"X")) {
               prfmlt(FTERRAB);
          }
          else {
               rstrin();
               FW_qserv_get_question(&q,rounds[usrnum].question);
               if (rounds[usrnum].detail != NODETAIL) {
                    FW_qserv_get_question(&before,rounds[usrnum].detail);
               }
               if (q.id != 0 && options.errid[0] != '\0') {
                    if (options.errid[0] == '/') {
                         if (getfid(options.errid+1)) {
                              if (rounds[usrnum].detail == NODETAIL) {
                                   FW_msg_send_mailmsg(options.errid,PRODUCT,"Question Error Report",FTAERRP1,
                                        l2as(q.id),q.category,q.prompt,q.answer,usaptr->userid,::input,NULL);
                              }
                              else {
                                   FW_msg_send_mailmsg(options.errid,PRODUCT,"Question Error Report",FTAERRP2,
                                        l2as(before.id),before.category,
                                        l2as(q.id),q.category,q.prompt,q.answer,usaptr->userid,::input,NULL);
                              }
                         }
                         else {
#line 1855
                              write_log(PRODUCT,VERSION,"%s FW_FTGam::mstate(): line %d: %s not the name of a Forum on the system.",__FILE__,__LINE__,options.errid);
                              FW_msg_send_mailmsg("Sysop",PRODUCT,"Bad Error Userid",FTBADID,options.errid,NULL);
                              shocst("FW: Trivia: Error Report","%1.18s tried to reported an error to userid: %s",usaptr->userid,options.errid);
                              prfmlt(FTERRUN);
                         }
                    }
                    else if (valid_user(options.errid) || getfid(options.errid)) {
                         if (rounds[usrnum].detail == NODETAIL) {
                              FW_msg_send_mailmsg(options.errid,PRODUCT,"Question Error Report",FTAERRP1,
                                   l2as(q.id),q.category,q.prompt,q.answer,usaptr->userid,::input,NULL);
                         }
                         else {
                              FW_msg_send_mailmsg(options.errid,PRODUCT,"Question Error Report",FTAERRP2,
                                   l2as(before.id),before.category,
                                   l2as(q.id),q.category,q.prompt,q.answer,usaptr->userid,::input,NULL);
                         }
                         shocst("FW: Trivia: Error Report","%s has reported an error in Trivia",usaptr->userid);
                         prfmlt(FTTXERR);
                    }
                    else {
#line 1885
                         write_log(PRODUCT,VERSION,"%s FW_FTGam::mstate(): line %d: %s is not a valid ID or Forum name.",__FILE__,__LINE__,options.errid);
                         FW_msg_send_mailmsg("Sysop",PRODUCT,"Bad Error Userid",FTBADID,options.errid,NULL);
                         shocst("FW: Trivia: Error Report","%1.18s tried to reported an error to userid: %s",usaptr->userid,options.errid);
                         prfmlt(FTERRUN);
                    }
               }
          }
          usrptr->substt=1;
          users[usrnum]->status|=GTCACTIVE;
          users[usrnum]->status&=~GTCERROR;
          usrptr->flags&=~NOINJO;
          usrptr->flags&=~NOGLOB;
          btumil(usrnum,0);
          break;
     default:
          handled=0;
          break;
     }
     return(handled);
}

/* Process departure from the game. */
VOID FW_FTGam::exit()
{
     if (checker->check(keys.actcode)) {
          prfmlt(FTEXIT);
     }
     else if (FW_qserv_get_num_questions() == DEMOQS) {
          prfmlt(GTCDEMO1,ftriv.descrp,spr("%ld",(LONG)DEMOQS),"75,000");
     }
     else {
          prfmlt(GTCNOAC1,ftriv.descrp);
     }
     outmlt(usrnum);
     clrmlt();
}

/* Initialize the newly connected terminal. */
INT FW_FTGam::logon()
{
     setmbk(msgbank);
     if (options.logmsg) {
          prfmlt(FTLOGON);
     }
     outmlt(usrnum);
     return(0);
}

/* Handle a dropped connection. */
VOID FW_FTGam::hangup()
{
     rounds[usrnum].score=0;
}

/* Award host credits for a prize place. */
VOID FW_FTGam::pay_credits()
{
     struct ftscore *row;  /* screen row */
     INT i;
     INT savusn;  /* terminal number to restore */

     if (options.payout && (row=scores->get_first(1)) != NULL) {
          savusn=usrnum;
          usrnum=-1;
          shocst("FW: " PRODUCT,"FW: Awarding " PRODUCT " credits!");
          usrnum=savusn;
          for (i=0 ; i < NUMPAY && i < PLACES ; i++) {
               if (row != NULL && row->score != 0 && options.pay[i] != 0) {
                    usrnum=-1;
                    addcrd(row->userid,l2as(options.pay[i]),FALSE);
                    usrnum=savusn;
                    setmbk(msgbank);
                    FW_msg_send_mailmsg(row->userid,ftriv.descrp,"Credit Payout",FTCRDPAY,
                         place_name(i+1),l2as(options.pay[i]));
                    rstmbk();
               }
               row=scores->get_next();
          }
     }
}

#define HGHTXT "FW_FTHGH.TXT"       /* scores of the previous periods      */
#define HGHOLD "FW_FTHGH.T-T"       /* its old version                     */

/* Write the high scores. */
VOID FW_FTGam::write_high_scores()
{
     FILE *fp;  /* open stream */
     FILE *old;  /* previous value */
     struct ftscore *row;  /* screen row */
     INT i;
     CHAR line[256];  /* text buffer */

     if (rename(HGHTXT,HGHOLD) == -1) {
          write_log(PRODUCT,VERSION,"FW_FTGam::write_high_scores(): Could not rename \"%s\" to \"%s\"!",HGHTXT,HGHOLD);
     }
     if ((fp=fopen(HGHTXT,"wt")) != NULL) {
          fprintf(fp,"\n");
          fprintf(fp,"Date: %s\n",ncedat(today()));
          fprintf(fp,"Time: %s\n",nctime(now()));
          fprintf(fp,"\n");
          fprintf(fp,"Farwest Trivia high scores before the last reset.\n");
          fprintf(fp,"\n");
          fprintf(fp,"==================== Farwest Trivia Top %2d Players =====================\n",PLACES);
          fprintf(fp,"   User-ID            Score Credits     User-ID            Score Credits\n");
          fprintf(fp,"   ------------------ ----- -------     ------------------ ----- -------\n");
          if ((row=scores->get_first(1)) != NULL) {
               for (i=0 ; i < PLACES ; i++) {
                    if (row != NULL) {
                         memcpy(&standings[i],row,sizeof(struct ftscore));
                    }
                    else {
                         memset(&standings[i],0,sizeof(struct ftscore));
                    }
                    row=scores->get_next();
               }
          }
          else {
               memset(standings,0,COLUMN*(2*sizeof(struct ftscore)));
          }
          for (i=0 ; i < COLUMN ; i++) {
               if (standings[i].userid[0] != '\0' && standings[i].score != 0) {
                    fprintf(fp,"%2d:%-18.18s %5s %7s  ",i+1,standings[i].userid,
                         spr("%ld",standings[i].score),
                         i < NUMPAY ? spr("%ld",options.pay[i]) : "none");
               }
               else {
                    fprintf(fp,"%2d:%-18.18s %5s %7s  ",i+1," ","0","0");
               }
               if (standings[COLUMN+i].userid[0] != '\0' && standings[COLUMN+i].score != 0) {
                    fprintf(fp,"%2d:%-18.18s %5s %7s\n",COLUMN+i+1,standings[COLUMN+i].userid,
                         spr("%ld",standings[COLUMN+i].score),
                         COLUMN+i < NUMPAY ? spr("%ld",options.pay[COLUMN+i]) : "none");
               }
               else {
                    fprintf(fp,"%2d:%-18.18s %5s %7s\n",COLUMN+i+1," ","0","0");
               }
          }
          fprintf(fp,"========================================================================\n");
          fprintf(fp,"\n");
          fprintf(fp,"*********************************************************************\n");
          if ((old=fopen(HGHOLD,"rt")) != NULL) {
               while (fgets(line,sizeof(line)-1,old) != NULL) {
                    fprintf(fp,"%s",line);
               }
               close_file(&old);
          }
          else {
               write_log(PRODUCT,VERSION,"FW_FTGam::write_high_scores(): Cannot open \"%s\" for reading!",HGHOLD);
          }
          if (unlink(HGHOLD) == -1) {
               write_log(PRODUCT,VERSION,"FW_FTGam::write_high_scores(): Could not delete \"%s\"!",HGHOLD);
          }
          close_file(&fp);
     }
     else {
          write_log(PRODUCT,VERSION,"FW_FTGam::write_high_scores(): Cannot open \"%s\" for writing!",HGHTXT);
     }
}

/* Run the daily maintenance callback. */
VOID FW_FTGam::midnight()
{
     INT date=today();  /* calendar date */

     usrnum=-2;
     if (options.veraud) {
          shocst("FW: " PRODUCT " v" VERSION,"Clean up!");
     }
     switch (options.clrtop) {
     case 0:                             /* never */
          return;
     case 1:                             /* every day */
          break;
     case 2:                             /* every week */
          if (daytoday() != options.weekdy) {
               return;
          }
          break;
     case 3:                             /* every month */
          if (ddday(date) != 1) {
               return;
          }
          break;
     case 4:                             /* every other month */
          if (ddday(date) != 1 || ddmon(date)%2 != 1) {
               return;
          }
          break;
     case 5:                             /* every quarter */
          if (ddday(date) != 1 || ddmon(date)%3 != 1) {
               return;
          }
          break;
     case 6:                             /* every half year */
          if (ddday(date) != 1 || ddmon(date)%6 != 1) {
               return;
          }
          break;
     case 7:                             /* every year */
          if (ddday(date) != 1 || ddmon(date) != 1) {
               return;
          }
          break;
     default:
          return;
     }
     usrnum=0;
     write_high_scores();
     pay_credits();
     scores->clear_scores();
     stats->reset();
     usrnum=-2;
     shocst("FW: " PRODUCT ": High Clear!","FW: " PRODUCT ": High scores cleared!");
}

/* Delete the account from the game records. */
VOID FW_FTGam::drop(const CHAR *userid)
{
     if (!scores->drop(userid)) {
     }
}

/* Release the trivia round state. */
FW_FTGam::~FW_FTGam()
{
     if (options.veraud) {
          usrnum=-1;
          shocst("FW: " PRODUCT " v" VERSION,"Shutting down!");
     }
     galfree(rounds);
     delete stats;
     delete random;
     delete scores;
}
