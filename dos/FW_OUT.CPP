/* FW_OUT.CPP: sends the prf buffer to the users in the game.  text...() goes to every terminal through
 * outmlt(), packet...() to the client/server users. */
#include "fw.h"

static struct flddef packetFields[] = {  /* client field layout for packet */
    { CVTFLD_SHORT, 1, 0, NULL },
    { CVTFLD_CHAR, 512, 2, NULL },
    { CVTFLD_END, 0, 0, NULL }
};
static struct saunam address;  /* record address */

/* Remove trailing white space. */
static char *trimEnd(char *text)
{
    int i;

    i = strlen(text) - 1;
    while (isspace(text[i]) && i > 0) {
        text[i] = '\0';
        i--;
    }
    return text;
}

/* Return the address used for the client data. */
struct saunam *FW_Out::addressOf(char *userid)
{
    stzcpy(address.sysid, msysid, SIDSIZ);
    stzcpy(address.usrid, userid, UIDSIZ);
    stzcpy(address.appid, appid, AIDSIZ);
    address.flags = '\0';
    stzcpy(address.suffix, suffix, SFXSIZ);
    return &address;
}

/* Attach the output handler to the channel state. */
FW_Out::FW_Out(GTCInfo **who)
{
    users = who;
    memset(appid, 0, sizeof(appid));
    memset(suffix, 0, sizeof(suffix));
}

/* Attach the output handler to the channel state. */
FW_Out::FW_Out(GTCInfo **who, char *application)
{
    users = who;
    stzcpy(appid, application, sizeof(appid));
    stzcpy(suffix, "ttymsg", sizeof(suffix));
}

/* Select the client key suffix. */
void FW_Out::setSuffix(char *name)
{
    stzcpy(suffix, name, sizeof(suffix));
}

/* Deliver the prepared output. */
int FW_Out::send(int chan)
{
    int sent;  /* delivery status */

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
}

/* Send formatted text to the entire room. */
void FW_Out::textAll()
{
    int i;

    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE
                && users[usrnum]->room == users[i]->room) {
            outmlt(i);
        }
    }
    clrmlt();
}

/* Send a client packet to the entire room. */
void FW_Out::packetAll()
{
    int i;

    for (i = 0; i < nterms; i++) {
        if (usroff(i)->flags & ISGCSU) {
            if (users[i]->status & ONLINE
                    && users[usrnum]->room == users[i]->room) {
                send(i);
            }
        }
    }
}

/* Send formatted text to players who can hear the sender. */
void FW_Out::textHearing()
{
    int i;

    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE
                && users[usrnum]->room == users[i]->room
                && !(users[i]->flags[usrnum] & FORGOTTEN)) {
            outmlt(i);
        }
    }
    clrmlt();
}

/* Send a client packet to players who can hear the sender. */
void FW_Out::packetHearing()
{
    int i;

    for (i = 0; i < nterms; i++) {
        if (usroff(i)->flags & ISGCSU) {
            if (users[i]->status & ONLINE
                    && users[usrnum]->room == users[i]->room
                    && !(users[i]->flags[usrnum] & FORGOTTEN)) {
                send(i);
            }
        }
    }
}

/* Send formatted text to the other participants. */
void FW_Out::textOthers()
{
    int i;

    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE
                && users[usrnum]->room == users[i]->room
                && i != usrnum) {
            outmlt(i);
        }
    }
    clrmlt();
}

/* Send a client packet to the other participants. */
void FW_Out::packetOthers()
{
    int i;

    for (i = 0; i < nterms; i++) {
        if (usroff(i)->flags & ISGCSU) {
            if (users[i]->status & ONLINE
                    && users[usrnum]->room == users[i]->room
                    && i != usrnum) {
                send(i);
            }
        }
    }
}

/* Send formatted text to the other participants. */
void FW_Out::textOthersHearing()
{
    int i;

    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE
                && users[usrnum]->room == users[i]->room
                && i != usrnum
                && !(users[i]->flags[usrnum] & FORGOTTEN)) {
            outmlt(i);
        }
    }
    clrmlt();
}

