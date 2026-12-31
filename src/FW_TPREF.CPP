/* FW_TPREF.CPP: the preferences of players. */
#include "gcomm.h"
#include "majorbbs.h"
#include "FW_FTVER.H"
#include "FW_LOG.H"
#include "FW_TPREF.H"

FW_TPref::FW_TPref(const CHAR *fname) : FW_Btv(fname,sizeof(struct ftpref))
{
}

INT FW_TPref::load(const CHAR *userid)
{
     INT found=1;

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

VOID FW_TPref::set_entry(const CHAR *userid,const CHAR *text)
{
     if (!load(userid)) {
          memset(&rec,0,sizeof(rec));
          stzcpy(rec.userid,userid,sizeof(rec.userid));
     }
     stzcpy(rec.entry,text,sizeof(rec.entry));
     save();
}

VOID FW_TPref::set_exit(const CHAR *userid,const CHAR *text)
{
     if (!load(userid)) {
          memset(&rec,0,sizeof(rec));
          stzcpy(rec.userid,userid,sizeof(rec.userid));
     }
     stzcpy(rec.exit,text,sizeof(rec.exit));
     save();
}

VOID FW_TPref::set_hangup(const CHAR *userid,const CHAR *text)
{
     if (!load(userid)) {
          memset(&rec,0,sizeof(rec));
          stzcpy(rec.userid,userid,sizeof(rec.userid));
     }
     stzcpy(rec.hangup,text,sizeof(rec.hangup));
     save();
}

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

CHAR *FW_TPref::get_entry(const CHAR *userid)
{
     if (load(userid)) {
          return(rec.entry);
     }
     memset(&rec,0,sizeof(rec));
     return(NULL);
}

CHAR *FW_TPref::get_exit(const CHAR *userid)
{
     if (load(userid)) {
          return(rec.exit);
     }
     memset(&rec,0,sizeof(rec));
     return(NULL);
}

CHAR *FW_TPref::get_hangup(const CHAR *userid)
{
     if (load(userid)) {
          return(rec.hangup);
     }
     memset(&rec,0,sizeof(rec));
     return(NULL);
}

INT FW_TPref::get_action_setting(const CHAR *userid)
{
     if (load(userid)) {
          return(rec.actions);
     }
     memset(&rec,0,sizeof(rec));
     return(0);
}

INT FW_TPref::drop(const CHAR *userid)
{
     INT found=0;

     if (query(userid,0)) {
          current(NULL,0);
          remove();
          found=1;
     }
     return(found);
}

FW_TPref::~FW_TPref()
{
}
