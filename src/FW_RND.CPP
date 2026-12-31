/* FW_RND.CPP: random numbers. */
#ifdef GCWINNT
#include "gcomm.h"
#include "FW_RND.H"
#else
#include "fw.h"
#endif

FW_Rnd::FW_Rnd()
{
#ifdef GCWINNT
     srand((UINT)time(NULL));
#else
    srand((unsigned)time(NULL));
#endif
}

#ifdef GCWINNT
FW_Rnd::FW_Rnd(USHORT start)
#else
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
INT FW_Rnd::next()
#else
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
FW_Rnd::~FW_Rnd()
{
}
#else
FW_Rnd::~FW_Rnd() { }
#endif
