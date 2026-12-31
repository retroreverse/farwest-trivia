/* FW_FTUTL.CPP: helpers. */
#include "gcomm.h"
#include "majorbbs.h"
#include "FW_FTVER.H"
#include "FW_FTUTL.H"

static const CHAR *banner[] = {     /* shown for the version command       */
     " ", PRODUCT, " ", "Version " VERSION, " ",
     "Copyright (c) 1992-1997 by Farwest BBS", "All Rights Reserved", " ", ""
};

/* Show the version. */
VOID show_version()
{
     INT i;

     for (i=0 ; *banner[i] != '\0' ; i++) {
          pmlt(spr("\x1b[0;1;37m%c%2ds%cs\n",'%',(usaptr->scnwid-strlen(banner[i]))/2,'%')," ",banner[i]);
     }
}

/* Choose the text for a Boolean setting. */
const CHAR *yes_no(INT flag)
{
     return(flag ? "YES" : "NO");
}

/* Format the place earned in the standings. */
const CHAR *place_name(INT place)
{
     static CHAR name[16];  /* display name */

     switch (place) {
     case 1:
          stzcpy(name,"1st",sizeof(name));
          break;
     case 2:
          stzcpy(name,"2nd",sizeof(name));
          break;
     case 3:
          stzcpy(name,"3rd",sizeof(name));
          break;
     default:
          stzcpy(name,spr("%d",place),sizeof(name));
          stzcat(name,"th",sizeof(name));
          break;
     }
     return(name);
}

/* Check whether the named account exists. */
GBOOL valid_user(const CHAR *userid)
{
     GBOOL valid=FALSE;  /* validation result */

     dfaSetBlk(accbb);
     if (dfaAcqEQ(NULL,userid,0) && !(((struct usracc *)accbb->data)->flags&DELTAG)) {
          valid=TRUE;
     }
     dfaRstBlk();
     return(valid);
}

/* Close the file. */
INT close_file(FILE **fp)
{
     INT rc=0;

     if (*fp != NULL && (rc=fclose(*fp)) == 0) {
          *fp=NULL;
     }
     return(rc);
}

/* Remove trailing white space. */
CHAR *trim_right(CHAR *s)
{
     INT i;

     i=strlen(s);
     while (i > 0 && isspace((UCHAR)s[--i])) {
          s[i]='\0';
     }
     return(s);
}

/* Test whether the input contains only digits. */
GBOOL all_digits(const CHAR *s)
{
     INT i;

     for (i=0 ; s[i] != '\0' ; i++) {
          if (!isdigit((UCHAR)s[i])) {
               return(FALSE);
          }
     }
     return(TRUE);
}

/* Find the file. */
GBOOL find_file(const CHAR *path)
{
     struct ffblk fb;  /* file search result */

     return(fnd1st(&fb,path,FAMDIR));
}
