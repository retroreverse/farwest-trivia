/* FW_LOG.CPP: the technical-support log of the Farwest modules. */
#include "fw.h"

static char logName[80] = "FW_LOG.LOG";
static char logTitle[80] = "Farwest BBS";
static int  logOpen = 0;
static char logText[512];

int fileExists(char *path)
{
    return access(path, 4) == 0 ? 1 : 0;
}

void copyText(char *dest, char *source, int size)
{
    stzcpy(dest, source, size);
}

void openLog(char *name, char *title)
{
    if (!logOpen) {
        copyText(logName, name, sizeof(logName));
        copyText(logTitle, title, sizeof(logTitle));
    }
    logOpen = 1;
}

int writeLog(char *source, char *topic, char *format, ...)
{
    FILE *fp;
    va_list args;
    int result;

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

void closeLog()
{
    if (logOpen) {
        /* nothing is kept open between two entries */
    }
    logOpen = 0;
}
