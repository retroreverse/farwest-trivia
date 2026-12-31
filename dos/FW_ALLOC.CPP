/* FW_ALLOC.CPP: memory from the server; nothing in this module uses it.  It is a unit of its own: in the
 * original its relocations stand apart from those of FW_ACODE. */
#include "fw.h"

/* Allocate storage for the trivia module. */
void *allocate(unsigned size)
{
    return alcmem(size);
}
