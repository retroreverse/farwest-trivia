/* Farwest Trivia DOS and NT statistics routines. */
#ifdef GCWINNT
/* FW_FTSTS.CPP: running totals of the game. */
#include "gcomm.h"
#include "majorbbs.h"
#include "FW_FTVER.H"
#include "FW_LOG.H"
#include "FW_FTUTL.H"
#include "FW_FTSTS.H"
#else
/* FW_FTSTS.CPP: how many questions were asked and answered, kept in a file. */
#include "fw.h"
#endif

#ifdef GCWINNT
#line 14 "\wgdev\fw_ftriv\fw_ftsts.cpp"
#else
char far comment = ';';                 /* not used */
#endif

#ifdef GCWINNT
const CHAR FW_FTSts::comment=';';      /* first character of a comment line */

/* Load the game statistics counters. */
FW_FTSts::FW_FTSts(const CHAR *fname)
#else
/* Load the game statistics counters. */
FW_FTSts::FW_FTSts(char *name)
#endif
{
#ifdef GCWINNT
     FILE *fp;  /* open stream */
     LONG pos;  /* position in the file */
     CHAR line[128];  /* text buffer */
#else
    FILE *fp;  /* open stream */
    long start;  /* starting position */
    char *got;  /* received count */
    char line[128];  /* text buffer */
#endif

#ifdef GCWINNT
     stzcpy(path,fname,sizeof(path));
     memset(this,0,10*sizeof(LONG));
     if ((fp=fopen(fname,"rb")) != NULL) {
          do {
               pos=ftell(fp);
          } while (fgets(line,sizeof(line)-1,fp) != NULL && line[0] == comment);
          fseek(fp,pos,SEEK_SET);
          fread(this,sizeof(LONG),10,fp);
          close_file(&fp);
     }
#else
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
#endif
}

#ifdef GCWINNT
/* Write the game statistics. */
INT FW_FTSts::write_stats()
#else
/* Write the game totals to disk. */
int FW_FTSts::write()
#endif
{
#ifdef GCWINNT
     FILE *fp;  /* open stream */
#else
    FILE *fp;  /* open stream */
#endif

#ifdef GCWINNT
     if ((fp=fopen(path,"wb")) == NULL) {
#line 53
          write_log(PRODUCT,"%s:, Line %d: FW_FTSts::write_stats(): Cannot open \"%s\" for writing",__FILE__,__LINE__,path);
          return(0);
     }
     fprintf(fp,";\r\n");
     fprintf(fp,"; File: %s\r\n",path);
     fprintf(fp,"; Date: %s\r\n",ncedat(today()));
     fprintf(fp,";\r\n");
     fprintf(fp,"; Comments: This file contains the statistics for Farwest Trivia. Please\r\n");
     fprintf(fp,";           do not edit or delete!\r\n");
     fprintf(fp,";\r\n");
     fwrite(this,sizeof(LONG),10,fp);
     close_file(&fp);
     return(1);
#else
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
#endif
}

#ifdef GCWINNT
/* Restore the initial game state. */
VOID FW_FTSts::reset()
#else
/* Reset the stored state for the next use. */
void FW_FTSts::clear()
#endif
{
#ifdef GCWINNT
     won[0]=0;
     won[1]=0;
     won[2]=0;
     won[3]=0;
     asked=0;
     write_stats();
#else
    count[0] = 0L;
    count[1] = 0L;
    count[2] = 0L;
    count[3] = 0L;
    count[4] = 0L;
    write();
#endif
}

/* Release the statistics state. */
FW_FTSts::~FW_FTSts()
{
#ifdef GCWINNT
     write_stats();
#else
    write();
#endif
}
