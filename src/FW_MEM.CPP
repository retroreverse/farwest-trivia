/* FW_MEM.CPP: memory from the server. */
#include "gcomm.h"

VOID *fwalloc(UINT size)
{
     return(alcmem(size));
}
