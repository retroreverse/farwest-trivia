/* Farwest Trivia DOS and NT module and terminal routines. */
#ifdef GCWINNT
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
#else
/* FW_FTRIV.CPP: the module itself: the talker around the game, its client/server agent, and the
 * calls the Worldgroup server and other modules make. */
#include "fw.h"
#include "fwmsg.h"
#include "phapi.h"
#endif

#ifdef GCWINNT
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
#else
#line 1 "\wgdev\fw_ftriv\fw_ftriv.cpp"
#endif

#ifdef GCWINNT
#define NOARG   -4                  /* find_player(): no words left        */
#define ALLUSR  -3                  /*   "ALL"                             */
#define TWOUSR  -2                  /*   several players match             */
#define NOUSR   -1                  /*   no player matches                 */
#else
#define ON      -1                      /* true for the Visual Basic client */
#define LISTING 32000                   /* usrptr->substt: the action word list */
#endif

#ifdef GCWINNT
struct infmsg {                     /* reply: may enter, and a text        */
     SHORT ok;                      /*   VBTRUE when they may              */
     SHORT show;                    /*   VBTRUE when there is a text       */
     CHAR text[INFLEN];  /* message text */
};
#else
/* Results of findUser() */
#define NOBODY  -1
#define SEVERAL -2
#define EVERYONE -3
#define NONAME  -4
#endif

#ifdef GCWINNT
struct setmsg {                     /* reply: settings                     */
     SHORT actions;                 /*   sees action words                 */
     SHORT next;                    /*   NEXT is available                 */
     SHORT payout;                  /*   credits are awarded               */
};
#else
/* Answers to the client ----------------------------------------------------------------------- */
struct Entry { int ok; int message; char text[PREFLEN]; };  /* entry permission and optional notice */
struct General { int actions, nextAllowed, payPrizes; };  /* action words, skip permission and prize setting */
struct Sent { int right; long now, score, best; int message; char text[256]; };  /* answer result, point totals and response text */
struct Messages { char enter[PREFLEN], exit[PREFLEN], hangup[PREFLEN]; };  /* arrival, departure and disconnect announcements */
struct Reply { int ok; char text[256]; };  /* status and response text */
struct Profile { int ok; char text[512]; };  /* status and profile text */
#endif

#ifdef GCWINNT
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
#else
/* Called by the server and by other modules, in the order of their ordinals */
extern "C" {
void EXPORT FW_FTRIV_FORGET(int chan, int other);
void EXPORT FW_FTRIV_REMEMBER(int chan, int other);
int  EXPORT FW_FTRIV_FORGOTTEN(int chan, int other);
void EXPORT FW_FTRIV_IGNORE(int chan, int other);
void EXPORT FW_FTRIV_NOTICE(int chan, int other);
int  EXPORT FW_FTRIV_IGNORED(int chan, int other);
void EXPORT RELOAD__FW_FTRIV();
void EXPORT INIT__FW_FTRIV();
#endif
}

