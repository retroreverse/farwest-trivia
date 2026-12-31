/* FW_BTV.H: one data file, reached through the Worldgroup DFA routines. */
#ifndef FW_BTV_H
#define FW_BTV_H

class FW_Btv {
public:
     CHAR name[_MAX_PATH];           /*   file name                         */
     DFAFILE *dfa;                  /*   the open file                     */

     FW_Btv(const CHAR *fname,INT reclen);
     LONG position();
     VOID read_at(VOID *rec,LONG pos,INT key);
     INT acquire_at(VOID *rec,LONG pos,INT key);
     INT step_first(VOID *rec);
     INT step_next(VOID *rec);
     INT step_prev(VOID *rec);
     INT step_last(VOID *rec);
     VOID insert(VOID *rec);
     INT try_insert(VOID *rec);
     VOID insert_var(VOID *rec,INT len);
     VOID update(VOID *rec);
     INT try_update(VOID *rec);
     VOID update_var(VOID *rec,INT len);
     INT length();
     VOID remove();
     INT query(const VOID *value,INT key);
     INT query_next();
     INT query_prev();
     INT query_greater(const VOID *value,INT key);
     INT query_at_least(const VOID *value,INT key);
     INT query_less(const VOID *value,INT key);
     INT query_at_most(const VOID *value,INT key);
     INT query_first(INT key);
     INT query_last(INT key);
     VOID get(VOID *rec,const VOID *value,INT key);
     VOID get_next(VOID *rec);
     VOID get_prev(VOID *rec);
     VOID get_greater(VOID *rec,const VOID *value,INT key);
     VOID get_at_least(VOID *rec,const VOID *value,INT key);
     VOID get_less(VOID *rec,const VOID *value,INT key);
     VOID get_at_most(VOID *rec,const VOID *value,INT key);
     VOID get_first(VOID *rec,INT key);
     VOID get_last(VOID *rec,INT key);
     VOID current(VOID *rec,INT key);
     virtual ~FW_Btv();
};

#endif
