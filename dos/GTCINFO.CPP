/* GTCINFO.CPP: what the game keeps for each channel. */
#include "fw.h"

/* Initialize the terminal state and per-user flags. */
GTCInfo::GTCInfo()
{
    status = 0;
    flags = (char *)alczer(nterms);
    room = 0L;
}

/* Release the terminal state. */
GTCInfo::~GTCInfo()
{
    free(flags);
}

/* Reserve an unused game callback. */
void unused()
{
}
