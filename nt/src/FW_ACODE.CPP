/* FW_ACODE.CPP: check of the activation code. */
#include "gcomm.h"
#include "majorbbs.h"
#include "FW_ACODE.H"

#define CODSIZ 13                   /* size of an activation code          */
#define CODBASE 23                  /* its digits are in base 23           */

/* Initialize the registration checker. */
FW_ACode::FW_ACode()
{
     strcpy(product,"FWDPI3NT");
}

/* Check the supplied registration value. */
GBOOL FW_ACode::check(const CHAR *code)
{
     CHAR text[CODSIZ];  /* message text */
     ULONG value,sum,diff,term;  /* working value */
     SHORT i,n,digit;
     INT p,b;

     i=strlen(code)-1;              /* the last character is a check digit */
     if (i <= 0) {
          return(FALSE);
     }
     memset(text,0,sizeof(text));
     strncpy(text,code,i);
     strupr(text);
     value=strtoul(text,NULL,CODBASE);
     sum=0;
     for (i=0 ; i < 8 ; i++) {
          p=(UCHAR)product[i];
          b=(UCHAR)bturno[i];
          term=b*b*p+5*b*p+p*p*b+23;
          term*=term;
          sum+=term;
     }
     value^=strtoul(bturno,NULL,10);
     diff=value^sum;
     value^=diff;
     if (sum == value) {
          SHORT j;

          memset(text,0,10);
          ultoa(value,text,10);
          digit=0;
          n=strlen(text);
          if (n > 12) {
               n=12;
          }
          for (j=0 ; j < n ; j++) {
               digit+=(UCHAR)text[j]-'0';
          }
          digit=digit%10+'0';
          n=strlen(code);
          b=(UCHAR)code[n-1];
          if (b == digit && diff == 0) {
               return(TRUE);
          }
          return(FALSE);
     }
     return(FALSE);
}

/* Require no additional cleanup on destruction. */
FW_ACode::~FW_ACode()
{
}