#ifdef GCWINNT
/* Find the player. */
INT find_player(INT *arg)
{
     INT i;
     INT who;  /* player identification text */
     INT count;  /* number of entries */
     INT result=0;  /* operation status */
     CHAR name[INPSIZ];  /* display name */
#else
GBOOL logonUser();
GBOOL mainInput();
void  statusInput();
GBOOL injected();
GBOOL logoffUser();
void  hangupUser();
void  cleanup();
void  deleteAccount(char *userid);
void  finish();
void  agentRead(int direction, struct saunam *dpk);
void  agentWrite(struct saunam *dpk, USHORT length, void *value);
void  agentDone();
void  agentAbort();
#endif

#ifdef GCWINNT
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
#else
void whisper(int where);
void direct();
void doAction(char *action, int where);
void startList();
int  talk();
void leave();
void reenter();

int (*getForumId)(char *name);
HMODULE galme;
int moduleState;
struct module trivia = {
    "", logonUser, mainInput, statusInput, injected, logoffUser, hangupUser, cleanup,
    deleteAccount, finish
};
GTCInfo **users;  /* terminal records */
FW_Out   *out;  /* room output service */
FW_FTGam *game;  /* active game object */
FW_TPref *prefs;  /* player preferences */
FW_ACode *acode;  /* registration checker */
HMCVFILE mcv;  /* module message catalog */
Level3 keys;  /* module access settings */
Level4 config;  /* game configuration */
Score *scoreTable;  /* player high scores */
static struct agent agent = { "FW_FTRIV", agentRead, agentWrite, agentDone, agentAbort };  /* client data callbacks */

/* Run hangup processing for the disconnected user. */
static void disconnected()
{
    hangupUser();
#endif
}

#ifdef GCWINNT
/* Set the forgotten flag for this user. */
INT forget(VOID)
#else
/* The user named by the words from *where on; the name may have more words than one. */
/* Find the user. */
int findUser(int *where)
#endif
{
#ifdef GCWINNT
     INT arg=1;  /* command argument */
     INT who=find_player(&arg);  /* player identification text */
     INT done=0;  /* completion flag */
#else
    int found, matches, result, i;  /* player lookup and match count */
    char name[256];  /* display name */
#endif

#ifdef GCWINNT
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
#else
    result = 0;
    if (*where == margc) {
        return NONAME;
    }
    if (sameas(margv[*where], "ALL")) {
        return EVERYONE;
    }
    memset(name, 0, sizeof(name));
    do {
        stzcat(name, margv[(*where)++], sizeof(name));
        matches = 0;
        for (i = 0; i < nterms; i++) {
            if ((users[i]->status & ONLINE) && !(usroff(i)->flags & INVISB)
             && sameto(name, uacoff(i)->userid)) {
                found = i;
                matches++;
            }
        }
        stzcat(name, " ", sizeof(name));
        if (matches != 0) {
            if (matches == 1) {
                result = 1;
                break;
            }
            result = matches;
        }
    } while (*where < margc && matches > 1);
    if (result == 0) {
        return NOBODY;
    }
    if (result == 1) {
        while (*where < margc) {
            stzcat(name, margv[*where], sizeof(name));
            if (!sameto(name, uacoff(found)->userid)) {
                break;
            }
            stzcat(name, " ", sizeof(name));
            (*where)++;
        }
        return found;
    }
    return SEVERAL;
#endif
}

#ifdef GCWINNT
/* Clear the forgotten flag for this user. */
INT remember(VOID)
#else
/* Mark the selected participant as forgotten. */
int forgetUser()
#endif
{
#ifdef GCWINNT
     INT done=0;  /* completion flag */
     INT arg=1;  /* command argument */
     INT who=find_player(&arg);  /* player identification text */
#else
    int where = 1, other, done;  /* input word position */
#endif

#ifdef GCWINNT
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
#else
    other = findUser(&where);
    done = 0;
    if (other != NONAME) {
        if (other != EVERYONE) {
            if (other == SEVERAL) {
                prfmlt(GTCMANY, margv[1]);
            }
            else if (other == NOBODY) {
                prfmlt(GTCNONE);
            }
            else if (other == usrnum) {
                prfmlt(GTCNOF1);
            }
            else if (uhskey(uacoff(other)->userid, "SYSOP")) {
                prfmlt(GTCNOF2, uacoff(other)->userid);
            }
            else {
                done = 1;
                users[usrnum]->forget(other);
                prfmlt(GTCFOR, uacoff(other)->userid);
            }
        }
    }
    return done;
#endif
}

#ifdef GCWINNT
/* Set the ignore flag for this user. */
INT ignore(VOID)
#else
/* Remove the forgotten flag for the selected participant. */
int rememberUser()
#endif
{
#ifdef GCWINNT
     INT arg=1;  /* command argument */
     INT who=find_player(&arg);  /* player identification text */
     INT done=0;  /* completion flag */
#else
    int done = 0, where = 1, other;  /* completion flag */
#endif

#ifdef GCWINNT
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
#else
    other = findUser(&where);
    if (other != NONAME) {
        if (other != EVERYONE) {
            if (other == SEVERAL) {
                prfmlt(GTCMANY, margv[1]);
            }
            else if (other == NOBODY) {
                prfmlt(GTCNONE);
            }
            else {
                users[usrnum]->remember(other);
                prfmlt(GTCREM, uacoff(other)->userid);
                done = 1;
            }
        }
    }
    return done;
#endif
}

#ifdef GCWINNT
/* Clear the ignore flag for this user. */
INT notice(VOID)
#else
/* Suppress messages from the selected participant. */
int ignoreUser()
#endif
{
#ifdef GCWINNT
     INT arg=1;  /* command argument */
     INT who=find_player(&arg);  /* player identification text */
     INT done=0;  /* completion flag */
#else
    int where = 1, other, done;  /* input word position */
#endif

#ifdef GCWINNT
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
#else
    other = findUser(&where);
    done = 0;
    if (other != NONAME) {
        if (other != EVERYONE) {
            if (other == SEVERAL) {
                prfmlt(GTCMANY, margv[1]);
                out->textSelf();
            }
            else if (other == NOBODY) {
                prfmlt(GTCNONE);
                out->textSelf();
            }
            else if (other == usrnum) {
                prfmlt(GTCNOI1);
            }
            else if (uhskey(uacoff(other)->userid, "SYSOP")) {
                prfmlt(GTCNOI2, uacoff(other)->userid);
            }
            else {
                done = 1;
                users[usrnum]->ignore(other);
                prfmlt(GTCIGNR, uacoff(other)->userid);
            }
        }
    }
    return done;
#endif
}

#ifdef GCWINNT
/* Handle the enter request. */
VOID enter_request(VOID)
#else
/* Resume messages from the selected participant. */
int noticeUser()
#endif
{
#ifdef GCWINNT
     struct flddef infmsgFDA[] = {  /* client field layout for infmsg */
          { CVTFLD_SHORT, 2,      fldoff(infmsg,ok),   NULL },
          { CVTFLD_CHAR,  INFLEN, fldoff(infmsg,text), NULL },
          { CVTFLD_END,   0,      0,                   NULL }
     };
     struct infmsg *reply=(struct infmsg *)rsptmp;  /* client response */
#else
    int where = 1, other, done;  /* input word position */
#endif

#ifdef GCWINNT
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
#else
    other = findUser(&where);
    done = 0;
    if (other != NONAME) {
        if (other != EVERYONE) {
            if (other == SEVERAL) {
                prfmlt(GTCMANY, margv[1]);
            }
            else if (other == NOBODY) {
                prfmlt(GTCNONE);
            }
            else {
                done = 1;
                users[usrnum]->notice(other);
                prfmlt(GTCNOTE, uacoff(other)->userid);
            }
        }
    }
    return done;
#endif
}

#ifdef GCWINNT
/* Handle the exit request. */
VOID exit_request(VOID)
#else
/* Client/server requests ---------------------------------------------------------------------- */
/* Send the entry response to the client. */
static void sendEntry()
#endif
{
#ifdef GCWINNT
     struct flddef infmsgFDA[] = {  /* client field layout for infmsg */
          { CVTFLD_SHORT, 2,      fldoff(infmsg,ok),   NULL },
          { CVTFLD_CHAR,  INFLEN, fldoff(infmsg,text), NULL },
          { CVTFLD_END,   0,      0,                   NULL }
     };
     struct infmsg *reply=(struct infmsg *)rsptmp;  /* client response */
#else
    Entry *reply;  /* client response */
    struct flddef fields[] = {  /* fields table */
        { CVTFLD_SHORT, 2, 0, NULL }, { CVTFLD_CHAR, PREFLEN, 4, NULL }, { CVTFLD_END, 0, 0, NULL }
    };
#endif

#ifdef GCWINNT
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
#else
    reply = (Entry *)rsptmp;
    memset(reply, 0, sizeof(Entry));
    reply->ok = ON;
    if (haskey(keys.entryKey)) {
        if (!acode->check(keys.activation)) {
            if (FW_QSERV_GET_NUM_QUESTIONS() == 25L) {
                prfmlt(GTCDEMO1, moduleName, spr("%ld", 25L), "75,000");
            }
            else {
                prfmlt(GTCNOAC1, moduleName);
            }
            stzcpy(reply->text, (char *)ptrblok(prfbuffers, clingo), sizeof(reply->text));
            clrmlt();
            reply->message = ON;
            stp4cs(reply->text);
        }
        if (prefs->getEnter(usaptr->userid) == NULL) {
            prefs->setEnter(usaptr->userid, spr("%s has just entered %s", usaptr->userid, moduleName));
            prefs->setExit(usaptr->userid, spr("%s has just left %s", usaptr->userid, moduleName));
            prefs->setHangup(usaptr->userid, spr("%s has just vanished from %s", usaptr->userid, moduleName));
            prefs->setActions(usaptr->userid, 0);
        }
        users[usrnum]->status |= ONLINE;
        users[usrnum]->room = 0L;
        if (prefs->getActions(usaptr->userid)) {
            users[usrnum]->status |= ACTIONS;
        }
        if (!(usrptr->flags & INVISB)) {
            pmlt("%s\n", prefs->getEnter(usaptr->userid));
            pmlt(config.prompt);
            out->textOthersHearing();
        }
    }
    else {
        prfmlt(FT1NOACC, moduleName);
        stzcpy(reply->text, (char *)ptrblok(prfbuffers, clingo), sizeof(reply->text));
        clrmlt();
        reply->ok = 0;
        reply->message = ON;
        stp4cs(reply->text);
    }
    c2bcvt(reply->text, sizeof(reply->text));
    rsp2read(NULL, sizeof(Entry), rsptmp, fields);
#endif
}

#ifdef GCWINNT
/* Handle the settings request. */
VOID settings_request(VOID)
#else
/* Send the exit response to the client. */
static void sendExit()
#endif
{
#ifdef GCWINNT
     struct flddef setmsgFDA[] = {  /* client field layout for setmsg */
          { CVTFLD_SHORT, 3, fldoff(setmsg,actions), NULL },
          { CVTFLD_END,   0, 0,                      NULL }
     };
     struct setmsg *reply=(struct setmsg *)rsptmp;  /* client response */
#else
    Entry *reply;  /* client response */
    struct flddef fields[] = {  /* fields table */
        { CVTFLD_SHORT, 2, 0, NULL }, { CVTFLD_CHAR, PREFLEN, 4, NULL }, { CVTFLD_END, 0, 0, NULL }
    };
#endif

#ifdef GCWINNT
     memset(reply,0,sizeof(struct setmsg));
     if (prefs->get_action_setting(usaptr->userid)) {
          reply->actions=VBTRUE;
     }
     reply->next=options.nxtavl ? VBTRUE : 0;
     reply->payout=options.payout ? VBTRUE : 0;
     rsp2read(NULL,sizeof(struct setmsg),rsptmp,setmsgFDA);
#else
    reply = (Entry *)rsptmp;
    memset(reply, 0, sizeof(Entry));
    reply->ok = ON;
    if (users[usrnum]->status & ONLINE) {
        if (!(usrptr->flags & INVISB)) {
            pmlt("%s\n", prefs->getExit(usaptr->userid));
            out->packetOthersHearing();
            pmlt(config.prompt);
            out->textOthersHearing();
        }
    }
    users[usrnum]->status &= ~ONLINE;
    if (!acode->check(keys.activation)) {
        if (FW_QSERV_GET_NUM_QUESTIONS() == 25L) {
            prfmlt(GTCDEMO1, moduleName, spr("%ld", 25L), "75,000");
        }
        else {
            prfmlt(GTCNOAC1, moduleName);
        }
        stzcpy(reply->text, (char *)ptrblok(prfbuffers, clingo), sizeof(reply->text));
        clrmlt();
        reply->message = ON;
        stp4cs(reply->text);
    }
    c2bcvt(reply->text, sizeof(reply->text));
    rsp2read(NULL, sizeof(Entry), rsptmp, fields);
#endif
}

#ifdef GCWINNT
/* Send a message to the selected recipients. */
VOID say_request(CHAR *value)
#else
/* Send the general room settings. */
static void sendGeneral()
#endif
{
#ifdef GCWINNT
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
#else
    General *reply;  /* client response */
    struct flddef fields[] = {  /* fields table */
        { CVTFLD_SHORT, 3, 0, NULL }, { CVTFLD_END, 0, 0, NULL }
    };
#endif

#ifdef GCWINNT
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
#else
    reply = (General *)rsptmp;
    memset(reply, 0, sizeof(General));
    if (prefs->getActions(usaptr->userid)) {
        reply->actions = ON;
    }
    reply->nextAllowed = config.nextAllowed ? ON : 0;
    reply->payPrizes = config.payPrizes ? ON : 0;
    rsp2read(NULL, sizeof(General), rsptmp, fields);
#endif
}

#ifdef GCWINNT
/* Get the messages. */
VOID get_messages(VOID)
#else
/* Process the client talk request. */
static void clientTalk(char *value)
#endif
{
#ifdef GCWINNT
     struct prfmsg *reply=(struct prfmsg *)rsptmp;  /* client response */
#else
    int where;  /* input word position */
    char *action;  /* action word */
    Sent reply;  /* client response */
    struct flddef fields[] = {  /* fields table */
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_LONG, 3, 2, NULL }, { CVTFLD_SHORT, 1, 14, NULL },
        { CVTFLD_CHAR, 256, 16, NULL }, { CVTFLD_END, 0, 0, NULL }
    };
#endif

#ifdef GCWINNT
     memset(reply,0,sizeof(struct prfmsg));
     stzcpy(reply->entry,prefs->get_entry(usaptr->userid),PRFSIZ);
     stzcpy(reply->exit,prefs->get_exit(usaptr->userid),PRFSIZ);
     stzcpy(reply->hangup,prefs->get_hangup(usaptr->userid),PRFSIZ);
     c2bcvt(reply->entry,PRFSIZ);
     c2bcvt(reply->exit,PRFSIZ);
     c2bcvt(reply->hangup,PRFSIZ);
     rsp2read(NULL,sizeof(struct prfmsg),rsptmp,NULL);
#else
    memset(&reply, 0, sizeof(reply));
    if (!(usrptr->flags & INVISB)) {
        if (keys.talkKey) {             /* always true */
            stzcpy(input, value, 256);
            inplen = strlen(input);
            if (inplen > 0) {
                parsin();
                if ((users[usrnum]->status & ACTIONS) && (action = FW_ACT_ACTION_EXISTS(&where)) != NULL) {
                    doAction(action, where);
                }
                else {
                    talk();
                }
                stzcpy(reply.text, (char *)ptrblok(prfbuffers, clingo), sizeof(reply.text));
                clrmlt();
                trim(stp4cs(reply.text));
            }
        }
        else {
            stzcpy(reply.text, getMsgBlk(GTCNOTLK), sizeof(reply.text));
            stp4cs(reply.text);
            reply.message = ON;
        }
    }
    else {
        stzcpy(reply.text, getMsgBlk(GTCINVIS), sizeof(reply.text));
        stp4cs(reply.text);
        reply.message = ON;
    }
    c2bcvt(reply.text, sizeof(reply.text));
    rsp2write(1, sizeof(reply), &reply, fields);
#endif
}

