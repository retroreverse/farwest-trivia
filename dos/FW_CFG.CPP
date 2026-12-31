/* FW_CFG.CPP: reads the options of FW_FTRIV.MSG. */
#include "fw.h"
#include "fwmsg.h"

static char *scheduleNames[] = {  /* schedule names text */
    "Never", "Daily", "Weekly", "Monthly", "Bi-Monthly", "Quarterly", "Semi-Annually", "Annually", ""
};
static char *weekdayNames[] = {  /* weekday names text */
    "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", ""
};

/* Provide an empty level3 hook. */
Level3::Level3() { }

/* Read the stored settings. */
void Level3::load()
{
    char *text;  /* message text */

    text = trim(strupr(stgopt(ACTCODE2)));
    stzcpy(activation, text, sizeof(activation));
    free(text);
    text = trim(strupr(stgopt(FT1CSKEY)));
    stzcpy(scoreKey, text, sizeof(scoreKey));
    free(text);
    text = trim(strupr(stgopt(GTC1EDKY)));
    stzcpy(editKey, text, sizeof(editKey));
    free(text);
    text = trim(strupr(stgopt(FT1ENTKY)));
    stzcpy(entryKey, text, sizeof(entryKey));
    free(text);
    text = trim(strupr(stgopt(GTC1TKKY)));
    stzcpy(talkKey, text, sizeof(talkKey));
    free(text);
    text = trim(strupr(stgopt(FT1PLYKY)));
    stzcpy(playKey, text, sizeof(playKey));
    free(text);
    text = trim(strupr(stgopt(FT1TOPKY)));
    stzcpy(topKey, text, sizeof(topKey));
    free(text);
    text = trim(strupr(stgopt(GTC1SYKY)));
    stzcpy(sysopKey, text, sizeof(sysopKey));
    free(text);
    text = trim(strupr(stgopt(FT1ERRKY)));
    stzcpy(errorKey, text, sizeof(errorKey));
    free(text);
    text = trim(strupr(stgopt(FT1HGHKY)));
    stzcpy(highKey, text, sizeof(highKey));
    free(text);
    text = trim(strupr(stgopt(FT1EXMPT)));
    stzcpy(exemptKey, text, sizeof(exemptKey));
    free(text);
    masterExempt = ynopt(FT1SYEXM);
    creditRate = numopt(GTC2CRAT, -32767, 32767);
}

/* Require no additional cleanup on destruction. */
Level3::~Level3() { }

/* Provide an empty level4 hook. */
Level4::Level4() { }

/* Read the stored settings. */
void Level4::load()
{
    char *text;  /* message text */
    int i;

    text = stgopt(GTCPRMPT);
    stzcpy(prompt, text, sizeof(prompt));
    free(text);
    profanityCheck = ynopt(GTCPFCHK);
    text = trim(strupr(stgopt(FTCAT)));
    stzcpy(category, text, sizeof(category));
    free(text);
    topPlayers = numopt(FT1MXHGH, 4, 20);
    audit = ynopt(FTVERAUD);
    logonMessage = ynopt(FTLOGMSG);
    showTop = ynopt(FTDSPETR);
    clearSchedule = tokopt(FTCLRTOP, "DAILY", "WEEKLY", "MONTH", "SEMMTH", "QUART", "SEMIANL", "ANNUAL", NULL);
    clearWeekday = tokopt(FTWEEKDY, "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN", NULL) % 7;
    nextAllowed = ynopt(FTNXTAVL);
    nextAlone = ynopt(FTNXTONE);
    minimumUsers = numopt(FTNUMUSR, 1, 256);
    hintDelay = numopt(FTHDELAY, 5, 60);
    questionDelay = numopt(FTQDELAY, 0, 30);
    difficulty = numopt(FTDIFLVL, 1, 4);
    showAnswer = ynopt(FTSHANSR);
    text = stgopt(FTERRID);
    stzcpy(errorUser, text, sizeof(errorUser));
    free(text);
    if ((payPrizes = ynopt(FTPAYOUT)) == 1) {
        for (i = 0; i < PRIZES; i++) {
            prizes[i] = lngopt(FTPAY1 + i, 0L, 1000000L);
        }
    }
    else {
        memset(prizes, 0, sizeof(prizes));
    }
}

/* Return the display name for a schedule entry. */
char *Level4::scheduleName()
{
    return scheduleNames[clearSchedule];
}

/* Return the weekday name. */
char *Level4::weekdayName()
{
    return weekdayNames[clearWeekday];
}

/* Require no additional cleanup on destruction. */
Level4::~Level4() { }
