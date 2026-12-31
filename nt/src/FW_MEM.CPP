/* FW_MEM.CPP: memory from the server. */
#include "gcomm.h"

/* Allocate storage for the trivia module. */
VOID *fwalloc(UINT size)
{
     return(alcmem(size));
}
