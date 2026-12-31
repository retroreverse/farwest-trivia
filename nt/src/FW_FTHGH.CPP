/* FW_FTHGH.CPP: the scores of all players. */
#include "gcomm.h"
#include "majorbbs.h"
#include "FW_FTVER.H"
#include "FW_LOG.H"
#include "FW_FTHGH.H"

/* Open the player high-score table. */
FW_FTHgh::FW_FTHgh(const CHAR *fname) : FW_Btv(fname,sizeof(struct ftscore))
{
     info=(struct ftcursor *)alczer(nterms*sizeof(struct ftcursor));
}

/* Credit points and update the personal best. */
VOID FW_FTHgh::post(const CHAR *userid,ULONG points)
{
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
}

/* Find the score record by account name. */
struct ftscore *FW_FTHgh::find(const CHAR *userid)
{
     if (query(userid,0)) {
          current(&rec,0);
          return(&rec);
     }
     memset(&rec,0,sizeof(rec));
     return(NULL);
}

/* Start the score scan on the selected key. */
struct ftscore *FW_FTHgh::get_first(INT type)
{
     if (query_last(type)) {
          current(&rec,type);
          info[usrnum].position=position();
          info[usrnum].type=type;
          return(&rec);
     }
     memset(&rec,0,sizeof(rec));
     return(NULL);
}

/* Continue the score scan at the saved position. */
struct ftscore *FW_FTHgh::get_next()
{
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
}

/* Count records in the score file. */
INT FW_FTHgh::count()
{
     struct ftscore tmp;
     INT n=0;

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
}

/* Remove the player score record. */
INT FW_FTHgh::drop(const CHAR *userid)
{
     INT found=0;  /* match indicator */

     if (query(userid,0)) {
          current(NULL,0);
          remove();
          found=1;
     }
     return(found);
}

/* Reset the cumulative scores. */
INT FW_FTHgh::clear_scores()
{
     INT n=0;

     if (query_first(0)) {
          do {
               n++;
               current(&rec,0);
               rec.score=0;
               update(&rec);
          } while (query_next());
     }
     return(n);
}

/* Reset all personal best scores. */
INT FW_FTHgh::clear_best()
{
     INT n=0;

     if (query_first(0)) {
          do {
               n++;
               current(&rec,0);
               rec.best=0;
               update(&rec);
          } while (query_next());
     }
     return(n);
}

/* Release the high-score table state. */
FW_FTHgh::~FW_FTHgh()
{
     galfree(info);
}
