/* FW_GAME.H: what a game does for the module; the defaults do nothing. */
#ifndef FW_GAME_H
#define FW_GAME_H

class FW_Game {
public:
     FW_Game();
     virtual INT logon();
     virtual VOID entry();
     virtual INT prompt();
     virtual INT input();
     virtual INT resume();
     virtual INT command();
     virtual INT mstate();
     virtual VOID exit();
     virtual VOID idle();
     virtual VOID status();
     virtual INT inject();
     virtual INT signoff();
     virtual VOID hangup();
     virtual VOID midnight();
     virtual VOID drop(const CHAR *userid);
     ~FW_Game();
};

#endif
