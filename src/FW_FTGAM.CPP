#ifdef GCWINNT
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
     CHAR text[TXTLEN];
};

struct scoreline {                  /* one player of a list                */
     CHAR userid[UIDSIZ];
     LONG score;                    /*   points, or credits for the place  */
};

struct scorelist {                  /* reply: a list of players            */
     SHORT count;
     struct scoreline line[NUMPAY];
};

struct setupmsg {                   /* reply: what the user may do         */
     SHORT play;
     SHORT edit;
     SHORT error;
     SHORT trivop;
     SHORT sysop;
};

struct aboutmsg {                   /* reply: about this program           */
     CHAR product[32];
     CHAR vendor[32];
     CHAR version[8];
     CHAR serial[8];
     CHAR years[16];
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
     CHAR userid[UIDSIZ];
};

struct userlist {                   /* reply: players in the game          */
     SHORT count;
     struct userline line[1];
};

struct answermsg {                  /* reply: judgement of an answer       */
     SHORT right;                   /*   VBTRUE when it was right          */
     LONG session;                  /*   scores of the user                */
     LONG score;
     LONG best;
     SHORT wrong;                   /*   VBTRUE when it was wrong          */
     CHAR text[TXTLEN];
};

struct cfgmsg {                     /* reply: the configuration            */
     SHORT ok;
     CHAR text[3072];
};

struct stsmsg {                     /* reply: the statistics               */
     SHORT ok;
     CHAR text[2048];
};

struct ansmsg {                     /* reply: the answer for the Sysop     */
     SHORT ok;
     CHAR text[QANSSIZ];
};

struct catlist {                    /* reply: the categories               */
     SHORT count;
     CHAR current[NAMELEN];         /*   the one in use                    */
     CHAR name[MAXCAT][NAMELEN];
};

struct errormsg {                   /* request: report of an error         */
     LONG id;                       /*   number of the question            */
     CHAR text[80];                 /*   what is wrong with it             */
};

static struct flddef okmsgFDA[] = {
     { CVTFLD_SHORT, 1,      fldoff(okmsg,ok),   NULL },
     { CVTFLD_CHAR,  TXTLEN, fldoff(okmsg,text), NULL },
     { CVTFLD_END,   0,      0,                  NULL }
};

static struct flddef questionFDA[] = {
     { CVTFLD_LONG, 2, fldoff(question,id), NULL },
     { CVTFLD_CHAR, QCATSIZ+QANSSIZ+QTXTSIZ, fldoff(question,category), NULL },
     { CVTFLD_END,  0, 0, NULL }
};

static struct flddef scorelineFDA[] = {
     { CVTFLD_CHAR, UIDSIZ, fldoff(scoreline,userid), NULL },
     { CVTFLD_LONG, 1,      fldoff(scoreline,score),  NULL },
     { CVTFLD_END,  0,      0,                        NULL }
};

static struct flddef scorelistFDA[] = {
     { CVTFLD_SHORT,  1,      fldoff(scorelist,count), NULL },
     { CVTFLD_STRUCT, NUMPAY, fldoff(scorelist,line),  scorelineFDA },
     { CVTFLD_END,    0,      0,                       NULL }
};

struct saunam *make_dpk(const CHAR *userid,const CHAR *suffix)
{
     static struct saunam dpk;

     stzcpy(dpk.sysid,msysid,SIDSIZ);
     stzcpy(dpk.usrid,userid,UIDSIZ);
     stzcpy(dpk.appid,MODULE,AIDSIZ);
     dpk.flags=0;
     stzcpy(dpk.suffix,suffix,SFXSIZ);
     return(&dpk);
}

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

