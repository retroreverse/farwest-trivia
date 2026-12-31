/* GTCINFO.CPP: what the teleconference knows of one terminal. */
#include "gcomm.h"
#include "majorbbs.h"
#include "GTCINFO.H"

GTCInfo::GTCInfo()
{
     status=0;
     bits=(CHAR *)alczer(nterms);
     channel=0;
}

GTCInfo::~GTCInfo()
{
     galfree(bits);
}
