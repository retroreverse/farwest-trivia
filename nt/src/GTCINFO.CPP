/* GTCINFO.CPP: what the teleconference knows of one terminal. */
#include "gcomm.h"
#include "majorbbs.h"
#include "GTCINFO.H"

/* Initialize the terminal state and per-user flags. */
GTCInfo::GTCInfo()
{
     status=0;
     bits=(CHAR *)alczer(nterms);
     channel=0;
}

/* Release the terminal state. */
GTCInfo::~GTCInfo()
{
     galfree(bits);
}
