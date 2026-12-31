/* FW_FTRIV.CPP: the module: a teleconference around the trivia game. */
#include <windows.h>
#include "gcomm.h"
#include "majorbbs.h"
#include "gcspsrv.h"
#include "cvtapi.h"
#include "FTMSG.H"
#include "FW_FTVER.H"
#include "FW_LOG.H"
#include "FW_FTUTL.H"
#include "FW_MSG.H"
#include "FW_QSERV.H"
#include "FW_ACT.H"
#include "FW_FTGAM.H"
#include "FW_FTRIV.H"

#define TXTLEN 256                  /* text of a reply                     */
#define INFLEN 240                  /* information text of a reply         */
#define PRFLEN 512                  /* text with somebody's preferences    */
#define ACTLEN 24                   /* size of an action word              */
#define VBTRUE -1                   /* Visual Basic's TRUE                 */
#define LSTSTT 32000                /* substate: listing action words      */
#define PFNMAX 12                   /* profanity that disconnects          */
#define PFNWRN 7                    /* profanity that gets a warning       */
#define SYSKEY "SYSOP"              /* key of those one cannot forget      */
#define PRIVATE "SECRETLY"          /* word for a private action           */

#define NOARG   -4                  /* find_player(): no words left        */
#define ALLUSR  -3                  /*   "ALL"                             */
#define TWOUSR  -2                  /*   several players match             */
#define NOUSR   -1                  /*   no player matches                 */

struct infmsg {                     /* reply: may enter, and a text        */
     SHORT ok;                      /*   VBTRUE when they may              */
     SHORT show;                    /*   VBTRUE when there is a text       */
     CHAR text[INFLEN];  /* message text */
};

struct setmsg {                     /* reply: settings                     */
     SHORT actions;                 /*   sees action words                 */
     SHORT next;                    /*   NEXT is available                 */
     SHORT payout;                  /*   credits are awarded               */
};

struct sndmsg {                     /* reply: something said               */
     SHORT right;                   /*   as the reply to an answer         */
     LONG session;  /* current terminal state */
     LONG score;  /* points earned */
     LONG best;  /* personal best score */
     SHORT failed;                  /*   VBTRUE when it was not sent       */
     CHAR text[TXTLEN];  /* message text */
};

struct prfmsg {                     /* the preferences of the user         */
     CHAR entry[PRFSIZ];  /* arrival message */
     CHAR exit[PRFSIZ];  /* departure message */
     CHAR hangup[PRFSIZ];  /* lost carrier message */
};

struct okmsg {                      /* reply: worked, or a text            */
     SHORT ok;                      /*   VBTRUE when it worked             */
     CHAR text[TXTLEN];  /* message text */
};

struct sysmsg {                     /* reply: somebody's preferences       */
     SHORT ok;  /* success flag */
     CHAR text[PRFLEN];  /* message text */
};

GBOOL ftrivlon(VOID);
GBOOL ftrivinp(VOID);
VOID ftrivsts(VOID);
GBOOL ftrivinj(VOID);
SHORT ftrivlof(VOID);
VOID ftrivhup(VOID);
VOID ftrivmcu(VOID);
VOID ftrivdla(CHAR *userid);
VOID ftrivfin(VOID);

VOID FTRIV_read(INT reqid,struct saunam *dpknam);
VOID FTRIV_write(struct saunam *dpknam,USHORT length,VOID *value);
VOID FTRIV_done(VOID);
VOID FTRIV_abort(VOID);

VOID list_players(VOID);
VOID do_action(CHAR *action,INT arg);
INT talk(VOID);

INT (*getfid)(const CHAR *forum);   /* number of a forum (from GALME.DLL)  */
INT modnum;                         /* number of this module               */
HMCVFILE msgbank;                   /* FW_FTRIV.MCV                        */
Level3 keys;                        /* access keys                         */
Level4 options;                     /* game options                        */
struct ftscore *standings;          /* the Top Player List                 */

HINSTANCE galme=NULL;               /* GALME.DLL                           */

struct module ftriv={               /* interface to the server             */
     "",
     ftrivlon,
     ftrivinp,
     ftrivsts,
     ftrivinj,
     ftrivlof,
     ftrivhup,
     ftrivmcu,
     ftrivdla,
     ftrivfin
};

GTCInfo **players=NULL;             /* one per terminal                    */
FW_Out *out=NULL;                   /* output to the players               */
FW_FTGam *game=NULL;                /* the game                            */
FW_TPref *prefs=NULL;               /* preferences of the players          */
FW_ACode *checker=NULL;             /* check of the activation code        */

struct agent ftrivagt={             /* interface to the client             */
     MODULE,
     FTRIV_read,
     FTRIV_write,
     FTRIV_done,
     FTRIV_abort
};

/* Remove the disconnected player from the room. */
VOID lost_carrier(VOID)
{
     ftrivhup();
}

/* Find the player. */
INT find_player(INT *arg)
{
     INT i;
     INT who;  /* player identification text */
     INT count;  /* number of entries */
     INT result=0;  /* operation status */
     CHAR name[INPSIZ];  /* display name */

     if (margc == *arg) {
          return(NOARG);
     }
     if (sameas(margv[*arg],"ALL")) {
          return(ALLUSR);
     }
     memset(name,0,sizeof(name));
     do {
          stzcat(name,margv[(*arg)++],sizeof(name));
          count=0;
          for (i=0 ; i < nterms ; i++) {
               if ((players[i]->status&GTCACTIVE) && !(usroff(i)->flags&INVISB)
                  && sameto(name,uacoff(i)->userid)) {
                    who=i;
                    count++;
               }
          }
          stzcat(name," ",sizeof(name));
          if (count != 0) {
               if (count == 1) {
                    result=1;
                    break;
               }
               result=count;
          }
     } while (margc > *arg && count > 1);
     if (result == 0) {
          return(NOUSR);
     }
     if (result == 1) {
          while (margc > *arg) {
               stzcat(name,margv[*arg],sizeof(name));
               if (!sameto(name,uacoff(who)->userid)) {
                    break;
               }
               stzcat(name," ",sizeof(name));
               (*arg)++;
          }
          return(who);
     }
     return(TWOUSR);
}

/* Set the forgotten flag for this user. */
INT forget(VOID)
{
     INT arg=1;  /* command argument */
     INT who=find_player(&arg);  /* player identification text */
     INT done=0;  /* completion flag */

     if (who != NOARG && who != ALLUSR) {
          if (who == TWOUSR) {
               prfmlt(GTCMANY,margv[1]);
          }
          else if (who == NOUSR) {
               prfmlt(GTCNONE);
          }
          else if (who == usrnum) {
               prfmlt(GTCNOF1);
          }
          else if (uhskey(uacoff(who)->userid,SYSKEY)) {
               prfmlt(GTCNOF2,uacoff(who)->userid);
          }
          else {
               done=1;
               players[usrnum]->forget(who);
               prfmlt(GTCFOR,uacoff(who)->userid);
          }
     }
     return(done);
}

/* Clear the forgotten flag for this user. */
INT remember(VOID)
{
     INT done=0;  /* completion flag */
     INT arg=1;  /* command argument */
     INT who=find_player(&arg);  /* player identification text */

     if (who != NOARG && who != ALLUSR) {
          if (who == TWOUSR) {
               prfmlt(GTCMANY,margv[1]);
          }
          else if (who == NOUSR) {
               prfmlt(GTCNONE);
          }
          else {
               players[usrnum]->remember(who);
               prfmlt(GTCREM,uacoff(who)->userid);
               done=1;
          }
     }
     return(done);
}

