#ifdef GCWINNT
/* FW_OUT.CPP: output to the players of a teleconference channel. */
#include "gcomm.h"
#include "majorbbs.h"
#include "gcspsrv.h"
#include "cvtapi.h"
#include "FW_OUT.H"
#else
/* FW_OUT.CPP: sends the prf buffer to the users in the game.  text...() goes to every terminal through
 * outmlt(), packet...() to the client/server users. */
#include "fw.h"
#endif

#ifdef GCWINNT
static struct flddef ttymsgFDA[] = {
     { CVTFLD_SHORT, 1,      fldoff(ttymsg,spare), NULL },
     { CVTFLD_CHAR,  TTYSIZ, fldoff(ttymsg,text),  NULL },
     { CVTFLD_END,   0,      0,                    NULL }
#else
static struct flddef packetFields[] = {
    { CVTFLD_SHORT, 1, 0, NULL },
    { CVTFLD_CHAR, 512, 2, NULL },
    { CVTFLD_END, 0, 0, NULL }
#endif
};
#ifndef GCWINNT
static struct saunam address;
#endif

#ifdef GCWINNT
static CHAR *trim(CHAR *s)
#else
static char *trimEnd(char *text)
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
     i=strlen(s)-1;
     while (isspace(s[i]) && i > 0) {
          s[i--]='\0';
     }
     return(s);
#else
    i = strlen(text) - 1;
    while (isspace(text[i]) && i > 0) {
        text[i] = '\0';
        i--;
    }
    return text;
#endif
}

#ifdef GCWINNT
struct saunam *FW_Out::make_dpk(const CHAR *userid)
#else
struct saunam *FW_Out::addressOf(char *userid)
#endif
{
#ifdef GCWINNT
     static struct saunam dpk;

     stzcpy(dpk.sysid,msysid,SIDSIZ);
     stzcpy(dpk.usrid,userid,UIDSIZ);
     stzcpy(dpk.appid,appid,AIDSIZ);
     dpk.flags=0;
     stzcpy(dpk.suffix,suffix,SFXSIZ);
     return(&dpk);
#else
    stzcpy(address.sysid, msysid, SIDSIZ);
    stzcpy(address.usrid, userid, UIDSIZ);
    stzcpy(address.appid, appid, AIDSIZ);
    address.flags = '\0';
    stzcpy(address.suffix, suffix, SFXSIZ);
    return &address;
#endif
}

#ifdef GCWINNT
FW_Out::FW_Out(GTCInfo **info)
#else
FW_Out::FW_Out(GTCInfo **who)
#endif
{
#ifdef GCWINNT
     users=info;
     memset(appid,0,sizeof(appid));
     memset(suffix,0,sizeof(suffix));
#else
    users = who;
    memset(appid, 0, sizeof(appid));
    memset(suffix, 0, sizeof(suffix));
#endif
}

#ifdef GCWINNT
FW_Out::FW_Out(GTCInfo **info,const CHAR *app)
#else
FW_Out::FW_Out(GTCInfo **who, char *application)
#endif
{
#ifdef GCWINNT
     users=info;
     stzcpy(appid,app,sizeof(appid));
     stzcpy(suffix,"ttymsg",sizeof(suffix));
#else
    users = who;
    stzcpy(appid, application, sizeof(appid));
    stzcpy(suffix, "ttymsg", sizeof(suffix));
#endif
}

#ifdef GCWINNT
VOID FW_Out::set_suffix(const CHAR *sfx)
#else
void FW_Out::setSuffix(char *name)
#endif
{
#ifdef GCWINNT
     stzcpy(suffix,sfx,sizeof(suffix));
#else
    stzcpy(suffix, name, sizeof(suffix));
#endif
}