/* Send a client packet to the other participants. */
void FW_Out::packetOthersHearing()
{
    int i;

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
}

/* Send formatted text to players with the required key. */
void FW_Out::textKey(char *key)
{
    int i;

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
}

/* Send a client packet to players with the required key. */
void FW_Out::packetKey(char *key)
{
    int i;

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
}

/* Send formatted text to the selected recipients as an action. */
void FW_Out::textAction(char *key)
{
    int i;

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
}

/* Send a client packet to the selected recipients as an action. */
void FW_Out::packetAction(char *key)
{
    int i;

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
}

/* Send formatted text to all but the excluded player. */
void FW_Out::textBut(int chan)
{
    int i;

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
}

/* Send a client packet to all but the excluded player. */
void FW_Out::packetBut(int chan)
{
    int i;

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
}

/* Send formatted text to all but the excluded player with an access check. */
void FW_Out::textButKey(int chan, char *key)
{
    int i;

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
}

/* Send a client packet to all but the excluded player with an access check. */
void FW_Out::packetButKey(int chan, char *key)
{
    int i;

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
}

/* Send formatted text to all but the excluded player as an action. */
void FW_Out::textButAction(int chan, char *key)
{
    int i;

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
}

/* Send a client packet to all but the excluded player as an action. */
void FW_Out::packetButAction(int chan, char *key)
{
    int i;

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
}

/* Send formatted text to one player. */
void FW_Out::textTo(int chan)
{
    if (!(users[chan]->flags[usrnum] & FORGOTTEN)
            && users[usrnum]->room == users[chan]->room) {
        outmlt(chan);
    }
    clrmlt();
}

/* Send a client packet to one player. */
void FW_Out::packetTo(int chan)
{
    if (usroff(chan)->flags & ISGCSU) {
        if (!(users[chan]->flags[usrnum] & FORGOTTEN)
                && users[usrnum]->room == users[chan]->room) {
            send(chan);
        }
    }
}

/* Send formatted text to one player with an access check. */
void FW_Out::textToKey(int chan, char *key)
{
    if (!(users[chan]->flags[usrnum] & FORGOTTEN)
            && users[usrnum]->room == users[chan]->room
            && uhskey(uacoff(chan)->userid, key)) {
        outmlt(chan);
    }
    clrmlt();
}

/* Send a client packet to one player with an access check. */
void FW_Out::packetToKey(int chan, char *key)
{
    if (usroff(chan)->flags & ISGCSU) {
        if (!(users[chan]->flags[usrnum] & FORGOTTEN)
                && users[usrnum]->room == users[chan]->room
                && uhskey(uacoff(chan)->userid, key)) {
            send(chan);
        }
    }
}

/* Send formatted text to one player as an action. */
void FW_Out::textToAction(int chan, char *key)
{
    if (!(users[chan]->flags[usrnum] & FORGOTTEN)
            && users[usrnum]->room == users[chan]->room
            && !(users[chan]->flags[usrnum] & IGNORED)
            && uhskey(uacoff(chan)->userid, key)) {
        outmlt(chan);
    }
    clrmlt();
}

/* Send a client packet to one player as an action. */
void FW_Out::packetToAction(int chan, char *key)
{
    if (usroff(chan)->flags & ISGCSU) {
        if (!(users[chan]->flags[usrnum] & FORGOTTEN)
                && users[usrnum]->room == users[chan]->room
                && !(users[chan]->flags[usrnum] & IGNORED)
                && uhskey(uacoff(chan)->userid, key)) {
            send(chan);
        }
    }
}

/* Send formatted text to the sender. */
void FW_Out::textSelf()
{
    outmlt(usrnum);
    clrmlt();
}

/* Send a client packet to the sender. */
void FW_Out::packetSelf()
{
    send(usrnum);
}

/* Require no additional cleanup on destruction. */
FW_Out::~FW_Out() { }
