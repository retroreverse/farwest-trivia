/* FW_FTGAM.CPP: the trivia game: its questions, commands, scores and client/server requests. */
#include "fw.h"
#include "fwmsg.h"

#line 1 "\wgdev\fw_ftriv\fw_ftgam.cpp"

#define ON      -1                      /* true for the Visual Basic client */
#define LINES   20                      /* scores in a list */

/* Answers to the client ----------------------------------------------------------------------- */
struct Reply { int ok; char text[256]; };  /* status and response text */
struct ScoreLine { char userid[UIDSIZ]; long score; };  /* account name and points */
struct ScoreList { int count; ScoreLine line[LINES]; };  /* entry count followed by ranked scores */
struct Setup { int play, edit, error, top, sysop; };  /* play, edit, report and operator permissions */
struct About { char module[32], author[32], version[8], release[8], years[16]; };  /* module, author, version, release and copyright years */
struct Scores { long now, score, best; };  /* session, cumulative and personal best points */
struct UserLine { int forgotten, ignored, skipped; long score; char userid[UIDSIZ]; };  /* visibility, skip vote, score and account name */
struct UserList { int count; UserLine line[1]; };  /* player count and first variable-length list entry */
struct Checked { int right; Scores scores; int wrong; char text[256]; };  /* answer result, updated points and error text */
struct Answer { int ok; char text[80]; };  /* status and answer text */
struct Config { int ok; char text[3072]; };  /* status and settings display */
struct Stats { int ok; char text[2048]; };  /* status and statistics display */
struct Categories { int count; char current[24]; char name[250][24]; };  /* count, active category and available names */
struct ErrorText { long number; char text[80]; };  /* question number and error description */

static struct flddef replyFields[] = {  /* client field layout for reply */
    { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 256, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
};
static struct flddef questionFields[] = {  /* client field layout for question */
    { CVTFLD_LONG, 2, 0, NULL }, { CVTFLD_CHAR, 904, 8, NULL }, { CVTFLD_END, 0, 0, NULL }
};
static struct flddef lineFields[] = {  /* client field layout for line */
    { CVTFLD_CHAR, 30, 0, NULL }, { CVTFLD_LONG, 1, 30, NULL }, { CVTFLD_END, 0, 0, NULL }
};
static struct flddef listFields[] = {  /* client field layout for list */
    { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_STRUCT, 20, 2, lineFields }, { CVTFLD_END, 0, 0, NULL }
};
static struct saunam address;  /* record address */

/* Return the address used for the client data. */
static struct saunam *addressOf(char *userid, char *suffix)
{
    stzcpy(address.sysid, msysid, SIDSIZ);
    stzcpy(address.usrid, userid, UIDSIZ);
    stzcpy(address.appid, "FW_FTRIV", AIDSIZ);
    address.flags = '\0';
    stzcpy(address.suffix, suffix, SFXSIZ);
    return &address;
}

/* Set up the trivia round and connect the room services. */
FW_FTGam::FW_FTGam(GTCInfo **who, FW_Out *output, FW_TPref *preferences)
{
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
}

/* Check the category. */
void FW_FTGam::checkCategory()
{
    if (FW_QSERV_CATEGORY_EXISTS(config.category)) {
        stzcpy(category, config.category, sizeof(category));
    }
    else {
        stzcpy(category, "GENERAL", sizeof(category));
        FW_MSG_SEND_MAILMSG("Sysop", FW_NAME, "Invalid Category", FT1BDCAT, FW_NAME, category);
    }
}

#define SCORELIST ((ScoreList *)rsptmp)

/* Send the high-score standings to the client. */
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
}

/* Send the personal best standings to the client. */
void FW_FTGam::sendBest()
{
    Score *s;
    int i;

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
}

/* Send the prizes. */
void FW_FTGam::sendPrizes()
{
    Score *s;
    int i = 0;
    ScoreList *list = (ScoreList *)rsptmp;  /* entries to display */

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
}

/* Send game permissions to the client. */
void FW_FTGam::sendSetup()
{
    Setup *setup;  /* client options */
    struct flddef fields[] = {  /* fields table */
        { CVTFLD_SHORT, 5, 0, NULL }, { CVTFLD_END, 0, 0, NULL }
    };

    setup = (Setup *)rsptmp;
    setup->play = haskey(keys.playKey) ? ON : 0;
    setup->edit = haskey(keys.editKey) ? ON : 0;
    setup->error = haskey(keys.errorKey) ? ON : 0;
    setup->top = haskey(keys.topKey) ? ON : 0;
    setup->sysop = haskey(keys.sysopKey) ? ON : 0;
    rsp2read(NULL, sizeof(Setup), rsptmp, fields);
}

