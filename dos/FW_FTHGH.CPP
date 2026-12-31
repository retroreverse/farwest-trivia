/* FW_FTHGH.CPP: the scores (FW_FTHGH.DAT). */
#include "fw.h"

FW_FTHgh::FW_FTHgh(char *filename) : FW_Btv(filename, sizeof(Score))
{
    info = (Position *)alczer(nterms * sizeof(Position));
}

void FW_FTHgh::add(char *userid, long points)
{
    if (queryEQ(userid, 0)) {
        absRec(&rec, 0);
        rec.score += points;
        if (rec.score > rec.best) {
            rec.best = rec.score;
        }
        update(&rec);
    }
    else {
        stzcpy(rec.userid, userid, UIDSIZ);
        rec.score = points;
        rec.best = points;
        insert(&rec);
    }
}

Score *FW_FTHgh::find(char *userid)
{
    if (queryEQ(userid, 0)) {
        absRec(&rec, 0);
        return &rec;
    }
    memset(&rec, 0, sizeof(rec));
    return NULL;
}

Score *FW_FTHgh::getFirst(int key)
{
    if (queryHI(key)) {
        absRec(&rec, key);
        info[usrnum].at = absolute();
        info[usrnum].key = key;
        return &rec;
    }
    memset(&rec, 0, sizeof(rec));
    return NULL;
}

Score *FW_FTHgh::getNext()
{
    if (acqAbs(&rec, info[usrnum].at, info[usrnum].key)) {
        if (queryPR()) {
            absRec(&rec, info[usrnum].key);
            info[usrnum].at = absolute();
            return &rec;
        }
    }
    else {
        writeLog(FW_NAME, FW_VERSION, "FW_FTHgh::get_next(): Acquire by absolute position failed! _info[%d].type: %d",
                 usrnum, info[usrnum].key);
    }
    memset(&rec, 0, sizeof(rec));
    return NULL;
}

long FW_FTHgh::count()
{
    long total = 0L;
    Score each;

    if (stepLO(&each)) {
        if (each.score != 0L) {
            total++;
        }
        while (stepNX(&each)) {
            if (each.score != 0L) {
                total++;
            }
        }
    }
    return total;
}

int FW_FTHgh::erase(char *userid)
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

long FW_FTHgh::clearScores()
{
    long total = 0L;

    if (queryLO(0)) {
        do {
            total++;
            absRec(&rec, 0);
            rec.score = 0L;
            update(&rec);
        } while (queryNX());
    }
    return total;
}

long FW_FTHgh::clearBest()
{
    long total = 0L;

    if (queryLO(0)) {
        do {
            total++;
            absRec(&rec, 0);
            rec.best = 0L;
            update(&rec);
        } while (queryNX());
    }
    return total;
}

FW_FTHgh::~FW_FTHgh()
{
    free(info);
}
