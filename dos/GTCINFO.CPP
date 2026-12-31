/* GTCINFO.CPP: what the game keeps for each channel. */
#include "fw.h"

GTCInfo::GTCInfo()
{
    status = 0;
    flags = (char *)alczer(nterms);
    room = 0L;
}

GTCInfo::~GTCInfo()
{
    free(flags);
}

void unused()
{
}
