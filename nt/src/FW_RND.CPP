/* FW_RND.CPP: random numbers. */
#include "gcomm.h"
#include "FW_RND.H"

FW_Rnd::FW_Rnd()
{
     srand((UINT)time(NULL));
}

FW_Rnd::FW_Rnd(USHORT start)
{
     srand(start);
}

INT FW_Rnd::next()
{
     return(rand());
}

FW_Rnd::~FW_Rnd()
{
}