/* Set the ignore flag for this user. */
INT ignore(VOID)
{
     INT arg=1;  /* command argument */
     INT who=find_player(&arg);  /* player identification text */
     INT done=0;  /* completion flag */

     if (who != NOARG && who != ALLUSR) {
          if (who == TWOUSR) {
               prfmlt(GTCMANY,margv[1]);
               out->tell_self();
          }
          else if (who == NOUSR) {
               prfmlt(GTCNONE);
               out->tell_self();
          }
          else if (who == usrnum) {
               prfmlt(GTCNOI1);
          }
          else if (uhskey(uacoff(who)->userid,SYSKEY)) {
               prfmlt(GTCNOI2,uacoff(who)->userid);
          }
          else {
               done=1;
               players[usrnum]->ignore(who);
               prfmlt(GTCIGNR,uacoff(who)->userid);
          }
     }
     return(done);
}

/* Clear the ignore flag for this user. */
INT notice(VOID)
{
     INT arg=1;  /* command argument */
     INT who=find_player(&arg);  /* player identification text */
     INT done=0;  /* completion flag */

     if (who != NOARG && who != ALLUSR) {
          if (who == TWOUSR) {
               prfmlt(GTCMANY,margv[1]);
          }
          else if (who == NOUSR) {
               prfmlt(GTCNONE);
          }
          else {
               done=1;
               players[usrnum]->notice(who);
               prfmlt(GTCNOTE,uacoff(who)->userid);
          }
     }
     return(done);
}

/* Handle the enter request. */
VOID enter_request(VOID)
{
     struct flddef infmsgFDA[] = {  /* client field layout for infmsg */
          { CVTFLD_SHORT, 2,      fldoff(infmsg,ok),   NULL },
          { CVTFLD_CHAR,  INFLEN, fldoff(infmsg,text), NULL },
          { CVTFLD_END,   0,      0,                   NULL }
     };
     struct infmsg *reply=(struct infmsg *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct infmsg));
     reply->ok=VBTRUE;
     if (haskey(keys.enter)) {
          if (!checker->check(keys.actcode)) {
               if (FW_qserv_get_num_questions() == DEMOQS) {
                    prfmlt(GTCDEMO1,ftriv.descrp,spr("%ld",(LONG)DEMOQS),"75,000");
               }
               else {
                    prfmlt(GTCNOAC1,ftriv.descrp);
               }
               stzcpy(reply->text,(CHAR *)ptrblok(prfbuffers,clingo),INFLEN);
               clrmlt();
               reply->show=VBTRUE;
               stp4cs(reply->text);
          }
          if (prefs->get_entry(usaptr->userid) == NULL) {
               prefs->set_entry(usaptr->userid,spr("%s has just entered %s",usaptr->userid,ftriv.descrp));
               prefs->set_exit(usaptr->userid,spr("%s has just left %s",usaptr->userid,ftriv.descrp));
               prefs->set_hangup(usaptr->userid,spr("%s has just vanished from %s",usaptr->userid,ftriv.descrp));
               prefs->set_action_setting(usaptr->userid,0);
          }
          players[usrnum]->status|=GTCACTIVE;
          players[usrnum]->channel=0;
          if (prefs->get_action_setting(usaptr->userid)) {
               players[usrnum]->status|=GTCACTION;
          }
          if (!(usrptr->flags&INVISB)) {
               pmlt("%s\n",prefs->get_entry(usaptr->userid));
               pmlt(options.prompt);
               out->say_others();
          }
     }
     else {
          prfmlt(FT1NOACC,ftriv.descrp);
          stzcpy(reply->text,(CHAR *)ptrblok(prfbuffers,clingo),INFLEN);
          clrmlt();
          reply->ok=0;
          reply->show=VBTRUE;
          stp4cs(reply->text);
     }
     c2bcvt(reply->text,INFLEN);
     rsp2read(NULL,sizeof(struct infmsg),rsptmp,infmsgFDA);
}

/* Handle the exit request. */
VOID exit_request(VOID)
{
     struct flddef infmsgFDA[] = {  /* client field layout for infmsg */
          { CVTFLD_SHORT, 2,      fldoff(infmsg,ok),   NULL },
          { CVTFLD_CHAR,  INFLEN, fldoff(infmsg,text), NULL },
          { CVTFLD_END,   0,      0,                   NULL }
     };
     struct infmsg *reply=(struct infmsg *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct infmsg));
     reply->ok=VBTRUE;
     if ((players[usrnum]->status&GTCACTIVE) && !(usrptr->flags&INVISB)) {
          pmlt("%s\n",prefs->get_exit(usaptr->userid));
          out->say_others_cs();
          pmlt(options.prompt);
          out->say_others();
     }
     players[usrnum]->status&=~GTCACTIVE;
     if (!checker->check(keys.actcode)) {
          if (FW_qserv_get_num_questions() == DEMOQS) {
               prfmlt(GTCDEMO1,ftriv.descrp,spr("%ld",(LONG)DEMOQS),"75,000");
          }
          else {
               prfmlt(GTCNOAC1,ftriv.descrp);
          }
          stzcpy(reply->text,(CHAR *)ptrblok(prfbuffers,clingo),INFLEN);
          clrmlt();
          reply->show=VBTRUE;
          stp4cs(reply->text);
     }
     c2bcvt(reply->text,INFLEN);
     rsp2read(NULL,sizeof(struct infmsg),rsptmp,infmsgFDA);
}

/* Handle the settings request. */
VOID settings_request(VOID)
{
     struct flddef setmsgFDA[] = {  /* client field layout for setmsg */
          { CVTFLD_SHORT, 3, fldoff(setmsg,actions), NULL },
          { CVTFLD_END,   0, 0,                      NULL }
     };
     struct setmsg *reply=(struct setmsg *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct setmsg));
     if (prefs->get_action_setting(usaptr->userid)) {
          reply->actions=VBTRUE;
     }
     reply->next=options.nxtavl ? VBTRUE : 0;
     reply->payout=options.payout ? VBTRUE : 0;
     rsp2read(NULL,sizeof(struct setmsg),rsptmp,setmsgFDA);
}

/* Send a message to the selected recipients. */
VOID say_request(CHAR *value)
{
     struct flddef sndmsgFDA[] = {  /* client field layout for sndmsg */
          { CVTFLD_SHORT, 1,      fldoff(sndmsg,right),   NULL },
          { CVTFLD_LONG,  3,      fldoff(sndmsg,session), NULL },
          { CVTFLD_SHORT, 1,      fldoff(sndmsg,failed),  NULL },
          { CVTFLD_CHAR,  TXTLEN, fldoff(sndmsg,text),    NULL },
          { CVTFLD_END,   0,      0,                      NULL }
     };
     INT arg;  /* command argument */
     CHAR *action;  /* action word */
     struct sndmsg reply;  /* client response */

     memset(&reply,0,sizeof(reply));
     if (!(usrptr->flags&INVISB)) {
          if (keys.talk) {
               stzcpy(input,value,INPSIZ);
               inplen=strlen(input);
               if (inplen > 0) {
                    parsin();
                    if (players[usrnum]->status&GTCACTION) {
                         if ((action=FW_act_action_exists(&arg)) != NULL) {
                              do_action(action,arg);
                         }
                         else {
                              talk();
                         }
                    }
                    else {
                         talk();
                    }
                    stzcpy(reply.text,(CHAR *)ptrblok(prfbuffers,clingo),TXTLEN);
                    clrmlt();
                    trim_right(stp4cs(reply.text));
               }
          }
          else {
               stzcpy(reply.text,getmsg(GTCNOTLK),TXTLEN);
               stp4cs(reply.text);
               reply.failed=VBTRUE;
          }
     }
     else {
          stzcpy(reply.text,getmsg(GTCINVIS),TXTLEN);
          stp4cs(reply.text);
          reply.failed=VBTRUE;
     }
     c2bcvt(reply.text,TXTLEN);
     rsp2write(TRUE,sizeof(reply),&reply,sndmsgFDA);
}