/* Send product and version information. */
void FW_FTGam::sendAbout()
{
    About *about;  /* product information reply */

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
}

/* Send the score. */
void FW_FTGam::sendScore()
{
    Score *s;
    Scores *reply;  /* client response */
    struct flddef fields[] = {  /* fields table */
        { CVTFLD_LONG, 3, 0, NULL }, { CVTFLD_END, 0, 0, NULL }
    };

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
}

/* Send the users. */
void FW_FTGam::sendUsers()
{
    UserList *list;  /* entries to display */
    int i, n;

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
}

/* Send the question. */
void FW_FTGam::sendQuestion()
{
    Question *q;

    q = (Question *)rsptmp;
    *q = question;
    stzcpy(q->answer, hint, sizeof(q->answer));
    c2bcvt(q->category, sizeof(q->category));
    c2bcvt(q->answer, sizeof(q->answer));
    c2bcvt(q->text, sizeof(q->text));
    rsp2read(NULL, sizeof(Question), rsptmp, questionFields);
}

/* Broadcast the question. */
void FW_FTGam::broadcastQuestion()
{
    int i;
    Question q;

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
}

/* Broadcast the hint. */
void FW_FTGam::broadcastHint(char *text)
{
    int i;
    char copy[80];  /* copy text */

    for (i = 0; i < nterms; i++) {
        if (users[i]->status & ONLINE && usroff(i)->flags & ISGCSU && qroom(i, 3)) {
            c2bcpy(copy, text, sizeof(copy));
            senddpk(i, "FW_FTRIV", 3, addressOf(uacoff(i)->userid, "new_hint"), sizeof(copy), copy, NULL);
        }
    }
}

/* Check the reply against the accepted answer list. */
int FW_FTGam::isAnswer(char *text)
{
    if (!answered && sameas(text, question.answer)) {
        return 1;
    }
    return 0;
}

/* Record a win for this question. */
void FW_FTGam::won()
{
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
}

/* Compare the player reply with the accepted answers. */
int FW_FTGam::tryAnswer(char *text)
{
    int right;  /* answer accepted flag */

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
}

/* Check the answer. */
void FW_FTGam::checkAnswer(unsigned length, char *value)
{
    Score *s;
    Checked *reply;  /* client response */
    char text[80];  /* message text */
    struct flddef fields[] = {  /* fields table */
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_LONG, 3, 2, NULL }, { CVTFLD_SHORT, 1, 14, NULL },
        { CVTFLD_CHAR, 256, 16, NULL }, { CVTFLD_END, 0, 0, NULL }
    };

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
}

/* Test whether the message could answer the question. */
int FW_FTGam::maybeAnswer(unsigned length, char *value)
{
    int used;  /* amount consumed */
    char text[80];  /* message text */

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
}

/* Record a request to skip this question. */
void FW_FTGam::requestNext()
{
    Reply *reply;  /* client response */
    struct flddef fields[] = {  /* fields table */
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 256, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
    };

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
}

/* Handle the operator command for next. */
void FW_FTGam::sysopNext()
{
    Reply *reply;  /* client response */

    reply = (Reply *)rsptmp;
    memset(reply, 0, sizeof(Reply));
    reply->ok = ON;
    nextQuestion();
    c2bcvt(reply->text, sizeof(reply->text));
    rsp2write(TRUE, sizeof(Reply), rsptmp, replyFields);
}

/* Handle the operator command for clear. */
void FW_FTGam::sysopClear()
{
    Reply *reply;  /* client response */

    reply = (Reply *)rsptmp;
    memset(reply, 0, sizeof(Reply));
    reply->ok = ON;
    clearAll();
    c2bcvt(reply->text, sizeof(reply->text));
    rsp2write(TRUE, sizeof(Reply), rsptmp, replyFields);
}

/* Send the preceding question to the client. */
void FW_FTGam::sendPrevious()
{
    Question *q;

    q = (Question *)rsptmp;
    memset(q, 0, sizeof(Question));
    FW_QSERV_GET_QUESTION(q, previousNumber);
    memset(q->answer, 0, sizeof(q->answer));
    rsp2read(NULL, sizeof(Question), rsptmp, questionFields);
}

