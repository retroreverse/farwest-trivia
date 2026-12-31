/* FW_LOG.CPP: the log file for technical support. */
#include "gcomm.h"
#include <io.h>
#include "FW_LOG.H"

#define NAMSIZ 80                   /* size of the names below             */

static CHAR logname[NAMSIZ]="FW_LOG.LOG";  /* logname text */
static CHAR support[NAMSIZ]="Farwest BBS";  /* support text */
static INT opened=0;  /* file open flag */

/* Check for the named file. */
static INT file_exists(const CHAR *fname)
{
     if (access(fname,4) == 0) {
          return(1);
     }
     return(0);
}

/* Copy the name within the destination limit. */
static VOID copy_name(CHAR *dst,const CHAR *src,INT size)
{
     stzcpy(dst,src,size);
}

/* Open the log. */
VOID open_log(const CHAR *fname,const CHAR *vendor)
{
     if (!opened) {
          copy_name(logname,fname,sizeof(logname));
          copy_name(support,vendor,sizeof(support));
     }
     opened=1;
}

/* Append a formatted support log entry. */
INT write_log(const CHAR *product,const CHAR *version,const CHAR *fmt,...)
{
     static CHAR buffer[512];  /* working storage */
     va_list ap;
     FILE *fp;  /* open stream */
     INT rc;

     if (file_exists(logname)) {
          if ((fp=fopen(logname,"at")) != NULL) {
               fprintf(fp,"%s %s: %s %s: ",ncedat(today()),nctime(now()),product,version);
               va_start(ap,fmt);
               vsprintf(buffer,fmt,ap);
               va_end(ap);
               rc=fprintf(fp,"%s\n",buffer);
               fclose(fp);
          }
          else {
               return(-1);
          }
     }
     else {
          if ((fp=fopen(logname,"wt")) != NULL) {
               fprintf(fp,":\n");
               fprintf(fp,": File: %s\n",logname);
               fprintf(fp,": Date: %s\n",ncedat(today()));
               fprintf(fp,":\n");
               fprintf(fp,": Comments: This file contains a log of information that may be useful\n");
               fprintf(fp,":           when phoning %s for technical support.  Please do\n",support);
               fprintf(fp,":           not edit or erase this file.\n");
               fprintf(fp,":\n");
               fprintf(fp,"%s %s: %s %s: ",ncedat(today()),nctime(now()),product,version);
               va_start(ap,fmt);
               vsprintf(buffer,fmt,ap);
               va_end(ap);
               rc=fprintf(fp,"%s\n",buffer);
               fclose(fp);
          }
          else {
               return(-1);
          }
     }
     return(rc);
}

/* Close the log. */
VOID close_log()
{
     if (opened) {
     }
     opened=0;
}
