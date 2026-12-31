/* FW_FTSTS.CPP: how many questions were asked and answered, kept in a file. */
#include "fw.h"

char far comment = ';';                 /* not used */

/* Load the game statistics counters. */
FW_FTSts::FW_FTSts(char *name)
{
    FILE *fp;  /* open stream */
    long start;  /* starting position */
    char *got;  /* received count */
    char line[128];  /* text buffer */

    stzcpy(filename, name, sizeof(filename));
    memset(count, 0, sizeof(count));
    if ((fp = fopen(name, "rb")) != NULL) {
        do {
            start = ftell(fp);
            got = fgets(line, sizeof(line) - 1, fp);
        } while (got != NULL && line[0] == ';');
        fseek(fp, start, SEEK_SET);
        fread(count, sizeof(long), 10, fp);
        closeFile(&fp);
    }
}

/* Write the game totals to disk. */
int FW_FTSts::write()
{
    FILE *fp;  /* open stream */

    if ((fp = fopen(filename, "wb")) == NULL) {
#line 53 "\wgdev\fw_ftriv\fw_ftsts.cpp"
        writeLog(FW_NAME, "%s:, Line %d: FW_FTSts::write_stats(): Cannot open \"%s\" for writing", __FILE__, __LINE__, filename);
        return 0;
    }
    fprintf(fp, ";\r\n");
    fprintf(fp, "; File: %s\r\n", filename);
    fprintf(fp, "; Date: %s\r\n", ncedat(today()));
    fprintf(fp, ";\r\n");
    fprintf(fp, "; Comments: This file contains the statistics for Farwest Trivia. Please\r\n");
    fprintf(fp, ";           do not edit or delete!\r\n");
    fprintf(fp, ";\r\n");
    fwrite(count, sizeof(long), 10, fp);
    closeFile(&fp);
    return 1;
}

/* Reset the stored state for the next use. */
void FW_FTSts::clear()
{
    count[0] = 0L;
    count[1] = 0L;
    count[2] = 0L;
    count[3] = 0L;
    count[4] = 0L;
    write();
}

/* Release the statistics state. */
FW_FTSts::~FW_FTSts()
{
    write();
}
