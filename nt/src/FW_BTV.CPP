/* FW_BTV.CPP: one data file, reached through the Worldgroup DFA routines. */
#include "gcomm.h"
#include "dfaapi.h"
#include "FW_BTV.H"

/* Open the record file and retain its name and handle. */
FW_Btv::FW_Btv(const CHAR *fname,INT reclen)
{
     stzcpy(name,fname,sizeof(name));
     dfa=dfaOpen(fname,reclen,NULL);
}

/* Return the physical address of the current record. */
LONG FW_Btv::position()
{
     LONG pos;  /* position in the file */

     dfaSetBlk(dfa);
     pos=dfaAbs();
     dfaRstBlk();
     return(pos);
}

/* Read a record at its absolute position. */
VOID FW_Btv::read_at(VOID *rec,LONG pos,INT key)
{
     dfaSetBlk(dfa);
     dfaGetAbs(rec,pos,key);
     dfaRstBlk();
}

/* Try to acquire the record at an absolute position. */
INT FW_Btv::acquire_at(VOID *rec,LONG pos,INT key)
{
     INT rc;

     dfaSetBlk(dfa);
     rc=dfaAcqAbs(rec,pos,key);
     dfaRstBlk();
     return(rc);
}

/* Read in physical order from the first record. */
INT FW_Btv::step_first(VOID *rec)
{
     INT rc;

     dfaSetBlk(dfa);
     rc=dfaStepLO(rec);
     dfaRstBlk();
     return(rc);
}

/* Read in physical order from the next record. */
INT FW_Btv::step_next(VOID *rec)
{
     INT rc;

     dfaSetBlk(dfa);
     rc=dfaStepNX(rec);
     dfaRstBlk();
     return(rc);
}

/* Read in physical order from the preceding record. */
INT FW_Btv::step_prev(VOID *rec)
{
     INT rc;

     dfaSetBlk(dfa);
     rc=dfaStepPR(rec);
     dfaRstBlk();
     return(rc);
}

/* Read in physical order from the last record. */
INT FW_Btv::step_last(VOID *rec)
{
     INT rc;

     dfaSetBlk(dfa);
     rc=dfaStepHI(rec);
     dfaRstBlk();
     return(rc);
}

/* Add a record to the selected file. */
VOID FW_Btv::insert(VOID *rec)
{
     dfaSetBlk(dfa);
     dfaInsert(rec);
     dfaRstBlk();
}

/* Attempt insertion and return the database status. */
INT FW_Btv::try_insert(VOID *rec)
{
     INT rc;

     dfaSetBlk(dfa);
     rc=dfaInsertDup(rec);
     dfaRstBlk();
     return(rc);
}

/* Insert a variable-length record. */
VOID FW_Btv::insert_var(VOID *rec,INT len)
{
     dfaSetBlk(dfa);
     dfaInsertV(rec,len);
     dfaRstBlk();
}

/* Write changes to the current record. */
VOID FW_Btv::update(VOID *rec)
{
     dfaSetBlk(dfa);
     dfaUpdate(rec);
     dfaRstBlk();
}

/* Attempt an update and return the database status. */
INT FW_Btv::try_update(VOID *rec)
{
     INT rc;

     dfaSetBlk(dfa);
     rc=dfaUpdateDup(rec);
     dfaRstBlk();
     return(rc);
}

/* Update a variable-length record. */
VOID FW_Btv::update_var(VOID *rec,INT len)
{
     dfaSetBlk(dfa);
     dfaUpdateV(rec,len);
     dfaRstBlk();
}

/* Return the length of the last record. */
INT FW_Btv::length()
{
     INT rc;

     dfaSetBlk(dfa);
     rc=dfaLastLen();
     dfaRstBlk();
     return(rc);
}

/* Delete the current record. */
VOID FW_Btv::remove()
{
     dfaSetBlk(dfa);
     dfaDelete();
     dfaRstBlk();
}

/* Position the index on a matching key. */
INT FW_Btv::query(const VOID *value,INT key)
{
     INT rc;

     dfaSetBlk(dfa);
     rc=dfaQueryEQ(value,key);
     dfaRstBlk();
     return(rc);
}

