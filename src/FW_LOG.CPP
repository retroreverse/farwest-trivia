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
static char logName[80] = "FW_LOG.LOG";
static char logTitle[80] = "Farwest BBS";
static int  logOpen = 0;
static char logText[512];
#endif

#ifdef GCWINNT
static CHAR logname[NAMSIZ]="FW_LOG.LOG";
static CHAR support[NAMSIZ]="Farwest BBS";
static INT opened=0;

static INT file_exists(const CHAR *fname)
#else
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
static VOID copy_name(CHAR *dst,const CHAR *src,INT size)
#else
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
VOID open_log(const CHAR *fname,const CHAR *vendor)
#else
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
INT write_log(const CHAR *product,const CHAR *version,const CHAR *fmt,...)
#else
int writeLog(char *source, char *topic, char *format, ...)
#endif
{
#ifdef GCWINNT
     static CHAR buffer[512];
     va_list ap;
     FILE *fp;
     INT rc;
#else
    FILE *fp;
    va_list args;
    int result;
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
VOID close_log()
#else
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
