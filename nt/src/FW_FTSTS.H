/* FW_FTSTS.H: running totals of the game, kept in a text file. */
#ifndef FW_FTSTS_H
#define FW_FTSTS_H

#define MAXHNT 4                    /* a question ends after three hints  */

class FW_FTSts {
public:
     LONG won[MAXHNT];              /*   answered, per hints given         */
     LONG asked;                    /*   questions asked                   */
     LONG totwon[MAXHNT];           /*   won[] since the game was installed*/
     LONG totask;                   /*   asked since the installation      */
     CHAR path[_MAX_PATH];          /*   name of the statistics file       */

     static const CHAR comment;     /*   first character of a comment line */

     FW_FTSts(const CHAR *fname);
     VOID add_question() { asked++; totask++; }
     VOID add_win(INT hints) { won[hints]++; totwon[hints]++; }
     INT write_stats();
     VOID reset();
     ~FW_FTSts();
};

#endif
