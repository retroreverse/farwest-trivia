/* FW_ACODE.CPP: the activation code of this system (its registration number and the module's key). */
#include "fw.h"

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

/* Initialize the registration checker. */
FW_ACode::FW_ACode()
{
    strcpy(key, "FWDPI3DS");
}

/* Check the supplied registration value. */
int FW_ACode::check(char *code)
{
    int i;
    unsigned long k, r, given, value, sum, rest;
    char digits[13];  /* digits text */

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
}

/* Require no additional cleanup on destruction. */
FW_ACode::~FW_ACode() { }
