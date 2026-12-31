/* FW_DEBUG.CPP: messages for a debugger. */
#include <windows.h>
#include "gcomm.h"

/* Format a diagnostic for the support log. */
VOID debug_printf(const CHAR *fmt,...)
{
     static CHAR buffer[512];  /* working storage */
     va_list ap;

     va_start(ap,fmt);
     vsprintf(buffer,fmt,ap);
     va_end(ap);
     strcat(buffer,"\n");
     OutputDebugString(buffer);
}
