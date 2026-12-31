/* FW_TEXT.CPP: the version banner and small helpers. */
#include "fw.h"

static char *banner[] = {
    " ", FW_NAME, " ", "Version " FW_VERSION, " ", "Copyright (c) 1992-1997 by " FW_AUTHOR, "All Rights Reserved", " ", ""
};
static char ordinalText[16];

void showVersion()
{
    int i;

    for (i = 0; banner[i][0] != '\0'; i++) {
        pmlt(spr("\x1b[0;1;37m%c%2ds%cs\n", '%', (usaptr->scnwid - strlen(banner[i])) / 2, '%'), " ", banner[i]);
    }
}

char *yesNo(int on)
{
    return on ? "YES" : "NO";
}

char *ordinal(int n)
{
    switch (n) {
    case 1:
        stzcpy(ordinalText, "1st", sizeof(ordinalText));
        break;
    case 2:
        stzcpy(ordinalText, "2nd", sizeof(ordinalText));
        break;
    case 3:
        stzcpy(ordinalText, "3rd", sizeof(ordinalText));
        break;
    default:
        stzcpy(ordinalText, spr("%d", n), sizeof(ordinalText));
        stzcat(ordinalText, "th", sizeof(ordinalText));
    }
    return ordinalText;
}

int userExists(char *userid)
{
    int found;

    found = 0;
    dfaSetBlk(accbb);
    if (dfaAcqEQ(NULL, userid, 0) && !(((struct usracc *)accbb->data)->flags & DELTAG)) {
        found = 1;
    }
    dfaRstBlk();
    return found;
}

int closeFile(FILE **fp)
{
    int result = 0;

    if (*fp != NULL) {
        if ((result = fclose(*fp)) == 0) {
            *fp = NULL;
        }
    }
    return result;
}

char *trim(char *text)
{
    int i;

    i = strlen(text);
    while (i > 0 && isspace(text[--i])) {
        text[i] = '\0';
    }
    return text;
}

int isNumber(char *text)
{
    int i;

    for (i = 0; text[i] != '\0'; i++) {
        if (!isdigit(text[i])) {
            return 0;
        }
    }
    return 1;
}

int findFile(char *path)
{
    struct ffblk found;

    return fnd1st(&found, path, FA_DIREC);
}