/* Get the messages. */
VOID get_messages(VOID)
{
     struct prfmsg *reply=(struct prfmsg *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct prfmsg));
     stzcpy(reply->entry,prefs->get_entry(usaptr->userid),PRFSIZ);
     stzcpy(reply->exit,prefs->get_exit(usaptr->userid),PRFSIZ);
     stzcpy(reply->hangup,prefs->get_hangup(usaptr->userid),PRFSIZ);
     c2bcvt(reply->entry,PRFSIZ);
     c2bcvt(reply->exit,PRFSIZ);
     c2bcvt(reply->hangup,PRFSIZ);
     rsp2read(NULL,sizeof(struct prfmsg),rsptmp,NULL);
}

/* Handle the client read callback. */
VOID FTRIV_read(INT reqid,struct saunam *dpknam)
{
     setmbk(msgbank);
     if (stdchk(keys.agent)) {
          if (!game->read(reqid,dpknam)) {
               if (reqid == 0) {
                    if (sameas(dpknam->suffix,"ENTER")) {
                         enter_request();
                    }
                    else if (sameas(dpknam->suffix,"EXIT")) {
                         exit_request();
                    }
                    else if (sameas(dpknam->suffix,"GENSET")) {
                         settings_request();
                    }
                    else if (sameas(dpknam->suffix,"GETMSG")) {
                         get_messages();
                    }
                    else {
#line 1 "\wgdev\fw_ftriv\fw_ftriv.cpp"
                         write_log(PRODUCT,VERSION,"%s: FTRIV_read(): Invalid read request! dpknam->suffix: %s",__FILE__,dpknam->suffix);
                         rejectreq();
                    }
               }
               else {
                    rejectreq();
               }
          }
     }
     else {
          rejectreq();
     }
     rstmbk();
}

/* Handle the forget request. */
VOID forget_request(UINT length,CHAR *value)
{
     struct flddef okmsgFDA[] = {  /* client field layout for okmsg */
          { CVTFLD_SHORT, 1,      fldoff(okmsg,ok),   NULL },
          { CVTFLD_CHAR,  TXTLEN, fldoff(okmsg,text), NULL },
          { CVTFLD_END,   0,      0,                  NULL }
     };
     struct okmsg *reply=(struct okmsg *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct okmsg));
     b2ccvt(value,length+1);
     stzcpy(input,"FORGET ",INPSIZ);
     stzcat(input,value,INPSIZ);
     parsin();
     reply->ok=forget() ? VBTRUE : 0;
     if (reply->ok == 0) {
          stzcpy(reply->text,(CHAR *)ptrblok(prfbuffers,clingo),TXTLEN);
          stp4cs(reply->text);
     }
     c2bcvt(reply->text,TXTLEN);
     rsp2write(TRUE,sizeof(struct okmsg),rsptmp,okmsgFDA);
}

/* Handle the remember request. */
VOID remember_request(UINT length,CHAR *value)
{
     struct flddef okmsgFDA[] = {  /* client field layout for okmsg */
          { CVTFLD_SHORT, 1,      fldoff(okmsg,ok),   NULL },
          { CVTFLD_CHAR,  TXTLEN, fldoff(okmsg,text), NULL },
          { CVTFLD_END,   0,      0,                  NULL }
     };
     struct okmsg *reply=(struct okmsg *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct okmsg));
     b2ccvt(value,length+1);
     stzcpy(input,"REMEMBER ",INPSIZ);
     stzcat(input,value,INPSIZ);
     parsin();
     reply->ok=remember() ? VBTRUE : 0;
     if (reply->ok == 0) {
          stzcpy(reply->text,(CHAR *)ptrblok(prfbuffers,clingo),TXTLEN);
          stp4cs(reply->text);
     }
     c2bcvt(reply->text,TXTLEN);
     rsp2write(TRUE,sizeof(struct okmsg),rsptmp,okmsgFDA);
}

/* Handle the ignore request. */
VOID ignore_request(UINT length,CHAR *value)
{
     struct flddef okmsgFDA[] = {  /* client field layout for okmsg */
          { CVTFLD_SHORT, 1,      fldoff(okmsg,ok),   NULL },
          { CVTFLD_CHAR,  TXTLEN, fldoff(okmsg,text), NULL },
          { CVTFLD_END,   0,      0,                  NULL }
     };
     struct okmsg *reply=(struct okmsg *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct okmsg));
     b2ccvt(value,length+1);
     stzcpy(input,"IGNORE ",INPSIZ);
     stzcat(input,value,INPSIZ);
     parsin();
     reply->ok=ignore() ? VBTRUE : 0;
     if (reply->ok == 0) {
          stzcpy(reply->text,(CHAR *)ptrblok(prfbuffers,clingo),TXTLEN);
          stp4cs(reply->text);
     }
     c2bcvt(reply->text,TXTLEN);
     rsp2write(TRUE,sizeof(struct okmsg),rsptmp,okmsgFDA);
}

/* Handle the notice request. */
VOID notice_request(UINT length,CHAR *value)
{
     struct flddef okmsgFDA[] = {  /* client field layout for okmsg */
          { CVTFLD_SHORT, 1,      fldoff(okmsg,ok),   NULL },
          { CVTFLD_CHAR,  TXTLEN, fldoff(okmsg,text), NULL },
          { CVTFLD_END,   0,      0,                  NULL }
     };
     struct okmsg *reply=(struct okmsg *)rsptmp;  /* client response */

     memset(reply,0,sizeof(struct okmsg));
     b2ccvt(value,length+1);
     stzcpy(input,"NOTICE ",INPSIZ);
     stzcat(input,value,INPSIZ);
     parsin();
     reply->ok=notice() ? VBTRUE : 0;
     if (reply->ok == 0) {
          stzcpy(reply->text,(CHAR *)ptrblok(prfbuffers,clingo),TXTLEN);
          stp4cs(reply->text);
     }
     c2bcvt(reply->text,TXTLEN);
     rsp2write(TRUE,sizeof(struct okmsg),rsptmp,okmsgFDA);
}

/* Set the messages. */
VOID set_messages(struct prfmsg *value)
{
     b2ccvt(value->entry,PRFSIZ);
     b2ccvt(value->exit,PRFSIZ);
     b2ccvt(value->hangup,PRFSIZ);
     trim_right(value->entry);
     trim_right(value->exit);
     trim_right(value->hangup);
     prefs->set_entry(usaptr->userid,value->entry);
     prefs->set_exit(usaptr->userid,value->exit);
     prefs->set_hangup(usaptr->userid,value->hangup);
     rsp2write(TRUE,0,NULL,NULL);
}

