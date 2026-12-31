/* FW_ACT.H: services of the Farwest Action Editor (FW_ACT.DLL). */
#ifndef FW_ACT_H
#define FW_ACT_H

#define ACT_USER   0                /* no player named: text for the user  */
#define ACT_ROOM   1                /*   ... for the others                */
#define ACT_1USER  2                /* player named: text for the others   */
#define ACT_1OTHR  3                /*   ... for that player               */
#define ACT_1SELF  4                /*   ... for the user                  */
#define ACT_ALLRM  5                /* "ALL" named: text for the others    */
#define ACT_ALLSLF 6                /*   ... for the user                  */

extern "C" {
CHAR *FW_act_action_exists(INT *argno);
CHAR *FW_act_get_action(const CHAR *action,INT which);
CHAR *FW_act_get_access_key(const CHAR *action);
INT FW_act_set_list(VOID);
CHAR *FW_act_next_list(VOID);
}

#endif