#ifdef GCWINNT
/* Handle the client read callback. */
VOID FTRIV_read(INT reqid,struct saunam *dpknam)
#else
/* Send the messages. */
static void sendMessages()
#endif
{
#ifdef GCWINNT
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
#else
    Messages *reply;  /* client response */

    reply = (Messages *)rsptmp;
    memset(reply, 0, sizeof(Messages));
    stzcpy(reply->enter, prefs->getEnter(usaptr->userid), PREFLEN);
    stzcpy(reply->exit, prefs->getExit(usaptr->userid), PREFLEN);
    stzcpy(reply->hangup, prefs->getHangup(usaptr->userid), PREFLEN);
    c2bcvt(reply->enter, PREFLEN);
    c2bcvt(reply->exit, PREFLEN);
    c2bcvt(reply->hangup, PREFLEN);
    rsp2read(NULL, sizeof(Messages), rsptmp, NULL);
#endif
}

#ifdef GCWINNT
/* Handle the forget request. */
VOID forget_request(UINT length,CHAR *value)
#else
/* Handle the client read callback. */
void agentRead(int direction, struct saunam *dpk)
#endif
{
#ifdef GCWINNT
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
#else
    setmbk(mcv);
    if (stdchk(keys.scoreKey)) {
        if (game->read(direction, dpk)) {
        }
        else if (direction == 0) {
            if (sameas(dpk->suffix, "ENTER")) {
                sendEntry();
            }
            else if (sameas(dpk->suffix, "EXIT")) {
                sendExit();
            }
            else if (sameas(dpk->suffix, "GENSET")) {
                sendGeneral();
            }
            else if (sameas(dpk->suffix, "GETMSG")) {
                sendMessages();
            }
            else {
                writeLog(FW_NAME, FW_VERSION, "%s: FTRIV_read(): Invalid read request! dpknam->suffix: %s", __FILE__, dpk->suffix);
                rejectreq();
            }
        }
        else {
            rejectreq();
        }
    }
    else {
        rejectreq();
    }
    rstmbk();
#endif
}

#ifdef GCWINNT
/* Handle the remember request. */
VOID remember_request(UINT length,CHAR *value)
#else
/* Process the client forget request. */
static void clientForget(USHORT length, char *value)
#endif
{
#ifdef GCWINNT
     struct flddef okmsgFDA[] = {  /* client field layout for okmsg */
          { CVTFLD_SHORT, 1,      fldoff(okmsg,ok),   NULL },
          { CVTFLD_CHAR,  TXTLEN, fldoff(okmsg,text), NULL },
          { CVTFLD_END,   0,      0,                  NULL }
     };
     struct okmsg *reply=(struct okmsg *)rsptmp;  /* client response */
#else
    Reply *reply;  /* client response */
    struct flddef fields[] = {  /* fields table */
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 256, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
    };
#endif

#ifdef GCWINNT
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
#else
    reply = (Reply *)rsptmp;
    memset(reply, 0, sizeof(Reply));
    b2ccvt(value, length + 1);
    stzcpy(input, "FORGET ", 256);
    stzcat(input, value, 256);
    parsin();
    reply->ok = forgetUser() ? ON : 0;
    if (!reply->ok) {
        stzcpy(reply->text, (char *)ptrblok(prfbuffers, clingo), sizeof(reply->text));
        stp4cs(reply->text);
    }
    c2bcvt(reply->text, sizeof(reply->text));
    rsp2write(1, sizeof(Reply), rsptmp, fields);
#endif
}

#ifdef GCWINNT
/* Handle the ignore request. */
VOID ignore_request(UINT length,CHAR *value)
#else
/* Process the client remember request. */
static void clientRemember(USHORT length, char *value)
#endif
{
#ifdef GCWINNT
     struct flddef okmsgFDA[] = {  /* client field layout for okmsg */
          { CVTFLD_SHORT, 1,      fldoff(okmsg,ok),   NULL },
          { CVTFLD_CHAR,  TXTLEN, fldoff(okmsg,text), NULL },
          { CVTFLD_END,   0,      0,                  NULL }
     };
     struct okmsg *reply=(struct okmsg *)rsptmp;  /* client response */
#else
    Reply *reply;  /* client response */
    struct flddef fields[] = {  /* fields table */
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 256, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
    };
#endif

#ifdef GCWINNT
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
#else
    reply = (Reply *)rsptmp;
    memset(reply, 0, sizeof(Reply));
    b2ccvt(value, length + 1);
    stzcpy(input, "REMEMBER ", 256);
    stzcat(input, value, 256);
    parsin();
    reply->ok = rememberUser() ? ON : 0;
    if (!reply->ok) {
        stzcpy(reply->text, (char *)ptrblok(prfbuffers, clingo), sizeof(reply->text));
        stp4cs(reply->text);
    }
    c2bcvt(reply->text, sizeof(reply->text));
    rsp2write(1, sizeof(Reply), rsptmp, fields);
#endif
}

#ifdef GCWINNT
/* Handle the notice request. */
VOID notice_request(UINT length,CHAR *value)
#else
/* Process the client ignore request. */
static void clientIgnore(USHORT length, char *value)
#endif
{
#ifdef GCWINNT
     struct flddef okmsgFDA[] = {  /* client field layout for okmsg */
          { CVTFLD_SHORT, 1,      fldoff(okmsg,ok),   NULL },
          { CVTFLD_CHAR,  TXTLEN, fldoff(okmsg,text), NULL },
          { CVTFLD_END,   0,      0,                  NULL }
     };
     struct okmsg *reply=(struct okmsg *)rsptmp;  /* client response */
#else
    Reply *reply;  /* client response */
    struct flddef fields[] = {  /* fields table */
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 256, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
    };
#endif

#ifdef GCWINNT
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
#else
    reply = (Reply *)rsptmp;
    memset(reply, 0, sizeof(Reply));
    b2ccvt(value, length + 1);
    stzcpy(input, "IGNORE ", 256);
    stzcat(input, value, 256);
    parsin();
    reply->ok = ignoreUser() ? ON : 0;
    if (!reply->ok) {
        stzcpy(reply->text, (char *)ptrblok(prfbuffers, clingo), sizeof(reply->text));
        stp4cs(reply->text);
    }
    c2bcvt(reply->text, sizeof(reply->text));
    rsp2write(1, sizeof(Reply), rsptmp, fields);
#endif
}

#ifdef GCWINNT
/* Set the messages. */
VOID set_messages(struct prfmsg *value)
#else
/* Process the client notice request. */
static void clientNotice(USHORT length, char *value)
#endif
{
#ifdef GCWINNT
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
#else
    Reply *reply;  /* client response */
    struct flddef fields[] = {  /* fields table */
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 256, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
    };

    reply = (Reply *)rsptmp;
    memset(reply, 0, sizeof(Reply));
    b2ccvt(value, length + 1);
    stzcpy(input, "NOTICE ", 256);
    stzcat(input, value, 256);
    parsin();
    reply->ok = noticeUser() ? ON : 0;
    if (!reply->ok) {
        stzcpy(reply->text, (char *)ptrblok(prfbuffers, clingo), sizeof(reply->text));
        stp4cs(reply->text);
    }
    c2bcvt(reply->text, sizeof(reply->text));
    rsp2write(1, sizeof(Reply), rsptmp, fields);
#endif
}