/* Handle the profile request. */
VOID profile_request(CHAR *value)
{
     struct flddef sysmsgFDA[] = {  /* client field layout for sysmsg */
          { CVTFLD_SHORT, 1,      fldoff(sysmsg,ok),   NULL },
          { CVTFLD_CHAR,  PRFLEN, fldoff(sysmsg,text), NULL },
          { CVTFLD_END,   0,      0,                   NULL }
     };
     struct sysmsg *reply=(struct sysmsg *)rsptmp;  /* client response */
     CHAR userid[UIDSIZ];  /* BBS account name */

     memset(reply,0,sizeof(struct sysmsg));
     b2ccpy(userid,value,sizeof(userid));
     if (valid_user(userid)) {
          if (prefs->get_entry(userid) != NULL) {
               prfmlt(GTCPREF,userid,prefs->get_entry(userid),
                    prefs->get_exit(userid),prefs->get_hangup(userid),
                    prefs->get_action_setting(userid) == 1 ? "ON" : "OFF");
               reply->ok=VBTRUE;
          }
          else {
               prfmlt(GTCNOPRF,userid,ftriv.descrp);
          }
     }
     else {
          prfmlt(GTCNOUSR,userid);
     }
     stzcpy(reply->text,(CHAR *)ptrblok(prfbuffers,clingo),PRFLEN);
     stp4cs(reply->text);
     c2bcvt(reply->text,PRFLEN);
     rsp2write(TRUE,sizeof(struct sysmsg),rsptmp,sysmsgFDA);
}

/* Handle the client write callback. */
VOID FTRIV_write(struct saunam *dpknam,USHORT length,VOID *value)
{
     setmbk(msgbank);
     if (stdchk(keys.agent)) {
          if (!game->write(dpknam,length,value)) {
               if (sameas(dpknam->suffix,"SNDTXT")) {
                    say_request((CHAR *)value);
               }
               else if (sameas(dpknam->suffix,"ACT_ON")) {
                    prefs->set_action_setting(usaptr->userid,1);
                    players[usrnum]->status|=GTCACTION;
                    rsp2write(TRUE,0,NULL,NULL);
               }
               else if (sameas(dpknam->suffix,"ACT_OFF")) {
                    prefs->set_action_setting(usaptr->userid,0);
                    players[usrnum]->status&=~GTCACTION;
                    rsp2write(TRUE,0,NULL,NULL);
               }
               else if (sameas(dpknam->suffix,"FORGET")) {
                    forget_request(length,(CHAR *)value);
               }
               else if (sameas(dpknam->suffix,"REMEMBER")) {
                    remember_request(length,(CHAR *)value);
               }
               else if (sameas(dpknam->suffix,"IGNORE")) {
                    ignore_request(length,(CHAR *)value);
               }
               else if (sameas(dpknam->suffix,"NOTICE")) {
                    notice_request(length,(CHAR *)value);
               }
               else if (sameas(dpknam->suffix,"SETMSG")) {
                    set_messages((struct prfmsg *)value);
               }
               else if (sameas(dpknam->suffix,"SYS_PROF")) {
                    profile_request((CHAR *)value);
               }
               else {
                    write_log(PRODUCT,VERSION,"%s: FTRIV_write(): Invalid write request! dpknam->suffix: %s",__FILE__,dpknam->suffix);
                    rejectreq();
               }
          }
     }
     else {
          rejectreq();
     }
     rstmbk();
}

/* Handle the client done callback. */
VOID FTRIV_done(VOID)
{
}

/* Handle the client abort callback. */
VOID FTRIV_abort(VOID)
{
}

/* Reload the trivia configuration. */
extern "C" VOID EXPORT reload__fw_ftriv(VOID)
{
     setmbk(msgbank);
     keys.read();
     options.read();
     galfree(standings);
     standings=(struct ftscore *)alczer(options.maxhgh/2*(2*sizeof(struct ftscore)));
     rstmbk();
}

/* Handle the FORGET teleconference callback. */
extern "C" VOID EXPORT FW_ftriv_forget(INT unum,INT other)
{
     players[unum]->forget(other);
}

/* Handle the REMEMBER teleconference callback. */
extern "C" VOID EXPORT FW_ftriv_remember(INT unum,INT other)
{
     players[unum]->remember(other);
}

/* Handle the FORGOTTEN teleconference callback. */
extern "C" INT EXPORT FW_ftriv_forgotten(INT unum,INT other)
{
     return(players[unum]->bits[other]&GTCFORGOT);
}

/* Handle the IGNORE teleconference callback. */
extern "C" VOID EXPORT FW_ftriv_ignore(INT unum,INT other)
{
     players[unum]->ignore(other);
}

/* Handle the NOTICE teleconference callback. */
extern "C" VOID EXPORT FW_ftriv_notice(INT unum,INT other)
{
     players[unum]->notice(other);
}

/* Handle the IGNORED teleconference callback. */
extern "C" INT EXPORT FW_ftriv_ignored(INT unum,INT other)
{
     return(players[unum]->bits[other]&GTCIGNORE);
}

/* Advance the game clock and pending round events. */
VOID tick(VOID)
{
     game->tick();
}

/* Finish setup after the host loads the other modules. */
VOID delayed_init(VOID)
{
     setmbk(msgbank);
     if (!checker->check(keys.actcode)) {
          FW_msg_send_mailmsg("Sysop",PRODUCT,"Invalid Activation Code",GT1ABADA,
               spr("%ld",(LONG)DEMOQS),"75,000");
     }
     if ((galme=LoadLibrary("GALME")) != NULL) {
          if ((getfid=(INT (*)(const CHAR *))GetProcAddress(galme,"_getfid")) == NULL) {
               write_log(PRODUCT,VERSION,"%s: delayed_init(): Cannot find _getfid! DosGetProcAddr returned NULL.",__FILE__);
          }
     }
     else {
          write_log(PRODUCT,VERSION,"%s: delayed_init(): GetProcAddress returned NULL.",__FILE__);
     }
     game->set_category();
     rstmbk();
     rtkick(1,tick);
}

/* Register the trivia module and prepare the game services. */
extern "C" VOID EXPORT init__fw_ftriv(VOID)
{
     INT i;

     stzcpy(ftriv.descrp,gmdnam("FW_FTRIV.MDF"),MNMSIZ);
     modnum=register_module(&ftriv);
     register_agent(&ftrivagt);
     hook_disconnect(lost_carrier);
     msgbank=opnmsg("FW_FTRIV.MCV");
     keys.read();
     options.read();
     open_log("FW_LOG.LOG","Farwest BBS");
     players=(GTCInfo **)alczer(nterms*sizeof(GTCInfo *));
     for (i=0 ; i < nterms ; i++) {
          players[i]=new GTCInfo;
     }
     out=new FW_Out(players,MODULE);
     out->set_suffix("ttymsg");
     prefs=new FW_TPref("FW_FTUSR.DAT");
     checker=new FW_ACode;
     game=new FW_FTGam(players,out,prefs);
     if (!checker->check(keys.actcode)) {
          shocst("FW: Trivia: Bad Activation Code!","Invalid Activation Code! Read Sysop Email!");
     }
     standings=(struct ftscore *)alczer(options.maxhgh/2*(2*sizeof(struct ftscore)));
     rtkick(1,delayed_init);
}

