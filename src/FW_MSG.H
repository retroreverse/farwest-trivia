/* FW_MSG.H: services of the Farwest Message Server (FW_MSG.DLL). */
#ifndef FW_MSG_H
#define FW_MSG_H

extern "C" {
VOID FW_msg_send_mailmsg(const CHAR *to,const CHAR *from,const CHAR *topic,
                         INT msgnum,...);
}

#endif