/* Position the index at the next record. */
INT FW_Btv::query_next()
{
     INT rc;

     dfaSetBlk(dfa);
     rc=dfaQueryNX();
     dfaRstBlk();
     return(rc);
}

/* Position the index at the preceding record. */
INT FW_Btv::query_prev()
{
     INT rc;

     dfaSetBlk(dfa);
     rc=dfaQueryPR();
     dfaRstBlk();
     return(rc);
}

/* Position the index at the first key above the bound. */
INT FW_Btv::query_greater(const VOID *value,INT key)
{
     INT rc;

     dfaSetBlk(dfa);
     rc=dfaQueryGT(value,key);
     dfaRstBlk();
     return(rc);
}

/* Position the index at the first key at or above the bound. */
INT FW_Btv::query_at_least(const VOID *value,INT key)
{
     INT rc;

     dfaSetBlk(dfa);
     rc=dfaQueryGE(value,key);
     dfaRstBlk();
     return(rc);
}

/* Position the index at the last key below the bound. */
INT FW_Btv::query_less(const VOID *value,INT key)
{
     INT rc;

     dfaSetBlk(dfa);
     rc=dfaQueryLT(value,key);
     dfaRstBlk();
     return(rc);
}

/* Position the index at the last key at or below the bound. */
INT FW_Btv::query_at_most(const VOID *value,INT key)
{
     INT rc;

     dfaSetBlk(dfa);
     rc=dfaQueryLE(value,key);
     dfaRstBlk();
     return(rc);
}

/* Position the index at the first record. */
INT FW_Btv::query_first(INT key)
{
     INT rc;

     dfaSetBlk(dfa);
     rc=dfaQueryLO(key);
     dfaRstBlk();
     return(rc);
}

/* Position the index at the last record. */
INT FW_Btv::query_last(INT key)
{
     INT rc;

     dfaSetBlk(dfa);
     rc=dfaQueryHI(key);
     dfaRstBlk();
     return(rc);
}

/* Fetch the record matching the key. */
VOID FW_Btv::get(VOID *rec,const VOID *value,INT key)
{
     dfaSetBlk(dfa);
     dfaGetEQ(rec,value,key);
     dfaRstBlk();
}

/* Read the next record. */
VOID FW_Btv::get_next(VOID *rec)
{
     dfaSetBlk(dfa);
     dfaGetNX(rec);
     dfaRstBlk();
}

/* Read the preceding record. */
VOID FW_Btv::get_prev(VOID *rec)
{
     dfaSetBlk(dfa);
     dfaGetPR(rec);
     dfaRstBlk();
}

/* Read the first key above the bound. */
VOID FW_Btv::get_greater(VOID *rec,const VOID *value,INT key)
{
     dfaSetBlk(dfa);
     dfaGetGT(rec,value,key);
     dfaRstBlk();
}

/* Read the first key at or above the bound. */
VOID FW_Btv::get_at_least(VOID *rec,const VOID *value,INT key)
{
     dfaSetBlk(dfa);
     dfaGetGE(rec,value,key);
     dfaRstBlk();
}

/* Read the last key below the bound. */
VOID FW_Btv::get_less(VOID *rec,const VOID *value,INT key)
{
     dfaSetBlk(dfa);
     dfaGetLT(rec,value,key);
     dfaRstBlk();
}

/* Read the last key at or below the bound. */
VOID FW_Btv::get_at_most(VOID *rec,const VOID *value,INT key)
{
     dfaSetBlk(dfa);
     dfaGetLE(rec,value,key);
     dfaRstBlk();
}

/* Read the first record. */
VOID FW_Btv::get_first(VOID *rec,INT key)
{
     dfaSetBlk(dfa);
     dfaGetLO(rec,key);
     dfaRstBlk();
}

/* Read the last record. */
VOID FW_Btv::get_last(VOID *rec,INT key)
{
     dfaSetBlk(dfa);
     dfaGetHI(rec,key);
     dfaRstBlk();
}

/* Retrieve the record at the current cursor. */
VOID FW_Btv::current(VOID *rec,INT key)
{
     dfaSetBlk(dfa);
     dfaAbsRec(rec,key);
     dfaRstBlk();
}

/* Close the database file. */
FW_Btv::~FW_Btv()
{
     if (dfa != NULL) {
          dfaClose(dfa);
     }
     dfa=NULL;
}
