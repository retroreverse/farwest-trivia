/* FW_OUT.CPP: output to the players of a teleconference channel. */
#include "gcomm.h"
#include "majorbbs.h"
#include "gcspsrv.h"
#include "cvtapi.h"
#include "FW_OUT.H"

static struct flddef ttymsgFDA[] = {  /* client field layout for ttymsg */
     { CVTFLD_SHORT, 1,      fldoff(ttymsg,spare), NULL },
     { CVTFLD_CHAR,  TTYSIZ, fldoff(ttymsg,text),  NULL },
     { CVTFLD_END,   0,      0,                    NULL }
};

/* Strip surrounding white space. */
static CHAR *trim(CHAR *s)
{
     INT i;

     i=strlen(s)-1;
     while (isspace(s[i]) && i > 0) {
          s[i--]='\0';
     }
     return(s);
}

/* Build a database key from the user ID and suffix. */
struct saunam *FW_Out::make_dpk(const CHAR *userid)
{
     static struct saunam dpk;  /* client data key */

     stzcpy(dpk.sysid,msysid,SIDSIZ);
     stzcpy(dpk.usrid,userid,UIDSIZ);
     stzcpy(dpk.appid,appid,AIDSIZ);
     dpk.flags=0;
     stzcpy(dpk.suffix,suffix,SFXSIZ);
     return(&dpk);
}

/* Attach the output handler to the channel state. */
FW_Out::FW_Out(GTCInfo **info)
{
     users=info;
     memset(appid,0,sizeof(appid));
     memset(suffix,0,sizeof(suffix));
}

/* Attach the output handler to the channel state. */
FW_Out::FW_Out(GTCInfo **info,const CHAR *app)
{
     users=info;
     stzcpy(appid,app,sizeof(appid));
     stzcpy(suffix,"ttymsg",sizeof(suffix));
}

/* Set the suffix. */
VOID FW_Out::set_suffix(const CHAR *sfx)
{
     stzcpy(suffix,sfx,sizeof(suffix));
}

/* Deliver the prepared client response. */
GBOOL FW_Out::send_cs(INT unum)
{
     GBOOL sent=FALSE;  /* delivery status */

     if (qroom(unum,3)) {
          sent=TRUE;
          memset(&msg,0,sizeof(msg));
          stzcpy(msg.text,(CHAR *)ptrblok(prfbuffers,clingo),sizeof(msg.text));
          stp4cs(trim(msg.text));
          c2bcvt(msg.text,sizeof(msg.text));
          senddpk(unum,appid,3,make_dpk(uacoff(unum)->userid),sizeof(msg),&msg,ttymsgFDA);
     }
     return(sent);
}

/* Send a message to the entire room. */
VOID FW_Out::tell_room()
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel) {
               outmlt(i);
          }
     }
     clrmlt();
}

/* Send a message to the entire room using the client protocol. */
VOID FW_Out::tell_room_cs()
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((usroff(i)->flags&ISGCSU)
             && (users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel) {
               send_cs(i);
          }
     }
}

/* Send a message to the entire room. */
VOID FW_Out::say_room()
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && !(users[i]->bits[usrnum]&GTCFORGOT)) {
               outmlt(i);
          }
     }
     clrmlt();
}

/* Send a message to the entire room using the client protocol. */
VOID FW_Out::say_room_cs()
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((usroff(i)->flags&ISGCSU)
             && (users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && !(users[i]->bits[usrnum]&GTCFORGOT)) {
               send_cs(i);
          }
     }
}

/* Send a message to the other participants. */
VOID FW_Out::tell_others()
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum) {
               outmlt(i);
          }
     }
     clrmlt();
}

/* Send a message to the other participants using the client protocol. */
VOID FW_Out::tell_others_cs()
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((usroff(i)->flags&ISGCSU)
             && (users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum) {
               send_cs(i);
          }
     }
}

/* Send a message to the other participants. */
VOID FW_Out::say_others()
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum
             && !(users[i]->bits[usrnum]&GTCFORGOT)) {
               outmlt(i);
          }
     }
     clrmlt();
}

/* Send a message to the other participants using the client protocol. */
VOID FW_Out::say_others_cs()
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((usroff(i)->flags&ISGCSU)
             && (users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum
             && !(users[i]->bits[usrnum]&GTCFORGOT)) {
               send_cs(i);
          }
     }
}

/* Send a message to players with the required key. */
VOID FW_Out::say_key(CHAR *key)
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum
             && !(users[i]->bits[usrnum]&GTCFORGOT)
             && uhskey(uacoff(i)->userid,key)) {
               outmlt(i);
          }
     }
     clrmlt();
}

/* Send a message to players with the required key using the client protocol. */
VOID FW_Out::say_key_cs(CHAR *key)
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((usroff(i)->flags&ISGCSU)
             && (users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum
             && !(users[i]->bits[usrnum]&GTCFORGOT)
             && uhskey(uacoff(i)->userid,key)) {
               send_cs(i);
          }
     }
}

/* Send an action to players with the required key. */
VOID FW_Out::act_key(CHAR *key)
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum
             && !(users[i]->bits[usrnum]&GTCIGNORE)
             && !(users[i]->bits[usrnum]&GTCFORGOT)
             && uhskey(uacoff(i)->userid,key)) {
               outmlt(i);
          }
     }
     clrmlt();
}

