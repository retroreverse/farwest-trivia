/* FW_FTHGH.CPP: the scores (FW_FTHGH.DAT). */
#include "fw.h"

/* Open the player high-score table. */
FW_FTHgh::FW_FTHgh(char *filename) : FW_Btv(filename, sizeof(Score))
{
    info = (Position *)alczer(nterms * sizeof(Position));
}

/* Credit points and update the personal best. */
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

/* Find the score record by account name. */
Score *FW_FTHgh::find(char *userid)
{
    if (queryEQ(userid, 0)) {
        absRec(&rec, 0);
        return &rec;
    }
    memset(&rec, 0, sizeof(rec));
    return NULL;
}

/* Start the score scan on the requested key. */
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

/* Continue the score scan from the saved cursor. */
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

/* Count records in the score file. */
long FW_FTHgh::count()
{
    long total = 0L;  /* running total */
    Score each;  /* amount per player */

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

/* Remove the player score record. */
int FW_FTHgh::erase(char *userid)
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

/* Reset the cumulative scores. */
long FW_FTHgh::clearScores()
{
    long total = 0L;  /* running total */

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

/* Reset all personal best scores. */
long FW_FTHgh::clearBest()
{
    long total = 0L;  /* running total */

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

/* Release the high-score table state. */
FW_FTHgh::~FW_FTHgh()
{
    free(info);
}
