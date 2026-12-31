/* FW_FTCFG.CPP: access keys and game options. */
#include "gcomm.h"
#include "majorbbs.h"
#include "FTMSG.H"
#include "FW_FTUTL.H"
#include "FW_FTCFG.H"

static const CHAR *clear_names[] = {  /* clear labels by index */
     "Never", "Daily", "Weekly", "Monthly", "Bi-Monthly", "Quarterly",
     "Semi-Annually", "Annually", ""
};

static const CHAR *day_names[] = {  /* day labels by index */
     "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday",
     "Saturday", ""
};

/* Read module access keys and registration settings. */
Level3::Level3()
{
}

/* Read stored game data. */
VOID Level3::read()
{
     CHAR *s;

     s=trim_right(strupr(stgopt(ACTCODE2)));
     stzcpy(actcode,s,sizeof(actcode));
     galfree(s);
     s=trim_right(strupr(stgopt(FT1CSKEY)));
     stzcpy(agent,s,sizeof(agent));
     galfree(s);
     s=trim_right(strupr(stgopt(GTC1EDKY)));
     stzcpy(edit,s,sizeof(edit));
     galfree(s);
     s=trim_right(strupr(stgopt(FT1ENTKY)));
     stzcpy(enter,s,sizeof(enter));
     galfree(s);
     s=trim_right(strupr(stgopt(GTC1TKKY)));
     stzcpy(talk,s,sizeof(talk));
     galfree(s);
     s=trim_right(strupr(stgopt(FT1PLYKY)));
     stzcpy(play,s,sizeof(play));
     galfree(s);
     s=trim_right(strupr(stgopt(FT1TOPKY)));
     stzcpy(trivop,s,sizeof(trivop));
     galfree(s);
     s=trim_right(strupr(stgopt(GTC1SYKY)));
     stzcpy(sysop,s,sizeof(sysop));
     galfree(s);
     s=trim_right(strupr(stgopt(FT1ERRKY)));
     stzcpy(error,s,sizeof(error));
     galfree(s);
     s=trim_right(strupr(stgopt(FT1HGHKY)));
     stzcpy(score,s,sizeof(score));
     galfree(s);
     s=trim_right(strupr(stgopt(FT1EXMPT)));
     stzcpy(exempt,s,sizeof(exempt));
     galfree(s);
     sysexm=ynopt(FT1SYEXM);
     crdrat=numopt(GTC2CRAT,-32767,32767);
}

/* Require no additional cleanup on destruction. */
Level3::~Level3()
{
}

/* Read the options that control game play. */
Level4::Level4()
{
}

/* Read stored game data. */
VOID Level4::read()
{
     CHAR *s;
     INT i;

     s=stgopt(GTCPRMPT);
     stzcpy(prompt,s,sizeof(prompt));
     galfree(s);
     pfchk=ynopt(GTCPFCHK);
     s=trim_right(strupr(stgopt(FTCAT)));
     stzcpy(category,s,sizeof(category));
     galfree(s);
     maxhgh=numopt(FT1MXHGH,4,20);
     veraud=ynopt(FTVERAUD);
     logmsg=ynopt(FTLOGMSG);
     dspetr=ynopt(FTDSPETR);
     clrtop=tokopt(FTCLRTOP,"DAILY","WEEKLY","MONTH","SEMMTH","QUART","SEMIANL","ANNUAL",NULL);
     weekdy=tokopt(FTWEEKDY,"MON","TUE","WED","THU","FRI","SAT","SUN",NULL)%7;
     nxtavl=ynopt(FTNXTAVL);
     nxtone=ynopt(FTNXTONE);
     numusr=numopt(FTNUMUSR,1,256);
     hdelay=numopt(FTHDELAY,5,60);
     qdelay=numopt(FTQDELAY,0,30);
     diflvl=numopt(FTDIFLVL,1,4);
     shansr=ynopt(FTSHANSR);
     s=stgopt(FTERRID);
     stzcpy(errid,s,sizeof(errid));
     galfree(s);
     if ((payout=ynopt(FTPAYOUT)) == 1) {
          for (i=0 ; i < NUMPAY ; i++) {
               pay[i]=lngopt(FTPAY1+i,0L,1000000L);
          }
     }
     else {
          memset(pay,0,sizeof(pay));
     }
}

/* Clear the name. */
const CHAR *Level4::clear_name()
{
     return(clear_names[clrtop]);
}

/* Return the weekday name. */
const CHAR *Level4::day_name()
{
     return(day_names[weekdy]);
}

/* Require no additional cleanup on destruction. */
Level4::~Level4()
{
}
