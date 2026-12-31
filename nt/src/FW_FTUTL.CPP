/* FW_FTUTL.CPP: helpers. */
#include "gcomm.h"
#include "majorbbs.h"
#include "FW_FTVER.H"
#include "FW_FTUTL.H"

static const CHAR *banner[] = {     /* shown for the version command       */
     " ", PRODUCT, " ", "Version " VERSION, " ",
     "Copyright (c) 1992-1997 by Farwest BBS", "All Rights Reserved", " ", ""
};

VOID show_version()
{
     INT i;

     for (i=0 ; *banner[i] != '\0' ; i++) {
          pmlt(spr("\x1b[0;1;37m%c%2ds%cs\n",'%',(usaptr->scnwid-strlen(banner[i]))/2,'%')," ",banner[i]);
     }
}

const CHAR *yes_no(INT flag)
{
     return(flag ? "YES" : "NO");
}

const CHAR *place_name(INT place)
{
     static CHAR name[16];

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

GBOOL valid_user(const CHAR *userid)
{
     GBOOL valid=FALSE;

     dfaSetBlk(accbb);
     if (dfaAcqEQ(NULL,userid,0) && !(((struct usracc *)accbb->data)->flags&DELTAG)) {
          valid=TRUE;
     }
     dfaRstBlk();
     return(valid);
}

INT close_file(FILE **fp)
{
     INT rc=0;

     if (*fp != NULL && (rc=fclose(*fp)) == 0) {
          *fp=NULL;
     }
     return(rc);
}

CHAR *trim_right(CHAR *s)
{
     INT i;

     i=strlen(s);
     while (i > 0 && isspace((UCHAR)s[--i])) {
          s[i]='\0';
     }
     return(s);
}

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

GBOOL find_file(const CHAR *path)
{
     struct ffblk fb;

     return(fnd1st(&fb,path,FAMDIR));
}
