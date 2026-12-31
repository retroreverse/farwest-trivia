/* FW_RND.CPP: random numbers. */
#ifdef GCWINNT
#include "gcomm.h"
#include "FW_RND.H"
#else
#include "fw.h"
#endif

/* Initialize the random number source. */
FW_Rnd::FW_Rnd()
{
#ifdef GCWINNT
     srand((UINT)time(NULL));
#else
    srand((unsigned)time(NULL));
#endif
}

#ifdef GCWINNT
/* Initialize the random number source. */
FW_Rnd::FW_Rnd(USHORT start)
#else
/* Initialize the random number source. */
FW_Rnd::FW_Rnd(int seed)
#endif
{
#ifdef GCWINNT
     srand(start);
#else
    srand(seed);
#endif
}

#ifdef GCWINNT
/* Return the next pseudorandom value. */
INT FW_Rnd::next()
#else
/* Return the next pseudorandom value. */
unsigned FW_Rnd::next()
#endif
{
#ifdef GCWINNT
     return(rand());
#else
    return rand();
#endif
}

#ifdef GCWINNT
/* Require no additional cleanup on destruction. */
FW_Rnd::~FW_Rnd()
{
}
#else
/* Require no additional cleanup on destruction. */
FW_Rnd::~FW_Rnd() { }
#endif
