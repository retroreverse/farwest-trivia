/* FW_TPREF.CPP: the preferences of players. */
#include "gcomm.h"
#include "majorbbs.h"
#include "FW_FTVER.H"
#include "FW_LOG.H"
#include "FW_TPREF.H"

/* Open the player preference records. */
FW_TPref::FW_TPref(const CHAR *fname) : FW_Btv(fname,sizeof(struct ftpref))
{
}

/* Read the stored settings. */
INT FW_TPref::load(const CHAR *userid)
{
     INT found=1;  /* match indicator */

     if (!sameas(rec.userid,userid)) {
          if (query(userid,0)) {
               current(&rec,0);
          }
          else {
               memset(&rec,0,sizeof(rec));
               found=0;
          }
     }
     return(found);
}

/* Write the current settings. */
VOID FW_TPref::save()
{
     if (query(rec.userid,0)) {
          current(NULL,0);
          update(&rec);
     }
     else {
          insert(&rec);
     }
}

/* Store the player arrival message. */
VOID FW_TPref::set_entry(const CHAR *userid,const CHAR *text)
{
     if (!load(userid)) {
          memset(&rec,0,sizeof(rec));
          stzcpy(rec.userid,userid,sizeof(rec.userid));
     }
     stzcpy(rec.entry,text,sizeof(rec.entry));
     save();
}

/* Store the player departure message. */
VOID FW_TPref::set_exit(const CHAR *userid,const CHAR *text)
{
     if (!load(userid)) {
          memset(&rec,0,sizeof(rec));
          stzcpy(rec.userid,userid,sizeof(rec.userid));
     }
     stzcpy(rec.exit,text,sizeof(rec.exit));
     save();
}

/* Store the player lost carrier message. */
VOID FW_TPref::set_hangup(const CHAR *userid,const CHAR *text)
{
     if (!load(userid)) {
          memset(&rec,0,sizeof(rec));
          stzcpy(rec.userid,userid,sizeof(rec.userid));
     }
     stzcpy(rec.hangup,text,sizeof(rec.hangup));
     save();
}

/* Set the action setting. */
VOID FW_TPref::set_action_setting(const CHAR *userid,INT action)
{
     if (action >= 0 && action <= 1) {
          if (!load(userid)) {
               memset(&rec,0,sizeof(rec));
               stzcpy(rec.userid,userid,sizeof(rec.userid));
          }
          rec.actions=action;
          save();
     }
     else {
          write_log(PRODUCT,VERSION,"FW_XPREF: FW_TPref::set_action_setting(): Invalid action paramter! action: %d",action);
     }
}

/* Read the player arrival message. */
CHAR *FW_TPref::get_entry(const CHAR *userid)
{
     if (load(userid)) {
          return(rec.entry);
     }
     memset(&rec,0,sizeof(rec));
     return(NULL);
}

/* Read the player departure message. */
CHAR *FW_TPref::get_exit(const CHAR *userid)
{
     if (load(userid)) {
          return(rec.exit);
     }
     memset(&rec,0,sizeof(rec));
     return(NULL);
}

/* Read the player lost carrier message. */
CHAR *FW_TPref::get_hangup(const CHAR *userid)
{
     if (load(userid)) {
          return(rec.hangup);
     }
     memset(&rec,0,sizeof(rec));
     return(NULL);
}

/* Get the action setting. */
INT FW_TPref::get_action_setting(const CHAR *userid)
{
     if (load(userid)) {
          return(rec.actions);
     }
     memset(&rec,0,sizeof(rec));
     return(0);
}

/* Remove the preferences for this account. */
INT FW_TPref::drop(const CHAR *userid)
{
     INT found=0;  /* match indicator */

     if (query(userid,0)) {
          current(NULL,0);
          remove();
          found=1;
     }
     return(found);
}

/* Require no additional cleanup on destruction. */
FW_TPref::~FW_TPref()
{
}