#ifdef GCWINNT
/* Handle the profile request. */
VOID profile_request(CHAR *value)
#else
/* Set the messages. */
static void setMessages(char *value)
#endif
{
#ifdef GCWINNT
     struct flddef sysmsgFDA[] = {  /* client field layout for sysmsg */
          { CVTFLD_SHORT, 1,      fldoff(sysmsg,ok),   NULL },
          { CVTFLD_CHAR,  PRFLEN, fldoff(sysmsg,text), NULL },
          { CVTFLD_END,   0,      0,                   NULL }
     };
     struct sysmsg *reply=(struct sysmsg *)rsptmp;  /* client response */
     CHAR userid[UIDSIZ];  /* BBS account name */
#else
    Messages *messages;  /* player announcement settings */
#endif

#ifdef GCWINNT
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
#else
    messages = (Messages *)value;
    b2ccvt(messages->enter, PREFLEN);
    b2ccvt(messages->exit, PREFLEN);
    b2ccvt(messages->hangup, PREFLEN);
    trim(messages->enter);
    trim(messages->exit);
    trim(messages->hangup);
    prefs->setEnter(usaptr->userid, messages->enter);
    prefs->setExit(usaptr->userid, messages->exit);
    prefs->setHangup(usaptr->userid, messages->hangup);
    rsp2write(1, 0, NULL, NULL);
#endif
}

#ifdef GCWINNT
/* Handle the client write callback. */
VOID FTRIV_write(struct saunam *dpknam,USHORT length,VOID *value)
#else
/* Process the client profile request. */
static void clientProfile(char *value)
#endif
{
#ifdef GCWINNT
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
#else
    Profile *reply;  /* client response */
    char userid[UIDSIZ];  /* BBS account name */
    struct flddef fields[] = {  /* fields table */
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 512, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
    };

    reply = (Profile *)rsptmp;
    memset(reply, 0, sizeof(Profile));
    b2ccpy(userid, value, UIDSIZ);
    if (userExists(userid)) {
        if (prefs->getEnter(userid) != NULL) {
            prfmlt(GTCPREF, userid, prefs->getEnter(userid), prefs->getExit(userid),
                   prefs->getHangup(userid), prefs->getActions(userid) == 1 ? "ON" : "OFF");
            reply->ok = ON;
        }
        else {
            prfmlt(GTCNOPRF, userid, moduleName);
        }
    }
    else {
        prfmlt(GTCNOUSR, userid);
    }
    stzcpy(reply->text, (char *)ptrblok(prfbuffers, clingo), sizeof(reply->text));
    stp4cs(reply->text);
    c2bcvt(reply->text, sizeof(reply->text));
    rsp2write(1, sizeof(Profile), rsptmp, fields);
#endif
}

#ifdef GCWINNT
/* Handle the client done callback. */
VOID FTRIV_done(VOID)
#else
/* Handle the client write callback. */
void agentWrite(struct saunam *dpk, USHORT length, void *value)
{
    setmbk(mcv);
    if (stdchk(keys.scoreKey)) {
        if (game->write(dpk, length, (char *)value)) {
        }
        else if (sameas(dpk->suffix, "SNDTXT")) {
            clientTalk((char *)value);
        }
        else if (sameas(dpk->suffix, "ACT_ON")) {
            prefs->setActions(usaptr->userid, 1);
            users[usrnum]->status |= ACTIONS;
            rsp2write(1, 0, NULL, NULL);
        }
        else if (sameas(dpk->suffix, "ACT_OFF")) {
            prefs->setActions(usaptr->userid, 0);
            users[usrnum]->status &= ~ACTIONS;
            rsp2write(1, 0, NULL, NULL);
        }
        else if (sameas(dpk->suffix, "FORGET")) {
            clientForget(length, (char *)value);
        }
        else if (sameas(dpk->suffix, "REMEMBER")) {
            clientRemember(length, (char *)value);
        }
        else if (sameas(dpk->suffix, "IGNORE")) {
            clientIgnore(length, (char *)value);
        }
        else if (sameas(dpk->suffix, "NOTICE")) {
            clientNotice(length, (char *)value);
        }
        else if (sameas(dpk->suffix, "SETMSG")) {
            setMessages((char *)value);
        }
        else if (sameas(dpk->suffix, "SYS_PROF")) {
            clientProfile((char *)value);
        }
        else {
            writeLog(FW_NAME, FW_VERSION, "%s: FTRIV_write(): Invalid write request! dpknam->suffix: %s", __FILE__, dpk->suffix);
            rejectreq();
        }
    }
    else {
        rejectreq();
    }
    rstmbk();
}

/* Handle the client done callback. */
void agentDone()
#endif
{
}

#ifdef GCWINNT
/* Handle the client abort callback. */
VOID FTRIV_abort(VOID)
#else
/* Handle the client abort callback. */
void agentAbort()
#endif
{
}

#ifdef GCWINNT
/* Reload the trivia configuration. */
extern "C" VOID EXPORT reload__fw_ftriv(VOID)
#else
/* Calls for other modules --------------------------------------------------------------------- */
/* Reload the trivia configuration. */
void EXPORT RELOAD__FW_FTRIV()
#endif
{
#ifdef GCWINNT
     setmbk(msgbank);
     keys.read();
     options.read();
     galfree(standings);
     standings=(struct ftscore *)alczer(options.maxhgh/2*(2*sizeof(struct ftscore)));
     rstmbk();
#else
    setmbk(mcv);
    keys.load();
    config.load();
    free(scoreTable);
    scoreTable = (Score *)alczer(config.topPlayers / 2 * (2 * sizeof(Score)));
    rstmbk();
#endif
}

#ifdef GCWINNT
/* Handle the FORGET teleconference callback. */
extern "C" VOID EXPORT FW_ftriv_forget(INT unum,INT other)
#else
/* Handle the FORGET teleconference callback. */
void EXPORT FW_FTRIV_FORGET(int chan, int other)
#endif
{
#ifdef GCWINNT
     players[unum]->forget(other);
#else
    users[chan]->forget(other);
#endif
}

#ifdef GCWINNT
/* Handle the REMEMBER teleconference callback. */
extern "C" VOID EXPORT FW_ftriv_remember(INT unum,INT other)
#else
/* Handle the REMEMBER teleconference callback. */
void EXPORT FW_FTRIV_REMEMBER(int chan, int other)
#endif
{
#ifdef GCWINNT
     players[unum]->remember(other);
#else
    users[chan]->remember(other);
#endif
}

#ifdef GCWINNT
/* Handle the FORGOTTEN teleconference callback. */
extern "C" INT EXPORT FW_ftriv_forgotten(INT unum,INT other)
#else
/* Handle the FORGOTTEN teleconference callback. */
int EXPORT FW_FTRIV_FORGOTTEN(int chan, int other)
#endif
{
#ifdef GCWINNT
     return(players[unum]->bits[other]&GTCFORGOT);
#else
    return users[chan]->flags[other] & FORGOTTEN;
#endif
}

#ifdef GCWINNT
/* Handle the IGNORE teleconference callback. */
extern "C" VOID EXPORT FW_ftriv_ignore(INT unum,INT other)
#else
/* Handle the IGNORE teleconference callback. */
void EXPORT FW_FTRIV_IGNORE(int chan, int other)
#endif
{
#ifdef GCWINNT
     players[unum]->ignore(other);
#else
    users[chan]->ignore(other);
#endif
}

#ifdef GCWINNT
/* Handle the NOTICE teleconference callback. */
extern "C" VOID EXPORT FW_ftriv_notice(INT unum,INT other)
#else
/* Handle the NOTICE teleconference callback. */
void EXPORT FW_FTRIV_NOTICE(int chan, int other)
#endif
{
#ifdef GCWINNT
     players[unum]->notice(other);
#else
    users[chan]->notice(other);
#endif
}

#ifdef GCWINNT
/* Handle the IGNORED teleconference callback. */
extern "C" INT EXPORT FW_ftriv_ignored(INT unum,INT other)
#else
/* Handle the IGNORED teleconference callback. */
int EXPORT FW_FTRIV_IGNORED(int chan, int other)
#endif
{
#ifdef GCWINNT
     return(players[unum]->bits[other]&GTCIGNORE);
#else
    return users[chan]->flags[other] & IGNORED;
#endif
}

#ifdef GCWINNT
/* Advance the game clock and pending round events. */
VOID tick(VOID)
#else
/* Start --------------------------------------------------------------------------------------- */
/* Advance the round timer and check for scheduled hints. */
void gameTick()
#endif
{
#ifdef GCWINNT
     game->tick();
#else
    game->tick();
#endif
}

#ifdef GCWINNT
/* Finish setup after the host loads the other modules. */
VOID delayed_init(VOID)
#else
/* Finish setup after the host loads the other modules. */
static void delayedInit()
#endif
{
#ifdef GCWINNT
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
#else
    USHORT rc;

    setmbk(mcv);
    if (!acode->check(keys.activation)) {
        FW_MSG_SEND_MAILMSG("Sysop", FW_NAME, "Invalid Activation Code", GT1ABADA, spr("%ld", 25L), "75,000");
    }
    if ((rc = DosGetModHandle("GALME", &galme)) == 0) {
        if ((rc = DosGetProcAddr(galme, "_GETFID", (PPFN)&getForumId)) != 0) {
            writeLog(FW_NAME, FW_VERSION, "%s: delayed_init(): Cannot find _GETFID! DosGetProcAddr returned %u.", __FILE__, rc);
        }
    }
    else {
        writeLog(FW_NAME, FW_VERSION, "%s: delayed_init(): DosGetModHandle returned %u.", __FILE__, rc);
    }
    game->checkCategory();
    rstmbk();
    rtkick(1, gameTick);
#endif
}

