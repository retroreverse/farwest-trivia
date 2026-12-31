/* FW_FTRIV.CPP: the module itself: the talker around the game, its client/server agent, and the
 * calls the Worldgroup server and other modules make. */
#include "fw.h"
#include "fwmsg.h"
#include "phapi.h"

#line 1 "\wgdev\fw_ftriv\fw_ftriv.cpp"

#define ON      -1                      /* true for the Visual Basic client */
#define LISTING 32000                   /* usrptr->substt: the action word list */

/* Results of findUser() */
#define NOBODY  -1
#define SEVERAL -2
#define EVERYONE -3
#define NONAME  -4

/* Answers to the client ----------------------------------------------------------------------- */
struct Entry { int ok; int message; char text[PREFLEN]; };
struct General { int actions, nextAllowed, payPrizes; };
struct Sent { int right; long now, score, best; int message; char text[256]; };
struct Messages { char enter[PREFLEN], exit[PREFLEN], hangup[PREFLEN]; };
struct Reply { int ok; char text[256]; };
struct Profile { int ok; char text[512]; };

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
}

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
GTCInfo **users;
FW_Out   *out;
FW_FTGam *game;
FW_TPref *prefs;
FW_ACode *acode;
HMCVFILE mcv;
Level3 keys;
Level4 config;
Score *scoreTable;
static struct agent agent = { "FW_FTRIV", agentRead, agentWrite, agentDone, agentAbort };

static void disconnected()
{
    hangupUser();
}

/* The user named by the words from *where on; the name may have more words than one. */
int findUser(int *where)
{
    int found, matches, result, i;
    char name[256];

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
}

int forgetUser()
{
    int where = 1, other, done;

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
}

int rememberUser()
{
    int done = 0, where = 1, other;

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
}

int ignoreUser()
{
    int where = 1, other, done;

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
}

int noticeUser()
{
    int where = 1, other, done;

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
}

/* Client/server requests ---------------------------------------------------------------------- */
static void sendEntry()
{
    Entry *reply;
    struct flddef fields[] = {
        { CVTFLD_SHORT, 2, 0, NULL }, { CVTFLD_CHAR, PREFLEN, 4, NULL }, { CVTFLD_END, 0, 0, NULL }
    };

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
}

static void sendExit()
{
    Entry *reply;
    struct flddef fields[] = {
        { CVTFLD_SHORT, 2, 0, NULL }, { CVTFLD_CHAR, PREFLEN, 4, NULL }, { CVTFLD_END, 0, 0, NULL }
    };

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
}

static void sendGeneral()
{
    General *reply;
    struct flddef fields[] = {
        { CVTFLD_SHORT, 3, 0, NULL }, { CVTFLD_END, 0, 0, NULL }
    };

    reply = (General *)rsptmp;
    memset(reply, 0, sizeof(General));
    if (prefs->getActions(usaptr->userid)) {
        reply->actions = ON;
    }
    reply->nextAllowed = config.nextAllowed ? ON : 0;
    reply->payPrizes = config.payPrizes ? ON : 0;
    rsp2read(NULL, sizeof(General), rsptmp, fields);
}

static void clientTalk(char *value)
{
    int where;
    char *action;
    Sent reply;
    struct flddef fields[] = {
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_LONG, 3, 2, NULL }, { CVTFLD_SHORT, 1, 14, NULL },
        { CVTFLD_CHAR, 256, 16, NULL }, { CVTFLD_END, 0, 0, NULL }
    };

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
}

static void sendMessages()
{
    Messages *reply;

    reply = (Messages *)rsptmp;
    memset(reply, 0, sizeof(Messages));
    stzcpy(reply->enter, prefs->getEnter(usaptr->userid), PREFLEN);
    stzcpy(reply->exit, prefs->getExit(usaptr->userid), PREFLEN);
    stzcpy(reply->hangup, prefs->getHangup(usaptr->userid), PREFLEN);
    c2bcvt(reply->enter, PREFLEN);
    c2bcvt(reply->exit, PREFLEN);
    c2bcvt(reply->hangup, PREFLEN);
    rsp2read(NULL, sizeof(Messages), rsptmp, NULL);
}

void agentRead(int direction, struct saunam *dpk)
{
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
}

static void clientForget(USHORT length, char *value)
{
    Reply *reply;
    struct flddef fields[] = {
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 256, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
    };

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
}

static void clientRemember(USHORT length, char *value)
{
    Reply *reply;
    struct flddef fields[] = {
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 256, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
    };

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
}

static void clientIgnore(USHORT length, char *value)
{
    Reply *reply;
    struct flddef fields[] = {
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 256, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
    };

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
}