#ifdef GCWINNT
GBOOL FW_Out::send_cs(INT unum)
#else
int FW_Out::send(int chan)
#endif
{
#ifdef GCWINNT
     GBOOL sent=FALSE;
#else
    int sent;
#endif

#ifdef GCWINNT
     if (qroom(unum,3)) {
          sent=TRUE;
          memset(&msg,0,sizeof(msg));
          stzcpy(msg.text,(CHAR *)ptrblok(prfbuffers,clingo),sizeof(msg.text));
          stp4cs(trim(msg.text));
          c2bcvt(msg.text,sizeof(msg.text));
          senddpk(unum,appid,3,make_dpk(uacoff(unum)->userid),sizeof(msg),&msg,ttymsgFDA);
     }
     return(sent);
#else
    sent = 0;
    if (qroom(chan, 3)) {
        sent = 1;
        memset(&packet, 0, sizeof(packet));
        stzcpy(packet.text, (char *)ptrblok(prfbuffers, clingo), sizeof(packet.text));
        stp4cs(trimEnd(packet.text));
        c2bcvt(packet.text, sizeof(packet.text));
        senddpk(chan, appid, 3, addressOf(uacoff(chan)->userid), sizeof(packet), &packet, packetFields);
    }
    return sent;
#endif
}

#ifdef GCWINNT
VOID FW_Out::tell_room()
#else
void FW_Out::textAll()
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel) {
               outmlt(i);
          }
     }
     clrmlt();
#else
    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE
                && users[usrnum]->room == users[i]->room) {
            outmlt(i);
        }
    }
    clrmlt();
#endif
}

#ifdef GCWINNT
VOID FW_Out::tell_room_cs()
#else
void FW_Out::packetAll()
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
     for (i=0 ; i < nterms ; i++) {
          if ((usroff(i)->flags&ISGCSU)
             && (users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel) {
               send_cs(i);
          }
     }
#else
    for (i = 0; i < nterms; i++) {
        if (usroff(i)->flags & ISGCSU) {
            if (users[i]->status & ONLINE
                    && users[usrnum]->room == users[i]->room) {
                send(i);
            }
        }
    }
#endif
}

#ifdef GCWINNT
VOID FW_Out::say_room()
#else
void FW_Out::textHearing()
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && !(users[i]->bits[usrnum]&GTCFORGOT)) {
               outmlt(i);
          }
     }
     clrmlt();
#else
    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE
                && users[usrnum]->room == users[i]->room
                && !(users[i]->flags[usrnum] & FORGOTTEN)) {
            outmlt(i);
        }
    }
    clrmlt();
#endif
}

#ifdef GCWINNT
VOID FW_Out::say_room_cs()
#else
void FW_Out::packetHearing()
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
     for (i=0 ; i < nterms ; i++) {
          if ((usroff(i)->flags&ISGCSU)
             && (users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && !(users[i]->bits[usrnum]&GTCFORGOT)) {
               send_cs(i);
          }
     }
#else
    for (i = 0; i < nterms; i++) {
        if (usroff(i)->flags & ISGCSU) {
            if (users[i]->status & ONLINE
                    && users[usrnum]->room == users[i]->room
                    && !(users[i]->flags[usrnum] & FORGOTTEN)) {
                send(i);
            }
        }
    }
#endif
}

#ifdef GCWINNT
VOID FW_Out::tell_others()
#else
void FW_Out::textOthers()
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum) {
               outmlt(i);
          }
     }
     clrmlt();
#else
    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE
                && users[usrnum]->room == users[i]->room
                && i != usrnum) {
            outmlt(i);
        }
    }
    clrmlt();
#endif
}

#ifdef GCWINNT
VOID FW_Out::tell_others_cs()
#else
void FW_Out::packetOthers()
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
     for (i=0 ; i < nterms ; i++) {
          if ((usroff(i)->flags&ISGCSU)
             && (users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum) {
               send_cs(i);
          }
     }
#else
    for (i = 0; i < nterms; i++) {
        if (usroff(i)->flags & ISGCSU) {
            if (users[i]->status & ONLINE
                    && users[usrnum]->room == users[i]->room
                    && i != usrnum) {
                send(i);
            }
        }
    }
#endif
}

