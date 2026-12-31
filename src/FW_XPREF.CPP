/* FW_XPREF.CPP: the users' own entry, exit and hang-up messages (FW_FTUSR.DAT). */
#include "fw.h"

FW_TPref::FW_TPref(char *filename) : FW_Btv(filename, sizeof(Preference))
{
}

int FW_TPref::load(char *userid)
{
    int found = 1;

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

void FW_TPref::setEnter(char *userid, char *text)
{
    if (!load(userid)) {
        memset(&rec, 0, sizeof(rec));
        stzcpy(rec.userid, userid, UIDSIZ);
    }
    stzcpy(rec.enterMsg, text, sizeof(rec.enterMsg));
    save();
}

void FW_TPref::setExit(char *userid, char *text)
{
    if (!load(userid)) {
        memset(&rec, 0, sizeof(rec));
        stzcpy(rec.userid, userid, UIDSIZ);
    }
    stzcpy(rec.exitMsg, text, sizeof(rec.exitMsg));
    save();
}

void FW_TPref::setHangup(char *userid, char *text)
{
    if (!load(userid)) {
        memset(&rec, 0, sizeof(rec));
        stzcpy(rec.userid, userid, UIDSIZ);
    }
    stzcpy(rec.hangupMsg, text, sizeof(rec.hangupMsg));
    save();
}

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

char *FW_TPref::getEnter(char *userid)
{
    if (load(userid)) {
        return rec.enterMsg;
    }
    memset(&rec, 0, sizeof(rec));
    return NULL;
}

char *FW_TPref::getExit(char *userid)
{
    if (load(userid)) {
        return rec.exitMsg;
    }
    memset(&rec, 0, sizeof(rec));
    return NULL;
}

char *FW_TPref::getHangup(char *userid)
{
    if (load(userid)) {
        return rec.hangupMsg;
    }
    memset(&rec, 0, sizeof(rec));
    return NULL;
}

int FW_TPref::getActions(char *userid)
{
    if (load(userid)) {
        return rec.actions;
    }
    memset(&rec, 0, sizeof(rec));
    return 0;
}

int FW_TPref::erase(char *userid)
{
    int found;

    found = 0;
    if (queryEQ(userid, 0)) {
        absRec(NULL, 0);
        remove();
        found = 1;
    }
    return found;
}

FW_TPref::~FW_TPref()
{
}
