/* FW.H: Farwest Trivia 5.00 for Worldgroup 3 DOS.  Records, classes and shared routines.
 *
 * Class names are the module's own (Borland keeps them in the run-time type records); names of
 * members, functions and fields are descriptions. */
#ifndef FW_H
#define FW_H

#include "gcomm.h"
#include "majorbbs.h"
#include "gcspsrv.h"

#define FW_NAME      "Farwest Trivia WG30DOS"
#define FW_VERSION   "5.00"
#define FW_AUTHOR    "Farwest BBS"

/* The option records, filled from FW_FTRIV.MSG ------------------------------------------------ */
#define KEYLEN 48

class Level3 {                          /* level 3 options: keys and codes */
public:
    char scoreKey[KEYLEN];              /* FT1CSKEY */
    char editKey[KEYLEN];               /* GTC1EDKY */
    char entryKey[KEYLEN];              /* FT1ENTKY */
    char talkKey[KEYLEN];               /* GTC1TKKY */
    char playKey[KEYLEN];               /* FT1PLYKY */
    char topKey[KEYLEN];                /* FT1TOPKY */
    char sysopKey[KEYLEN];              /* GTC1SYKY */
    char errorKey[KEYLEN];              /* FT1ERRKY */
    char highKey[KEYLEN];               /* FT1HGHKY */
    char exemptKey[KEYLEN];             /* FT1EXMPT */
    int  masterExempt;                  /* FT1SYEXM */
    int  creditRate;                    /* GTC2CRAT */
    char activation[13];                /* ACTCODE2 */

    Level3();
    void load();
    ~Level3();
};

#define PRIZES 20

class Level4 {                          /* level 4 options: the game */
public:
    char prompt[20];                    /* GTCPRMPT */
    int  profanityCheck;                /* GTCPFCHK */
    char category[24];                  /* FTCAT */
    int  topPlayers;                    /* FT1MXHGH */
    int  audit;                         /* FTVERAUD */
    int  logonMessage;                  /* FTLOGMSG */
    int  showTop;                       /* FTDSPETR */
    int  clearSchedule;                 /* FTCLRTOP: 0 daily ... 6 annual */
    int  clearWeekday;                  /* FTWEEKDY: 0 Sunday ... */
    int  nextAllowed;                   /* FTNXTAVL */
    int  nextAlone;                     /* FTNXTONE */
    int  minimumUsers;                  /* FTNUMUSR */
    int  hintDelay;                     /* FTHDELAY */
    int  questionDelay;                 /* FTQDELAY */
    int  difficulty;                    /* FTDIFLVL */
    int  showAnswer;                    /* FTSHANSR */
    char errorUser[30];                 /* FTERRID */
    int  payPrizes;                     /* FTPAYOUT */
    long prizes[PRIZES];                /* FTPAY1 ... FTPAY20 */

    Level4();
    void load();
    char *scheduleName();
    char *weekdayName();
    ~Level4();
};

/* The user in the game ------------------------------------------------------------------------ */
#define FORGOTTEN 1                     /* flags[other]: other is forgotten */
#define IGNORED   2                     /* flags[other]: no actions from other */

#define ONLINE    1                     /* status: in the game */
#define ACTIONS   2                     /* status: uses action words */
#define EDITING   4                     /* status: edits the messages */
#define SKIPPED   8                     /* status: had a try, or asked for the next question */
#define REPORTING 16                    /* status: reports an error */

class GTCInfo {
public:
    char *flags;                        /* one byte for each channel */
    long room;                          /* users hear those in the same room */
    int  status;  /* connection state */

    GTCInfo();
    /* Set the forgotten flag for this user. */
    void forget(int other)   { flags[other] |= FORGOTTEN; }
    /* Clear the forgotten flag for this user. */
    void remember(int other) { flags[other] &= ~FORGOTTEN; }
    /* Set the ignore flag for this user. */
    void ignore(int other)   { flags[other] |= IGNORED; }
    /* Clear the ignore flag for this user. */
    void notice(int other)   { flags[other] &= ~IGNORED; }
    /* Reset the stored state for the next use. */
    void clear()             { memset(flags, 0, nterms); status = 0; room = 0L; }
    ~GTCInfo();
};

/* Output to the other users ------------------------------------------------------------------- */
class FW_Out {
public:
    struct { int kind; char text[512]; } packet;
    GTCInfo **users;  /* terminal records */
    char appid[AIDSIZ];  /* client application ID */
    char suffix[SFXSIZ];  /* key suffix */

