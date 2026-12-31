/* FW_OUT.H: output to the players of a teleconference channel. */
#ifndef FW_OUT_H
#define FW_OUT_H

#include "GTCINFO.H"

#define TTYSIZ 512                  /* text sent to a client in one dynapak*/

struct ttymsg {                     /* dynapak with text for a client      */
     INT spare;                     /*   always 0                          */
     CHAR text[TTYSIZ];  /* message text */
};

/* Each member that ends in _cs reaches the players who use the client; the
   member of the same name without it reaches the terminals.                */

class FW_Out {
public:
     struct ttymsg msg;             /*   dynapak being sent                */
     GTCInfo **users;               /*   one per terminal                  */
     CHAR appid[AIDSIZ];            /*   client application                */
     CHAR suffix[SFXSIZ];           /*   suffix of the dynapaks            */

     FW_Out(GTCInfo **info);
     FW_Out(GTCInfo **info,const CHAR *app);
     struct saunam *make_dpk(const CHAR *userid);
     VOID set_suffix(const CHAR *sfx);
     GBOOL send_cs(INT unum);
     VOID tell_room();
     VOID tell_room_cs();
     VOID say_room();
     VOID say_room_cs();
     VOID tell_others();
     VOID tell_others_cs();
     VOID say_others();
     VOID say_others_cs();
     VOID say_key(CHAR *key);
     VOID say_key_cs(CHAR *key);
     VOID act_key(CHAR *key);
     VOID act_key_cs(CHAR *key);
     VOID say_except(INT unum);
     VOID say_except_cs(INT unum);
     VOID say_except_key(INT unum,CHAR *key);
     VOID say_except_key_cs(INT unum,CHAR *key);
     VOID act_except(INT unum,CHAR *key);
     VOID act_except_cs(INT unum,CHAR *key);
     VOID say_user(INT unum);
     VOID say_user_cs(INT unum);
     VOID say_user_key(INT unum,CHAR *key);
     VOID say_user_key_cs(INT unum,CHAR *key);
     VOID act_user(INT unum,CHAR *key);
     VOID act_user_cs(INT unum,CHAR *key);
     VOID tell_self();
     VOID tell_self_cs();
     ~FW_Out();
};

#endif