#ifdef GCWINNT
/* Register the trivia module and prepare the game services. */
extern "C" VOID EXPORT init__fw_ftriv(VOID)
#else
/* Register the trivia module and prepare the game services. */
void EXPORT INIT__FW_FTRIV()
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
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
#else
    stzcpy(moduleName, gmdnam("FW_FTRIV.MDF"), MNMSIZ);
    moduleState = register_module(&trivia);
    register_agent(&agent);
    hook_disconnect(disconnected);
    mcv = opnmsg("FW_FTRIV.MCV");
    keys.load();
    config.load();
    openLog("FW_LOG.LOG", FW_AUTHOR);
    users = (GTCInfo **)alczer(nterms * sizeof(GTCInfo *));
    for (i = 0; i < nterms; i++) {
        users[i] = new GTCInfo;
    }
    out = new FW_Out(users, "FW_FTRIV");
    out->setSuffix("ttymsg");
    prefs = new FW_TPref("FW_FTUSR.DAT");
    acode = new FW_ACode;
    game = new FW_FTGam(users, out, prefs);
    if (!acode->check(keys.activation)) {
        shocst("FW: Trivia: Bad Activation Code!", "Invalid Activation Code! Read Sysop Email!");
    }
    scoreTable = (Score *)alczer(config.topPlayers / 2 * (2 * sizeof(Score)));
    rtkick(1, delayedInit);
#endif
}

#ifdef GCWINNT
/* Enumerate players visible to the caller. */
INT visible_players(VOID)
#else
/* The talker ---------------------------------------------------------------------------------- */
/* Count the connected players in the room. */
int countUsers()
#endif
{
#ifdef GCWINNT
     INT n=0;
     INT i;
#else
    int count = 0, i;  /* number of entries */
#endif

#ifdef GCWINNT
     for (i=0 ; i < nterms ; i++) {
          if ((players[i]->status&GTCACTIVE) && !(usroff(i)->flags&INVISB)) {
               n++;
          }
     }
     return(n);
#else
    for (i = 0; i < nterms; i++) {
        if ((users[i]->status & ONLINE) && !(usroff(i)->flags & INVISB)) {
            count++;
        }
    }
    return count;
#endif
}

#ifdef GCWINNT
/* List participants hidden from ordinary users. */
VOID list_invisible(VOID)
#else
/* An invisible user is not among the users counted. */
/* List hidden players in the room. */
void whosHereInvisible()
#endif
{
#ifdef GCWINNT
     INT count;  /* number of entries */
     INT i;
     INT n;
#else
    int total, i, shown;  /* player count and entries displayed */
#endif

#ifdef GCWINNT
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
#else
    total = countUsers() + 1;
    if (total == 1) {
        prfmlt(GTCBSELF);
    }
    else if (total == 2) {
        for (i = 0; i < nterms; i++) {
            if ((users[i]->status & ONLINE) && i != usrnum && !(usroff(i)->flags & INVISB)) {
                prfmlt(GTCONEU, uacoff(i)->userid);
                break;
            }
        }
    }
    else if (total > 2) {
        shown = 0;
        for (i = 0; i < nterms; i++) {
            if ((users[i]->status & ONLINE) && i != usrnum && !(usroff(i)->flags & INVISB)) {
                if (shown == total - 2) {
                    prfmlt(GTCTWOU, uacoff(i)->userid);
                }
                else if (shown == total - 3) {
                    pmlt("\x1b[1;37m%s ", uacoff(i)->userid);
                }
                else {
                    pmlt("\x1b[1;37m%s\x1b[0;37m,\x1b[1;37m ", uacoff(i)->userid);
                }
                shown++;
            }
        }
    }
#endif
}

#ifdef GCWINNT
/* List participants visible to the caller. */
VOID list_visible(VOID)
#else
/* List visible players in the room. */
void whosHereVisible()
#endif
{
#ifdef GCWINNT
     INT count;  /* number of entries */
     INT i;
     INT n;
#else
    int total, i, shown;  /* player count and entries displayed */
#endif

#ifdef GCWINNT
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
#else
    total = countUsers();
    if (total == 1) {
        prfmlt(GTCBSELF);
    }
    else if (total == 2) {
        for (i = 0; i < nterms; i++) {
            if ((users[i]->status & ONLINE) && i != usrnum && !(usroff(i)->flags & INVISB)) {
                prfmlt(GTCONEU, uacoff(i)->userid);
                break;
            }
        }
    }
    else if (total > 2) {
        shown = 0;
        for (i = 0; i < nterms; i++) {
            if ((users[i]->status & ONLINE) && i != usrnum && !(usroff(i)->flags & INVISB)) {
                if (shown == total - 2) {
                    prfmlt(GTCTWOU, uacoff(i)->userid);
                }
                else if (shown == total - 3) {
                    pmlt("\x1b[1;37m%s ", uacoff(i)->userid);
                }
                else {
                    pmlt("\x1b[1;37m%s\x1b[0;37m,\x1b[1;37m ", uacoff(i)->userid);
                }
                shown++;
            }
        }
    }
#endif
}

#ifdef GCWINNT
/* List the players. */
VOID list_players(VOID)
#else
/* List the players in the room. */
void whosHere()
#endif
{
#ifdef GCWINNT
     if (usrptr->flags&INVISB) {
          list_invisible();
     }
     else {
          list_visible();
     }
#else
    if (usrptr->flags & INVISB) {
        whosHereInvisible();
    }
    else {
        whosHereVisible();
    }
#endif
}

#ifdef GCWINNT
/* Redisplay the active player prompt. */
VOID prompt_player(VOID)
#else
/* Restore the player after returning to the game. */
void reenter()
#endif
{
#ifdef GCWINNT
     usrptr->substt=1;
     btuxnf(usrnum,0,19);
     pmlt(options.prompt);
     players[usrnum]->status|=GTCACTIVE;
#else
    usrptr->substt = FTENTRY;
    btuxnf(usrnum, 0, 19);
    pmlt(config.prompt);
    users[usrnum]->status |= ONLINE;
#endif
}

#ifdef GCWINNT
/* List the actions. */
INT list_actions(VOID)
#else
/* The next lines of the action word list, three words in a line. */
/* List the actions. */
int listActions()
#endif
{
#ifdef GCWINNT
     INT n=0;
     INT done=0;  /* completion flag */
     CHAR *action;  /* action word */
     CHAR name[3][ACTLEN];  /* display name */
#else
    char *word;  /* current input word */
    int n = 0, done = 0;
    char words[3][24];  /* words text */
#endif

#ifdef GCWINNT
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
#else
    if (btuoba(usrnum) >= outbsz - 2 * sizeof(words)) {
        setmbk(mcv);
        while (n < 3) {
            if ((word = FW_ACT_NEXT_LIST()) != NULL) {
                if (haskey(FW_ACT_GET_ACCESS_KEY(word))) {
                    stzcpy(words[n], word, sizeof(words[0]));
#endif
                    n++;
#ifdef GCWINNT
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
#else
                }
            }
            else {
                memset(words[n], 0, sizeof(words[0]));
                n++;
                done = 1;
            }
        }
        prfmlt(GTCLSTEL, words[0], words[1], words[2]);
        if (done) {
            goto listed;
        }
    }
    btuinj(usrnum, CYCLE);
    return -1;
listed:
    reenter();
    return 0;
#endif
}

#ifdef GCWINNT
/* Display the stored player preferences. */
VOID view_preferences(VOID)
#else
/* Display the selected player profile. */
void viewProfile()
#endif
{
#ifdef GCWINNT
     INT i;
     CHAR name[INPSIZ];  /* display name */
#else
    int i;
    char userid[256];  /* BBS account name */
#endif

#ifdef GCWINNT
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
#else
    memset(userid, 0, sizeof(userid));
    for (i = 2; i < margc; i++) {
        stzcat(userid, margv[i], sizeof(userid));
        stzcat(userid, " ", sizeof(userid));
    }
    trim(userid);
    if (userExists(userid)) {
        if (prefs->getEnter(userid) != NULL) {
            prfmlt(GTCPREF, userid, prefs->getEnter(userid), prefs->getExit(userid),
                   prefs->getHangup(userid), prefs->getActions(userid) == 1 ? "ON" : "OFF");
        }
        else {
            prfmlt(GTCNOPRF, userid, moduleName);
        }
    }
    else {
        prfmlt(GTCNOUSR, userid);
    }
#endif
}