#ifdef GCWINNT
VOID FW_Out::say_others()
#else
void FW_Out::textOthersHearing()
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
     for (i=0 ; i < nterms ; i++) {
          if ((users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum
             && !(users[i]->bits[usrnum]&GTCFORGOT)) {
               outmlt(i);
          }
     }
     clrmlt();
#else
    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE
                && users[usrnum]->room == users[i]->room
                && i != usrnum
                && !(users[i]->flags[usrnum] & FORGOTTEN)) {
            outmlt(i);
        }
    }
    clrmlt();
#endif
}

#ifdef GCWINNT
VOID FW_Out::say_others_cs()
#else
void FW_Out::packetOthersHearing()
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
     for (i=0 ; i < nterms ; i++) {
          if ((usroff(i)->flags&ISGCSU)
             && (users[i]->status&GTCACTIVE)
             && users[usrnum]->channel == users[i]->channel
             && i != usrnum
             && !(users[i]->bits[usrnum]&GTCFORGOT)) {
               send_cs(i);
          }
     }
#else
    for (i = 0; i < nterms; i++) {
        if (usroff(i)->flags & ISGCSU) {
            if (users[i]->status & ONLINE
                    && users[usrnum]->room == users[i]->room
                    && i != usrnum
                    && !(users[i]->flags[usrnum] & FORGOTTEN)) {
                send(i);
            }
        }
    }
#endif
}

#ifdef GCWINNT
VOID FW_Out::say_key(CHAR *key)
#else
void FW_Out::textKey(char *key)
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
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
#else
    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE
                && users[usrnum]->room == users[i]->room
                && i != usrnum
                && !(users[i]->flags[usrnum] & FORGOTTEN)
                && uhskey(uacoff(i)->userid, key)) {
            outmlt(i);
        }
    }
    clrmlt();
#endif
}

#ifdef GCWINNT
VOID FW_Out::say_key_cs(CHAR *key)
#else
void FW_Out::packetKey(char *key)
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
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
#else
    for (i = 0; i < nterms; i++) {
        if (usroff(i)->flags & ISGCSU) {
            if (users[i]->status & ONLINE
                    && users[usrnum]->room == users[i]->room
                    && i != usrnum
                    && !(users[i]->flags[usrnum] & FORGOTTEN)
                    && uhskey(uacoff(i)->userid, key)) {
                send(i);
            }
        }
    }
#endif
}

#ifdef GCWINNT
VOID FW_Out::act_key(CHAR *key)
#else
void FW_Out::textAction(char *key)
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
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
#else
    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE
                && users[usrnum]->room == users[i]->room
                && i != usrnum
                && !(users[i]->flags[usrnum] & IGNORED)
                && !(users[i]->flags[usrnum] & FORGOTTEN)
                && uhskey(uacoff(i)->userid, key)) {
            outmlt(i);
        }
    }
    clrmlt();
#endif
}

#ifdef GCWINNT
VOID FW_Out::act_key_cs(CHAR *key)
#else
void FW_Out::packetAction(char *key)
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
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
#else
    for (i = 0; i < nterms; i++) {
        if (usroff(i)->flags & ISGCSU) {
            if (users[i]->status & ONLINE
                    && users[usrnum]->room == users[i]->room
                    && i != usrnum
                    && !(users[i]->flags[usrnum] & IGNORED)
                    && !(users[i]->flags[usrnum] & FORGOTTEN)
                    && uhskey(uacoff(i)->userid, key)) {
                send(i);
            }
        }
    }
#endif
}

#ifdef GCWINNT
VOID FW_Out::say_except(INT unum)
#else
void FW_Out::textBut(int chan)
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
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
#else
    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE
                && users[usrnum]->room == users[i]->room
                && i != usrnum
                && i != chan
                && !(users[i]->flags[usrnum] & FORGOTTEN)) {
            outmlt(i);
        }
    }
    clrmlt();
#endif
}

