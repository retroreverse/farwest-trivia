/* FW_XPREF.CPP: the users' own entry, exit and hang-up messages (FW_FTUSR.DAT). */
#include "fw.h"

/* Open the player preference records. */
FW_TPref::FW_TPref(char *filename) : FW_Btv(filename, sizeof(Preference))
{
}

/* Read the stored settings. */
int FW_TPref::load(char *userid)
{
    int found = 1;  /* match indicator */

    if (!sameas(rec.userid, userid)) {
        if (queryEQ(userid, 0)) {
            absRec(&rec, 0);
        }
        else {
            memset(&rec, 0, sizeof(rec));
            found = 0;
        }
    }
    return found;
}

/* Write the current settings. */
void FW_TPref::save()
{
    if (queryEQ(rec.userid, 0)) {
        absRec(NULL, 0);
        update(&rec);
    }
    else {
        insert(&rec);
    }
}

/* Store the player arrival message. */
void FW_TPref::setEnter(char *userid, char *text)
{
    if (!load(userid)) {
        memset(&rec, 0, sizeof(rec));
        stzcpy(rec.userid, userid, UIDSIZ);
    }
    stzcpy(rec.enterMsg, text, sizeof(rec.enterMsg));
    save();
}

/* Store the player departure message. */
void FW_TPref::setExit(char *userid, char *text)
{
    if (!load(userid)) {
        memset(&rec, 0, sizeof(rec));
        stzcpy(rec.userid, userid, UIDSIZ);
    }
    stzcpy(rec.exitMsg, text, sizeof(rec.exitMsg));
    save();
}

/* Store the player lost carrier message. */
void FW_TPref::setHangup(char *userid, char *text)
{
    if (!load(userid)) {
        memset(&rec, 0, sizeof(rec));
        stzcpy(rec.userid, userid, UIDSIZ);
    }
    stzcpy(rec.hangupMsg, text, sizeof(rec.hangupMsg));
    save();
}

/* Store the player action word preference. */
void FW_TPref::setActions(char *userid, int on)
{
    if (on >= 0 && on <= 1) {
        if (!load(userid)) {
            memset(&rec, 0, sizeof(rec));
            stzcpy(rec.userid, userid, UIDSIZ);
        }
        rec.actions = on;
        save();
    }
    else {
        writeLog(FW_NAME, FW_VERSION, "FW_XPREF: FW_TPref::set_action_setting(): Invalid action paramter! action: %d", on);
    }
}

/* Read the player arrival message. */
char *FW_TPref::getEnter(char *userid)
{
    if (load(userid)) {
        return rec.enterMsg;
    }
    memset(&rec, 0, sizeof(rec));
    return NULL;
}

/* Read the player departure message. */
char *FW_TPref::getExit(char *userid)
{
    if (load(userid)) {
        return rec.exitMsg;
    }
    memset(&rec, 0, sizeof(rec));
    return NULL;
}

/* Read the player lost carrier message. */
char *FW_TPref::getHangup(char *userid)
{
    if (load(userid)) {
        return rec.hangupMsg;
    }
    memset(&rec, 0, sizeof(rec));
    return NULL;
}

/* Read the player action word preference. */
int FW_TPref::getActions(char *userid)
{
    if (load(userid)) {
        return rec.actions;
    }
    memset(&rec, 0, sizeof(rec));
    return 0;
}

/* Remove the preferences for this account. */
int FW_TPref::erase(char *userid)
{
    int found;  /* match indicator */

    found = 0;
    if (queryEQ(userid, 0)) {
        absRec(NULL, 0);
        remove();
        found = 1;
    }
    return found;
}

/* Require no additional cleanup on destruction. */
FW_TPref::~FW_TPref()
{
}
