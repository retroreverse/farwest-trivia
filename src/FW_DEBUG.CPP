/* FW_DEBUG.CPP: messages for a debugger. */
#include <windows.h>
#include "gcomm.h"

VOID debug_printf(const CHAR *fmt,...)
{
     static CHAR buffer[512];
     va_list ap;

     va_start(ap,fmt);
     vsprintf(buffer,fmt,ap);
     va_end(ap);
     strcat(buffer,"\n");
     OutputDebugString(buffer);
}