#ifdef GCWINNT
VOID FW_Out::say_except_cs(INT unum)
#else
void FW_Out::packetBut(int chan)
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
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
#else
    for (i = 0; i < nterms; i++) {
        if (usroff(i)->flags & ISGCSU) {
            if (users[i]->status & ONLINE
                    && users[usrnum]->room == users[i]->room
                    && i != usrnum
                    && i != chan
                    && !(users[i]->flags[usrnum] & FORGOTTEN)) {
                send(i);
            }
        }
    }
#endif
}

#ifdef GCWINNT
VOID FW_Out::say_except_key(INT unum,CHAR *key)
#else
void FW_Out::textButKey(int chan, char *key)
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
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
#else
    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE
                && users[usrnum]->room == users[i]->room
                && i != usrnum
                && i != chan
                && !(users[i]->flags[usrnum] & FORGOTTEN)
                && uhskey(uacoff(i)->userid, key)) {
            outmlt(i);
        }
    }
    clrmlt();
#endif
}

#ifdef GCWINNT
VOID FW_Out::say_except_key_cs(INT unum,CHAR *key)
#else
void FW_Out::packetButKey(int chan, char *key)
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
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
#else
    for (i = 0; i < nterms; i++) {
        if (usroff(i)->flags & ISGCSU) {
            if (users[i]->status & ONLINE
                    && users[usrnum]->room == users[i]->room
                    && i != usrnum
                    && i != chan
                    && !(users[i]->flags[usrnum] & FORGOTTEN)
                    && uhskey(uacoff(i)->userid, key)) {
                send(i);
            }
        }
    }
#endif
}

#ifdef GCWINNT
VOID FW_Out::act_except(INT unum,CHAR *key)
#else
void FW_Out::textButAction(int chan, char *key)
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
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
#else
    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE
                && users[usrnum]->room == users[i]->room
                && i != usrnum
                && i != chan
                && !(users[i]->flags[usrnum] & FORGOTTEN)
                && !(users[i]->flags[usrnum] & IGNORED)
                && uhskey(uacoff(i)->userid, key)) {
            outmlt(i);
        }
    }
    clrmlt();
#endif
}

#ifdef GCWINNT
VOID FW_Out::act_except_cs(INT unum,CHAR *key)
#else
void FW_Out::packetButAction(int chan, char *key)
#endif
{
#ifdef GCWINNT
     INT i;
#else
    int i;
#endif

#ifdef GCWINNT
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
#else
    for (i = 0; i < nterms; i++) {
        if (usroff(i)->flags & ISGCSU) {
            if (users[i]->status & ONLINE
                    && users[usrnum]->room == users[i]->room
                    && i != usrnum
                    && i != chan
                    && !(users[i]->flags[usrnum] & FORGOTTEN)
                    && !(users[i]->flags[usrnum] & IGNORED)
                    && uhskey(uacoff(i)->userid, key)) {
                send(i);
            }
        }
    }
#endif
}

#ifdef GCWINNT
VOID FW_Out::say_user(INT unum)
#else
void FW_Out::textTo(int chan)
#endif
{
#ifdef GCWINNT
     if (!(users[unum]->bits[usrnum]&GTCFORGOT)
        && users[usrnum]->channel == users[unum]->channel) {
          outmlt(unum);
     }
     clrmlt();
#else
    if (!(users[chan]->flags[usrnum] & FORGOTTEN)
            && users[usrnum]->room == users[chan]->room) {
        outmlt(chan);
    }
    clrmlt();
#endif
}

#ifdef GCWINNT
VOID FW_Out::say_user_cs(INT unum)
#else
void FW_Out::packetTo(int chan)
#endif
{
#ifdef GCWINNT
     if ((usroff(unum)->flags&ISGCSU)
        && !(users[unum]->bits[usrnum]&GTCFORGOT)
        && users[usrnum]->channel == users[unum]->channel) {
          send_cs(unum);
     }
#else
    if (usroff(chan)->flags & ISGCSU) {
        if (!(users[chan]->flags[usrnum] & FORGOTTEN)
                && users[usrnum]->room == users[chan]->room) {
            send(chan);
        }
    }
#endif
}

