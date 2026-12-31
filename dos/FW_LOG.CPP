/* FW_LOG.CPP: the technical-support log of the Farwest modules. */
#include "fw.h"

static char logName[80] = "FW_LOG.LOG";  /* support log filename */
static char logTitle[80] = "Farwest BBS";  /* support log heading */
static int  logOpen = 0;  /* log open flag */
static char logText[512];  /* log text text */

/* Check for the named file. */
int fileExists(char *path)
{
    return access(path, 4) == 0 ? 1 : 0;
}

/* Copy the text within the destination limit. */
void copyText(char *dest, char *source, int size)
{
    stzcpy(dest, source, size);
}

/* Open the log. */
void openLog(char *name, char *title)
{
    if (!logOpen) {
        copyText(logName, name, sizeof(logName));
        copyText(logTitle, title, sizeof(logTitle));
    }
    logOpen = 1;
}

/* Append a formatted support log entry. */
int writeLog(char *source, char *topic, char *format, ...)
{
    FILE *fp;  /* open stream */
    va_list args;  /* variable argument list */
    int result;  /* operation status */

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
}

/* Close the log. */
void closeLog()
{
    if (logOpen) {
        /* nothing is kept open between two entries */
    }
    logOpen = 0;
}