#ifdef GCWINNT
/* Send a private message to a player. */
VOID whisper(INT arg)
#else
/* "/user text": only that user sees it. */
/* Send a private message to a player. */
void whisper(int where)
#endif
{
#ifdef GCWINNT
     INT who;  /* player identification text */
     CHAR text[INPSIZ];  /* message text */
#else
    int other;  /* other participant */
    char text[256];  /* message text */
#endif

#ifdef GCWINNT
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
#else
    if (usrptr->flags & INVISB) {
        prfmlt(GTCINWSP);
    }
    else {
        switch (other = findUser(&where)) {
        case NONAME:
        case EVERYONE:
            break;
        case NOBODY:
            prfmlt(GTCNONE);
            break;
        case SEVERAL:
            prfmlt(GTCMANY, margv[0]);
            break;
        default:
            if (where < margc) {
                memset(text, 0, sizeof(text));
                while (where < margc) {
                    stzcat(text, margv[where++], sizeof(text));
                    stzcat(text, " ", sizeof(text));
                }
                prfmlt(GTCFROM2, usaptr->userid, text);
                out->packetTo(other);
                pmlt(config.prompt);
                out->textTo(other);
                prfmlt(GTCMSG2, uacoff(other)->userid);
            }
            break;
        }
    }
#endif
}

#ifdef GCWINNT
/* Address output to a single recipient. */
VOID direct(VOID)
#else
/* ">user text": to that user, but everyone sees it. */
/* Address output to a single recipient. */
void direct()
#endif
{
#ifdef GCWINNT
     INT who;  /* player identification text */
     INT arg=0;  /* command argument */
     CHAR text[INPSIZ];  /* message text */
#else
    int other, where = 0;  /* recipient and input cursor */
    char text[256];  /* message text */
#endif

#ifdef GCWINNT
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
#else
    if (usrptr->flags & INVISB) {
        prfmlt(GTCINDRT);
    }
    else {
        switch (other = findUser(&where)) {
        case NONAME:
        case EVERYONE:
            break;
        case NOBODY:
            prfmlt(GTCNONE);
            break;
        case SEVERAL:
            prfmlt(GTCMANY, margv[0]);
            break;
        default:
            if (where < margc) {
                memset(text, 0, sizeof(text));
                while (where < margc) {
                    stzcat(text, margv[where++], sizeof(text));
                    stzcat(text, " ", sizeof(text));
                }
                prfmlt(GTCFROM3, usaptr->userid, text);
                out->packetTo(other);
                pmlt(config.prompt);
                out->textTo(other);
                prfmlt(GTCFROM4, usaptr->userid, uacoff(other)->userid, text);
                out->packetBut(other);
                pmlt(config.prompt);
                out->textBut(other);
                prfmlt(GTCMSG3, uacoff(other)->userid);
            }
            break;
        }
    }
#endif
}

#ifdef GCWINNT
/* Expand and deliver an action word. */
VOID do_action(CHAR *action,INT arg)
#else
/* An action word, alone, with a user, or with "all", and maybe text of the user's own. */
/* Expand and deliver an action word. */
void doAction(char *action, int where)
#endif
{
#ifdef GCWINNT
     INT start;  /* starting position */
     INT n;
     INT who;  /* player identification text */
     CHAR *s;
     CHAR text[INPSIZ];  /* message text */
#else
    int start, other;  /* first word and recipient */
    char *text;  /* message text */
    char words[256];  /* words text */
#endif

#ifdef GCWINNT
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
#else
    if (usrptr->flags & INVISB) {
        prfmlt(GTCINACT);
    }
    else {
        start = where;
        switch (other = findUser(&where)) {
        case NOBODY:
            where--;
            memset(words, 0, sizeof(words));
            while (where < margc) {
                stzcat(words, margv[where++], sizeof(words));
                stzcat(words, " ", sizeof(words));
            }
            trim(words);
            text = FW_ACT_GET_ACTION(action, 0);
            if (*text != '\0') {
                if (words[0] != '\0') {
                    pmlt("%s %s\n", text, words);
                }
                else {
                    pmlt("%s\n", text);
                }
                out->packetAction(FW_ACT_GET_ACCESS_KEY(action));
                pmlt(config.prompt);
                out->textAction(FW_ACT_GET_ACCESS_KEY(action));
            }
            text = FW_ACT_GET_ACTION(action, 1);
            if (*text != '\0') {
                if (words[0] != '\0') {
                    pmlt("%s %s\n", text, words);
                }
                else {
                    pmlt("%s\n", text);
                }
            }
            break;
        case SEVERAL:
            prfmlt(GTCMANY, margv[start]);
            break;
        case EVERYONE:
            othusn = other;
            text = FW_ACT_GET_ACTION(action, 5);
            if (*text != '\0') {
                memset(words, 0, sizeof(words));
                where++;
                while (where < margc) {
                    stzcat(words, margv[where++], sizeof(words));
                    stzcat(words, " ", sizeof(words));
                }
                trim(words);
                if (words[0] != '\0') {
                    pmlt("%s \x1b[36m<-> \x1b[37m%s\n", text, words);
                }
                else {
                    pmlt("%s\n", text);
                }
                out->packetAction(FW_ACT_GET_ACCESS_KEY(action));
                pmlt(config.prompt);
                out->textAction(FW_ACT_GET_ACCESS_KEY(action));
            }
            othusn = other;
            text = FW_ACT_GET_ACTION(action, 6);
            if (*text != '\0') {
                pmlt("%s\n", text);
            }
            break;
        case NONAME:
            text = FW_ACT_GET_ACTION(action, 0);
            if (*text != '\0') {
                pmlt("%s\n", text);
                out->packetAction(FW_ACT_GET_ACCESS_KEY(action));
                pmlt(config.prompt);
                out->textAction(FW_ACT_GET_ACCESS_KEY(action));
            }
            text = FW_ACT_GET_ACTION(action, 1);
            if (*text != '\0') {
                pmlt("%s\n", text);
            }
            break;
        default:
            if (where < margc && sameto(margv[where], "SECRETLY")) {
                start = where + 1;
            }
            else {
                start = where;
            }
            memset(words, 0, sizeof(words));
            while (start < margc) {
                stzcat(words, margv[start++], sizeof(words));
                stzcat(words, " ", sizeof(words));
            }
            othusn = other;
            text = FW_ACT_GET_ACTION(action, 2);
            if (where < margc) {
                if (!sameto(margv[where], "SECRETLY")) {
                    if (*text != '\0') {
                        if (words[0] != '\0') {
                            pmlt("%s \x1b[36m<-> \x1b[37m%s\n", text, words);
                        }
                        else {
                            pmlt("%s\n", text);
                        }
                        out->packetButAction(othusn, FW_ACT_GET_ACCESS_KEY(action));
                        pmlt(config.prompt);
                        out->textButAction(othusn, FW_ACT_GET_ACCESS_KEY(action));
#endif
                    }
#ifdef GCWINNT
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
#else
                }
            }
            else if (*text != '\0') {
                if (words[0] != '\0') {
                    pmlt("%s \x1b[36m<-> \x1b[37m%s\n", text, words);
                }
                else {
                    pmlt("%s\n", text);
                }
                out->packetButAction(othusn, FW_ACT_GET_ACCESS_KEY(action));
                pmlt(config.prompt);
                out->textButAction(othusn, FW_ACT_GET_ACCESS_KEY(action));
            }
            othusn = other;
            text = FW_ACT_GET_ACTION(action, 3);
            if (*text != '\0') {
                if (words[0] != '\0') {
                    pmlt("%s \x1b[36m<-> \x1b[37m%s\n", text, words);
                }
                else {
                    pmlt("%s\n", text);
                }
                if (where < margc && sameto(margv[where], "SECRETLY")) {
#endif
                    prfmlt(GTCSEC);
#ifdef GCWINNT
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
#else
                }
                out->packetToAction(othusn, FW_ACT_GET_ACCESS_KEY(action));
                pmlt(config.prompt);
                out->textToAction(othusn, FW_ACT_GET_ACCESS_KEY(action));
            }
            othusn = other;
            text = FW_ACT_GET_ACTION(action, 4);
            if (*text != '\0') {
                pmlt("%s\n", text);
                if (where < margc && sameto(margv[where], "SECRETLY")) {
#endif
                    prfmlt(GTCSEC);
#ifdef GCWINNT
               }
          }
          break;
     }
#else
                }
            }
            break;
        }
    }
#endif
}

#ifdef GCWINNT
/* Begin a paged list. */
VOID start_list(VOID)
#else
/* Begin a paged list. */
void startList()
#endif
{
#ifdef GCWINNT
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
#else
    if (!FW_ACT_SET_LIST()) {
        prfmlt(GTCNLIST);
        out->textSelf();
    }
    else {
        users[usrnum]->status &= ~ONLINE;
        rstrxf();
        prfmlt(GTCLIST);
        out->textSelf();
        usrptr->substt = LISTING;
        btuinj(usrnum, CYCLE);
    }
#endif
}

#ifdef GCWINNT
/* Prepare a terminal at logon. */
GBOOL ftrivlon(VOID)
#else
/* Initialize the terminal at signon. */
GBOOL logonUser()
#endif
{
#ifdef GCWINNT
     return(game->logon());
#else
    return game->logon();
#endif
}