static void clientNotice(USHORT length, char *value)
{
    Reply *reply;
    struct flddef fields[] = {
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
}

static void setMessages(char *value)
{
    Messages *messages;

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
}

static void clientProfile(char *value)
{
    Profile *reply;
    char userid[UIDSIZ];
    struct flddef fields[] = {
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
}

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

void agentDone()
{
}

void agentAbort()
{
}

/* Calls for other modules --------------------------------------------------------------------- */
void EXPORT RELOAD__FW_FTRIV()
{
    setmbk(mcv);
    keys.load();
    config.load();
    free(scoreTable);
    scoreTable = (Score *)alczer(config.topPlayers / 2 * (2 * sizeof(Score)));
    rstmbk();
}

void EXPORT FW_FTRIV_FORGET(int chan, int other)
{
    users[chan]->forget(other);
}

void EXPORT FW_FTRIV_REMEMBER(int chan, int other)
{
    users[chan]->remember(other);
}

int EXPORT FW_FTRIV_FORGOTTEN(int chan, int other)
{
    return users[chan]->flags[other] & FORGOTTEN;
}

void EXPORT FW_FTRIV_IGNORE(int chan, int other)
{
    users[chan]->ignore(other);
}

void EXPORT FW_FTRIV_NOTICE(int chan, int other)
{
    users[chan]->notice(other);
}

int EXPORT FW_FTRIV_IGNORED(int chan, int other)
{
    return users[chan]->flags[other] & IGNORED;
}

/* Start --------------------------------------------------------------------------------------- */
void gameTick()
{
    game->tick();
}

static void delayedInit()
{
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
}

void EXPORT INIT__FW_FTRIV()
{
    int i;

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
}

/* The talker ---------------------------------------------------------------------------------- */
int countUsers()
{
    int count = 0, i;

    for (i = 0; i < nterms; i++) {
        if ((users[i]->status & ONLINE) && !(usroff(i)->flags & INVISB)) {
            count++;
        }
    }
    return count;
}

/* An invisible user is not among the users counted. */
void whosHereInvisible()
{
    int total, i, shown;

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
}

void whosHereVisible()
{
    int total, i, shown;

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
}

void whosHere()
{
    if (usrptr->flags & INVISB) {
        whosHereInvisible();
    }
    else {
        whosHereVisible();
    }
}

void reenter()
{
    usrptr->substt = FTENTRY;
    btuxnf(usrnum, 0, 19);
    pmlt(config.prompt);
    users[usrnum]->status |= ONLINE;
}

/* The next lines of the action word list, three words in a line. */
int listActions()
{
    char *word;
    int n = 0, done = 0;
    char words[3][24];

    if (btuoba(usrnum) >= outbsz - 2 * sizeof(words)) {
        setmbk(mcv);
        while (n < 3) {
            if ((word = FW_ACT_NEXT_LIST()) != NULL) {
                if (haskey(FW_ACT_GET_ACCESS_KEY(word))) {
                    stzcpy(words[n], word, sizeof(words[0]));
                    n++;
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
}

void viewProfile()
{
    int i;
    char userid[256];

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
}

/* "/user text": only that user sees it. */
void whisper(int where)
{
    int other;
    char text[256];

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
}

/* ">user text": to that user, but everyone sees it. */
void direct()
{
    int other, where = 0;
    char text[256];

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
}

/* An action word, alone, with a user, or with "all", and maybe text of the user's own. */
void doAction(char *action, int where)
{
    int start, other;
    char *text;
    char words[256];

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
                    }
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
                    prfmlt(GTCSEC);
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
                    prfmlt(GTCSEC);
                }
            }
            break;
        }
    }
}

void startList()
{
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
}

GBOOL logonUser()
{
    return game->logon();
}

/* What the user typed goes to the others; 1 if the user was thrown off for the language in it. */
int talk()
{
    int off = 0;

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
}

void leave()
{
    users[usrnum]->status &= ~ONLINE;
    if (!(usrptr->flags & INVISB)) {
        pmlt("%s\n", prefs->getExit(usaptr->userid));
        out->packetOthersHearing();
        pmlt(config.prompt);
        out->textOthersHearing();
    }
    rstrxf();
    game->leave();
}

GBOOL mainInput()
{
    char *action;
    int where;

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
                    }
                    else {
                        prfmlt(GTCNOAC1, moduleName);
                    }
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
}

GBOOL injected()
{
    return game->injected();
}

void statusInput()
{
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
}

void hangupUser()
{
    int i;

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
}

GBOOL logoffUser()
{
    users[usrnum]->clear();
    return game->logoff();
}

void cleanup()
{
    game->cleanup();
}

void deleteAccount(char *userid)
{
    prefs->erase(userid);
    game->deleteUser(userid);
}

void finish()
{
    int i;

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
}