/* Handle the operator command for answers. */
void FW_FTGam::sysopAnswer()
{
    Answer *reply;  /* client response */
    struct flddef fields[] = {  /* fields table */
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 80, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
    };

    reply = (Answer *)rsptmp;
    memset(reply, 0, sizeof(Answer));
    shocst("FW: Trivia: Sys Answer", "Farwest Trivia: %s: Sysop Answer command used!", uacoff(usrnum)->userid);
    reply->ok = ON;
    c2bcpy(reply->text, question.answer, sizeof(reply->text));
    rsp2read(NULL, sizeof(Answer), rsptmp, fields);
}

/* Handle the operator command for config. */
void FW_FTGam::sysopConfig()
{
    Config *reply;  /* client response */
    struct flddef fields[] = {  /* fields table */
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 3072, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
    };

    reply = (Config *)rsptmp;
    memset(reply, 0, sizeof(Config));
    reply->ok = ON;
    showConfig();
    stzcpy(reply->text, (char *)ptrblok(prfbuffers, clingo), 3072);
    stp4cs(reply->text);
    c2bcvt(reply->text, 3072);
    rsp2read(NULL, sizeof(Config), rsptmp, fields);
}

/* Handle the operator command for stats. */
void FW_FTGam::sysopStats()
{
    Stats *reply;  /* client response */
    struct flddef fields[] = {  /* fields table */
        { CVTFLD_SHORT, 1, 0, NULL }, { CVTFLD_CHAR, 2048, 2, NULL }, { CVTFLD_END, 0, 0, NULL }
    };

    reply = (Stats *)rsptmp;
    memset(reply, 0, sizeof(Stats));
    reply->ok = ON;
    showStats();
    stzcpy(reply->text, (char *)ptrblok(prfbuffers, clingo), 3072);
    stp4cs(reply->text);
    c2bcvt(reply->text, 3072);
    rsp2read(NULL, sizeof(Stats), rsptmp, fields);
}

/* Send the categories. */
void FW_FTGam::sendCategories()
{
    Categories *list;  /* entries to display */
    int i, k;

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
}

/* Change the category. */
void FW_FTGam::changeCategory(char *value)
{
    Reply *reply;  /* client response */
    char name[24];  /* display name */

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
}

/* Handle the operator command for score. */
void FW_FTGam::sysopScore(char *value)
{
    Reply *reply;  /* client response */
    char userid[UIDSIZ];  /* BBS account name */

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
}

/* Mail the question report to the configured recipient. */
void FW_FTGam::mailError(long number, char *text)
{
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
}

/* Submit a report about the selected question. */
void FW_FTGam::reportError(unsigned length, char *value)
{
    Reply *reply;  /* client response */
    ErrorText error;  /* error indicator */

    error.number = ((ErrorText *)value)->number;
    b2ccpy(error.text, ((ErrorText *)value)->text, length - sizeof(long) + 1);
    reply = (Reply *)rsptmp;
    memset(reply, 0, sizeof(Reply));
    reply->ok = ON;
    mailError(error.number, error.text);
    c2bcvt(reply->text, sizeof(reply->text));
    rsp2write(TRUE, sizeof(Reply), rsptmp, replyFields);
}

/* Send the current question number. */
void FW_FTGam::sendNumber(char *value)
{
    Question *q;

    q = (Question *)rsptmp;
    memset(q, 0, sizeof(Question));
    FW_QSERV_GET_QUESTION(q, *(long *)value);
    memset(q->answer, 0, sizeof(q->answer));
    rsp2write(TRUE, sizeof(Question), rsptmp, questionFields);
}

