/* GTCINFO.H: what the teleconference knows of one terminal. */
#ifndef GTCINFO_H
#define GTCINFO_H

#define GTCACTIVE 0x01              /* in the game                         */
#define GTCACTION 0x02              /* sees action words                   */
#define GTCEDITOR 0x04              /* editing preferences                 */
#define GTCNEXT   0x08              /* wants the next question             */
#define GTCERROR  0x10              /* reporting an error                  */

#define GTCFORGOT 0x01              /* bits: does not hear the user        */
#define GTCIGNORE 0x02              /* bits: does not see their actions    */

class GTCInfo {
public:
     CHAR *bits;                    /*   GTCFORGOT, GTCIGNORE per terminal */
     INT channel;                   /*   channel of the teleconference     */
     INT status;                    /*   GTCACTIVE...                      */

     GTCInfo();
     ~GTCInfo();
     VOID forget(INT usr)   { bits[usr]|=GTCFORGOT; }
     VOID remember(INT usr) { bits[usr]&=~GTCFORGOT; }
     VOID ignore(INT usr)   { bits[usr]|=GTCIGNORE; }
     VOID notice(INT usr)   { bits[usr]&=~GTCIGNORE; }
};

#endif
