/* FW_RND.CPP: random numbers. */
#include "gcomm.h"
#include "FW_RND.H"

/* Initialize the random number source. */
FW_Rnd::FW_Rnd()
{
     srand((UINT)time(NULL));
}

/* Initialize the random number source. */
FW_Rnd::FW_Rnd(USHORT start)
{
     srand(start);
}

/* Return the next pseudorandom value. */
INT FW_Rnd::next()
{
     return(rand());
}

/* Require no additional cleanup on destruction. */
FW_Rnd::~FW_Rnd()
{
}
