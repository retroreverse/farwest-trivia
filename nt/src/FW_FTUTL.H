/* FW_FTUTL.H: helpers. */
#ifndef FW_FTUTL_H
#define FW_FTUTL_H

VOID show_version();
const CHAR *yes_no(INT flag);
const CHAR *place_name(INT place);
GBOOL valid_user(const CHAR *userid);
INT close_file(FILE **fp);
CHAR *trim_right(CHAR *s);
GBOOL all_digits(const CHAR *s);
GBOOL find_file(const CHAR *path);

#endif
