/* FW_FTHGH.H: the scores of all players. */
#ifndef FW_FTHGH_H
#define FW_FTHGH_H

#include "FW_BTV.H"

struct ftscore {                    /* record of FW_FTRIV.DAT              */
     CHAR userid[UIDSIZ];           /*   player                            */
     ULONG score;                   /*   points since the last clearing    */
     ULONG best;                    /*   personal best                     */
};

struct ftcursor {                   /* place of a terminal in the file     */
     LONG position;                 /*   absolute position                 */
     INT type;                      /*   key: by score or by best          */
};

class FW_FTHgh : FW_Btv {
public:
     struct ftscore rec;            /*   current record                    */
     struct ftcursor *info;         /*   one per terminal                  */

     FW_FTHgh(const CHAR *fname);
     VOID post(const CHAR *userid,ULONG points);
     struct ftscore *find(const CHAR *userid);
     struct ftscore *get_first(INT type);
     struct ftscore *get_next();
     INT count();
     INT drop(const CHAR *userid);
     INT clear_scores();
     INT clear_best();
     virtual ~FW_FTHgh();
};

#endif