    FW_Out(GTCInfo **who);
    FW_Out(GTCInfo **who, char *application);
    void setSuffix(char *name);
    struct saunam *addressOf(char *userid);
    int  send(int chan);                /* prf buffer to a client/server user */
    /* text goes to terminals, packet to client/server users; every one in the caller's room ... */
    void textAll();
    void packetAll();
    void textHearing();                 /* ... that has not forgotten the caller */
    void packetHearing();
    void textOthers();                  /* ... except the caller */
    void packetOthers();
    void textOthersHearing();
    void packetOthersHearing();
    void textKey(char *key);            /* ... that has the key */
    void packetKey(char *key);
    void textAction(char *key);         /* ... and does not ignore the caller */
    void packetAction(char *key);
    void textBut(int chan);             /* ... except the caller and chan */
    void packetBut(int chan);
    void textButKey(int chan, char *key);
    void packetButKey(int chan, char *key);
    void textButAction(int chan, char *key);
    void packetButAction(int chan, char *key);
    void textTo(int chan);              /* one user */
    void packetTo(int chan);
    void textToKey(int chan, char *key);
    void packetToKey(int chan, char *key);
    void textToAction(int chan, char *key);
    void packetToAction(int chan, char *key);
    void textSelf();
    void packetSelf();
    ~FW_Out();
};

/* Data files ---------------------------------------------------------------------------------- */
class FW_Btv {
public:
    char name[80];  /* display name */
    DFAFILE *file;  /* open file handle */

    FW_Btv(char *filename, int length);
    long absolute();
    void getAbs(void *rec, long pos, int key);
    int  acqAbs(void *rec, long pos, int key);
    int  stepLO(void *rec);
    int  stepNX(void *rec);
    int  stepPR(void *rec);
    int  stepHI(void *rec);
    void insert(void *rec);
    int  insertDup(void *rec);
    void insertV(void *rec, int length);
    void update(void *rec);
    int  updateDup(void *rec);
    void updateV(void *rec, int length);
    int  lastLen();
    void remove();
    int  queryEQ(void *key, int num);
    int  queryNX();
    int  queryPR();
    int  queryGT(void *key, int num);
    int  queryGE(void *key, int num);
    int  queryLT(void *key, int num);
    int  queryLE(void *key, int num);
    int  queryLO(int num);
    int  queryHI(int num);
    void getEQ(void *rec, void *key, int num);
    void getNX(void *rec);
    void getPR(void *rec);
    void getGT(void *rec, void *key, int num);
    void getGE(void *rec, void *key, int num);
    void getLT(void *rec, void *key, int num);
    void getLE(void *rec, void *key, int num);
    void getLO(void *rec, int num);
    void getHI(void *rec, int num);
    void absRec(void *rec, int key);
    virtual ~FW_Btv();
};

struct Score {                          /* FW_FTHGH.DAT */
    char userid[UIDSIZ];  /* BBS account name */
    unsigned long score;                /* since the last reset */
    unsigned long best;  /* personal best score */
};

class FW_FTHgh : private FW_Btv {
public:
    Score rec;  /* record buffer */
    struct Position { long at; int key; } *info;    /* one for each channel */

    FW_FTHgh(char *filename);
    void add(char *userid, long points);
    Score *find(char *userid);
    Score *getFirst(int key);
    Score *getNext();
    long count();
    int  erase(char *userid);
    long clearScores();
    long clearBest();
    ~FW_FTHgh();
};

#define PREFLEN 240

struct Preference {                     /* FW_FTUSR.DAT */
    char userid[UIDSIZ];  /* BBS account name */
    int  actions;  /* action word setting */
    char enterMsg[PREFLEN], exitMsg[PREFLEN], hangupMsg[PREFLEN];  /* arrival, departure and hangup messages */
};

class FW_TPref : private FW_Btv {
public:
    Preference rec;  /* record buffer */

    FW_TPref(char *filename);
    int  load(char *userid);
    void save();
    void setEnter(char *userid, char *text);
    void setExit(char *userid, char *text);
    void setHangup(char *userid, char *text);
    void setActions(char *userid, int on);
    char *getEnter(char *userid);
    char *getExit(char *userid);
    char *getHangup(char *userid);
    int  getActions(char *userid);
    int  erase(char *userid);
    ~FW_TPref();
};

/* Statistics, random numbers, activation ------------------------------------------------------ */
class FW_FTSts {
public:
    long count[10];                     /* answered after 0, 1, 2, 3 hints; asked; the same since the start */
    char filename[80];  /* filename text */

    FW_FTSts(char *name);
    int  write();
    void clear();
    /* Count the question in both reporting periods. */
    void countAsked() { count[4]++; count[9]++; }
    /* Count a win in the bucket for the number of hints used. */
    void countWon(int hints) { count[hints]++; count[hints + 5]++; }
    ~FW_FTSts();
};

class FW_Rnd {
public:
    FW_Rnd();
    FW_Rnd(int seed);
    unsigned next();
    ~FW_Rnd();
};

class FW_ACode {
public:
    char key[9];  /* lookup or input key */

    FW_ACode();
    int check(char *code);
    ~FW_ACode();
};

#define FTENTRY  1                      /* usrptr->substt: in the game */

/* What the talker calls in a game ------------------------------------------------------------- */
class FW_Game {
public:
    FW_Game();
    virtual int  logon();
    virtual void enter();
    virtual int  begin();
    virtual int  chatting();
    virtual int  noInput();
    virtual int  play();
    virtual int  reply();
    virtual void leave();
    virtual void unused();
    virtual void status();
    virtual int  injected();
    virtual int  logoff();
    virtual void hangup();
    virtual void cleanup();
    virtual void deleteUser(char *userid);
    ~FW_Game();
};