/* Enumerate players visible to the caller. */
INT visible_players(VOID)
{
     INT n=0;
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((players[i]->status&GTCACTIVE) && !(usroff(i)->flags&INVISB)) {
               n++;
          }
     }
     return(n);
}

/* List participants hidden from ordinary users. */
VOID list_invisible(VOID)
{
     INT count;  /* number of entries */
     INT i;
     INT n;

     count=visible_players();
     count++;
     if (count == 1) {
          prfmlt(GTCBSELF);
     }
     else if (count == 2) {
          for (i=0 ; i < nterms ; i++) {
               if ((players[i]->status&GTCACTIVE) && i != usrnum
                  && !(usroff(i)->flags&INVISB)) {
                    prfmlt(GTCONEU,uacoff(i)->userid);
                    break;
               }
          }
     }
     else if (count > 2) {
          n=0;
          for (i=0 ; i < nterms ; i++) {
               if ((players[i]->status&GTCACTIVE) && i != usrnum
                  && !(usroff(i)->flags&INVISB)) {
                    if (n == count-2) {
                         prfmlt(GTCTWOU,uacoff(i)->userid);
                    }
                    else if (n == count-3) {
                         pmlt("\x1b[1;37m%s ",uacoff(i)->userid);
                    }
                    else {
                         pmlt("\x1b[1;37m%s\x1b[0;37m,\x1b[1;37m ",uacoff(i)->userid);
                    }
                    n++;
               }
          }
     }
}

/* List participants visible to the caller. */
VOID list_visible(VOID)
{
     INT count;  /* number of entries */
     INT i;
     INT n;

     count=visible_players();
     if (count == 1) {
          prfmlt(GTCBSELF);
     }
     else if (count == 2) {
          for (i=0 ; i < nterms ; i++) {
               if ((players[i]->status&GTCACTIVE) && i != usrnum
                  && !(usroff(i)->flags&INVISB)) {
                    prfmlt(GTCONEU,uacoff(i)->userid);
                    break;
               }
          }
     }
     else if (count > 2) {
          n=0;
          for (i=0 ; i < nterms ; i++) {
               if ((players[i]->status&GTCACTIVE) && i != usrnum
                  && !(usroff(i)->flags&INVISB)) {
                    if (n == count-2) {
                         prfmlt(GTCTWOU,uacoff(i)->userid);
                    }
                    else if (n == count-3) {
                         pmlt("\x1b[1;37m%s ",uacoff(i)->userid);
                    }
                    else {
                         pmlt("\x1b[1;37m%s\x1b[0;37m,\x1b[1;37m ",uacoff(i)->userid);
                    }
                    n++;
               }
          }
     }
}

/* List the players. */
VOID list_players(VOID)
{
     if (usrptr->flags&INVISB) {
          list_invisible();
     }
     else {
          list_visible();
     }
}

/* Redisplay the active player prompt. */
VOID prompt_player(VOID)
{
     usrptr->substt=1;
     btuxnf(usrnum,0,19);
     pmlt(options.prompt);
     players[usrnum]->status|=GTCACTIVE;
}

/* List the actions. */
INT list_actions(VOID)
{
     INT n=0;
     INT done=0;  /* completion flag */
     CHAR *action;  /* action word */
     CHAR name[3][ACTLEN];  /* display name */

     if (btuoba(usrnum) >= outbsz-2*sizeof(name)) {
          setmbk(msgbank);
          while (n < 3) {
               if ((action=FW_act_next_list()) != NULL) {
                    if (haskey(FW_act_get_access_key(action))) {
                         stzcpy(name[n],action,ACTLEN);
                         n++;
                    }
               }
               else {
                    memset(name[n],0,ACTLEN);
                    n++;
                    done=1;
               }
          }
          prfmlt(GTCLSTEL,name[0],name[1],name[2]);
          if (!done) {
               btuinj(usrnum,CYCLE);
               return(-1);
          }
     }
     else {
          btuinj(usrnum,CYCLE);
          return(-1);
     }
     prompt_player();
     return(0);
}

/* Display the stored player preferences. */
VOID view_preferences(VOID)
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
          if (prefs->get_entry(name) != NULL) {
               prfmlt(GTCPREF,name,prefs->get_entry(name),prefs->get_exit(name),
                    prefs->get_hangup(name),
                    prefs->get_action_setting(name) == 1 ? "ON" : "OFF");
          }
          else {
               prfmlt(GTCNOPRF,name,ftriv.descrp);
          }
     }
     else {
          prfmlt(GTCNOUSR,name);
     }
}

/* Send a private message to a player. */
VOID whisper(INT arg)
{
     INT who;  /* player identification text */
     CHAR text[INPSIZ];  /* message text */

     if (usrptr->flags&INVISB) {
          prfmlt(GTCINWSP);
     }
     else {
          switch (who=find_player(&arg)) {
          case NOUSR:
               prfmlt(GTCNONE);
               break;
          case TWOUSR:
               prfmlt(GTCMANY,margv[0]);
               break;
          case ALLUSR:
               break;
          case NOARG:
               break;
          default:
               if (margc > arg) {
                    memset(text,0,sizeof(text));
                    while (margc > arg) {
                         stzcat(text,margv[arg++],sizeof(text));
                         stzcat(text," ",sizeof(text));
                    }
                    prfmlt(GTCFROM2,usaptr->userid,text);
                    out->say_user_cs(who);
                    pmlt(options.prompt);
                    out->say_user(who);
                    prfmlt(GTCMSG2,uacoff(who)->userid);
               }
               break;
          }
     }
}

/* Address output to a single recipient. */
VOID direct(VOID)
{
     INT who;  /* player identification text */
     INT arg=0;  /* command argument */
     CHAR text[INPSIZ];  /* message text */

     if (usrptr->flags&INVISB) {
          prfmlt(GTCINDRT);
     }
     else {
          switch (who=find_player(&arg)) {
          case NOUSR:
               prfmlt(GTCNONE);
               break;
          case TWOUSR:
               prfmlt(GTCMANY,margv[0]);
               break;
          case ALLUSR:
               break;
          case NOARG:
               break;
          default:
               if (margc > arg) {
                    memset(text,0,sizeof(text));
                    while (margc > arg) {
                         stzcat(text,margv[arg++],sizeof(text));
                         stzcat(text," ",sizeof(text));
                    }
                    prfmlt(GTCFROM3,usaptr->userid,text);
                    out->say_user_cs(who);
                    pmlt(options.prompt);
                    out->say_user(who);
                    prfmlt(GTCFROM4,usaptr->userid,uacoff(who)->userid,text);
                    out->say_except_cs(who);
                    pmlt(options.prompt);
                    out->say_except(who);
                    prfmlt(GTCMSG3,uacoff(who)->userid);
               }
               break;
          }
     }
}

