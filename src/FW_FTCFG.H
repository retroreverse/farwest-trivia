/* FW_FTCFG.H: access keys and game options, read from FW_FTRIV.MSG. */
#ifndef FW_FTCFG_H
#define FW_FTCFG_H

#define KEYSIZ 48                   /* size of an access key buffer        */
#define NUMPAY 20                   /* number of places that earn credits  */

class Level3 {                    /* Level 3: security and accounting    */
public:
     CHAR agent[KEYSIZ];            /*   FT1CSKEY: client/server agent     */
     CHAR edit[KEYSIZ];             /*   GTC1EDKY: edit preferences        */
     CHAR enter[KEYSIZ];            /*   FT1ENTKY: enter                   */
     CHAR talk[KEYSIZ];             /*   GTC1TKKY: speak                   */
     CHAR play[KEYSIZ];             /*   FT1PLYKY: play                    */
     CHAR trivop[KEYSIZ];           /*   FT1TOPKY: Triv-Op commands        */
     CHAR sysop[KEYSIZ];            /*   GTC1SYKY: Sysop commands          */
     CHAR error[KEYSIZ];            /*   FT1ERRKY: report errors           */
     CHAR score[KEYSIZ];            /*   FT1HGHKY: accumulate a score      */
     CHAR exempt[KEYSIZ];           /*   FT1EXMPT: not in Top Player List  */
     INT sysexm;                    /*   FT1SYEXM: MASTER is exempt too    */
     INT crdrat;                    /*   GTC2CRAT: credits per minute      */
     CHAR actcode[13];              /*   ACTCODE2: activation code         */

     Level3();
     VOID read();
     ~Level3();
};

class Level4 {                    /* Level 4: game options               */
public:
     CHAR prompt[20];               /*   GTCPRMPT: prompt                  */
     INT pfchk;                     /*   GTCPFCHK: profanity checking      */
     CHAR category[24];             /*   FTCAT: default category           */
     INT maxhgh;                    /*   FT1MXHGH: size of Top Player List */
     INT veraud;                    /*   FTVERAUD: version audit message   */
     INT logmsg;                    /*   FTLOGMSG: logon message           */
     INT dspetr;                    /*   FTDSPETR: list upon entry         */
     INT clrtop;                    /*   FTCLRTOP: interval of clearing    */
     INT weekdy;                    /*   FTWEEKDY: week day to clear       */
     INT nxtavl;                    /*   FTNXTAVL: NEXT available          */
     INT nxtone;                    /*   FTNXTONE: NEXT for single player  */
     INT numusr;                    /*   FTNUMUSR: players to update list  */
     INT hdelay;                    /*   FTHDELAY: seconds between hints   */
     INT qdelay;                    /*   FTQDELAY: ... between questions   */
     INT diflvl;                    /*   FTDIFLVL: difficulty              */
     INT shansr;                    /*   FTSHANSR: show the answer         */
     CHAR errid[30];                /*   FTERRID: user-id for errors       */
     INT payout;                    /*   FTPAYOUT: award credits           */
     LONG pay[NUMPAY];              /*   FTPAY1...: credits per place      */

     Level4();
     VOID read();
     const CHAR *clear_name();
     const CHAR *day_name();
     ~Level4();
};

#endif
