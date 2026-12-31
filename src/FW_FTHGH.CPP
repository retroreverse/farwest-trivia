/* Farwest Trivia DOS and NT high-score table routines. */
#ifdef GCWINNT
/* FW_FTHGH.CPP: the scores of all players. */
#include "gcomm.h"
#include "majorbbs.h"
#include "FW_FTVER.H"
#include "FW_LOG.H"
#include "FW_FTHGH.H"
#else
/* FW_FTHGH.CPP: the scores (FW_FTHGH.DAT). */
#include "fw.h"
#endif

#ifdef GCWINNT
/* Open the player high-score table. */
FW_FTHgh::FW_FTHgh(const CHAR *fname) : FW_Btv(fname,sizeof(struct ftscore))
#else
/* Open the player high-score table. */
FW_FTHgh::FW_FTHgh(char *filename) : FW_Btv(filename, sizeof(Score))
#endif
{
#ifdef GCWINNT
     info=(struct ftcursor *)alczer(nterms*sizeof(struct ftcursor));
#else
    info = (Position *)alczer(nterms * sizeof(Position));
#endif
}

#ifdef GCWINNT
/* Credit points and update the personal best. */
VOID FW_FTHgh::post(const CHAR *userid,ULONG points)
#else
/* Credit points and update the personal best. */
void FW_FTHgh::add(char *userid, long points)
#endif
{
#ifdef GCWINNT
     if (query(userid,0)) {
          current(&rec,0);
          rec.score+=points;
          if (rec.score > rec.best) {
               rec.best=rec.score;
          }
          update(&rec);
     }
     else {
          stzcpy(rec.userid,userid,sizeof(rec.userid));
          rec.score=points;
          rec.best=points;
          insert(&rec);
     }
#else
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
#endif
}

#ifdef GCWINNT
/* Find the score record by account name. */
struct ftscore *FW_FTHgh::find(const CHAR *userid)
#else
/* Find the score record by account name. */
Score *FW_FTHgh::find(char *userid)
#endif
{
#ifdef GCWINNT
     if (query(userid,0)) {
          current(&rec,0);
          return(&rec);
     }
     memset(&rec,0,sizeof(rec));
     return(NULL);
#else
    if (queryEQ(userid, 0)) {
        absRec(&rec, 0);
        return &rec;
    }
    memset(&rec, 0, sizeof(rec));
    return NULL;
#endif
}

#ifdef GCWINNT
/* Start the score scan on the selected key. */
struct ftscore *FW_FTHgh::get_first(INT type)
#else
/* Start the score scan on the requested key. */
Score *FW_FTHgh::getFirst(int key)
#endif
{
#ifdef GCWINNT
     if (query_last(type)) {
          current(&rec,type);
          info[usrnum].position=position();
          info[usrnum].type=type;
          return(&rec);
     }
     memset(&rec,0,sizeof(rec));
     return(NULL);
#else
    if (queryHI(key)) {
        absRec(&rec, key);
        info[usrnum].at = absolute();
        info[usrnum].key = key;
        return &rec;
    }
    memset(&rec, 0, sizeof(rec));
    return NULL;
#endif
}

#ifdef GCWINNT
/* Continue the score scan at the saved position. */
struct ftscore *FW_FTHgh::get_next()
#else
/* Continue the score scan from the saved cursor. */
Score *FW_FTHgh::getNext()
#endif
{
#ifdef GCWINNT
     if (acquire_at(&rec,info[usrnum].position,info[usrnum].type)) {
          if (query_prev()) {
               current(&rec,info[usrnum].type);
               info[usrnum].position=position();
               return(&rec);
          }
     }
     else {
          write_log(PRODUCT,VERSION,"FW_FTHgh::get_next(): Acquire by absolute position failed! _info[%d].type: %d",usrnum,info[usrnum].type);
     }
     memset(&rec,0,sizeof(rec));
     return(NULL);
#else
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
#endif
}

#ifdef GCWINNT
/* Count records in the score file. */
INT FW_FTHgh::count()
#else
/* Count records in the score file. */
long FW_FTHgh::count()
#endif
{
#ifdef GCWINNT
     struct ftscore tmp;
     INT n=0;
#else
    long total = 0L;  /* running total */
    Score each;  /* amount per player */
#endif

#ifdef GCWINNT
     if (step_first(&tmp)) {
          if (tmp.score != 0) {
               n++;
          }
          while (step_next(&tmp)) {
               if (tmp.score != 0) {
                    n++;
               }
          }
     }
     return(n);
#else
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
#endif
}

#ifdef GCWINNT
/* Remove the player score record. */
INT FW_FTHgh::drop(const CHAR *userid)
#else
/* Remove the player score record. */
int FW_FTHgh::erase(char *userid)
#endif
{
#ifdef GCWINNT
     INT found=0;  /* match indicator */
#else
    int found;  /* match indicator */
#endif

#ifdef GCWINNT
     if (query(userid,0)) {
          current(NULL,0);
          remove();
          found=1;
     }
     return(found);
#else
    found = 0;
    if (queryEQ(userid, 0)) {
        absRec(NULL, 0);
        remove();
        found = 1;
    }
    return found;
#endif
}

#ifdef GCWINNT
/* Reset the cumulative scores. */
INT FW_FTHgh::clear_scores()
#else
/* Reset the cumulative scores. */
long FW_FTHgh::clearScores()
#endif
{
#ifdef GCWINNT
     INT n=0;
#else
    long total = 0L;  /* running total */
#endif

#ifdef GCWINNT
     if (query_first(0)) {
          do {
               n++;
               current(&rec,0);
               rec.score=0;
               update(&rec);
          } while (query_next());
     }
     return(n);
#else
    if (queryLO(0)) {
        do {
            total++;
            absRec(&rec, 0);
            rec.score = 0L;
            update(&rec);
        } while (queryNX());
    }
    return total;
#endif
}

#ifdef GCWINNT
/* Reset all personal best scores. */
INT FW_FTHgh::clear_best()
#else
/* Reset all personal best scores. */
long FW_FTHgh::clearBest()
#endif
{
#ifdef GCWINNT
     INT n=0;
#else
    long total = 0L;  /* running total */
#endif

#ifdef GCWINNT
     if (query_first(0)) {
          do {
               n++;
               current(&rec,0);
               rec.best=0;
               update(&rec);
          } while (query_next());
     }
     return(n);
#else
    if (queryLO(0)) {
        do {
            total++;
            absRec(&rec, 0);
            rec.best = 0L;
            update(&rec);
        } while (queryNX());
    }
    return total;
#endif
}

/* Release the high-score table state. */
FW_FTHgh::~FW_FTHgh()
{
#ifdef GCWINNT
     galfree(info);
#else
    free(info);
#endif
}