VOID FW_FTGam::high_list()
{
     struct ftscore *row;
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

VOID FW_FTGam::best_list()
{
     struct ftscore *row;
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

VOID FW_FTGam::prize_list()
{
     struct ftscore *row;
     INT n=0;
     struct scorelist *reply=(struct scorelist *)rsptmp;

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
     struct flddef lineFDA[] = {
          { CVTFLD_CHAR, UIDSIZ, fldoff(scoreline,userid), NULL },
          { CVTFLD_LONG, 1,      fldoff(scoreline,score),  NULL },
          { CVTFLD_END,  0,      0,                        NULL }
     };
     struct flddef listFDA[] = {
          { CVTFLD_SHORT,  1,      fldoff(scorelist,count), NULL },
          { CVTFLD_STRUCT, NUMPAY, fldoff(scorelist,line),  lineFDA },
          { CVTFLD_END,    0,      0,                       NULL }
     };
     cvtDataIP(reply,sizeof(struct scorelist),sizeof(struct scorelist),
               listFDA,CVTSERVER,CVTCLIENT,usrnum);
     rsp2read(NULL,reply->count*sizeof(struct scoreline)+sizeof(SHORT),rsptmp,NULL);
}

VOID FW_FTGam::setup()
{
     struct flddef setupFDA[] = {
          { CVTFLD_SHORT, 5, fldoff(setupmsg,play), NULL },
          { CVTFLD_END,   0, 0,                     NULL }
     };
     struct setupmsg *reply=(struct setupmsg *)rsptmp;

     reply->play=haskey(keys.play) ? VBTRUE : 0;
     reply->edit=haskey(keys.edit) ? VBTRUE : 0;
     reply->error=haskey(keys.error) ? VBTRUE : 0;
     reply->trivop=haskey(keys.trivop) ? VBTRUE : 0;
     reply->sysop=haskey(keys.sysop) ? VBTRUE : 0;
     rsp2read(NULL,sizeof(struct setupmsg),rsptmp,setupFDA);
}

VOID FW_FTGam::about()
{
     struct aboutmsg *reply=(struct aboutmsg *)rsptmp;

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

VOID FW_FTGam::get_score()
{
     struct flddef scoreFDA[] = {
          { CVTFLD_LONG, 3, fldoff(scoremsg,session), NULL },
          { CVTFLD_END,  0, 0,                        NULL }
     };
     struct scoremsg *reply=(struct scoremsg *)rsptmp;
     struct ftscore *row;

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

VOID FW_FTGam::user_list()
{
     INT n=0;
     INT i;
     struct userlist *reply=(struct userlist *)rsptmp;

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
     struct flddef lineFDA[] = {
          { CVTFLD_SHORT, 3,      fldoff(userline,forgot), NULL },
          { CVTFLD_LONG,  1,      fldoff(userline,score),  NULL },
          { CVTFLD_CHAR,  UIDSIZ, fldoff(userline,userid), NULL },
          { CVTFLD_END,   0,      0,                       NULL }
     };
     struct flddef listFDA[] = {
          { CVTFLD_SHORT,  1,      fldoff(userlist,count), NULL },
          { CVTFLD_STRUCT, nterms, fldoff(userlist,line),  lineFDA },
          { CVTFLD_END,    0,      0,                      NULL }
     };
     cvtDataIP(reply,reply->count*sizeof(struct userline)+sizeof(struct userlist),
               reply->count*sizeof(struct userline)+sizeof(struct userlist),
               listFDA,CVTSERVER,CVTCLIENT,usrnum);
     rsp2read(NULL,reply->count*sizeof(struct userline)+sizeof(struct userlist),rsptmp,NULL);
}

VOID FW_FTGam::current_q()
{
     struct question *reply=(struct question *)rsptmp;

     *reply=current;
     stzcpy(reply->answer,hint,sizeof(reply->answer));
     c2bcvt(reply->category,sizeof(reply->category));
     c2bcvt(reply->answer,sizeof(reply->answer));
     c2bcvt(reply->prompt,sizeof(reply->prompt));
     rsp2read(NULL,sizeof(struct question),rsptmp,questionFDA);
}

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

VOID FW_FTGam::send_hint(CHAR *text)
{
     INT i;
     CHAR msg[QANSSIZ];

     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE) && (usroff(i)->flags&ISGCSU)
             && qroom(i,3)) {
               c2bcpy(msg,text,sizeof(msg));
               senddpk(i,MODULE,3,make_dpk(uacoff(i)->userid,"new_hint"),sizeof(msg),msg,NULL);
          }
     }
}

GBOOL FW_FTGam::check_answer(const CHAR *text)
{
     return(!finished && sameas(text,current.answer));
}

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

GBOOL FW_FTGam::try_answer(const CHAR *text)
{
     GBOOL right=FALSE;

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

VOID FW_FTGam::chkans(UINT length,CHAR *value)
{
     struct flddef answerFDA[] = {
          { CVTFLD_SHORT, 1,      fldoff(answermsg,right),   NULL },
          { CVTFLD_LONG,  3,      fldoff(answermsg,session), NULL },
          { CVTFLD_SHORT, 1,      fldoff(answermsg,wrong),   NULL },
          { CVTFLD_CHAR,  TXTLEN, fldoff(answermsg,text),    NULL },
          { CVTFLD_END,   0,      0,                         NULL }
     };
     struct answermsg *reply=(struct answermsg *)rsptmp;
     struct ftscore *row;
     CHAR text[QANSSIZ];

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

INT FW_FTGam::sndtxt(UINT length,CHAR *value)
{
     INT answer=0;
     CHAR text[QANSSIZ];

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

VOID FW_FTGam::req_next()
{
     struct flddef nextFDA[] = {
          { CVTFLD_SHORT, 1,      fldoff(okmsg,ok),   NULL },
          { CVTFLD_CHAR,  TXTLEN, fldoff(okmsg,text), NULL },
          { CVTFLD_END,   0,      0,                  NULL }
     };
     struct okmsg *reply=(struct okmsg *)rsptmp;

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

VOID FW_FTGam::sys_next()
{
     struct okmsg *reply=(struct okmsg *)rsptmp;

     memset(reply,0,sizeof(struct okmsg));
     reply->ok=VBTRUE;
     force_next();
     c2bcvt(reply->text,TXTLEN);
     rsp2write(TRUE,sizeof(struct okmsg),rsptmp,okmsgFDA);
}

VOID FW_FTGam::sys_clear()
{
     struct okmsg *reply=(struct okmsg *)rsptmp;

     memset(reply,0,sizeof(struct okmsg));
     reply->ok=VBTRUE;
     clear();
     c2bcvt(reply->text,TXTLEN);
     rsp2write(TRUE,sizeof(struct okmsg),rsptmp,okmsgFDA);
}

VOID FW_FTGam::prev_q()
{
     struct question *reply=(struct question *)rsptmp;

     memset(reply,0,sizeof(struct question));
     FW_qserv_get_question(reply,previous_question);
     memset(reply->answer,0,sizeof(reply->answer));
     rsp2read(NULL,sizeof(struct question),rsptmp,questionFDA);
}

VOID FW_FTGam::sys_ans()
{
     struct flddef ansFDA[] = {
          { CVTFLD_SHORT, 1,       fldoff(ansmsg,ok),   NULL },
          { CVTFLD_CHAR,  QANSSIZ, fldoff(ansmsg,text), NULL },
          { CVTFLD_END,   0,       0,                   NULL }
     };
     struct ansmsg *reply=(struct ansmsg *)rsptmp;

     memset(reply,0,sizeof(struct ansmsg));
     shocst("FW: Trivia: Sys Answer","Farwest Trivia: %s: Sysop Answer command used!",uacoff(usrnum)->userid);
     reply->ok=VBTRUE;
     c2bcpy(reply->text,current.answer,sizeof(reply->text));
     rsp2read(NULL,sizeof(struct ansmsg),rsptmp,ansFDA);
}

VOID FW_FTGam::sys_cfg()
{
     struct flddef cfgFDA[] = {
          { CVTFLD_SHORT, 1,    fldoff(cfgmsg,ok),   NULL },
          { CVTFLD_CHAR,  3072, fldoff(cfgmsg,text), NULL },
          { CVTFLD_END,   0,    0,                   NULL }
     };
     struct cfgmsg *reply=(struct cfgmsg *)rsptmp;

     memset(reply,0,sizeof(struct cfgmsg));
     reply->ok=VBTRUE;
     show_config();
     stzcpy(reply->text,(CHAR *)ptrblok(prfbuffers,clingo),3072);
     stp4cs(reply->text);
     c2bcvt(reply->text,3072);
     rsp2read(NULL,sizeof(struct cfgmsg),rsptmp,cfgFDA);
}

VOID FW_FTGam::sys_stats()
{
     struct flddef stsFDA[] = {
          { CVTFLD_SHORT, 1,    fldoff(stsmsg,ok),   NULL },
          { CVTFLD_CHAR,  2048, fldoff(stsmsg,text), NULL },
          { CVTFLD_END,   0,    0,                   NULL }
     };
     struct stsmsg *reply=(struct stsmsg *)rsptmp;

     memset(reply,0,sizeof(struct stsmsg));
     reply->ok=VBTRUE;
     show_stats();
     stzcpy(reply->text,(CHAR *)ptrblok(prfbuffers,clingo),3072);
     stp4cs(reply->text);
     c2bcvt(reply->text,3072);
     rsp2read(NULL,sizeof(struct stsmsg),rsptmp,stsFDA);
}

VOID FW_FTGam::cat_list()
{
     struct catlist *reply=(struct catlist *)rsptmp;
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
     struct flddef listFDA[] = {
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

VOID FW_FTGam::change_cat(CHAR *value)
{
     struct okmsg *reply=(struct okmsg *)rsptmp;
     CHAR category[NAMELEN];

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

VOID FW_FTGam::sys_score(CHAR *value)
{
     struct okmsg *reply=(struct okmsg *)rsptmp;
     CHAR userid[UIDSIZ];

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
#else
/* FW_FTGAM.CPP: the trivia game: its questions, commands, scores and client/server requests. */
#include "fw.h"
#include "fwmsg.h"
#endif

#line 1 "\wgdev\fw_ftriv\fw_ftgam.cpp"
#ifdef GCWINNT
VOID FW_FTGam::mail_error_report(LONG id,const CHAR *text)
{
     struct question q;
#endif

#ifdef GCWINNT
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
#else
#define ON      -1                      /* true for the Visual Basic client */
#define LINES   20                      /* scores in a list */

/* Answers to the client ----------------------------------------------------------------------- */
struct Reply { int ok; char text[256]; };
struct ScoreLine { char userid[UIDSIZ]; long score; };
struct ScoreList { int count; ScoreLine line[LINES]; };
struct Setup { int play, edit, error, top, sysop; };
struct About { char module[32], author[32], version[8], release[8], years[16]; };
struct Scores { long now, score, best; };
struct UserLine { int forgotten, ignored, skipped; long score; char userid[UIDSIZ]; };
struct UserList { int count; UserLine line[1]; };
struct Checked { int right; Scores scores; int wrong; char text[256]; };
struct Answer { int ok; char text[80]; };
struct Config { int ok; char text[3072]; };
struct Stats { int ok; char text[2048]; };
struct Categories { int count; char current[24]; char name[250][24]; };
struct ErrorText { long number; char text[80]; };

static struct flddef replyFields[] = {
    { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 256, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
};
static struct flddef questionFields[] = {
    { CVTFLD_LONG, 2, 0, NULL }, { CVTFLD_CHAR, 904, 8, NULL }, { CVTFLD_END, 0, 0, NULL }
};
static struct flddef lineFields[] = {
    { CVTFLD_CHAR, 30, 0, NULL }, { CVTFLD_LONG, 1, 30, NULL }, { CVTFLD_END, 0, 0, NULL }
};
static struct flddef listFields[] = {
    { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_STRUCT, 20, 2, lineFields }, { CVTFLD_END, 0, 0, NULL }
};
static struct saunam address;

static struct saunam *addressOf(char *userid, char *suffix)
{
    stzcpy(address.sysid, msysid, SIDSIZ);
    stzcpy(address.usrid, userid, UIDSIZ);
    stzcpy(address.appid, "FW_FTRIV", AIDSIZ);
    address.flags = '\0';
    stzcpy(address.suffix, suffix, SFXSIZ);
    return &address;
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::q_error(UINT length,VOID *value)
#else
FW_FTGam::FW_FTGam(GTCInfo **who, FW_Out *output, FW_TPref *preferences)
#endif
{
#ifdef GCWINNT
     struct errormsg report;
     struct okmsg *reply;

     report.id=((struct errormsg *)value)->id;
     b2ccpy(report.text,((struct errormsg *)value)->text,length-sizeof(LONG)+1);
     reply=(struct okmsg *)rsptmp;
     memset(reply,0,sizeof(struct okmsg));
     reply->ok=VBTRUE;
     mail_error_report(report.id,report.text);
     c2bcvt(reply->text,TXTLEN);
     rsp2write(TRUE,sizeof(struct okmsg),rsptmp,okmsgFDA);
#else
    if (config.audit) {
        usrnum = -1;
        if (!acode->check(keys.activation)) {
            shocst("FW: " FW_NAME " v" FW_VERSION " (Demo)", "Initializing!");
        }
        else {
            shocst("FW: " FW_NAME " v" FW_VERSION, "Initializing!");
        }
    }
    users = who;
    out = output;
    prefs = preferences;
    restart = 1;
    answered = 0;
    ticks = 0;
    memset(&question, 0, sizeof(question));
    memset(hint, 0, sizeof(hint));
    previousNumber = 0L;
    memset(previousCategory, 0, sizeof(previousCategory));
    unavailable = 0;
    scores = new FW_FTHgh("FW_FTHGH.DAT");
    random = new FW_Rnd;
    stats = new FW_FTSts("FW_FTSTS.STS");
    players = (Player *)alczer(nterms * sizeof(Player));
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::get_qnum(LONG *id)
#else
void FW_FTGam::checkCategory()
#endif
{
#ifdef GCWINNT
     struct question *reply=(struct question *)rsptmp;

     memset(reply,0,sizeof(struct question));
     FW_qserv_get_question(reply,*id);
     memset(reply->answer,0,sizeof(reply->answer));
     rsp2write(TRUE,sizeof(struct question),rsptmp,questionFDA);
#else
    if (FW_QSERV_CATEGORY_EXISTS(config.category)) {
        stzcpy(category, config.category, sizeof(category));
    }
    else {
        stzcpy(category, "GENERAL", sizeof(category));
        FW_MSG_SEND_MAILMSG("Sysop", FW_NAME, "Invalid Category", FT1BDCAT, FW_NAME, category);
    }
#endif
}

#ifdef GCWINNT
INT FW_FTGam::read(INT reqid,struct saunam *dpk)
{
     INT handled=1;
#else
#define SCORELIST ((ScoreList *)rsptmp)
#endif

#ifdef GCWINNT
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
#else
void FW_FTGam::sendHigh()
{
    Score *s;
    int i;

    memset(rsptmp, 0, sizeof(ScoreList));
    SCORELIST->count = config.topPlayers / 2 * 2;
    if ((s = scores->getFirst(1)) != NULL) {
        for (i = 0; i < SCORELIST->count; i++) {
            if (s != NULL) {
                stzcpy(SCORELIST->line[i].userid, s->userid, UIDSIZ);
                SCORELIST->line[i].score = s->score;
            }
            else {
                memset(&SCORELIST->line[i], 0, sizeof(ScoreLine));
            }
            s = scores->getNext();
        }
    }
    for (i = 0; i < SCORELIST->count; i++) {
        c2bcvt(SCORELIST->line[i].userid, UIDSIZ);
    }
    rsp2read(NULL, SCORELIST->count * sizeof(ScoreLine) + sizeof(int), rsptmp, NULL);
#endif
}

#ifdef GCWINNT
INT FW_FTGam::write(struct saunam *dpk,UINT length,VOID *value)
#else
void FW_FTGam::sendBest()
#endif
{
#ifdef GCWINNT
     INT handled=1;
#else
    Score *s;
    int i;
#endif

#ifdef GCWINNT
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
#else
    memset(rsptmp, 0, sizeof(ScoreList));
    SCORELIST->count = config.topPlayers / 2 * 2;
    if ((s = scores->getFirst(2)) != NULL) {
        for (i = 0; i < SCORELIST->count; i++) {
            if (s != NULL) {
                stzcpy(SCORELIST->line[i].userid, s->userid, UIDSIZ);
                SCORELIST->line[i].score = s->best;
            }
            else {
                memset(&SCORELIST->line[i], 0, sizeof(ScoreLine));
            }
            s = scores->getNext();
        }
    }
    for (i = 0; i < SCORELIST->count; i++) {
        c2bcvt(SCORELIST->line[i].userid, UIDSIZ);
    }
    rsp2read(NULL, SCORELIST->count * sizeof(ScoreLine) + sizeof(int), rsptmp, NULL);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::tell_players()
#else
void FW_FTGam::sendPrizes()
#endif
{
#ifdef GCWINNT
     INT i;
#else
    Score *s;
    int i = 0;
    ScoreList *list = (ScoreList *)rsptmp;
#endif

#ifdef GCWINNT
     for (i=0 ; i < nterms ; i++) {
          if (users[i]->status&GTCACTIVE) {
               outmlt(i);
          }
     }
     clrmlt();
#else
    memset(list, 0, sizeof(ScoreList));
    if (config.prizes[0] != 0L && (s = scores->getFirst(1)) != NULL) {
        do {
            if (s->score != 0L) {
                stzcpy(list->line[i].userid, s->userid, UIDSIZ);
                c2bcvt(list->line[i].userid, UIDSIZ);
                list->line[i].score = config.prizes[i];
                i++;
            }
        } while (i < PRIZES && config.prizes[i] != 0L && (s = scores->getNext()) != NULL);
    }
    list->count = i;
    rsp2read(NULL, list->count * sizeof(ScoreLine) + sizeof(int), rsptmp, NULL);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::clear_votes()
#else
void FW_FTGam::sendSetup()
#endif
{
#ifdef GCWINNT
     INT i;
#else
    Setup *setup;
    struct flddef fields[] = {
        { CVTFLD_SHORT, 5, 0, NULL }, { CVTFLD_END, 0, 0, NULL }
    };
#endif

#ifdef GCWINNT
     for (i=0 ; i < nterms ; i++) {
          users[i]->status&=~GTCNEXT;
     }
#else
    setup = (Setup *)rsptmp;
    setup->play = haskey(keys.playKey) ? ON : 0;
    setup->edit = haskey(keys.editKey) ? ON : 0;
    setup->error = haskey(keys.errorKey) ? ON : 0;
    setup->top = haskey(keys.topKey) ? ON : 0;
    setup->sysop = haskey(keys.sysopKey) ? ON : 0;
    rsp2read(NULL, sizeof(Setup), rsptmp, fields);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::get_question()
#else
void FW_FTGam::sendAbout()
#endif
{
#ifdef GCWINNT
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
#else
    About *about;

    about = (About *)rsptmp;
    stzcpy(about->module, FW_NAME, sizeof(about->module));
    stzcpy(about->author, FW_AUTHOR, sizeof(about->author));
    stzcpy(about->version, FW_VERSION, sizeof(about->version));
    stzcpy(about->release, "N/A", sizeof(about->release));
    stzcpy(about->years, "1992-1997", sizeof(about->years));
    c2bcvt(about->module, sizeof(about->module));
    c2bcvt(about->author, sizeof(about->author));
    c2bcvt(about->version, sizeof(about->version));
    c2bcvt(about->release, sizeof(about->release));
    c2bcvt(about->years, sizeof(about->years));
    rsp2read(NULL, sizeof(About), rsptmp, NULL);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::new_question()
#else
void FW_FTGam::sendScore()
#endif
{
#ifdef GCWINNT
     INT i;
#else
    Score *s;
    Scores *reply;
    struct flddef fields[] = {
        { CVTFLD_LONG, 3, 0, NULL }, { CVTFLD_END, 0, 0, NULL }
    };
#endif

#ifdef GCWINNT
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
#else
    reply = (Scores *)rsptmp;
    if ((s = scores->find(usaptr->userid)) != NULL) {
        reply->now = players[usrnum].score;
        reply->score = s->score;
        reply->best = s->best;
    }
    else {
        reply->now = 0L;
        reply->score = 0L;
        reply->best = 0L;
    }
    rsp2read(NULL, sizeof(Scores), rsptmp, fields);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::give_hint()
#else
void FW_FTGam::sendUsers()
#endif
{
#ifdef GCWINNT
     INT i,pos;
#else
    UserList *list;
    int i, n;
#endif

#ifdef GCWINNT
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
#else
    n = 0;
    list = (UserList *)rsptmp;
    memset(list, 0, sizeof(UserList));
    for (i = 0; i < nterms; i++) {
        if (!(usroff(i)->flags & INVISB) && users[i]->status & ONLINE) {
            list->line[n].forgotten = users[usrnum]->flags[i] & FORGOTTEN ? ON : 0;
            list->line[n].ignored = users[usrnum]->flags[i] & IGNORED ? ON : 0;
            list->line[n].skipped = users[i]->status & SKIPPED ? ON : 0;
            list->line[n].score = players[i].score;
            stzcpy(list->line[n].userid, uacoff(i)->userid, UIDSIZ);
            c2bcvt(list->line[n].userid, UIDSIZ);
            n++;
        }
    }
    list->count = n;
    rsp2read(NULL, list->count * sizeof(UserLine) + sizeof(UserList), rsptmp, NULL);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::tick()
#else
void FW_FTGam::sendQuestion()
#endif
{
#ifdef GCWINNT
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
#else
    Question *q;

    q = (Question *)rsptmp;
    *q = question;
    stzcpy(q->answer, hint, sizeof(q->answer));
    c2bcvt(q->category, sizeof(q->category));
    c2bcvt(q->answer, sizeof(q->answer));
    c2bcvt(q->text, sizeof(q->text));
    rsp2read(NULL, sizeof(Question), rsptmp, questionFields);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::show_best()
#else
void FW_FTGam::broadcastQuestion()
#endif
{
#ifdef GCWINNT
     struct ftscore *row;
     INT i;
#else
    int i;
    Question q;
#endif

#ifdef GCWINNT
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
#else
    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE && usroff(i)->flags & ISGCSU && qroom(i, 3)) {
            q = question;
            stzcpy(q.answer, hint, sizeof(q.answer));
            c2bcvt(q.category, sizeof(q.category));
            c2bcvt(q.answer, sizeof(q.answer));
            c2bcvt(q.text, sizeof(q.text));
            senddpk(i, "FW_FTRIV", 3, addressOf(uacoff(i)->userid, "new_q"), sizeof(Question), &q, questionFields);
        }
    }
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::show_high()
#else
void FW_FTGam::broadcastHint(char *text)
#endif
{
#ifdef GCWINNT
     struct ftscore *row;
     INT i;
#else
    int i;
    char copy[80];
#endif

#ifdef GCWINNT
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
#else
    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE && usroff(i)->flags & ISGCSU && qroom(i, 3)) {
            c2bcpy(copy, text, sizeof(copy));
            senddpk(i, "FW_FTRIV", 3, addressOf(uacoff(i)->userid, "new_hint"), sizeof(copy), copy, NULL);
        }
    }
#endif
}

#ifdef GCWINNT
INT FW_FTGam::count_players()
#else
int FW_FTGam::isAnswer(char *text)
#endif
{
#ifdef GCWINNT
     INT n=0;
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE) && !(usroff(i)->flags&INVISB)) {
               n++;
          }
     }
     return(n);
#else
    if (!answered && sameas(text, question.answer)) {
        return 1;
    }
    return 0;
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::scan()
#else
void FW_FTGam::won()
#endif
{
#ifdef GCWINNT
     INT i;
     CHAR doing[50];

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
#else
    addPoints();
    stats->countWon(hints);
    prfmlt(FT1UGOT, usaptr->userid, question.answer);
    out->packetOthers();
    out->textOthers();
    prfmlt(FT1IGOT);
    previousNumber = question.number;
    stzcpy(previousCategory, question.category, sizeof(previousCategory));
    memset(&question, 0, sizeof(question));
    hints = 0;
    answered = 1;
    clearSkips();
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::help()
#else
int FW_FTGam::tryAnswer(char *text)
#endif
{
#ifdef GCWINNT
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
#else
    int right;

    right = 0;
    if (!(usrptr->flags & INVISB)) {
        if (isAnswer(text)) {
            if (haskey(keys.playKey)) {
                if (!(users[usrnum]->status & SKIPPED)) {
                    won();
                    right = 1;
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
    return right;
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::show_stats()
#else
void FW_FTGam::checkAnswer(unsigned length, char *value)
#endif
{
#ifdef GCWINNT
     INT i;
     CHAR num[10][12];
#else
    Score *s;
    Checked *reply;
    char text[80];
    struct flddef fields[] = {
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_LONG, 3, 2, NULL }, { CVTFLD_SHORT, 1, 14, NULL },
        { CVTFLD_CHAR, 256, 16, NULL }, { CVTFLD_END, 0, 0, NULL }
    };
#endif

#ifdef GCWINNT
     for (i=0 ; i <= 9 ; i++) {
          stzcpy(num[i],l2as(((LONG *)stats)[i]),sizeof(num[i]));
     }
     prfmlt(FT1STS1,num[4],num[9],num[0],num[5],num[1],num[6],num[2],num[7],num[3],num[8],
          l2as(stats->won[0]+stats->won[1]+stats->won[2]+stats->won[3]),
          l2as(stats->totwon[0]+stats->totwon[1]+stats->totwon[2]+stats->totwon[3]),
          spr("%ld",scores->count()),
          l2as((mdstats[modnum].seconds+1800)/3600),l2as(mdstats[modnum].creds));
#else
    reply = (Checked *)rsptmp;
    memset(reply, 0, sizeof(Checked));
    b2ccpy(text, value, length + 1);
    if (tryAnswer(text)) {
        reply->right = ON;
    }
    else {
        reply->wrong = ON;
    }
    stzcpy(reply->text, (char *)ptrblok(prfbuffers, clingo), sizeof(reply->text));
    trim(stp4cs(reply->text));
    if ((s = scores->find(usaptr->userid)) != NULL) {
        reply->scores.now = players[usrnum].score;
        reply->scores.score = s->score;
        reply->scores.best = s->best;
    }
    else {
        reply->scores.now = 0L;
        reply->scores.score = 0L;
        reply->scores.best = 0L;
    }
    c2bcvt(reply->text, sizeof(reply->text));
    rsp2write(TRUE, sizeof(Checked), rsptmp, fields);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::force_next()
#else
int FW_FTGam::maybeAnswer(unsigned length, char *value)
#endif
{
#ifdef GCWINNT
     hint_count=0;
     restart=1;
     previous_question=current.id;
     stzcpy(previous_category,current.category,sizeof(previous_category));
     memset(&current,0,sizeof(current));
     clear_votes();
     shocst("FW: Trivia: Sys Next","Farwest Trivia: %s: Sysop Next command used!",uacoff(usrnum)->userid);
#else
    int used;
    char text[80];

    used = 0;
    if (length >= sizeof(text)) {
        length = sizeof(text) - 1;
    }
    b2ccpy(text, value, length + 1);
    if (isAnswer(text)) {
        checkAnswer(length, value);
        used = 1;
    }
    return used;
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::clear()
#else
void FW_FTGam::requestNext()
#endif
{
#ifdef GCWINNT
     INT i;
#else
    Reply *reply;
    struct flddef fields[] = {
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 256, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
    };
#endif

#ifdef GCWINNT
     write_high_scores();
     pay_credits();
     scores->clear_scores();
     stats->reset();
     shocst("FW: Trivia: Sys Clear",PRODUCT ": %s: High scores cleared!",uacoff(usrnum)->userid);
     for (i=0 ; i < nterms ; i++) {
          rounds[i].score=0;
     }
     prfmlt(FTHGHCLR);
#else
    reply = (Reply *)rsptmp;
    memset(reply, 0, sizeof(Reply));
    if (!(usrptr->flags & INVISB)) {
        if (config.nextAlone || count() > 1) {
            askNext();
            memset(reply, 0, sizeof(Reply));
        }
        else {
            reply->ok = ON;
            prfmlt(FTNXTMOR);
            stzcpy(reply->text, (char *)ptrblok(prfbuffers, clingo), sizeof(reply->text));
            trim(stp4cs(reply->text));
        }
    }
    else {
        reply->ok = ON;
        prfmlt(FT1NNXTI);
        stzcpy(reply->text, (char *)ptrblok(prfbuffers, clingo), sizeof(reply->text));
        trim(stp4cs(reply->text));
    }
    c2bcvt(reply->text, sizeof(reply->text));
    rsp2write(TRUE, sizeof(Reply), rsptmp, fields);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::show_config()
#else
void FW_FTGam::sysopNext()
#endif
{
#ifdef GCWINNT
     CHAR *text;
#else
    Reply *reply;
#endif

#ifdef GCWINNT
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
#else
    reply = (Reply *)rsptmp;
    memset(reply, 0, sizeof(Reply));
    reply->ok = ON;
    nextQuestion();
    c2bcvt(reply->text, sizeof(reply->text));
    rsp2write(TRUE, sizeof(Reply), rsptmp, replyFields);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::add_score()
#else
void FW_FTGam::sysopClear()
#endif
{
#ifdef GCWINNT
     if (count_players() >= options.numusr && haskey(keys.score)
        && (!keys.sysexm || !(usaptr->flags&HASMST))
        && (!haskey(keys.exempt) || (usaptr->flags&HASMST))) {
          scores->post(usaptr->userid,current.reward);
          rounds[usrnum].score+=current.reward;
     }
#else
    Reply *reply;

    reply = (Reply *)rsptmp;
    memset(reply, 0, sizeof(Reply));
    reply->ok = ON;
    clearAll();
    c2bcvt(reply->text, sizeof(reply->text));
    rsp2write(TRUE, sizeof(Reply), rsptmp, replyFields);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::vote_next()
#else
void FW_FTGam::sendPrevious()
#endif
{
#ifdef GCWINNT
     INT i;
#else
    Question *q;
#endif

#ifdef GCWINNT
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
#else
    q = (Question *)rsptmp;
    memset(q, 0, sizeof(Question));
    FW_QSERV_GET_QUESTION(q, previousNumber);
    memset(q->answer, 0, sizeof(q->answer));
    rsp2read(NULL, sizeof(Question), rsptmp, questionFields);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::show_score(const CHAR *userid)
#else
void FW_FTGam::sysopAnswer()
#endif
{
#ifdef GCWINNT
     struct ftscore *row;
#else
    Answer *reply;
    struct flddef fields[] = {
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 80, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
    };
#endif

#ifdef GCWINNT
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
#else
    reply = (Answer *)rsptmp;
    memset(reply, 0, sizeof(Answer));
    shocst("FW: Trivia: Sys Answer", "Farwest Trivia: %s: Sysop Answer command used!", uacoff(usrnum)->userid);
    reply->ok = ON;
    c2bcpy(reply->text, question.answer, sizeof(reply->text));
    rsp2read(NULL, sizeof(Answer), rsptmp, fields);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::show_prizes()
#else
void FW_FTGam::sysopConfig()
#endif
{
#ifdef GCWINNT
     struct ftscore *row;
     INT n=0;
#else
    Config *reply;
    struct flddef fields[] = {
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 3072, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
    };
#endif

#ifdef GCWINNT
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
#else
    reply = (Config *)rsptmp;
    memset(reply, 0, sizeof(Config));
    reply->ok = ON;
    showConfig();
    stzcpy(reply->text, (char *)ptrblok(prfbuffers, clingo), 3072);
    stp4cs(reply->text);
    c2bcvt(reply->text, 3072);
    rsp2read(NULL, sizeof(Config), rsptmp, fields);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::score_command()
#else
void FW_FTGam::sysopStats()
#endif
{
#ifdef GCWINNT
     INT i;
     CHAR name[INPSIZ];
#else
    Stats *reply;
    struct flddef fields[] = {
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 2048, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
    };
#endif

#ifdef GCWINNT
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
#else
    reply = (Stats *)rsptmp;
    memset(reply, 0, sizeof(Stats));
    reply->ok = ON;
    showStats();
    stzcpy(reply->text, (char *)ptrblok(prfbuffers, clingo), 3072);
    stp4cs(reply->text);
    c2bcvt(reply->text, 3072);
    rsp2read(NULL, sizeof(Stats), rsptmp, fields);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::category_command()
#else
void FW_FTGam::sendCategories()
#endif
{
#ifdef GCWINNT
     INT i;
     CHAR category[NAMELEN];
     CHAR name[INPSIZ];
#else
    Categories *list;
    int i, k;
#endif

#ifdef GCWINNT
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
#else
    list = (Categories *)rsptmp;
    memset(list, 0, sizeof(Categories));
    c2bcpy(list->current, category, sizeof(list->current));
    i = 0;
    stzcpy(list->name[i], "GENERAL", sizeof(list->name[i]));
    while (list->name[i][0] != '\0') {
        i++;
        stzcpy(list->name[i], FW_QSERV_GET_NEXT_CATEGORY(list->name[i - 1]), sizeof(list->name[i]));
    }
    list->count = i;
    for (i = 0; i < list->count; i++) {
        for (k = 0; list->name[i][k] != '\0'; k++) {
            if (list->name[i][k] == 255) {
                list->name[i][k] = ' ';
            }
        }
        c2bcvt(list->name[i], sizeof(list->name[i]));
    }
    rsp2read(NULL, list->count * sizeof(list->name[0]) + 26, rsptmp, NULL);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::error_report(LONG question,LONG detail)
#else
void FW_FTGam::changeCategory(char *value)
#endif
{
#ifdef GCWINNT
     struct question q;
#else
    Reply *reply;
    char name[24];
#endif

#ifdef GCWINNT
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
#else
    reply = (Reply *)rsptmp;
    memset(reply, 0, sizeof(Reply));
    b2ccpy(name, value, sizeof(name));
    if (FW_QSERV_CATEGORY_EXISTS(strupr(name))) {
        stzcpy(category, name, sizeof(category));
        reply->ok = ON;
    }
    else {
        prfmlt(FTNOCAT, name);
        stzcpy(reply->text, (char *)ptrblok(prfbuffers, clingo), sizeof(reply->text));
        stp4cs(reply->text);
        c2bcvt(reply->text, sizeof(reply->text));
    }
    c2bcvt(reply->text, sizeof(reply->text));
    rsp2write(TRUE, sizeof(Reply), rsptmp, replyFields);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::show_numbers()
#else
void FW_FTGam::sysopScore(char *value)
#endif
{
#ifdef GCWINNT
     prfmlt(FTAQNUMS,
          previous_question == 0 ? "none" : spr("%lu",previous_question),
          previous_question == 0 ? "N/A" : previous_category,
          current.id == 0 ? "none" : spr("%lu",current.id),
          current.id == 0 ? "N/A" : current.category);
#else
    Reply *reply;
    char userid[UIDSIZ];

    reply = (Reply *)rsptmp;
    memset(reply, 0, sizeof(Reply));
    b2ccpy(userid, value, sizeof(userid));
    if (userExists(userid)) {
        prfmlt(FTSSCORE, userid);
        showScore(userid);
        reply->ok = ON;
    }
    else {
        prfmlt(GTCNOUSR, userid);
    }
    stzcpy(reply->text, (char *)ptrblok(prfbuffers, clingo), sizeof(reply->text));
    stp4cs(reply->text);
    c2bcvt(reply->text, sizeof(reply->text));
    rsp2write(TRUE, sizeof(Reply), rsptmp, replyFields);
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::entry()
#else
void FW_FTGam::mailError(long number, char *text)
#endif
{
#ifdef GCWINNT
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
#else
    Question q;

    FW_QSERV_GET_QUESTION(&q, number);
    if (q.number != 0L && config.errorUser[0] != '\0') {
        if (config.errorUser[0] == '/') {
            if (getForumId(config.errorUser + 1)) {
                FW_MSG_SEND_MAILMSG(config.errorUser, FW_NAME, "Question Error Report", FTAERRP1, l2as(q.number), q.category,
                        q.text, q.answer, usaptr->userid, text, 0);
                shocst("FW: Trivia: Error Report", "%s has reported an error in Trivia", usaptr->userid);
            }
            else {
#line 862
                writeLog(FW_NAME, FW_VERSION, "%s FW_FTGam::mail_error_report(): line %d: %s not the name of a Forum on the system.", __FILE__, __LINE__, config.errorUser);
                FW_MSG_SEND_MAILMSG("Sysop", FW_NAME, "Bad Error User-ID", FTBADID, config.errorUser, 0);
                shocst("FW: Trivia: Error Report", "%1.18s tried to reported an error to userid: %s", usaptr->userid, config.errorUser);
            }
        }
        else {
            if (userExists(config.errorUser) || getForumId(config.errorUser)) {
                FW_MSG_SEND_MAILMSG(config.errorUser, FW_NAME, "Question Error Report", FTAERRP1, l2as(q.number), q.category,
                        q.text, q.answer, usaptr->userid, text, 0);
                shocst("FW: Trivia: Error Report", "%s has reported an error in Trivia", usaptr->userid);
            }
            else {
#line 871
                writeLog(FW_NAME, FW_VERSION, "%s FW_FTGam::mail_error_report(): line %d: %s is not a valid ID or Forum name.", __FILE__, __LINE__, config.errorUser);
                FW_MSG_SEND_MAILMSG("Sysop", FW_NAME, "Bad Error User-ID", FTBADID, config.errorUser, 0);
                shocst("FW: Trivia: Error Report", "%1.18s tried to reported an error to userid: %s", usaptr->userid, config.errorUser);
            }
        }
    }
#endif
}

#ifdef GCWINNT
INT FW_FTGam::resume()
#else
void FW_FTGam::reportError(unsigned length, char *value)
#endif
{
#ifdef GCWINNT
     INT handled=1;
     struct question q;
#else
    Reply *reply;
    ErrorText error;
#endif

#ifdef GCWINNT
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
#else
    error.number = ((ErrorText *)value)->number;
    b2ccpy(error.text, ((ErrorText *)value)->text, length - sizeof(long) + 1);
    reply = (Reply *)rsptmp;
    memset(reply, 0, sizeof(Reply));
    reply->ok = ON;
    mailError(error.number, error.text);
    c2bcvt(reply->text, sizeof(reply->text));
    rsp2write(TRUE, sizeof(Reply), rsptmp, replyFields);
#endif
}

#ifdef GCWINNT
INT FW_FTGam::command()
#else
void FW_FTGam::sendNumber(char *value)
#endif
{
#ifdef GCWINNT
     INT handled=1;
     INT i;
#else
    Question *q;
#endif

#ifdef GCWINNT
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
#else
    q = (Question *)rsptmp;
    memset(q, 0, sizeof(Question));
    FW_QSERV_GET_QUESTION(q, *(long *)value);
    memset(q->answer, 0, sizeof(q->answer));
    rsp2write(TRUE, sizeof(Question), rsptmp, questionFields);
#endif
}

#ifdef GCWINNT
INT FW_FTGam::mstate()
#else
int FW_FTGam::read(int direction, struct saunam *dpk)
#endif
{
#ifdef GCWINNT
     INT handled=1;
     struct question q;
     struct question before;
#else
    int used;
#endif

#ifdef GCWINNT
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
#else
    used = 1;
    if (direction == 0) {
        if (sameas(dpk->suffix, "CURRENT_Q")) {
            sendQuestion();
        }
        else if (sameas(dpk->suffix, "GET_SCORE")) {
            sendScore();
        }
        else if (sameas(dpk->suffix, "SETUP")) {
            sendSetup();
        }
        else if (sameas(dpk->suffix, "ABOUT")) {
            sendAbout();
        }
        else if (sameas(dpk->suffix, "HGH_SCORE")) {
            sendHigh();
        }
        else if (sameas(dpk->suffix, "BEST_LIST")) {
            sendBest();
        }
        else if (sameas(dpk->suffix, "PRIZE_LIST")) {
            sendPrizes();
        }
        else if (sameas(dpk->suffix, "USER_LIST")) {
            sendUsers();
        }
        else if (sameas(dpk->suffix, "GETQ_PREV")) {
            sendPrevious();
        }
        else if (sameas(dpk->suffix, "SYS_ANS")) {
            sysopAnswer();
        }
        else if (sameas(dpk->suffix, "SYS_CFG")) {
            sysopConfig();
        }
        else if (sameas(dpk->suffix, "SYS_STATS")) {
            sysopStats();
        }
        else if (sameas(dpk->suffix, "CAT_LIST")) {
            sendCategories();
        }
        else {
            used = 0;
        }
    }
    else {
        used = 0;
    }
    return used;
}

int FW_FTGam::write(struct saunam *dpk, unsigned length, char *value)
{
    int used;

    used = 1;
    if (sameas(dpk->suffix, "CHKANS")) {
        checkAnswer(length, value);
    }
    else if (sameas(dpk->suffix, "SNDTXT")) {
        used = maybeAnswer(length, value);
    }
    else if (sameas(dpk->suffix, "REQ_NEXT")) {
        requestNext();
    }
    else if (sameas(dpk->suffix, "SYS_NEXT")) {
        sysopNext();
    }
    else if (sameas(dpk->suffix, "SYS_CLEAR")) {
        sysopClear();
    }
    else if (sameas(dpk->suffix, "CHGCAT")) {
        changeCategory(value);
    }
    else if (sameas(dpk->suffix, "SYS_SCORE")) {
        sysopScore(value);
    }
    else if (sameas(dpk->suffix, "GET_QNUM")) {
        sendNumber(value);
    }
    else if (sameas(dpk->suffix, "Q_ERROR")) {
        reportError(length, value);
    }
    else {
        used = 0;
    }
    return used;
}

void FW_FTGam::outputAll()
{
    int i;

    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE) {
            outmlt(i);
        }
    }
    clrmlt();
}

void FW_FTGam::clearSkips()
{
    int i;

    for (i = 0; i < nterms; i++) {
        users[i]->status &= ~SKIPPED;
    }
}

void FW_FTGam::getQuestion()
{
    if (FW_QSERV_ACTIVE()) {
        if (acode->check(keys.activation)) {
            FW_QSERV_GET_RANDOM_QUESTION(&question, category);
        }
        else {
            FW_QSERV_GET_QUESTION(&question, random->next() % 25L + 1L);
        }
        if (question.number == 0L) {
            prfmlt(FTACNTFD);
            pmlt(config.prompt);
#line 1017
            writeLog(FW_NAME, FW_VERSION, "File: %s, Line %d: FW_FTGam::get_question(): Cannot find any question!", __FILE__, __LINE__);
        }
    }
    else {
        unavailable = 1;
    }
}

void FW_FTGam::ask()
{
    int i;

    setmbk(mcv);
    hints = 0;
    if (question.number != 0L) {
        previousNumber = question.number;
        stzcpy(previousCategory, question.category, sizeof(previousCategory));
    }
    getQuestion();
    memset(hint, 0, sizeof(hint));
    for (i = 0; question.answer[i] != '\0'; i++) {
        if (ispunct(question.answer[i]) || isspace(question.answer[i])) {
            hint[i] = question.answer[i];
        }
        else {
            hint[i] = '.';
        }
    }
    prfmlt(FTQUEST, question.text, hint);
    pmlt(config.prompt);
    outputAll();
    broadcastQuestion();
    stats->countAsked();
    clearSkips();
}

void FW_FTGam::giveHint()
{
    int k, i;

    setmbk(mcv);
    if (hints == 3) {
        if (config.showAnswer) {
            prfmlt(FTANSWER, question.text, question.answer);
        }
        else {
            prfmlt(FTANSWNS);
        }
        ask();
    }
    else {
        switch (config.difficulty) {
        case 1:
        case 2:
        case 3:
            k = 0;
            for (i = 0; i <= hints; i++) {
                if (question.answer[k] == ' ' || ispunct(question.answer[k])) {
                    k++;
                }
                k++;
            }
            k--;
            for (i = k; question.answer[i] != '\0'; i++) {
                if (question.answer[i] == question.answer[k]) {
                    hint[i] = question.answer[i];
                }
            }
            break;
        case 4:
            k = 0;
            for (i = 0; i <= hints; i++) {
                if (question.answer[k] == ' ' || ispunct(question.answer[k])) {
                    k++;
                }
                k++;
            }
            for (i = 0; i < k; i++) {
                hint[i] = question.answer[i];
            }
            break;
        default:
            break;
        }
        prfmlt(FTANSIS, hints + 1, question.text, hint);
        pmlt(config.prompt);
        outputAll();
        broadcastHint(hint);
        hints++;
    }
}

void FW_FTGam::tick()
{
    if (!restart) {
        if (!answered) {
            if (ticks < config.hintDelay) {
                ticks++;
            }
            else {
                ticks = 0;
                giveHint();
            }
        }
        else {
            restart++;
            if (config.questionDelay == 0) {
                tick();
            }
            else {
                rtkick(config.questionDelay, gameTick);
            }
            return;
        }
    }
    else {
        ticks = 0;
        answered = 0;
        restart = 0;
        ask();
    }
    if (!unavailable) {
        rtkick(1, gameTick);
    }
}

#define HALF (config.topPlayers / 2)

void FW_FTGam::showBest()
{
    Score *s;
    int i;

    prfmlt(FTATOP, HALF * 2);
    if ((s = scores->getFirst(2)) != NULL) {
        for (i = 0; i < HALF * 2; i++) {
            if (s != NULL) {
                memcpy(&scoreTable[i], s, sizeof(Score));
            }
            else {
                memset(&scoreTable[i], 0, sizeof(Score));
            }
            s = scores->getNext();
        }
    }
    else {
        memset(scoreTable, 0, HALF * (2 * sizeof(Score)));
    }
    for (i = 0; i < HALF; i++) {
        if (scoreTable[i].userid[0] != '\0') {
            prfmlt(FTTOPSCR, i + 1, scoreTable[i].userid, spr("%ld", scoreTable[i].best),
                   HALF + i + 1, scoreTable[HALF + i].userid, spr("%ld", scoreTable[HALF + i].best));
        }
        else {
            prfmlt(FTTOPSCR, i + 1, " ", "0", HALF + i + 1, " ", "0");
        }
    }
    prfmlt(FTATPEND);
}

void FW_FTGam::showHigh()
{
    Score *s;
    int i;

    if ((s = scores->getFirst(2)) != NULL) {
        prfmlt(FTTOPLST, s->userid, spr("%ld", s->best), HALF * 2);
    }
    else {
        prfmlt(FTTOPLST, "None", "N/A", HALF * 2);
    }
    if ((s = scores->getFirst(1)) != NULL) {
        for (i = 0; i < HALF * 2; i++) {
            if (s != NULL) {
                memcpy(&scoreTable[i], s, sizeof(Score));
            }
            else {
                memset(&scoreTable[i], 0, sizeof(Score));
            }
            s = scores->getNext();
        }
    }
    else {
        memset(scoreTable, 0, HALF * (2 * sizeof(Score)));
    }
    for (i = 0; i < HALF; i++) {
        if (scoreTable[i].userid[0] != '\0' && scoreTable[i].score != 0L) {
            prfmlt(FTTOPSCR, i + 1, scoreTable[i].userid, spr("%ld", scoreTable[i].score), HALF + i + 1,
                   scoreTable[HALF + i].score != 0L ? scoreTable[HALF + i].userid : " ",
                   spr("%ld", scoreTable[HALF + i].score));
        }
        else {
            prfmlt(FTTOPSCR, i + 1, " ", "0", HALF + i + 1, " ", "0");
        }
    }
    prfmlt(FTTOPEND, HALF * 2);
}

int FW_FTGam::count()
{
    int n = 0, i;

    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE && !(usroff(i)->flags & INVISB)) {
            n++;
        }
    }
    return n;
}

void FW_FTGam::scan()
{
    int i;
    char action[50];

    prfmlt(FTSCNHDR);
    for (i = 0; i < nterms; i++) {
        if ((!(usroff(i)->flags & INVISB) && users[i]->status & ONLINE) || users[i]->status & EDITING
                || users[i]->status & REPORTING) {
            prfmlt(FTSCNLN1, users[usrnum]->flags[i] & IGNORED ? '+' : ' ', users[usrnum]->flags[i] & FORGOTTEN ? '*' : ' ',
                   users[i]->status & SKIPPED ? 'N' : ' ', uacoff(i)->userid, spr("%4ld", players[i].score));
            if (users[i]->status & EDITING) {
                stzcpy(action, getmsg(FTACT1), sizeof(action));
            }
            else if (users[i]->status & REPORTING) {
                stzcpy(action, getmsg(FTACT2), sizeof(action));
            }
            else {
                stzcpy(action, getmsg(FTACT3), sizeof(action));
            }
            prfmlt(FTSCNLN2, action);
        }
    }
    prfmlt(FTSCNTLR);
    if (config.nextAllowed) {
        prfmlt(FTSCNTL2);
    }
}

void FW_FTGam::help()
{
    prfmlt(FTHELP1);
    if (haskey(keys.errorKey)) {
        prfmlt(FTHELP2);
    }
    prfmlt(FTHELP3);
    if (config.nextAllowed) {
        prfmlt(FTHELP4);
    }
    if (config.payPrizes) {
        prfmlt(FTHELP5);
    }
    prfmlt(FTHELP6);
    if (haskey(keys.errorKey)) {
        prfmlt(FTHELP7);
    }
    if (haskey(keys.topKey)) {
        prfmlt(FT1HLP8);
    }
    if (haskey(keys.sysopKey)) {
        prfmlt(FT1HLP9);
    }
}

void FW_FTGam::showStats()
{
    int i;
    char text[10][12];

    for (i = 0; i <= 9; i++) {
        stzcpy(text[i], l2as(stats->count[i]), sizeof(text[i]));
    }
    prfmlt(FT1STS1, text[4], text[9], text[0], text[5], text[1], text[6], text[2], text[7], text[3], text[8],
           l2as(stats->count[0] + stats->count[1] + stats->count[2] + stats->count[3]),
           l2as(stats->count[5] + stats->count[6] + stats->count[7] + stats->count[8]),
           spr("%ld", scores->count()), l2as((mdstats[moduleState].seconds + 1800L) / 3600L),
           l2as(mdstats[moduleState].creds));
}

void FW_FTGam::nextQuestion()
{
    hints = 0;
    restart = 1;
    previousNumber = question.number;
    stzcpy(previousCategory, question.category, sizeof(previousCategory));
    memset(&question, 0, sizeof(question));
    clearSkips();
    shocst("FW: Trivia: Sys Next", "Farwest Trivia: %s: Sysop Next command used!", uacoff(usrnum)->userid);
}

void FW_FTGam::clearAll()
{
    int i;

    writeScores();
    awardCredits();
    scores->clearScores();
    stats->clear();
    shocst("FW: Trivia: Sys Clear", FW_NAME ": %s: High scores cleared!", uacoff(usrnum)->userid);
    for (i = 0; i < nterms; i++) {
        players[i].score = 0L;
    }
    prfmlt(FTHGHCLR);
}

void FW_FTGam::showConfig()
{
    char *text;

    prfmlt(FT2SYSCF, keys.activation, keys.creditRate, keys.scoreKey, keys.entryKey, keys.talkKey, keys.playKey,
           keys.highKey, keys.editKey, keys.errorKey, keys.topKey, keys.sysopKey, keys.exemptKey,
           yesNo(keys.masterExempt), config.prompt, yesNo(config.profanityCheck), config.topPlayers,
           yesNo(config.audit), yesNo(config.logonMessage), yesNo(config.showTop), config.minimumUsers,
           config.hintDelay, config.questionDelay, config.difficulty, yesNo(config.showAnswer),
           yesNo(config.nextAllowed),
           config.nextAllowed ? spr("One User Next\x1b[0;32m:\x1b[1;37m          %s", yesNo(config.nextAlone)) : " ",
           config.scheduleName(),
           config.clearSchedule == 2 ? spr("Week Day\x1b[0;32m:\x1b[1;37m               %s", config.weekdayName()) : " ",
           config.category, config.errorUser, yesNo(config.payPrizes));
    if (config.payPrizes) {
        text = (char *)alczer(2048);
        sprintf(text, getmsg(FT3CFG2), config.prizes[0], config.prizes[1], config.prizes[2], config.prizes[3],
                config.prizes[4], config.prizes[5], config.prizes[6], config.prizes[7], config.prizes[8],
                config.prizes[9], config.prizes[10], config.prizes[11], config.prizes[12], config.prizes[13],
                config.prizes[14], config.prizes[15], config.prizes[16], config.prizes[17], config.prizes[18],
                config.prizes[19]);
        pmlt("%s", text);
        free(text);
    }
    prfmlt(FTCFG3);
}

void FW_FTGam::addPoints()
{
    if (count() >= config.minimumUsers && haskey(keys.highKey) && !(keys.masterExempt && usaptr->flags & HASMST)
            && (!haskey(keys.exemptKey) || usaptr->flags & HASMST)) {
        scores->add(usaptr->userid, question.value);
        players[usrnum].score = players[usrnum].score + question.value;
    }
}

void FW_FTGam::askNext()
{
    int i;

    if (users[usrnum]->status & SKIPPED) {
        prfmlt(FTNEXT);
        out->textSelf();
        return;
    }
    users[usrnum]->status |= SKIPPED;
    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE && !(usroff(i)->flags & INVISB) && !(users[i]->status & SKIPPED)) {
            prfmlt(FTUSRNXT, usaptr->userid);
            out->packetOthersHearing();
            out->textOthersHearing();
            prfmlt(FTNEXT);
            out->textSelf();
            return;
        }
    }
    hints = 0;
    restart = 1;
    previousNumber = question.number;
    stzcpy(previousCategory, question.category, sizeof(previousCategory));
    memset(&question, 0, sizeof(question));
    clearSkips();
    prfmlt(FTNXTREQ);
    out->packetAll();
    out->textAll();
}

void FW_FTGam::showScore(char *userid)
{
    Score *s;

    if ((s = scores->find(userid)) != NULL) {
        if (onsysn(userid, 1)) {
            if (othusp->flags & INVISB) {
                players[othusn].score = 0L;
                prfmlt(FTSCORE, "0", spr("%ld", s->score), spr("%ld", s->best));
            }
            else {
                prfmlt(FTSCORE, spr("%ld", players[othusn].score), spr("%ld", s->score), spr("%ld", s->best));
            }
        }
        else {
            prfmlt(FTSCORE, "0", spr("%ld", s->score), spr("%ld", s->best));
        }
    }
    else {
        prfmlt(FTSCORE, "0", "0", "0");
    }
}

void FW_FTGam::showPrizes()
{
    Score *s;
    int i = 0;

    prfmlt(FTPAYHDR);
    if (config.prizes[0] != 0L && (s = scores->getFirst(1)) != NULL) {
        do {
            if (s->score != 0L) {
                prfmlt(FTPAYLN, ordinal(++i), s->userid, spr("%ld", config.prizes[i]));
            }
        } while (i < PRIZES && config.prizes[i] != 0L && (s = scores->getNext()) != NULL);
    }
    prfmlt(FTPAYTLR);
}

void FW_FTGam::lookupScore()
{
    int i;
    char userid[256];

    memset(userid, 0, sizeof(userid));
    i = 2;
    while (i < margc) {
        stzcat(userid, margv[i], sizeof(userid));
        stzcat(userid, " ", sizeof(userid));
        i++;
    }
    trim(userid);
    if (userExists(userid)) {
        prfmlt(FTSSCORE, userid);
        showScore(userid);
    }
    else {
        prfmlt(GTCNOUSR, userid);
    }
}

void FW_FTGam::setCategory()
{
    int i;
    char each[24];
    char name[256];

    memset(name, 0, sizeof(name));
    i = 2;
    while (i < margc) {
        stzcat(name, margv[i], sizeof(name));
        stzcat(name, " ", sizeof(name));
        i++;
    }
    trim(name);
    if (sameas(name, "LIST")) {
        prfmlt(FTCATLSH);
        stzcpy(each, "GENERAL", sizeof(each));
        while (each[0] != '\0') {
            prfmlt(FTCATLST, each);
            stzcpy(each, FW_QSERV_GET_NEXT_CATEGORY(each), sizeof(each));
        }
    }
    else if (FW_QSERV_CATEGORY_EXISTS(strupr(name))) {
        stzcpy(category, name, sizeof(category));
        prfmlt(FTCATCHG, name);
    }
    else {
        prfmlt(FTNOCAT, name);
    }
}

void FW_FTGam::errorReport(long number, long previous)
{
    Question q;

    if (number != 0L) {
        FW_QSERV_GET_QUESTION(&q, number);
        if (q.number != 0L) {
            prfmlt(FTERRHDR);
            prfmlt(usrptr->substt = FTERRMSG, q.text);
            prfmlt(GTCEDLN);
            players[usrnum].question = number;
            players[usrnum].previous = previous;
            users[usrnum]->status &= ~ONLINE;
            users[usrnum]->status |= REPORTING;
            usrptr->flags |= NOINJO;
            usrptr->flags |= 0x2000;
            btumil(usrnum, 78);
        }
        else {
#line 1539
            writeLog(FW_NAME, FW_VERSION, "%s: FW_GTGam::error_report(): line %d: No previous question!", __FILE__, __LINE__);
        }
    }
    else {
        prfmlt(FTNOEQ);
    }
}

void FW_FTGam::showNumbers()
{
    prfmlt(FTAQNUMS, previousNumber == 0L ? "none" : spr("%lu", previousNumber),
           previousNumber == 0L ? "N/A" : previousCategory,
           question.number == 0L ? "none" : spr("%lu", question.number),
           question.number == 0L ? "N/A" : question.category);
}

void FW_FTGam::enter()
{
    if (config.nextAllowed) {
        prfmlt(FTNXTBUT);
    }
    if (haskey(keys.errorKey)) {
        prfmlt(FTERRBUT);
    }
    users[usrnum]->room = 0L;
    if (config.showTop) {
        showHigh();
    }
}

int FW_FTGam::noInput()
{
    int used;
    Question q;

    used = 1;
    switch (usrptr->substt) {
    case FTERRMSG:
        FW_QSERV_GET_QUESTION(&q, players[usrnum].question);
        if (q.number != 0L) {
            prfmlt(usrptr->substt = FTERRMSG, q.text);
            prfmlt(GTCEDLN);
        }
        break;
    default:
        used = 0;
    }
    return used;
}

int FW_FTGam::play()
{
    int used;

    used = 1;
    rstrin();
    if (isAnswer(input)) {
        if (!(usrptr->flags & INVISB)) {
            if (haskey(keys.playKey)) {
                if (!(users[usrnum]->status & SKIPPED)) {
                    won();
                    used = 1;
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
        return used;
    }
    parsin();
    if (margc == 1) {
        if (sameas(margv[0], "D") || sameas(margv[0], "DISPLAY")) {
            if (question.number != 0L) {
                prfmlt(FTANSIS, hints, question.text, hint);
            }
            else {
                prfmlt(FTNOQ);
            }
        }
        else if (sameas(margv[0], "H") || sameas(margv[0], "HIGH")) {
            showHigh();
        }
        else if (sameas(margv[0], "B") || sameas(margv[0], "BEST")) {
            showBest();
        }
        else if (sameas(margv[0], "SCAN") || sameas(margv[0], "/S")) {
            scan();
        }
        else if (sameas(margv[0], "N") || sameas(margv[0], "NEXT")) {
            if (config.nextAllowed) {
                if (!(usrptr->flags & INVISB)) {
                    if (config.nextAlone || count() > 1) {
                        askNext();
#endif
                    }
#ifdef GCWINNT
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
#else
                    else {
                        prfmlt(FTNXTMOR);
                    }
                }
                else {
                    prfmlt(FT1NNXTI);
                }
            }
            else {
                used = 0;
            }
        }
        else if (sameas(margv[0], "E") || sameas(margv[0], "ERROR")) {
            if (haskey(keys.errorKey)) {
                errorReport(question.number, previousNumber);
            }
            else {
                used = 0;
            }
        }
        else if (sameas(margv[0], "S") || sameas(margv[0], "SCORE")) {
            showScore(usaptr->userid);
        }
        else if (sameas(margv[0], "P") || sameas(margv[0], "PRIZES")) {
            if (config.payPrizes) {
                showPrizes();
            }
            else {
                used = 0;
            }
        }
        else if (sameas(margv[0], "Q") || sameas(margv[0], "Q#")) {
            showNumbers();
        }
        else if (sameas(margv[0], "?") || sameas(margv[0], "HELP")) {
            help();
        }
        else if (sameas(margv[0], "HELP2")) {
            prfmlt(FTAHELP9);
        }
        else if (sameas(margv[0], "V") || sameas(margv[0], "VERSION")) {
            showVersion();
        }
        else {
            used = 0;
        }
    }
    else if (margc == 2) {
        if (sameas(margv[0], "E") || sameas(margv[0], "ERROR")) {
            if (haskey(keys.errorKey)) {
                if (acode->check(keys.activation)) {
                    if (sameas(margv[1], "CURRENT") || sameas(margv[1], "C")) {
                        errorReport(question.number, previousNumber);
                    }
                    else if (sameas(margv[1], "PREVIOUS") || sameas(margv[1], "P")) {
                        errorReport(previousNumber, -1L);
                    }
                    else if (isNumber(margv[1])) {
                        errorReport(atol(margv[1]), -1L);
                    }
                    else if (sameas(margv[1], "HELP") || sameas(margv[1], "?")) {
                        prfmlt(FTEHELP, config.errorUser);
                    }
                    else {
                        used = 0;
                    }
                }
                else {
                    prfmlt(FTNOERR);
                }
            }
            else {
                used = 0;
            }
        }
        else if (sameas(margv[0], "SYS")) {
            if (haskey(keys.sysopKey)) {
                if (sameas(margv[1], "?") || sameas(margv[1], "HELP")) {
                    prfmlt(FTASYSHP);
                }
                else if (acode->check(keys.activation)) {
                    if (sameas(margv[1], "ANSWER")) {
                        pmlt("%s\n", question.answer);
                        shocst("FW: Trivia: Sys Answer", "Farwest Trivia: %s: Sysop Answer command used!", uacoff(usrnum)->userid);
                    }
                    else if (sameas(margv[1], "STATS")) {
                        showStats();
                    }
                    else if (sameas(margv[1], "NEXT")) {
                        nextQuestion();
                    }
                    else if (sameas(margv[1], "CLEAR")) {
                        clearAll();
                    }
                    else if (sameas(margv[1], "CONFIG")) {
                        showConfig();
                    }
                    else if (sameas(margv[1], "CATEGORY")) {
                        prfmlt(FTCURCAT, category);
                    }
                    else {
                        used = 0;
                    }
                }
                else {
                    prfmlt(FT1NOSRG);
                }
            }
            else {
                used = 0;
            }
        }
        else if (sameas(margv[0], "TOP")) {
            if (haskey(keys.topKey)) {
                if (sameas(margv[1], "?") || sameas(margv[1], "HELP")) {
                    prfmlt(FT1TOPHP);
                }
                else if (acode->check(keys.activation)) {
                    if (sameas(margv[1], "NEXT")) {
                        hints = 0;
                        restart = 1;
                        previousNumber = question.number;
                        stzcpy(previousCategory, question.category, sizeof(previousCategory));
                        memset(&question, 0, sizeof(question));
                        clearSkips();
                        shocst("FW: Trivia: TOp Next", "Farwest Trivia: %s: Triv-Op Next command used!", uacoff(usrnum)->userid);
                    }
                    else if (sameas(margv[1], "CATEGORY")) {
                        prfmlt(FTCURCAT, category);
                    }
                    else {
                        used = 0;
                    }
                }
                else {
                    prfmlt(FT1NOTRG);
                }
            }
            else {
                used = 0;
            }
        }
        else {
            used = 0;
        }
    }
    else if (margc >= 3) {
        if (sameas(margv[0], "SYS")) {
            if (haskey(keys.sysopKey)) {
                if (acode->check(keys.activation)) {
                    if (sameas(margv[1], "SCORE")) {
                        lookupScore();
                    }
                    else if (sameas(margv[1], "CATEGORY")) {
                        setCategory();
                    }
                    else {
                        used = 0;
                    }
                }
                else {
                    prfmlt(FT1NOSRG);
                }
            }
            else {
                used = 0;
            }
        }
        else if (sameas(margv[0], "TOP")) {
            if (haskey(keys.topKey)) {
                if (acode->check(keys.activation)) {
                    if (sameas(margv[1], "CATEGORY")) {
                        setCategory();
                    }
                    else {
                        used = 0;
                    }
                }
                else {
                    prfmlt(FT1NOTRG);
                }
            }
            else {
                used = 0;
            }
        }
        else {
            used = 0;
        }
    }
    else {
        used = 0;
    }
    if (!used) {
        rstrin();
        if (!answered && (config.difficulty == 1 || config.difficulty == 2)) {
            int i;

            for (i = 0; question.answer[i] != '\0'; i++) {
                if (toupper(input[i]) == toupper(question.answer[i])) {
                    hint[i] = question.answer[i];
                }
                else if (config.difficulty == 2) {
                    break;
                }
            }
        }
        parsin();
    }
    return used;
}

int FW_FTGam::reply()
{
    int used;
    Question q, previous;

    used = 1;
    switch (usrptr->substt) {
    case FTERRMSG:
        if (margc == 1 && sameas(margv[0], "X")) {
            prfmlt(FTERRAB);
        }
        else {
            rstrin();
            FW_QSERV_GET_QUESTION(&q, players[usrnum].question);
            if (players[usrnum].previous != -1L) {
                FW_QSERV_GET_QUESTION(&previous, players[usrnum].previous);
            }
            if (q.number != 0L && config.errorUser[0] != '\0') {
                if (config.errorUser[0] == '/') {
                    if (getForumId(config.errorUser + 1)) {
                        if (players[usrnum].previous == -1L) {
                            FW_MSG_SEND_MAILMSG(config.errorUser, FW_NAME, "Question Error Report", FTAERRP1, l2as(q.number),
                                    q.category, q.text, q.answer, usaptr->userid, input, 0);
                        }
                        else {
                            FW_MSG_SEND_MAILMSG(config.errorUser, FW_NAME, "Question Error Report", FTAERRP2, l2as(previous.number),
                                    previous.category, l2as(q.number), q.category, q.text, q.answer, usaptr->userid, input, 0);
                        }
                    }
                    else {
#line 1855
                        writeLog(FW_NAME, FW_VERSION, "%s FW_FTGam::mstate(): line %d: %s not the name of a Forum on the system.", __FILE__, __LINE__, config.errorUser);
                        FW_MSG_SEND_MAILMSG("Sysop", FW_NAME, "Bad Error Userid", FTBADID, config.errorUser, 0);
                        shocst("FW: Trivia: Error Report", "%1.18s tried to reported an error to userid: %s", usaptr->userid, config.errorUser);
                        prfmlt(FTERRUN);
                    }
                }
                else {
                    if (userExists(config.errorUser) || getForumId(config.errorUser)) {
                        if (players[usrnum].previous == -1L) {
                            FW_MSG_SEND_MAILMSG(config.errorUser, FW_NAME, "Question Error Report", FTAERRP1, l2as(q.number),
                                    q.category, q.text, q.answer, usaptr->userid, input, 0);
                        }
                        else {
                            FW_MSG_SEND_MAILMSG(config.errorUser, FW_NAME, "Question Error Report", FTAERRP2, l2as(previous.number),
                                    previous.category, l2as(q.number), q.category, q.text, q.answer, usaptr->userid, input, 0);
                        }
                        shocst("FW: Trivia: Error Report", "%s has reported an error in Trivia", usaptr->userid);
                        prfmlt(FTTXERR);
#endif
                    }
                    else {
#line 1885
#ifdef GCWINNT
                         write_log(PRODUCT,VERSION,"%s FW_FTGam::mstate(): line %d: %s is not a valid ID or Forum name.",__FILE__,__LINE__,options.errid);
                         FW_msg_send_mailmsg("Sysop",PRODUCT,"Bad Error Userid",FTBADID,options.errid,NULL);
                         shocst("FW: Trivia: Error Report","%1.18s tried to reported an error to userid: %s",usaptr->userid,options.errid);
                         prfmlt(FTERRUN);
#else
                        writeLog(FW_NAME, FW_VERSION, "%s FW_FTGam::mstate(): line %d: %s is not a valid ID or Forum name.", __FILE__, __LINE__, config.errorUser);
                        FW_MSG_SEND_MAILMSG("Sysop", FW_NAME, "Bad Error Userid", FTBADID, config.errorUser, 0);
                        shocst("FW: Trivia: Error Report", "%1.18s tried to reported an error to userid: %s", usaptr->userid, config.errorUser);
                        prfmlt(FTERRUN);
#endif
                    }
#ifdef GCWINNT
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
#else
                }
            }
        }
        usrptr->substt = FTENTRY;
        users[usrnum]->status |= ONLINE;
        users[usrnum]->status &= ~REPORTING;
        usrptr->flags &= ~NOINJO;
        usrptr->flags &= ~0x2000L;
        btumil(usrnum, 0);
        break;
    default:
        used = 0;
    }
    return used;
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::exit()
#else
void FW_FTGam::leave()
#endif
{
#ifdef GCWINNT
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
#else
    if (acode->check(keys.activation)) {
        prfmlt(FTEXIT);
    }
    else if (FW_QSERV_GET_NUM_QUESTIONS() == 25L) {
        prfmlt(GTCDEMO1, moduleName, spr("%ld", 25L), "75,000");
    }
    else {
        prfmlt(GTCNOAC1, moduleName);
    }
    outmlt(usrnum);
    clrmlt();
#endif
}

#ifdef GCWINNT
INT FW_FTGam::logon()
#else
int FW_FTGam::logon()
#endif
{
#ifdef GCWINNT
     setmbk(msgbank);
     if (options.logmsg) {
          prfmlt(FTLOGON);
     }
     outmlt(usrnum);
     return(0);
#else
    setmbk(mcv);
    if (config.logonMessage) {
        prfmlt(FTLOGON);
    }
    outmlt(usrnum);
    return 0;
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::hangup()
#else
void FW_FTGam::hangup()
#endif
{
#ifdef GCWINNT
     rounds[usrnum].score=0;
#else
    players[usrnum].score = 0L;
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::pay_credits()
#else
void FW_FTGam::awardCredits()
#endif
{
#ifdef GCWINNT
     struct ftscore *row;
     INT i;
     INT savusn;
#else
    Score *s;
    int i, chan;
#endif

#ifdef GCWINNT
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
#else
    if (config.payPrizes && (s = scores->getFirst(1)) != NULL) {
        chan = usrnum;
        usrnum = -1;
        shocst("FW: " FW_NAME, "FW: Awarding " FW_NAME " credits!");
        usrnum = chan;
        for (i = 0; i < PRIZES && i < HALF * 2; i++) {
            if (s != NULL && s->score != 0L && config.prizes[i] != 0L) {
                usrnum = -1;
                addcrd(s->userid, l2as(config.prizes[i]), 0);
                usrnum = chan;
                setmbk(mcv);
                FW_MSG_SEND_MAILMSG(s->userid, moduleName, "Credit Payout", FTCRDPAY, ordinal(i + 1), l2as(config.prizes[i]));
                rstmbk();
            }
            s = scores->getNext();
        }
    }
#endif
}

#ifdef GCWINNT
#define HGHTXT "FW_FTHGH.TXT"       /* scores of the previous periods      */
#define HGHOLD "FW_FTHGH.T-T"       /* its old version                     */
#else
#define HISTORY    "FW_FTHGH.TXT"
#define OLDHISTORY "FW_FTHGH.T-T"
#endif

#ifdef GCWINNT
VOID FW_FTGam::write_high_scores()
#else
void FW_FTGam::writeScores()
#endif
{
#ifdef GCWINNT
     FILE *fp;
     FILE *old;
     struct ftscore *row;
     INT i;
     CHAR line[256];
#else
    FILE *fp, *old;
    Score *s;
    int i;
    char line[256];
#endif

#ifdef GCWINNT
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
#else
    if (rename(HISTORY, OLDHISTORY) == -1) {
        writeLog(FW_NAME, FW_VERSION, "FW_FTGam::write_high_scores(): Could not rename \"%s\" to \"%s\"!", HISTORY, OLDHISTORY);
    }
    if ((fp = fopen(HISTORY, "wt")) != NULL) {
        fprintf(fp, "\n");
        fprintf(fp, "Date: %s\n", ncedat(today()));
        fprintf(fp, "Time: %s\n", nctime(now()));
        fprintf(fp, "\n");
        fprintf(fp, "Farwest Trivia high scores before the last reset.\n");
        fprintf(fp, "\n");
        fprintf(fp, "==================== Farwest Trivia Top %2d Players =====================\n", HALF * 2);
        fprintf(fp, "   User-ID            Score Credits     User-ID            Score Credits\n");
        fprintf(fp, "   ------------------ ----- -------     ------------------ ----- -------\n");
        if ((s = scores->getFirst(1)) != NULL) {
            for (i = 0; i < HALF * 2; i++) {
                if (s != NULL) {
                    memcpy(&scoreTable[i], s, sizeof(Score));
                }
                else {
                    memset(&scoreTable[i], 0, sizeof(Score));
                }
                s = scores->getNext();
            }
        }
        else {
            memset(scoreTable, 0, HALF * (2 * sizeof(Score)));
        }
        for (i = 0; i < HALF; i++) {
            if (scoreTable[i].userid[0] != '\0' && scoreTable[i].score != 0L) {
                fprintf(fp, "%2d:%-18.18s %5s %7s  ", i + 1, scoreTable[i].userid, spr("%ld", scoreTable[i].score),
                        i < PRIZES ? spr("%ld", config.prizes[i]) : "none");
            }
            else {
                fprintf(fp, "%2d:%-18.18s %5s %7s  ", i + 1, " ", "0", "0");
            }
            if (scoreTable[HALF + i].userid[0] != '\0' && scoreTable[HALF + i].score != 0L) {
                fprintf(fp, "%2d:%-18.18s %5s %7s\n", HALF + i + 1, scoreTable[HALF + i].userid,
                        spr("%ld", scoreTable[HALF + i].score),
                        HALF + i < PRIZES ? spr("%ld", config.prizes[HALF + i]) : "none");
            }
            else {
                fprintf(fp, "%2d:%-18.18s %5s %7s\n", HALF + i + 1, " ", "0", "0");
            }
        }
        fprintf(fp, "========================================================================\n");
        fprintf(fp, "\n");
        fprintf(fp, "*********************************************************************\n");
        if ((old = fopen(OLDHISTORY, "rt")) != NULL) {
            while (fgets(line, sizeof(line) - 1, old) != NULL) {
                fprintf(fp, "%s", line);
            }
            closeFile(&old);
        }
        else {
            writeLog(FW_NAME, FW_VERSION, "FW_FTGam::write_high_scores(): Cannot open \"%s\" for reading!", OLDHISTORY);
        }
        if (unlink(OLDHISTORY) == -1) {
            writeLog(FW_NAME, FW_VERSION, "FW_FTGam::write_high_scores(): Could not delete \"%s\"!", OLDHISTORY);
        }
        closeFile(&fp);
    }
    else {
        writeLog(FW_NAME, FW_VERSION, "FW_FTGam::write_high_scores(): Cannot open \"%s\" for writing!", HISTORY);
    }
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::midnight()
#else
void FW_FTGam::cleanup()
#endif
{
#ifdef GCWINNT
     INT date=today();
#else
    int date;
#endif

#ifdef GCWINNT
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
#else
    date = today();
    usrnum = -2;
    if (config.audit) {
        shocst("FW: " FW_NAME " v" FW_VERSION, "Clean up!");
    }
    switch (config.clearSchedule) {
    case 0:
        return;
    case 1:
        break;
    case 2:
        if (daytoday() != config.clearWeekday) {
            return;
        }
        break;
    case 3:
        if (ddday(date) != 1) {
            return;
        }
        break;
    case 4:
        if (ddday(date) != 1 || ddmon(date) % 2 != 1) {
            return;
        }
        break;
    case 5:
        if (ddday(date) != 1 || ddmon(date) % 3 != 1) {
            return;
        }
        break;
    case 6:
        if (ddday(date) != 1 || ddmon(date) % 6 != 1) {
            return;
        }
        break;
    case 7:
        if (ddday(date) != 1 || ddmon(date) != 1) {
            return;
        }
        break;
    default:
        return;
    }
    usrnum = 0;
    writeScores();
    awardCredits();
    scores->clearScores();
    stats->clear();
    usrnum = -2;
    shocst("FW: " FW_NAME ": High Clear!", "FW: " FW_NAME ": High scores cleared!");
#endif
}

#ifdef GCWINNT
VOID FW_FTGam::drop(const CHAR *userid)
#else
void FW_FTGam::deleteUser(char *userid)
#endif
{
#ifdef GCWINNT
     if (!scores->drop(userid)) {
     }
#else
    if (scores->erase(userid)) {
        /* the user had a score */
    }
#endif
}

FW_FTGam::~FW_FTGam()
{
#ifdef GCWINNT
     if (options.veraud) {
          usrnum=-1;
          shocst("FW: " PRODUCT " v" VERSION,"Shutting down!");
     }
     galfree(rounds);
     delete stats;
     delete random;
     delete scores;
#else
    if (config.audit) {
        usrnum = -1;
        shocst("FW: " FW_NAME " v" FW_VERSION, "Shutting down!");
    }
    free(players);
    delete stats;
    delete random;
    delete scores;
#endif
}