/* Expand and deliver an action word. */
VOID do_action(CHAR *action,INT arg)
{
     INT start;  /* starting position */
     INT n;
     INT who;  /* player identification text */
     CHAR *s;
     CHAR text[INPSIZ];  /* message text */

     if (usrptr->flags&INVISB) {
          prfmlt(GTCINACT);
          return;
     }
     start=arg;
     switch (who=find_player(&arg)) {
     case NOUSR:
          arg--;
          memset(text,0,sizeof(text));
          while (margc > arg) {
               stzcat(text,margv[arg++],sizeof(text));
               stzcat(text," ",sizeof(text));
          }
          trim_right(text);
          s=FW_act_get_action(action,ACT_USER);
          if (*s != '\0') {
               if (text[0] != '\0') {
                    pmlt("%s %s\n",s,text);
               }
               else {
                    pmlt("%s\n",s);
               }
               out->act_key_cs(FW_act_get_access_key(action));
               pmlt(options.prompt);
               out->act_key(FW_act_get_access_key(action));
          }
          s=FW_act_get_action(action,ACT_ROOM);
          if (*s != '\0') {
               if (text[0] != '\0') {
                    pmlt("%s %s\n",s,text);
               }
               else {
                    pmlt("%s\n",s);
               }
          }
          break;
     case TWOUSR:
          prfmlt(GTCMANY,margv[start]);
          break;
     case ALLUSR:
          othusn=who;
          s=FW_act_get_action(action,ACT_ALLRM);
          if (*s != '\0') {
               memset(text,0,sizeof(text));
               arg++;
               while (margc > arg) {
                    stzcat(text,margv[arg++],sizeof(text));
                    stzcat(text," ",sizeof(text));
               }
               trim_right(text);
               if (text[0] != '\0') {
                    pmlt("%s \x1b[36m<-> \x1b[37m%s\n",s,text);
               }
               else {
                    pmlt("%s\n",s);
               }
               out->act_key_cs(FW_act_get_access_key(action));
               pmlt(options.prompt);
               out->act_key(FW_act_get_access_key(action));
          }
          othusn=who;
          s=FW_act_get_action(action,ACT_ALLSLF);
          if (*s != '\0') {
               pmlt("%s\n",s);
          }
          break;
     case NOARG:
          s=FW_act_get_action(action,ACT_USER);
          if (*s != '\0') {
               pmlt("%s\n",s);
               out->act_key_cs(FW_act_get_access_key(action));
               pmlt(options.prompt);
               out->act_key(FW_act_get_access_key(action));
          }
          s=FW_act_get_action(action,ACT_ROOM);
          if (*s != '\0') {
               pmlt("%s\n",s);
          }
          break;
     default:
          if (margc > arg && sameto(margv[arg],PRIVATE)) {
               n=arg+1;
          }
          else {
               n=arg;
          }
          memset(text,0,sizeof(text));
          while (n < margc) {
               stzcat(text,margv[n++],sizeof(text));
               stzcat(text," ",sizeof(text));
          }
          othusn=who;
          s=FW_act_get_action(action,ACT_1USER);
          if (margc > arg) {
               if (!sameto(margv[arg],PRIVATE) && *s != '\0') {
                    if (text[0] != '\0') {
                         pmlt("%s \x1b[36m<-> \x1b[37m%s\n",s,text);
                    }
                    else {
                         pmlt("%s\n",s);
                    }
                    out->act_except_cs(othusn,FW_act_get_access_key(action));
                    pmlt(options.prompt);
                    out->act_except(othusn,FW_act_get_access_key(action));
               }
          }
          else if (*s != '\0') {
               if (text[0] != '\0') {
                    pmlt("%s \x1b[36m<-> \x1b[37m%s\n",s,text);
               }
               else {
                    pmlt("%s\n",s);
               }
               out->act_except_cs(othusn,FW_act_get_access_key(action));
               pmlt(options.prompt);
               out->act_except(othusn,FW_act_get_access_key(action));
          }
          othusn=who;
          s=FW_act_get_action(action,ACT_1OTHR);
          if (*s != '\0') {
               if (text[0] != '\0') {
                    pmlt("%s \x1b[36m<-> \x1b[37m%s\n",s,text);
               }
               else {
                    pmlt("%s\n",s);
               }
               if (margc > arg && sameto(margv[arg],PRIVATE)) {
                    prfmlt(GTCSEC);
               }
               out->act_user_cs(othusn,FW_act_get_access_key(action));
               pmlt(options.prompt);
               out->act_user(othusn,FW_act_get_access_key(action));
          }
          othusn=who;
          s=FW_act_get_action(action,ACT_1SELF);
          if (*s != '\0') {
               pmlt("%s\n",s);
               if (margc > arg && sameto(margv[arg],PRIVATE)) {
                    prfmlt(GTCSEC);
               }
          }
          break;
     }
}

/* Begin a paged list. */
VOID start_list(VOID)
{
     if (!FW_act_set_list()) {
          prfmlt(GTCNLIST);
          out->tell_self();
     }
     else {
          players[usrnum]->status&=~GTCACTIVE;
          rstrxf();
          prfmlt(GTCLIST);
          out->tell_self();
          usrptr->substt=LSTSTT;
          btuinj(usrnum,CYCLE);
     }
}

/* Prepare a terminal at logon. */
GBOOL ftrivlon(VOID)
{
     return(game->logon());
}

/* Route the player message to the room. */
INT talk(VOID)
{
     INT gone=0;  /* departure indicator */

     if (haskey(keys.talk)) {
          if (options.pfchk) {
               if (usrptr->pfnacc > PFNMAX) {
                    if (!(usrptr->flags&INVISB)) {
                         prfmlt(GTCABUSE,usaptr->userid);
                         out->tell_others_cs();
                         pmlt(options.prompt);
                         out->tell_others();
                    }
                    players[usrnum]->status&=~GTCACTIVE;
                    shocst("FW Trivia: Abusive Language","%s: %s was disconnected!",PRODUCT,uacoff(usrnum)->userid);
                    byenow(GTCBLANG);
                    gone=1;
               }
               else if (pfnlvl >= 2 && usrptr->pfnacc > PFNWRN) {
                    prfmlt(GTCRNCH);
               }
               else if (pfnlvl > 2) {
                    prfmlt(GTCPFNWD);
               }
          }
          if (margv[0][0] == '/') {
               margv[0]++;
               whisper(0);
          }
          else if (margv[0][0] == '>') {
               margv[0]++;
               direct();
          }
          else {
               rstrin();
               prfmlt(GTCFROM1,usaptr->userid,input);
               out->say_others_cs();
               pmlt(options.prompt);
               out->say_others();
               prfmlt(GTCMSG1);
          }
     }
     else {
          prfmlt(GTCNOTLK);
     }
     return(gone);
}

/* Detach the player from the game. */
VOID leave(VOID)
{
     players[usrnum]->status&=~GTCACTIVE;
     if (!(usrptr->flags&INVISB)) {
          pmlt("%s\n",prefs->get_exit(usaptr->userid));
          out->say_others_cs();
          pmlt(options.prompt);
          out->say_others();
     }
     rstrxf();
     game->exit();
}

