/* FW_FTSTS.CPP: running totals of the game. */
#include "gcomm.h"
#include "majorbbs.h"
#include "FW_FTVER.H"
#include "FW_LOG.H"
#include "FW_FTUTL.H"
#include "FW_FTSTS.H"

#line 14 "\wgdev\fw_ftriv\fw_ftsts.cpp"

const CHAR FW_FTSts::comment=';';      /* first character of a comment line */

/* Load the game statistics counters. */
FW_FTSts::FW_FTSts(const CHAR *fname)
{
     FILE *fp;  /* open stream */
     LONG pos;  /* position in the file */
     CHAR line[128];  /* text buffer */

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
}

/* Write the game statistics. */
INT FW_FTSts::write_stats()
{
     FILE *fp;  /* open stream */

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
}

/* Restore the initial game state. */
VOID FW_FTSts::reset()
{
     won[0]=0;
     won[1]=0;
     won[2]=0;
     won[3]=0;
     asked=0;
     write_stats();
}

/* Release the statistics state. */
FW_FTSts::~FW_FTSts()
{
     write_stats();
}
