/* FW_RND.CPP: random numbers. */
#include "fw.h"

FW_Rnd::FW_Rnd()
{
    srand((unsigned)time(NULL));
}

FW_Rnd::FW_Rnd(int seed)
{
    srand(seed);
}

unsigned FW_Rnd::next()
{
    return rand();
}

FW_Rnd::~FW_Rnd() { }