/* Send an action to players with the required key using the client protocol. */
VOID FW_Out::act_key_cs(CHAR *key)
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((usroff(i)->flags&ISGCSU)
             && (users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum
             && !(users[i]->bits[usrnum]&GTCIGNORE)
             && !(users[i]->bits[usrnum]&GTCFORGOT)
             && uhskey(uacoff(i)->userid,key)) {
               send_cs(i);
          }
     }
}

/* Send a message to all but the excluded player. */
VOID FW_Out::say_except(INT unum)
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum
             && i != unum
             && !(users[i]->bits[usrnum]&GTCFORGOT)) {
               outmlt(i);
          }
     }
     clrmlt();
}

/* Send a message to all but the excluded player using the client protocol. */
VOID FW_Out::say_except_cs(INT unum)
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((usroff(i)->flags&ISGCSU)
             && (users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum
             && i != unum
             && !(users[i]->bits[usrnum]&GTCFORGOT)) {
               send_cs(i);
          }
     }
}

/* Send a message to all but the excluded player with an access check. */
VOID FW_Out::say_except_key(INT unum,CHAR *key)
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum
             && i != unum
             && !(users[i]->bits[usrnum]&GTCFORGOT)
             && uhskey(uacoff(i)->userid,key)) {
               outmlt(i);
          }
     }
     clrmlt();
}

/* Send a message to all but the excluded player using the client protocol. */
VOID FW_Out::say_except_key_cs(INT unum,CHAR *key)
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((usroff(i)->flags&ISGCSU)
             && (users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum
             && i != unum
             && !(users[i]->bits[usrnum]&GTCFORGOT)
             && uhskey(uacoff(i)->userid,key)) {
               send_cs(i);
          }
     }
}

/* Send an action to all but the excluded player. */
VOID FW_Out::act_except(INT unum,CHAR *key)
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum
             && i != unum
             && !(users[i]->bits[usrnum]&GTCFORGOT)
             && !(users[i]->bits[usrnum]&GTCIGNORE)
             && uhskey(uacoff(i)->userid,key)) {
               outmlt(i);
          }
     }
     clrmlt();
}

/* Send an action to all but the excluded player using the client protocol. */
VOID FW_Out::act_except_cs(INT unum,CHAR *key)
{
     INT i;

     for (i=0 ; i < nterms ; i++) {
          if ((usroff(i)->flags&ISGCSU)
             && (users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum
             && i != unum
             && !(users[i]->bits[usrnum]&GTCFORGOT)
             && !(users[i]->bits[usrnum]&GTCIGNORE)
             && uhskey(uacoff(i)->userid,key)) {
               send_cs(i);
          }
     }
}

/* Send a message to one player. */
VOID FW_Out::say_user(INT unum)
{
     if (!(users[unum]->bits[usrnum]&GTCFORGOT)
        && users[usrnum]->channel == users[unum]->channel) {
          outmlt(unum);
     }
     clrmlt();
}

/* Send a message to one player using the client protocol. */
VOID FW_Out::say_user_cs(INT unum)
{
     if ((usroff(unum)->flags&ISGCSU)
        && !(users[unum]->bits[usrnum]&GTCFORGOT)
        && users[usrnum]->channel == users[unum]->channel) {
          send_cs(unum);
     }
}

/* Send a message to one player with an access check. */
VOID FW_Out::say_user_key(INT unum,CHAR *key)
{
     if (!(users[unum]->bits[usrnum]&GTCFORGOT)
        && users[usrnum]->channel == users[unum]->channel
        && uhskey(uacoff(unum)->userid,key)) {
          outmlt(unum);
     }
     clrmlt();
}

/* Send a message to one player using the client protocol. */
VOID FW_Out::say_user_key_cs(INT unum,CHAR *key)
{
     if ((usroff(unum)->flags&ISGCSU)
        && !(users[unum]->bits[usrnum]&GTCFORGOT)
        && users[usrnum]->channel == users[unum]->channel
        && uhskey(uacoff(unum)->userid,key)) {
          send_cs(unum);
     }
}

/* Send an action to one player. */
VOID FW_Out::act_user(INT unum,CHAR *key)
{
     if (!(users[unum]->bits[usrnum]&GTCFORGOT)
        && users[usrnum]->channel == users[unum]->channel
        && !(users[unum]->bits[usrnum]&GTCIGNORE)
        && uhskey(uacoff(unum)->userid,key)) {
          outmlt(unum);
     }
     clrmlt();
}

/* Send an action to one player using the client protocol. */
VOID FW_Out::act_user_cs(INT unum,CHAR *key)
{
     if ((usroff(unum)->flags&ISGCSU)
        && !(users[unum]->bits[usrnum]&GTCFORGOT)
        && users[usrnum]->channel == users[unum]->channel
        && !(users[unum]->bits[usrnum]&GTCIGNORE)
        && uhskey(uacoff(unum)->userid,key)) {
          send_cs(unum);
     }
}

/* Send a message to the sender. */
VOID FW_Out::tell_self()
{
     outmlt(usrnum);
     clrmlt();
}

/* Send a message to the sender using the client protocol. */
VOID FW_Out::tell_self_cs()
{
     send_cs(usrnum);
}

/* Require no additional cleanup on destruction. */
FW_Out::~FW_Out()
{
}
