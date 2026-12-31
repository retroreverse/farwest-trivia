/* Farwest Trivia DOS and NT registration routines. */
#ifdef GCWINNT
/* FW_ACODE.CPP: check of the activation code. */
#include "gcomm.h"
#include "majorbbs.h"
#include "FW_ACODE.H"
#else
/* FW_ACODE.CPP: the activation code of this system (its registration number and the module's key). */
#include "fw.h"
#endif

#ifdef GCWINNT
#define CODSIZ 13                   /* size of an activation code          */
#define CODBASE 23                  /* its digits are in base 23           */
#else
/* Raise the integer base to the given exponent. */
static long power(int base, int exponent)
{
    int i;
    long result;  /* operation status */

    if (exponent == 0) {
        return 1L;
    }
    result = base;
    for (i = 1; i < exponent; i++) {
        result *= base;
    }
    return result;
}

/* Convert the number from the supplied base. */
static long fromBase(char *digits, int base)
{
    int length, i;  /* byte count */
    long result = 0L, digit;  /* accumulated number and current digit */

    if (base < 2 || base > 36) {
        return 0L;
    }
    strupr(digits);
    length = strlen(digits);
    for (i = 0; i < length; i++) {
        char c = digits[length - 1 - i];
        digit = c >= '0' && c <= '9' ? c - '0' : c - 'A' + 10;
        result += digit * power(base, i);
    }
    return result;
}
#endif

/* Initialize the registration checker. */
FW_ACode::FW_ACode()
{
#ifdef GCWINNT
     strcpy(product,"FWDPI3NT");
#else
    strcpy(key, "FWDPI3DS");
#endif
}

#ifdef GCWINNT
/* Check the supplied registration value. */
GBOOL FW_ACode::check(const CHAR *code)
#else
/* Check the supplied registration value. */
int FW_ACode::check(char *code)
#endif
{
#ifdef GCWINNT
     CHAR text[CODSIZ];  /* message text */
     ULONG value,sum,diff,term;  /* working value */
     SHORT i,n,digit;
     INT p,b;
#else
    int i;
    unsigned long k, r, given, value, sum, rest;
    char digits[13];  /* digits text */
#endif

#ifdef GCWINNT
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
#else
    i = strlen(code) - 1;
    if (i > 0) {
        memset(digits, 0, sizeof(digits));
        strncpy(digits, code, i);
        strupr(digits);
        given = fromBase(digits, 23);
        sum = 0L;
        for (i = 0; i < 8; i++) {
            k = key[i];
            r = bturno[i];
            value = k * (r * r) + 5L * (r * k) + r * (k * k) + 23;
            value *= value;
            sum += value;
        }
        r = fromBase(bturno, 10);
        given ^= r;
        rest = sum ^ given;
        given ^= rest;
        if (sum == given) {
            int n, last;  /* count and final position */
#endif

#ifdef GCWINNT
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
#else
            memset(digits, 0, 10);
            ultoa(given, digits, 10);
            i = 0;
            last = strlen(digits);
            if (last > 12) {
                last = 12;
            }
            for (n = 0; n < last; n++) {
                i += digits[n] - '0';
            }
            i = i % 10 + '0';
            last = strlen(code);
            if (code[last - 1] == i && rest == 0L) {
                return 1;
            }
        }
    }
    return 0;
#endif
}

#ifdef GCWINNT
/* Require no additional cleanup on destruction. */
FW_ACode::~FW_ACode()
{
}
#else
/* Require no additional cleanup on destruction. */
FW_ACode::~FW_ACode() { }
#endif