/* Dispatch terminal input to the game. */
GBOOL ftrivinp(VOID)
{
     INT arg;  /* command argument */
     CHAR *action;  /* action word */

     setmbk(msgbank);
     if (usrptr->flags&ABOIP) {
          switch (usrptr->substt) {
          case 0:
          case 1:
               break;
          case GTCEDITP:
          case GTCAEDIT:
               prfmlt(usrptr->substt);
               break;
          case LSTSTT:
               prompt_player();
               outmlt(usrnum);
               return(1);
          default:
               if (!game->prompt()) {
                    write_log(PRODUCT,VERSION,"FW_GTC: main(): Unexpected substate (case 1)! usrptr->substt: %d",usrptr->substt);
                    players[usrnum]->status&=~GTCACTIVE;
                    rstrxf();
                    return(0);
               }
               break;
          }
     }
     else if (usrptr->flags&INJOIP) {
          switch (usrptr->substt) {
          case 0:
          case 1:
               break;
          case GTCEDITP:
          case GTCAEDIT:
               prfmlt(usrptr->substt);
               break;
          case LSTSTT:
               break;
          default:
               if (!game->input()) {
                    write_log(PRODUCT,VERSION,"FW_GTC: main(): Unexpected substate (case 2)! usrptr->substt: %d",usrptr->substt);
                    players[usrnum]->status&=~GTCACTIVE;
                    rstrxf();
                    return(0);
               }
               break;
          }
     }
     else if (margc == 0) {
          switch (usrptr->substt) {
          case 0:
               break;
          case 1:
               game->show_score(usaptr->userid);
               list_players();
               prfmlt(FTLNHLP);
               break;
          case GTCEDITP:
               prfmlt(GTCEDIT,prefs->get_entry(usaptr->userid),
                    prefs->get_exit(usaptr->userid),
                    prefs->get_hangup(usaptr->userid),
                    prefs->get_action_setting(usaptr->userid) == 1 ? "ON" : "OFF");
               prfmlt(GTCEDITP);
               break;
          case GTCAEDIT:
               prfmlt(usrptr->substt);
               break;
          case GTCENEDP:
          case GTCEXEDP:
          case GTCHUEDP:
               prfmlt(GTCEDLNA);
               prfmlt(usrptr->substt=GTCEDITP);
               usrptr->flags&=~NOINJO;
               usrptr->flags&=~NOGLOB;
               btumil(usrnum,0);
               break;
          case LSTSTT:
               prompt_player();
               outmlt(usrnum);
               return(1);
          default:
               if (!game->resume()) {
                    write_log(PRODUCT,VERSION,"%s: main(): Unexpected substate (case 3)! usrptr->substt: %d",__FILE__,usrptr->substt);
                    players[usrnum]->status&=~GTCACTIVE;
                    rstrxf();
                    return(0);
               }
               break;
          }
     }
     else {
          switch (usrptr->substt) {
          case 0:
               if (haskey(keys.enter)) {
                    if (!checker->check(keys.actcode)) {
                         if (FW_qserv_get_num_questions() == DEMOQS) {
                              prfmlt(GTCDEMO1,ftriv.descrp,spr("%ld",(LONG)DEMOQS),"75,000");
                         }
                         else {
                              prfmlt(GTCNOAC1,ftriv.descrp);
                         }
                         out->tell_self();
                    }
                    if (prefs->get_entry(usaptr->userid) == NULL) {
                         prefs->set_entry(usaptr->userid,spr("%s has just entered %s",usaptr->userid,ftriv.descrp));
                         prefs->set_exit(usaptr->userid,spr("%s has just left %s",usaptr->userid,ftriv.descrp));
                         prefs->set_hangup(usaptr->userid,spr("%s has just vanished from %s",usaptr->userid,ftriv.descrp));
                         prefs->set_action_setting(usaptr->userid,0);
                    }
                    players[usrnum]->status|=GTCACTIVE;
                    players[usrnum]->channel=0;
                    if (prefs->get_action_setting(usaptr->userid)) {
                         players[usrnum]->status|=GTCACTION;
                    }
                    usrptr->substt=1;
                    if (!(usrptr->flags&INVISB)) {
                         pmlt("%s\n",prefs->get_entry(usaptr->userid));
                         out->say_others_cs();
                         pmlt(options.prompt);
                         out->say_others();
                    }
                    if (keys.crdrat != -1) {
                         usrptr->crdrat=keys.crdrat;
                    }
                    btuxnf(usrnum,0,19);
                    prfmlt(GTCENTRS,usaptr->userid,ftriv.descrp);
                    list_players();
                    btupmt(usrnum,0);
                    game->entry();
               }
               else {
                    prfmlt(FT1NOACC,ftriv.descrp);
                    outmlt(usrnum);
                    clrmlt();
                    return(0);
               }
               break;
          case 1:
               if (!haskey(keys.enter)) {
                    prfmlt(FT1LSTAC,ftriv.descrp);
                    out->tell_self();
                    leave();
                    return(0);
               }
               if (game->command()) {
                    break;
               }
               if (margc == 1) {
                    if (sameas(margv[0],"X") || sameas(margv[0],"EXIT")) {
                         leave();
                         return(0);
                    }
                    if (sameas(margv[0],"EDIT") || sameas(margv[0],"/E")) {
                         if (haskey(keys.edit)) {
                              if (checker->check(keys.actcode)) {
                                   players[usrnum]->status&=~GTCACTIVE;
                                   players[usrnum]->status|=GTCEDITOR;
                                   if (!(usrptr->flags&INVISB)) {
                                        prfmlt(GTCEDITG,usaptr->userid,
                                             usaptr->sex == 'M' ? "his" : "her",
                                             ftriv.descrp);
                                        pmlt(options.prompt);
                                        out->say_others();
                                   }
                                   prfmlt(GTCEDIT,prefs->get_entry(usaptr->userid),
                                        prefs->get_exit(usaptr->userid),
                                        prefs->get_hangup(usaptr->userid),
                                        prefs->get_action_setting(usaptr->userid) == 1 ? "ON" : "OFF");
                                   prfmlt(usrptr->substt=GTCEDITP);
                              }
                              else {
                                   prfmlt(FTNOEDIT);
                              }
                         }
                         else {
                              prfmlt(GTCNOED);
                         }
                         break;
                    }
               }
               else if (margc > 1) {
                    if (sameas(margv[0],"FORGET")) {
                         forget();
                         break;
                    }
                    if (sameas(margv[0],"REMEMBER")) {
                         remember();
                         break;
                    }
                    if (sameas(margv[0],"IGNORE")) {
                         ignore();
                         break;
                    }
                    if (sameas(margv[0],"NOTICE")) {
                         notice();
                         break;
                    }
                    if (sameas(margv[0],"SYS")) {
                         if (haskey(keys.sysop)) {
                              if (checker->check(keys.actcode)) {
                                   if (margc > 2 && sameas(margv[1],"VIEW")) {
                                        view_preferences();
                                        break;
                                   }
                              }
                              else {
                                   prfmlt(FT1NOSRG);
                              }
                         }
                    }
                    else if (sameas(margv[0],"ACTION") || sameas(margv[0],"/A")) {
                         if (sameas(margv[1],"ON")) {
                              prefs->set_action_setting(usaptr->userid,1);
                              players[usrnum]->status|=GTCACTION;
                              prfmlt(GTCAON);
                         }
                         else if (sameas(margv[1],"OFF")) {
                              prefs->set_action_setting(usaptr->userid,0);
                              players[usrnum]->status&=~GTCACTION;
                              prfmlt(GTCAOFF);
                         }
                         else if (sameas(margv[1],"LIST")) {
                              start_list();
                         }
                         else {
                              prfmlt(GTCACTHP);
                         }
                         break;
                    }
               }
               if (haskey(keys.talk) && (players[usrnum]->status&GTCACTION)
                  && (action=FW_act_action_exists(&arg)) != NULL) {
                    do_action(action,arg);
                    break;
               }
               if (!(usrptr->flags&INVISB)) {
                    if (!talk()) {
                         break;
                    }
               }
               else {
                    prfmlt(GTCINVIS);
               }
               break;
          case GTCEDITP:
               if (margc == 1 && strlen(margv[0]) == 1) {
                    switch (toupper(margv[0][0])) {
                    case 'X':
                         players[usrnum]->status|=GTCACTIVE;
                         players[usrnum]->status&=~GTCEDITOR;
                         usrptr->substt=1;
                         if (!(usrptr->flags&INVISB)) {
                              prfmlt(GTCEDITB,usaptr->userid,
                                   usaptr->sex == 'M' ? "his" : "her",
                                   ftriv.descrp);
                              pmlt(options.prompt);
                              out->say_others();
                         }
                         prfmlt(GTCEDITR,ftriv.descrp);
                         list_players();
                         break;
                    case '1':
                         prfmlt(usrptr->substt=GTCENEDP);
                         prfmlt(GTCEDLN);
                         usrptr->flags|=NOINJO;
                         usrptr->flags|=NOGLOB;
                         btumil(usrnum,78);
                         break;
                    case '2':
                         prfmlt(usrptr->substt=GTCEXEDP);
                         prfmlt(GTCEDLN);
                         usrptr->flags|=NOINJO;
                         usrptr->flags|=NOGLOB;
                         btumil(usrnum,78);
                         break;
                    case '3':
                         prfmlt(usrptr->substt=GTCHUEDP);
                         prfmlt(GTCEDLN);
                         usrptr->flags|=NOINJO;
                         usrptr->flags|=NOGLOB;
                         btumil(usrnum,78);
                         break;
                    case '4':
                         prfmlt(usrptr->substt=GTCAEDIT);
                         break;
                    default:
                         prfmlt(GTCEDITE);
                         prfmlt(GTCEDITP);
                         break;
                    }
               }
               else {
                    prfmlt(GTCEDITE);
                    prfmlt(GTCEDITP);
               }
               break;
          case GTCAEDIT:
               if (margc == 1) {
                    if (sameas(margv[0],"X")) {
                         prfmlt(usrptr->substt=GTCEDITP);
                    }
                    else if (sameas(margv[0],"YES") || sameas(margv[0],"Y")) {
                         prefs->set_action_setting(usaptr->userid,1);
                         players[usrnum]->status|=GTCACTION;
                         prfmlt(usrptr->substt=GTCEDITP);
                    }
                    else if (sameas(margv[0],"NO") || sameas(margv[0],"N")) {
                         prefs->set_action_setting(usaptr->userid,0);
                         players[usrnum]->status&=~GTCACTION;
                         prfmlt(usrptr->substt=GTCEDITP);
                    }
                    else {
                         prfmlt(GTCAEDER);
                         prfmlt(GTCAEDIT);
                    }
               }
               else {
                    prfmlt(GTCAEDER);
                    prfmlt(GTCAEDIT);
               }
               break;
          case GTCENEDP:
               if (margc == 1 && sameas(margv[0],"X")) {
                    prfmlt(GTCEDLNA);
               }
               else {
                    rstrin();
                    prefs->set_entry(usaptr->userid,input);
               }
               prfmlt(usrptr->substt=GTCEDITP);
               usrptr->flags&=~NOINJO;
               usrptr->flags&=~NOGLOB;
               btumil(usrnum,0);
               break;
          case GTCEXEDP:
               if (margc == 1 && sameas(margv[0],"X")) {
                    prfmlt(GTCEDLNA);
               }
               else {
                    rstrin();
                    prefs->set_exit(usaptr->userid,input);
               }
               prfmlt(usrptr->substt=GTCEDITP);
               usrptr->flags&=~NOINJO;
               usrptr->flags&=~NOGLOB;
               btumil(usrnum,0);
               break;
          case GTCHUEDP:
               if (margc == 1 && sameas(margv[0],"X")) {
                    prfmlt(GTCEDLNA);
               }
               else {
                    rstrin();
                    prefs->set_hangup(usaptr->userid,input);
               }
               prfmlt(usrptr->substt=GTCEDITP);
               usrptr->flags&=~NOINJO;
               usrptr->flags&=~NOGLOB;
               btumil(usrnum,0);
               break;
          case LSTSTT:
               break;
          default:
               if (!game->mstate()) {
                    write_log(PRODUCT,VERSION,"%s: main(): Unexpected substate! (case 4) usrptr->substt: %d",__FILE__,usrptr->substt);
                    players[usrnum]->status&=~GTCACTIVE;
                    rstrxf();
                    return(0);
               }
               break;
          }
     }
     if (usrptr->substt == 1 && usrptr->state == modnum) {
          pmlt(options.prompt);
     }
     outmlt(usrnum);
     clrmlt();
     return(1);
}