/* Serve a client data request for the game. */
int FW_FTGam::read(int direction, struct saunam *dpk)
{
    int used;  /* amount consumed */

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

/* Dispatch incoming client data to the game. */
int FW_FTGam::write(struct saunam *dpk, unsigned length, char *value)
{
    int used;  /* amount consumed */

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

/* Send the buffered output to everyone in the room. */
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

/* Clear all votes to skip the question. */
void FW_FTGam::clearSkips()
{
    int i;

    for (i = 0; i < nterms; i++) {
        users[i]->status &= ~SKIPPED;
    }
}

/* Get the question. */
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

/* Present the next question to the room. */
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

/* Give the hint. */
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

/* Advance the game clock and pending round events. */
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

/* Display the personal best standings. */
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

/* Display the high-score standings. */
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

/* Count participating players. */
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

/* Scan the available entries. */
void FW_FTGam::scan()
{
    int i;
    char action[50];  /* action word */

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

/* Display the available game commands. */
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

/* Show the game statistics. */
void FW_FTGam::showStats()
{
    int i;
    char text[10][12];  /* message text */

    for (i = 0; i <= 9; i++) {
        stzcpy(text[i], l2as(stats->count[i]), sizeof(text[i]));
    }
    prfmlt(FT1STS1, text[4], text[9], text[0], text[5], text[1], text[6], text[2], text[7], text[3], text[8],
           l2as(stats->count[0] + stats->count[1] + stats->count[2] + stats->count[3]),
           l2as(stats->count[5] + stats->count[6] + stats->count[7] + stats->count[8]),
           spr("%ld", scores->count()), l2as((mdstats[moduleState].seconds + 1800L) / 3600L),
           l2as(mdstats[moduleState].creds));
}

/* Advance the round to a new question. */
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

/* Reset all terminal flags. */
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

/* Show the configuration. */
void FW_FTGam::showConfig()
{
    char *text;  /* message text */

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

/* Credit points for a correct reply. */
void FW_FTGam::addPoints()
{
    if (count() >= config.minimumUsers && haskey(keys.highKey) && !(keys.masterExempt && usaptr->flags & HASMST)
            && (!haskey(keys.exemptKey) || usaptr->flags & HASMST)) {
        scores->add(usaptr->userid, question.value);
        players[usrnum].score = players[usrnum].score + question.value;
    }
}

/* Advance to the next trivia question. */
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

/* Show the score. */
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

/* Show the prizes. */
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

/* Look up the score for a user ID. */
void FW_FTGam::lookupScore()
{
    int i;
    char userid[256];  /* BBS account name */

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

/* Set the category. */
void FW_FTGam::setCategory()
{
    int i;
    char each[24];  /* amount per player */
    char name[256];  /* display name */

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

/* Prepare a report for a disputed question. */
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

/* Display question numbers. */
void FW_FTGam::showNumbers()
{
    prfmlt(FTAQNUMS, previousNumber == 0L ? "none" : spr("%lu", previousNumber),
           previousNumber == 0L ? "N/A" : previousCategory,
           question.number == 0L ? "none" : spr("%lu", question.number),
           question.number == 0L ? "N/A" : question.category);
}

/* Admit the player to the game. */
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

/* Handle an empty input line. */
int FW_FTGam::noInput()
{
    int used;  /* amount consumed */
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

/* Process the current turn of trivia. */
int FW_FTGam::play()
{
    int used;  /* amount consumed */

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

/* Handle the game reply. */
int FW_FTGam::reply()
{
    int used;  /* amount consumed */
    Question q, previous;  /* current and preceding questions */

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
                    }
                    else {
#line 1885
                        writeLog(FW_NAME, FW_VERSION, "%s FW_FTGam::mstate(): line %d: %s is not a valid ID or Forum name.", __FILE__, __LINE__, config.errorUser);
                        FW_MSG_SEND_MAILMSG("Sysop", FW_NAME, "Bad Error Userid", FTBADID, config.errorUser, 0);
                        shocst("FW: Trivia: Error Report", "%1.18s tried to reported an error to userid: %s", usaptr->userid, config.errorUser);
                        prfmlt(FTERRUN);
                    }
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
}

/* Detach the player from the game. */
void FW_FTGam::leave()
{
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
}

/* Initialize the newly connected terminal. */
int FW_FTGam::logon()
{
    setmbk(mcv);
    if (config.logonMessage) {
        prfmlt(FTLOGON);
    }
    outmlt(usrnum);
    return 0;
}

/* Handle a dropped connection. */
void FW_FTGam::hangup()
{
    players[usrnum].score = 0L;
}

/* Award host credits for a prize place. */
void FW_FTGam::awardCredits()
{
    Score *s;
    int i, chan;  /* recipient channel and scan index */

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
}

#define HISTORY    "FW_FTHGH.TXT"
#define OLDHISTORY "FW_FTHGH.T-T"

/* Write the scores. */
void FW_FTGam::writeScores()
{
    FILE *fp, *old;  /* open stream */
    Score *s;
    int i;
    char line[256];  /* text buffer */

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
}

/* Release game resources. */
void FW_FTGam::cleanup()
{
    int date;  /* calendar date */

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
}

/* Delete the user. */
void FW_FTGam::deleteUser(char *userid)
{
    if (scores->erase(userid)) {
        /* the user had a score */
    }
}

/* Release the trivia round state. */
FW_FTGam::~FW_FTGam()
{
    if (config.audit) {
        usrnum = -1;
        shocst("FW: " FW_NAME " v" FW_VERSION, "Shutting down!");
    }
    free(players);
    delete stats;
    delete random;
    delete scores;
}
