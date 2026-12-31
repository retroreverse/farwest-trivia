/* FW_FTRIV.H: what the module shares with the game. */
#ifndef FW_FTRIV_H
#define FW_FTRIV_H

#include "FW_FTCFG.H"
#include "FW_ACODE.H"

#define MODULE "FW_FTRIV"           /* name of the module and its agent    */

extern INT (*getfid)(const CHAR *forum); /* number of a forum; 0 = no such */
extern INT modnum;                  /* number of this module               */
extern HMCVFILE msgbank;            /* FW_FTRIV.MCV                        */
extern Level3 keys;                 /* access keys                         */
extern Level4 options;              /* game options                        */
extern struct ftscore *standings;   /* the Top Player List                 */
extern struct module ftriv;         /* interface to the server             */
extern FW_ACode *checker;           /* check of the activation code        */

VOID tick(VOID);                    /* once a second                       */

extern "C" {                        /* services for other modules          */
VOID EXPORT FW_ftriv_forget(INT unum,INT other);
VOID EXPORT FW_ftriv_remember(INT unum,INT other);
INT EXPORT FW_ftriv_forgotten(INT unum,INT other);
VOID EXPORT FW_ftriv_ignore(INT unum,INT other);
VOID EXPORT FW_ftriv_notice(INT unum,INT other);
INT EXPORT FW_ftriv_ignored(INT unum,INT other);
}

#endif
