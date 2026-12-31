/* Farwest Trivia DOS and NT support log routines. */
#ifdef GCWINNT
/* FW_LOG.CPP: the log file for technical support. */
#include "gcomm.h"
#include <io.h>
#include "FW_LOG.H"
#else
/* FW_LOG.CPP: the technical-support log of the Farwest modules. */
#include "fw.h"
#endif

#ifdef GCWINNT
#define NAMSIZ 80                   /* size of the names below             */
#else
static char logName[80] = "FW_LOG.LOG";  /* support log filename */
static char logTitle[80] = "Farwest BBS";  /* support log heading */
static int  logOpen = 0;  /* log open flag */
static char logText[512];  /* log text text */
#endif

#ifdef GCWINNT
static CHAR logname[NAMSIZ]="FW_LOG.LOG";  /* logname text */
static CHAR support[NAMSIZ]="Farwest BBS";  /* support text */
static INT opened=0;  /* file open flag */

/* Check for the named file. */
static INT file_exists(const CHAR *fname)
#else
/* Check for the named file. */
int fileExists(char *path)
#endif
{
#ifdef GCWINNT
     if (access(fname,4) == 0) {
          return(1);
     }
     return(0);
#else
    return access(path, 4) == 0 ? 1 : 0;
#endif
}

#ifdef GCWINNT
/* Copy the name within the destination limit. */
static VOID copy_name(CHAR *dst,const CHAR *src,INT size)
#else
/* Copy the text within the destination limit. */
void copyText(char *dest, char *source, int size)
#endif
{
#ifdef GCWINNT
     stzcpy(dst,src,size);
#else
    stzcpy(dest, source, size);
#endif
}

#ifdef GCWINNT
/* Open the log. */
VOID open_log(const CHAR *fname,const CHAR *vendor)
#else
/* Open the log. */
void openLog(char *name, char *title)
#endif
{
#ifdef GCWINNT
     if (!opened) {
          copy_name(logname,fname,sizeof(logname));
          copy_name(support,vendor,sizeof(support));
     }
     opened=1;
#else
    if (!logOpen) {
        copyText(logName, name, sizeof(logName));
        copyText(logTitle, title, sizeof(logTitle));
    }
    logOpen = 1;
#endif
}

#ifdef GCWINNT
/* Append a formatted support log entry. */
INT write_log(const CHAR *product,const CHAR *version,const CHAR *fmt,...)
#else
/* Append a formatted support log entry. */
int writeLog(char *source, char *topic, char *format, ...)
#endif
{
#ifdef GCWINNT
     static CHAR buffer[512];  /* working storage */
     va_list ap;
     FILE *fp;  /* open stream */
     INT rc;
#else
    FILE *fp;  /* open stream */
    va_list args;  /* variable argument list */
    int result;  /* operation status */
#endif

#ifdef GCWINNT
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
#else
    if (fileExists(logName)) {
        if ((fp = fopen(logName, "at")) != NULL) {
            fprintf(fp, "%s %s: %s %s: ", ncedat(today()), nctime(now()), source, topic);
            va_start(args, format);
            vsprintf(logText, format, args);
            va_end(args);
            result = fprintf(fp, "%s\n", logText);
            fclose(fp);
        }
        else {
            return -1;
        }
    }
    else {
        if ((fp = fopen(logName, "wt")) != NULL) {
            fprintf(fp, ":\n");
            fprintf(fp, ": File: %s\n", logName);
            fprintf(fp, ": Date: %s\n", ncedat(today()));
            fprintf(fp, ":\n");
            fprintf(fp, ": Comments: This file contains a log of information that may be useful\n");
            fprintf(fp, ":           when phoning %s for technical support.  Please do\n", logTitle);
            fprintf(fp, ":           not edit or erase this file.\n");
            fprintf(fp, ":\n");
            fprintf(fp, "%s %s: %s %s: ", ncedat(today()), nctime(now()), source, topic);
            va_start(args, format);
            vsprintf(logText, format, args);
            va_end(args);
            result = fprintf(fp, "%s\n", logText);
            fclose(fp);
        }
        else {
            return -1;
        }
    }
    return result;
#endif
}

#ifdef GCWINNT
/* Close the log. */
VOID close_log()
#else
/* Close the log. */
void closeLog()
#endif
{
#ifdef GCWINNT
     if (opened) {
     }
     opened=0;
#else
    if (logOpen) {
        /* nothing is kept open between two entries */
    }
    logOpen = 0;
#endif
}