#ifdef GCWINNT
/* Route the player message to the room. */
INT talk(VOID)
#else
/* What the user typed goes to the others; 1 if the user was thrown off for the language in it. */
/* Route the player message to the room. */
int talk()
#endif
{
#ifdef GCWINNT
     INT gone=0;  /* departure indicator */
#else
    int off = 0;  /* buffer offset */
#endif

#ifdef GCWINNT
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
#else
    if (haskey(keys.talkKey)) {
        if (config.profanityCheck) {
            if (usrptr->pfnacc > 12) {
                if (!(usrptr->flags & INVISB)) {
                    prfmlt(GTCABUSE, usaptr->userid);
                    out->packetOthers();
                    pmlt(config.prompt);
                    out->textOthers();
                }
                users[usrnum]->status &= ~ONLINE;
                shocst("FW Trivia: Abusive Language", "%s: %s was disconnected!", FW_NAME, uacoff(usrnum)->userid);
                byenow(GTCBLANG);
                off = 1;
            }
            else if (pfnlvl >= 2 && usrptr->pfnacc > 7) {
                prfmlt(GTCRNCH);
            }
            else if (pfnlvl > 2) {
                prfmlt(GTCPFNWD);
            }
        }
        if (*margv[0] == '/') {
            margv[0] = margv[0] + 1;
            whisper(0);
        }
        else if (*margv[0] == '>') {
            margv[0] = margv[0] + 1;
            direct();
        }
        else {
            rstrin();
            prfmlt(GTCFROM1, usaptr->userid, input);
            out->packetOthersHearing();
            pmlt(config.prompt);
            out->textOthersHearing();
            prfmlt(GTCMSG1);
        }
    }
    else {
        prfmlt(GTCNOTLK);
    }
    return off;
#endif
}

#ifdef GCWINNT
/* Detach the player from the game. */
VOID leave(VOID)
#else
/* Detach the player from the game. */
void leave()
#endif
{
#ifdef GCWINNT
     players[usrnum]->status&=~GTCACTIVE;
     if (!(usrptr->flags&INVISB)) {
          pmlt("%s\n",prefs->get_exit(usaptr->userid));
          out->say_others_cs();
          pmlt(options.prompt);
          out->say_others();
     }
     rstrxf();
     game->exit();
#else
    users[usrnum]->status &= ~ONLINE;
    if (!(usrptr->flags & INVISB)) {
        pmlt("%s\n", prefs->getExit(usaptr->userid));
        out->packetOthersHearing();
        pmlt(config.prompt);
        out->textOthersHearing();
    }
    rstrxf();
    game->leave();
#endif
}

