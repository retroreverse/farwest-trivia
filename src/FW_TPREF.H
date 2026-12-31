/* FW_TPREF.H: the preferences of players. */
#ifndef FW_TPREF_H
#define FW_TPREF_H

#include "FW_BTV.H"

#define PRFSIZ 240                  /* size of a preference message        */

struct ftpref {                     /* record of the preferences file      */
     CHAR userid[UIDSIZ];           /*   player                            */
     SHORT actions;                 /*   sees action words?                */
     CHAR entry[PRFSIZ];            /*   entry message                     */
     CHAR exit[PRFSIZ];             /*   exit message                      */
     CHAR hangup[PRFSIZ];           /*   hangup message                    */
};

class FW_TPref : FW_Btv {
public:
     struct ftpref rec;             /*   current record                    */

     FW_TPref(const CHAR *fname);
     INT load(const CHAR *userid);
     VOID save();
     VOID set_entry(const CHAR *userid,const CHAR *text);
     VOID set_exit(const CHAR *userid,const CHAR *text);
     VOID set_hangup(const CHAR *userid,const CHAR *text);
     VOID set_action_setting(const CHAR *userid,INT action);
     CHAR *get_entry(const CHAR *userid);
     CHAR *get_exit(const CHAR *userid);
     CHAR *get_hangup(const CHAR *userid);
     INT get_action_setting(const CHAR *userid);
     INT drop(const CHAR *userid);
     virtual ~FW_TPref();
};

#endif