/* Process input injected by the host. */
GBOOL ftrivinj(VOID)
{
     return(game->inject());
}

/* Dispatch a host status event to the game. */
VOID ftrivsts(VOID)
{
     setmbk(msgbank);
     if (status == CYCLE) {
          switch (usrptr->substt) {
          case LSTSTT:
               if (list_actions() == -1) {
               }
               outmlt(usrnum);
               break;
          default:
               game->status();
               break;
          }
     }
     else {
          game->status();
     }
     rstmbk();
}

/* Clean up the terminal after carrier loss. */
VOID ftrivhup(VOID)
{
     INT i;
     GTCInfo *info;  /* terminal information */

     setmbk(msgbank);
     if ((players[usrnum]->status&GTCACTIVE) && !(usrptr->flags&INVISB)) {
          pmlt("%s\n",prefs->get_hangup(usaptr->userid));
          out->say_others_cs();
          pmlt(options.prompt);
          out->say_others();
     }
     for (i=0 ; i < nterms ; i++) {
          players[i]->remember(usrnum);
          players[i]->notice(usrnum);
     }
     info=players[usrnum];
     memset(info->bits,0,nterms);
     info->status=0;
     info->channel=0;
     game->hangup();
     rstmbk();
}

/* Release player state at logoff. */
SHORT ftrivlof(VOID)
{
     GTCInfo *info=players[usrnum];  /* terminal information */

     memset(info->bits,0,nterms);
     info->status=0;
     info->channel=0;
     return(game->signoff());
}

/* Perform midnight maintenance. */
VOID ftrivmcu(VOID)
{
     game->midnight();
}

/* Remove stored data for a deleted account. */
VOID ftrivdla(CHAR *userid)
{
     prefs->drop(userid);
     game->drop(userid);
}

/* Release the trivia services at shutdown. */
VOID ftrivfin(VOID)
{
     INT i;

     if (msgbank != NULL) {
          clsmsg(msgbank);
          msgbank=NULL;
     }
     if (game != NULL) {
          delete game;
          game=NULL;
     }
     if (checker != NULL) {
          delete checker;
          checker=NULL;
     }
     if (prefs != NULL) {
          delete prefs;
          prefs=NULL;
     }
     if (out != NULL) {
          delete out;
          out=NULL;
     }
     if (players != NULL) {
          for (i=0 ; i < nterms ; i++) {
               delete players[i];
          }
          galfree(players);
          players=NULL;
     }
     close_log();
     if (galme != NULL) {
          FreeLibrary(galme);
     }
}