#ifdef GCWINNT
VOID FW_Out::say_user_key(INT unum,CHAR *key)
#else
void FW_Out::textToKey(int chan, char *key)
#endif
{
#ifdef GCWINNT
     if (!(users[unum]->bits[usrnum]&GTCFORGOT)
        && users[usrnum]->channel == users[unum]->channel
        && uhskey(uacoff(unum)->userid,key)) {
          outmlt(unum);
     }
     clrmlt();
#else
    if (!(users[chan]->flags[usrnum] & FORGOTTEN)
            && users[usrnum]->room == users[chan]->room
            && uhskey(uacoff(chan)->userid, key)) {
        outmlt(chan);
    }
    clrmlt();
#endif
}

#ifdef GCWINNT
VOID FW_Out::say_user_key_cs(INT unum,CHAR *key)
#else
void FW_Out::packetToKey(int chan, char *key)
#endif
{
#ifdef GCWINNT
     if ((usroff(unum)->flags&ISGCSU)
        && !(users[unum]->bits[usrnum]&GTCFORGOT)
        && users[usrnum]->channel == users[unum]->channel
        && uhskey(uacoff(unum)->userid,key)) {
          send_cs(unum);
     }
#else
    if (usroff(chan)->flags & ISGCSU) {
        if (!(users[chan]->flags[usrnum] & FORGOTTEN)
                && users[usrnum]->room == users[chan]->room
                && uhskey(uacoff(chan)->userid, key)) {
            send(chan);
        }
    }
#endif
}

#ifdef GCWINNT
VOID FW_Out::act_user(INT unum,CHAR *key)
#else
void FW_Out::textToAction(int chan, char *key)
#endif
{
#ifdef GCWINNT
     if (!(users[unum]->bits[usrnum]&GTCFORGOT)
        && users[usrnum]->channel == users[unum]->channel
        && !(users[unum]->bits[usrnum]&GTCIGNORE)
        && uhskey(uacoff(unum)->userid,key)) {
          outmlt(unum);
     }
     clrmlt();
#else
    if (!(users[chan]->flags[usrnum] & FORGOTTEN)
            && users[usrnum]->room == users[chan]->room
            && !(users[chan]->flags[usrnum] & IGNORED)
            && uhskey(uacoff(chan)->userid, key)) {
        outmlt(chan);
    }
    clrmlt();
#endif
}

#ifdef GCWINNT
VOID FW_Out::act_user_cs(INT unum,CHAR *key)
#else
void FW_Out::packetToAction(int chan, char *key)
#endif
{
#ifdef GCWINNT
     if ((usroff(unum)->flags&ISGCSU)
        && !(users[unum]->bits[usrnum]&GTCFORGOT)
        && users[usrnum]->channel == users[unum]->channel
        && !(users[unum]->bits[usrnum]&GTCIGNORE)
        && uhskey(uacoff(unum)->userid,key)) {
          send_cs(unum);
     }
#else
    if (usroff(chan)->flags & ISGCSU) {
        if (!(users[chan]->flags[usrnum] & FORGOTTEN)
                && users[usrnum]->room == users[chan]->room
                && !(users[chan]->flags[usrnum] & IGNORED)
                && uhskey(uacoff(chan)->userid, key)) {
            send(chan);
        }
    }
#endif
}

#ifdef GCWINNT
VOID FW_Out::tell_self()
#else
void FW_Out::textSelf()
#endif
{
#ifdef GCWINNT
     outmlt(usrnum);
     clrmlt();
#else
    outmlt(usrnum);
    clrmlt();
#endif
}

#ifdef GCWINNT
VOID FW_Out::tell_self_cs()
#else
void FW_Out::packetSelf()
#endif
{
#ifdef GCWINNT
     send_cs(usrnum);
#else
    send(usrnum);
#endif
}

#ifdef GCWINNT
FW_Out::~FW_Out()
{
}
#else
FW_Out::~FW_Out() { }
#endif
