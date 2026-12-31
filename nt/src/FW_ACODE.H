/* FW_ACODE.H: check of the activation code. */
#ifndef FW_ACODE_H
#define FW_ACODE_H

class FW_ACode {
public:
     CHAR product[9];               /*   product code                      */

     FW_ACode();
     GBOOL check(const CHAR *code);
     ~FW_ACode();
};

#endif
