/* FW_LOG.H: the log file for technical support. */
#ifndef FW_LOG_H
#define FW_LOG_H

VOID open_log(const CHAR *fname,const CHAR *vendor);
INT write_log(const CHAR *product,const CHAR *version,const CHAR *fmt,...);
VOID close_log();

#endif
