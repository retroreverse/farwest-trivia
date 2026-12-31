/* FW_RND.CPP: random numbers. */
#include "fw.h"

/* Initialize the random number source. */
FW_Rnd::FW_Rnd()
{
    srand((unsigned)time(NULL));
}

/* Initialize the random number source. */
FW_Rnd::FW_Rnd(int seed)
{
    srand(seed);
}

/* Return the next pseudorandom value. */
unsigned FW_Rnd::next()
{
    return rand();
}

/* Require no additional cleanup on destruction. */
FW_Rnd::~FW_Rnd() { }