struct Question {                       /* a record of the question server */
    long number, value;  /* question number and point value */
    char category[24], answer[80], text[800];  /* category, accepted answer and question text */
};

struct Player { long score, question, previous; };  /* player score and current and previous question numbers */

class FW_FTGam : public FW_Game {
public:
    GTCInfo **users;  /* terminal records */
    FW_Out   *out;  /* room output service */
    FW_TPref *prefs;  /* player preferences */
    FW_FTHgh *scores;  /* high-score records */
    FW_Rnd   *random;  /* random number source */
    FW_FTSts *stats;  /* game statistics */
    Question question;  /* question in play */
    char hint[80];  /* current clue */
    char category[24];  /* question category */
    Player *players;                    /* one for each channel */
    int  ticks, answered, restart, hints, unavailable;  /* round clock, answer status, restart, clues and availability */
    long previousNumber;  /* previous question number */
    char previousCategory[24];  /* previous category text */

    FW_FTGam(GTCInfo **who, FW_Out *output, FW_TPref *preferences);
    void checkCategory();
    void sendHigh();
    void sendBest();
    void sendPrizes();
    void sendSetup();
    void sendAbout();
    void sendScore();
    void sendUsers();
    void sendQuestion();
    void broadcastQuestion();
    void broadcastHint(char *text);
    int  isAnswer(char *text);
    void won();
    int  tryAnswer(char *text);
    void checkAnswer(unsigned length, char *value);
    int  maybeAnswer(unsigned length, char *value);
    void requestNext();
    void sysopNext();
    void sysopClear();
    void sendPrevious();
    void sysopAnswer();
    void sysopConfig();
    void sysopStats();
    void sendCategories();
    void changeCategory(char *value);
    void sysopScore(char *value);
    void mailError(long number, char *text);
    void reportError(unsigned length, char *value);
    void sendNumber(char *value);
    int  read(int direction, struct saunam *dpk);
    int  write(struct saunam *dpk, unsigned length, char *value);
    void outputAll();
    void clearSkips();
    void getQuestion();
    void ask();
    void giveHint();
    void tick();
    void showBest();
    void showHigh();
    int  count();
    void scan();
    void help();
    void showStats();
    void nextQuestion();
    void clearAll();
    void showConfig();
    void addPoints();
    void askNext();
    void showScore(char *userid);
    void showPrizes();
    void lookupScore();
    void setCategory();
    void errorReport(long number, long previous);
    void showNumbers();
    void writeScores();
    void awardCredits();
    virtual int  logon();
    virtual void enter();
    virtual int  noInput();
    virtual int  play();
    virtual int  reply();
    virtual void leave();
    virtual void hangup();
    virtual void cleanup();
    virtual void deleteUser(char *userid);
    ~FW_FTGam();
};

/* Shared routines ----------------------------------------------------------------------------- */
void  showVersion();
char *yesNo(int on);
char *ordinal(int n);
int   userExists(char *userid);
int   closeFile(FILE **fp);
char *trim(char *text);
int   isNumber(char *text);
int   findFile(char *path);

int   fileExists(char *path);
void  copyText(char *dest, char *source, int size);
void  openLog(char *name, char *title);
int   writeLog(char *source, char *topic, char *format, ...);
void  closeLog();

void  gameTick();

/* The companion modules, imported by ordinal -------------------------------------------------- */
extern "C" {
long  FW_QSERV_GET_NUM_QUESTIONS();                     /* FW_QSERV @1: questions on file */
int   FW_QSERV_ACTIVE();                     /* FW_QSERV @5 */
void  FW_QSERV_GET_QUESTION(Question *to, long number);              /* @6 */
void  FW_QSERV_GET_RANDOM_QUESTION(Question *to, char *category);    /* @7 */
int   FW_QSERV_CATEGORY_EXISTS(char *category);                 /* @8 */
char *FW_QSERV_GET_NEXT_CATEGORY(char *category);                /* @9 */
int   FW_MSG_SEND_MAILMSG(char *to, char *from, char *topic, int message, ...);     /* FW_MSG @3 */
char *FW_ACT_ACTION_EXISTS(int *where);              /* FW_ACT @3: action word in the input */
char *FW_ACT_GET_ACTION(char *action, int which); /* @4 */
char *FW_ACT_GET_ACCESS_KEY(char *action);             /* @5 */
int   FW_ACT_SET_LIST();                       /* @6 */
char *FW_ACT_NEXT_LIST();                        /* @7 */
}

extern FW_ACode *acode;  /* registration checker */
extern Level3 keys;  /* module access settings */
extern Level4 config;  /* game configuration */
extern Score *scoreTable;  /* player high scores */
extern HMCVFILE mcv;  /* module message catalog */
extern struct module trivia;  /* host callback table */
#define moduleName trivia.descrp
extern int  moduleState;  /* registered module state */
extern int (*getForumId)(char *name);

#endif
