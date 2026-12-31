/* Farwest Trivia DOS and NT terminal routines. */
#ifdef GCWINNT
/* GTCINFO.CPP: what the teleconference knows of one terminal. */
#include "gcomm.h"
#include "majorbbs.h"
#include "GTCINFO.H"
#else
/* GTCINFO.CPP: what the game keeps for each channel. */
#include "fw.h"
#endif

/* Initialize the terminal state and per-user flags. */
GTCInfo::GTCInfo()
{
#ifdef GCWINNT
     status=0;
     bits=(CHAR *)alczer(nterms);
     channel=0;
#else
    status = 0;
    flags = (char *)alczer(nterms);
    room = 0L;
#endif
}

/* Release the terminal state. */
GTCInfo::~GTCInfo()
{
#ifdef GCWINNT
     galfree(bits);
#else
    free(flags);
#endif
}
#ifndef GCWINNT

/* Reserve an unused game callback. */
void unused()
{
}
#endif