#ifdef GCWINNT
/* Dispatch terminal input to the game. */
GBOOL ftrivinp(VOID)
#else
/* Dispatch a line of terminal input. */
GBOOL mainInput()
#endif
{
#ifdef GCWINNT
     INT arg;  /* command argument */
     CHAR *action;  /* action word */
#else
    char *action;  /* action word */
    int where;  /* input word position */
#endif

#ifdef GCWINNT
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
#else
    setmbk(mcv);
    if (usrptr->flags & ABOIP) {
        switch (usrptr->substt) {
        case 0:
        case FTENTRY:
            break;
        case GTCEDITP:
        case GTCAEDIT:
            prfmlt(usrptr->substt);
            break;
        case LISTING:
            reenter();
            outmlt(usrnum);
            return 1;
        default:
            if (!game->begin()) {
                writeLog(FW_NAME, FW_VERSION, "FW_GTC: main(): Unexpected substate (case 1)! usrptr->substt: %d", usrptr->substt);
                users[usrnum]->status &= ~ONLINE;
                rstrxf();
                return 0;
            }
            break;
        }
    }
    else if (usrptr->flags & INJOIP) {
        switch (usrptr->substt) {
        case 0:
        case FTENTRY:
        case LISTING:
            break;
        case GTCEDITP:
        case GTCAEDIT:
            prfmlt(usrptr->substt);
            break;
        default:
            if (!game->chatting()) {
                writeLog(FW_NAME, FW_VERSION, "FW_GTC: main(): Unexpected substate (case 2)! usrptr->substt: %d", usrptr->substt);
                users[usrnum]->status &= ~ONLINE;
                rstrxf();
                return 0;
            }
            break;
        }
    }
    else if (margc == 0) {
        switch (usrptr->substt) {
        case 0:
            break;
        case FTENTRY:
            game->showScore(usaptr->userid);
            whosHere();
            prfmlt(FTLNHLP);
            break;
        case GTCEDITP:
            prfmlt(GTCEDIT, prefs->getEnter(usaptr->userid), prefs->getExit(usaptr->userid),
                   prefs->getHangup(usaptr->userid),
                   prefs->getActions(usaptr->userid) == 1 ? "ON" : "OFF");
            prfmlt(GTCEDITP);
            break;
        case GTCAEDIT:
            prfmlt(usrptr->substt);
            break;
        case GTCENEDP:
        case GTCEXEDP:
        case GTCHUEDP:
            prfmlt(GTCEDLNA);
            prfmlt(usrptr->substt = GTCEDITP);
            usrptr->flags &= ~NOINJO;
            usrptr->flags &= ~NOGLOB;
            btumil(usrnum, 0);
            break;
        case LISTING:
            reenter();
            outmlt(usrnum);
            return 1;
        default:
            if (!game->noInput()) {
                writeLog(FW_NAME, FW_VERSION, "%s: main(): Unexpected substate (case 3)! usrptr->substt: %d", __FILE__, usrptr->substt);
                users[usrnum]->status &= ~ONLINE;
                rstrxf();
                return 0;
            }
            break;
        }
    }
    else {
        switch (usrptr->substt) {
        case 0:
            if (haskey(keys.entryKey)) {
                if (!acode->check(keys.activation)) {
                    if (FW_QSERV_GET_NUM_QUESTIONS() == 25L) {
                        prfmlt(GTCDEMO1, moduleName, spr("%ld", 25L), "75,000");
#endif
                    }
                    else {
#ifdef GCWINNT
                         prfmlt(GTCAEDER);
                         prfmlt(GTCAEDIT);
#else
                        prfmlt(GTCNOAC1, moduleName);
#endif
                    }
#ifdef GCWINNT
               }
               else {
#else
                    out->textSelf();
                }
                if (prefs->getEnter(usaptr->userid) == NULL) {
                    prefs->setEnter(usaptr->userid, spr("%s has just entered %s", usaptr->userid, moduleName));
                    prefs->setExit(usaptr->userid, spr("%s has just left %s", usaptr->userid, moduleName));
                    prefs->setHangup(usaptr->userid, spr("%s has just vanished from %s", usaptr->userid, moduleName));
                    prefs->setActions(usaptr->userid, 0);
                }
                users[usrnum]->status |= ONLINE;
                users[usrnum]->room = 0L;
                if (prefs->getActions(usaptr->userid)) {
                    users[usrnum]->status |= ACTIONS;
                }
                usrptr->substt = FTENTRY;
                if (!(usrptr->flags & INVISB)) {
                    pmlt("%s\n", prefs->getEnter(usaptr->userid));
                    out->packetOthersHearing();
                    pmlt(config.prompt);
                    out->textOthersHearing();
                }
                if (keys.creditRate != -1) {
                    usrptr->crdrat = keys.creditRate;
                }
                btuxnf(usrnum, 0, 19);
                prfmlt(GTCENTRS, usaptr->userid, moduleName);
                whosHere();
                btupmt(usrnum, 0);
                game->enter();
            }
            else {
                prfmlt(FT1NOACC, moduleName);
                outmlt(usrnum);
                clrmlt();
                return 0;
            }
            break;
        case FTENTRY:
            if (!haskey(keys.entryKey)) {
                prfmlt(FT1LSTAC, moduleName);
                out->textSelf();
                leave();
                return 0;
            }
            if (!game->play()) {
                if (margc == 1) {
                    if (sameas(margv[0], "X") || sameas(margv[0], "EXIT")) {
                        leave();
                        return 0;
                    }
                    if (sameas(margv[0], "EDIT") || sameas(margv[0], "/E")) {
                        if (haskey(keys.editKey)) {
                            if (acode->check(keys.activation)) {
                                users[usrnum]->status &= ~ONLINE;
                                users[usrnum]->status |= EDITING;
                                if (!(usrptr->flags & INVISB)) {
                                    prfmlt(GTCEDITG, usaptr->userid, usaptr->sex == 'M' ? "his" : "her", moduleName);
                                    pmlt(config.prompt);
                                    out->textOthersHearing();
                                }
                                prfmlt(GTCEDIT, prefs->getEnter(usaptr->userid), prefs->getExit(usaptr->userid),
                                       prefs->getHangup(usaptr->userid),
                                       prefs->getActions(usaptr->userid) == 1 ? "ON" : "OFF");
                                prfmlt(usrptr->substt = GTCEDITP);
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
                    if (sameas(margv[0], "FORGET")) {
                        forgetUser();
                        break;
                    }
                    if (sameas(margv[0], "REMEMBER")) {
                        rememberUser();
                        break;
                    }
                    if (sameas(margv[0], "IGNORE")) {
                        ignoreUser();
                        break;
                    }
                    if (sameas(margv[0], "NOTICE")) {
                        noticeUser();
                        break;
                    }
                    if (sameas(margv[0], "SYS")) {
                        if (haskey(keys.sysopKey)) {
                            if (acode->check(keys.activation)) {
                                if (margc > 2 && sameas(margv[1], "VIEW")) {
                                    viewProfile();
                                    break;
                                }
                            }
                            else {
                                prfmlt(FT1NOSRG);
                            }
                        }
                    }
                    else if (sameas(margv[0], "ACTION") || sameas(margv[0], "/A")) {
                        if (sameas(margv[1], "ON")) {
                            prefs->setActions(usaptr->userid, 1);
                            users[usrnum]->status |= ACTIONS;
                            prfmlt(GTCAON);
                        }
                        else if (sameas(margv[1], "OFF")) {
                            prefs->setActions(usaptr->userid, 0);
                            users[usrnum]->status &= ~ACTIONS;
                            prfmlt(GTCAOFF);
                        }
                        else if (sameas(margv[1], "LIST")) {
                            startList();
                        }
                        else {
                            prfmlt(GTCACTHP);
                        }
                        break;
                    }
                }
                if (haskey(keys.talkKey) && (users[usrnum]->status & ACTIONS)) {
                    if ((action = FW_ACT_ACTION_EXISTS(&where)) != NULL) {
                        doAction(action, where);
                        break;
                    }
                }
                if (!(usrptr->flags & INVISB)) {
                    if (talk()) {
                        break;
                    }
                }
                else {
                    prfmlt(GTCINVIS);
                }
            }
            break;
        case GTCEDITP:
            if (margc == 1 && strlen(margv[0]) == 1) {
                switch (toupper(margv[0][0])) {
                case 'X':
                    users[usrnum]->status |= ONLINE;
                    users[usrnum]->status &= ~EDITING;
                    usrptr->substt = FTENTRY;
                    if (!(usrptr->flags & INVISB)) {
                        prfmlt(GTCEDITB, usaptr->userid, usaptr->sex == 'M' ? "his" : "her", moduleName);
                        pmlt(config.prompt);
                        out->textOthersHearing();
                    }
                    prfmlt(GTCEDITR, moduleName);
                    whosHere();
                    break;
                case '1':
                    prfmlt(usrptr->substt = GTCENEDP);
                    prfmlt(GTCEDLN);
                    usrptr->flags |= NOINJO;
                    usrptr->flags |= NOGLOB;
                    btumil(usrnum, 78);
                    break;
                case '2':
                    prfmlt(usrptr->substt = GTCEXEDP);
                    prfmlt(GTCEDLN);
                    usrptr->flags |= NOINJO;
                    usrptr->flags |= NOGLOB;
                    btumil(usrnum, 78);
                    break;
                case '3':
                    prfmlt(usrptr->substt = GTCHUEDP);
                    prfmlt(GTCEDLN);
                    usrptr->flags |= NOINJO;
                    usrptr->flags |= NOGLOB;
                    btumil(usrnum, 78);
                    break;
                case '4':
                    prfmlt(usrptr->substt = GTCAEDIT);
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
                if (sameas(margv[0], "X")) {
                    prfmlt(usrptr->substt = GTCEDITP);
                }
                else if (sameas(margv[0], "YES") || sameas(margv[0], "Y")) {
                    prefs->setActions(usaptr->userid, 1);
                    users[usrnum]->status |= ACTIONS;
                    prfmlt(usrptr->substt = GTCEDITP);
                }
                else if (sameas(margv[0], "NO") || sameas(margv[0], "N")) {
                    prefs->setActions(usaptr->userid, 0);
                    users[usrnum]->status &= ~ACTIONS;
                    prfmlt(usrptr->substt = GTCEDITP);
                }
                else {
#endif
                    prfmlt(GTCAEDER);
                    prfmlt(GTCAEDIT);
#ifdef GCWINNT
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
#else
                }
            }
            else {
                prfmlt(GTCAEDER);
                prfmlt(GTCAEDIT);
            }
            break;
        case GTCENEDP:
            if (margc == 1 && sameas(margv[0], "X")) {
                prfmlt(GTCEDLNA);
            }
            else {
                rstrin();
                prefs->setEnter(usaptr->userid, input);
            }
            prfmlt(usrptr->substt = GTCEDITP);
            usrptr->flags &= ~NOINJO;
            usrptr->flags &= ~NOGLOB;
            btumil(usrnum, 0);
            break;
        case GTCEXEDP:
            if (margc == 1 && sameas(margv[0], "X")) {
                prfmlt(GTCEDLNA);
            }
            else {
                rstrin();
                prefs->setExit(usaptr->userid, input);
            }
            prfmlt(usrptr->substt = GTCEDITP);
            usrptr->flags &= ~NOINJO;
            usrptr->flags &= ~NOGLOB;
            btumil(usrnum, 0);
            break;
        case GTCHUEDP:
            if (margc == 1 && sameas(margv[0], "X")) {
                prfmlt(GTCEDLNA);
            }
            else {
                rstrin();
                prefs->setHangup(usaptr->userid, input);
            }
            prfmlt(usrptr->substt = GTCEDITP);
            usrptr->flags &= ~NOINJO;
            usrptr->flags &= ~NOGLOB;
            btumil(usrnum, 0);
            break;
        case LISTING:
            break;
        default:
            if (!game->reply()) {
                writeLog(FW_NAME, FW_VERSION, "%s: main(): Unexpected substate! (case 4) usrptr->substt: %d", __FILE__, usrptr->substt);
                users[usrnum]->status &= ~ONLINE;
                rstrxf();
                return 0;
            }
            break;
        }
    }
    if (usrptr->substt == FTENTRY && usrptr->state == moduleState) {
        pmlt(config.prompt);
    }
    outmlt(usrnum);
    clrmlt();
    return 1;
#endif
}

#ifdef GCWINNT
/* Process input injected by the host. */
GBOOL ftrivinj(VOID)
#else
/* Handle an injected event. */
GBOOL injected()
#endif
{
#ifdef GCWINNT
     return(game->inject());
#else
    return game->injected();
#endif
}

#ifdef GCWINNT
/* Dispatch a host status event to the game. */
VOID ftrivsts(VOID)
#else
/* Dispatch the host status event. */
void statusInput()
#endif
{
#ifdef GCWINNT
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
#else
    setmbk(mcv);
    if (status == CYCLE) {
        switch (usrptr->substt) {
        case LISTING:
            if (listActions() == -1) {
                /* more to come */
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
#endif
}

#ifdef GCWINNT
/* Clean up the terminal after carrier loss. */
VOID ftrivhup(VOID)
#else
/* Clean up after a dropped connection. */
void hangupUser()
#endif
{
#ifdef GCWINNT
     INT i;
     GTCInfo *info;  /* terminal information */
#else
    int i;
#endif

#ifdef GCWINNT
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
#else
    setmbk(mcv);
    if (users[usrnum]->status & ONLINE) {
        if (!(usrptr->flags & INVISB)) {
            pmlt("%s\n", prefs->getHangup(usaptr->userid));
            out->packetOthersHearing();
            pmlt(config.prompt);
            out->textOthersHearing();
        }
    }
    for (i = 0; i < nterms; i++) {
        users[i]->remember(usrnum);
        users[i]->notice(usrnum);
    }
    users[usrnum]->clear();
    game->hangup();
    rstmbk();
#endif
}

#ifdef GCWINNT
/* Release player state at logoff. */
SHORT ftrivlof(VOID)
#else
/* Clean up the session at signoff. */
GBOOL logoffUser()
#endif
{
#ifdef GCWINNT
     GTCInfo *info=players[usrnum];  /* terminal information */

     memset(info->bits,0,nterms);
     info->status=0;
     info->channel=0;
     return(game->signoff());
#else
    users[usrnum]->clear();
    return game->logoff();
#endif
}

#ifdef GCWINNT
/* Perform midnight maintenance. */
VOID ftrivmcu(VOID)
#else
/* Release game resources. */
void cleanup()
#endif
{
#ifdef GCWINNT
     game->midnight();
#else
    game->cleanup();
#endif
}

#ifdef GCWINNT
/* Remove stored data for a deleted account. */
VOID ftrivdla(CHAR *userid)
#else
/* Delete the account. */
void deleteAccount(char *userid)
#endif
{
#ifdef GCWINNT
     prefs->drop(userid);
     game->drop(userid);
#else
    prefs->erase(userid);
    game->deleteUser(userid);
#endif
}

#ifdef GCWINNT
/* Release the trivia services at shutdown. */
VOID ftrivfin(VOID)
#else
/* Complete the pending operation. */
void finish()
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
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
#else
    if (mcv != NULL) {
        clsmsg(mcv);
        mcv = NULL;
    }
    if (game != NULL) {
        delete game;
        game = NULL;
    }
    if (acode != NULL) {
        delete acode;
        acode = NULL;
    }
    if (prefs != NULL) {
        delete prefs;
        prefs = NULL;
    }
    if (out != NULL) {
        delete out;
        out = NULL;
    }
    if (users != NULL) {
        for (i = 0; i < nterms; i++) {
            delete users[i];
        }
        free(users);
        users = NULL;
    }
    closeLog();
#endif
}
