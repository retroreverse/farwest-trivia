/* Farwest Trivia DOS and NT record file routines. */
#ifdef GCWINNT
/* FW_BTV.CPP: one data file, reached through the Worldgroup DFA routines. */
#include "gcomm.h"
#include "dfaapi.h"
#include "FW_BTV.H"
#else
/* FW_BTV.CPP: a Btrieve file; every call selects the file, does one operation and restores. */
#include "fw.h"
#endif

#ifdef GCWINNT
/* Open the record file and retain its name and handle. */
FW_Btv::FW_Btv(const CHAR *fname,INT reclen)
#else
/* Open the record file and retain its name and handle. */
FW_Btv::FW_Btv(char *filename, int length)
#endif
{
#ifdef GCWINNT
     stzcpy(name,fname,sizeof(name));
     dfa=dfaOpen(fname,reclen,NULL);
#else
    stzcpy(name, filename, sizeof(name));
    file = dfaOpen(filename, length, NULL);
#endif
}

#ifdef GCWINNT
/* Return the physical address of the current record. */
LONG FW_Btv::position()
#else
/* Return the physical address of the current record. */
long FW_Btv::absolute()
#endif
{
#ifdef GCWINNT
     LONG pos;  /* position in the file */
#else
    long result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     pos=dfaAbs();
     dfaRstBlk();
     return(pos);
#else
    dfaSetBlk(file);
    result = dfaAbs();
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Read a record at its absolute position. */
VOID FW_Btv::read_at(VOID *rec,LONG pos,INT key)
#else
/* Read a record at its absolute position. */
void FW_Btv::getAbs(void *rec, long pos, int key)
#endif
{
#ifdef GCWINNT
     dfaSetBlk(dfa);
     dfaGetAbs(rec,pos,key);
     dfaRstBlk();
#else
    dfaSetBlk(file);
    dfaGetAbs(rec, pos, key);
    dfaRstBlk();
#endif
}

#ifdef GCWINNT
/* Try to acquire the record at an absolute position. */
INT FW_Btv::acquire_at(VOID *rec,LONG pos,INT key)
#else
/* Try to acquire the record at an absolute position. */
int FW_Btv::acqAbs(void *rec, long pos, int key)
#endif
{
#ifdef GCWINNT
     INT rc;
#else
    int result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     rc=dfaAcqAbs(rec,pos,key);
     dfaRstBlk();
     return(rc);
#else
    dfaSetBlk(file);
    result = dfaAcqAbs(rec, pos, key);
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Read in physical order from the first record. */
INT FW_Btv::step_first(VOID *rec)
#else
/* Read in physical order from the first record. */
int FW_Btv::stepLO(void *rec)
#endif
{
#ifdef GCWINNT
     INT rc;
#else
    int result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     rc=dfaStepLO(rec);
     dfaRstBlk();
     return(rc);
#else
    dfaSetBlk(file);
    result = dfaStepLO(rec);
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Read in physical order from the next record. */
INT FW_Btv::step_next(VOID *rec)
#else
/* Read in physical order from the next record. */
int FW_Btv::stepNX(void *rec)
#endif
{
#ifdef GCWINNT
     INT rc;
#else
    int result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     rc=dfaStepNX(rec);
     dfaRstBlk();
     return(rc);
#else
    dfaSetBlk(file);
    result = dfaStepNX(rec);
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Read in physical order from the preceding record. */
INT FW_Btv::step_prev(VOID *rec)
#else
/* Read in physical order from the preceding record. */
int FW_Btv::stepPR(void *rec)
#endif
{
#ifdef GCWINNT
     INT rc;
#else
    int result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     rc=dfaStepPR(rec);
     dfaRstBlk();
     return(rc);
#else
    dfaSetBlk(file);
    result = dfaStepPR(rec);
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Read in physical order from the last record. */
INT FW_Btv::step_last(VOID *rec)
#else
/* Read in physical order from the last record. */
int FW_Btv::stepHI(void *rec)
#endif
{
#ifdef GCWINNT
     INT rc;
#else
    int result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     rc=dfaStepHI(rec);
     dfaRstBlk();
     return(rc);
#else
    dfaSetBlk(file);
    result = dfaStepHI(rec);
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Add a record to the selected file. */
VOID FW_Btv::insert(VOID *rec)
#else
/* Add a record to the selected file. */
void FW_Btv::insert(void *rec)
#endif
{
#ifdef GCWINNT
     dfaSetBlk(dfa);
     dfaInsert(rec);
     dfaRstBlk();
#else
    dfaSetBlk(file);
    dfaInsert(rec);
    dfaRstBlk();
#endif
}

#ifdef GCWINNT
/* Attempt insertion and return the database status. */
INT FW_Btv::try_insert(VOID *rec)
#else
/* Report a duplicate key on insertion. */
int FW_Btv::insertDup(void *rec)
#endif
{
#ifdef GCWINNT
     INT rc;
#else
    int result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     rc=dfaInsertDup(rec);
     dfaRstBlk();
     return(rc);
#else
    dfaSetBlk(file);
    result = dfaInsertDup(rec);
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Insert a variable-length record. */
VOID FW_Btv::insert_var(VOID *rec,INT len)
#else
/* Insert a variable-length record. */
void FW_Btv::insertV(void *rec, int length)
#endif
{
#ifdef GCWINNT
     dfaSetBlk(dfa);
     dfaInsertV(rec,len);
     dfaRstBlk();
#else
    dfaSetBlk(file);
    dfaInsertV(rec, length);
    dfaRstBlk();
#endif
}

#ifdef GCWINNT
/* Write changes to the current record. */
VOID FW_Btv::update(VOID *rec)
#else
/* Write changes to the current record. */
void FW_Btv::update(void *rec)
#endif
{
#ifdef GCWINNT
     dfaSetBlk(dfa);
     dfaUpdate(rec);
     dfaRstBlk();
#else
    dfaSetBlk(file);
    dfaUpdate(rec);
    dfaRstBlk();
#endif
}

#ifdef GCWINNT
/* Attempt an update and return the database status. */
INT FW_Btv::try_update(VOID *rec)
#else
/* Report a duplicate key on update. */
int FW_Btv::updateDup(void *rec)
#endif
{
#ifdef GCWINNT
     INT rc;
#else
    int result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     rc=dfaUpdateDup(rec);
     dfaRstBlk();
     return(rc);
#else
    dfaSetBlk(file);
    result = dfaUpdateDup(rec);
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Update a variable-length record. */
VOID FW_Btv::update_var(VOID *rec,INT len)
#else
/* Update a variable-length record. */
void FW_Btv::updateV(void *rec, int length)
#endif
{
#ifdef GCWINNT
     dfaSetBlk(dfa);
     dfaUpdateV(rec,len);
     dfaRstBlk();
#else
    dfaSetBlk(file);
    dfaUpdateV(rec, length);
    dfaRstBlk();
#endif
}

#ifdef GCWINNT
/* Return the length of the last record. */
INT FW_Btv::length()
#else
/* Return the length of the last record. */
int FW_Btv::lastLen()
#endif
{
#ifdef GCWINNT
     INT rc;
#else
    int result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     rc=dfaLastLen();
     dfaRstBlk();
     return(rc);
#else
    dfaSetBlk(file);
    result = dfaLastLen();
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Delete the current record. */
VOID FW_Btv::remove()
#else
/* Delete the current record. */
void FW_Btv::remove()
#endif
{
#ifdef GCWINNT
     dfaSetBlk(dfa);
     dfaDelete();
     dfaRstBlk();
#else
    dfaSetBlk(file);
    dfaDelete();
    dfaRstBlk();
#endif
}

#ifdef GCWINNT
/* Position the index on a matching key. */
INT FW_Btv::query(const VOID *value,INT key)
#else
/* Position the index at the matching record. */
int FW_Btv::queryEQ(void *key, int num)
#endif
{
#ifdef GCWINNT
     INT rc;
#else
    int result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     rc=dfaQueryEQ(value,key);
     dfaRstBlk();
     return(rc);
#else
    dfaSetBlk(file);
    result = dfaQueryEQ(key, num);
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Position the index at the next record. */
INT FW_Btv::query_next()
#else
/* Position the index at the next record. */
int FW_Btv::queryNX()
#endif
{
#ifdef GCWINNT
     INT rc;
#else
    int result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     rc=dfaQueryNX();
     dfaRstBlk();
     return(rc);
#else
    dfaSetBlk(file);
    result = dfaQueryNX();
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Position the index at the preceding record. */
INT FW_Btv::query_prev()
#else
/* Position the index at the preceding record. */
int FW_Btv::queryPR()
#endif
{
#ifdef GCWINNT
     INT rc;
#else
    int result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     rc=dfaQueryPR();
     dfaRstBlk();
     return(rc);
#else
    dfaSetBlk(file);
    result = dfaQueryPR();
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Position the index at the first key above the bound. */
INT FW_Btv::query_greater(const VOID *value,INT key)
#else
/* Position the index at the first key above the bound. */
int FW_Btv::queryGT(void *key, int num)
#endif
{
#ifdef GCWINNT
     INT rc;
#else
    int result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     rc=dfaQueryGT(value,key);
     dfaRstBlk();
     return(rc);
#else
    dfaSetBlk(file);
    result = dfaQueryGT(key, num);
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Position the index at the first key at or above the bound. */
INT FW_Btv::query_at_least(const VOID *value,INT key)
#else
/* Position the index at the first key at or above the bound. */
int FW_Btv::queryGE(void *key, int num)
#endif
{
#ifdef GCWINNT
     INT rc;
#else
    int result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     rc=dfaQueryGE(value,key);
     dfaRstBlk();
     return(rc);
#else
    dfaSetBlk(file);
    result = dfaQueryGE(key, num);
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Position the index at the last key below the bound. */
INT FW_Btv::query_less(const VOID *value,INT key)
#else
/* Position the index at the last key below the bound. */
int FW_Btv::queryLT(void *key, int num)
#endif
{
#ifdef GCWINNT
     INT rc;
#else
    int result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     rc=dfaQueryLT(value,key);
     dfaRstBlk();
     return(rc);
#else
    dfaSetBlk(file);
    result = dfaQueryLT(key, num);
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Position the index at the last key at or below the bound. */
INT FW_Btv::query_at_most(const VOID *value,INT key)
#else
/* Position the index at the last key at or below the bound. */
int FW_Btv::queryLE(void *key, int num)
#endif
{
#ifdef GCWINNT
     INT rc;
#else
    int result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     rc=dfaQueryLE(value,key);
     dfaRstBlk();
     return(rc);
#else
    dfaSetBlk(file);
    result = dfaQueryLE(key, num);
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Position the index at the first record. */
INT FW_Btv::query_first(INT key)
#else
/* Position the index at the first record. */
int FW_Btv::queryLO(int num)
#endif
{
#ifdef GCWINNT
     INT rc;
#else
    int result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     rc=dfaQueryLO(key);
     dfaRstBlk();
     return(rc);
#else
    dfaSetBlk(file);
    result = dfaQueryLO(num);
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Position the index at the last record. */
INT FW_Btv::query_last(INT key)
#else
/* Position the index at the last record. */
int FW_Btv::queryHI(int num)
#endif
{
#ifdef GCWINNT
     INT rc;
#else
    int result;  /* operation status */
#endif

#ifdef GCWINNT
     dfaSetBlk(dfa);
     rc=dfaQueryHI(key);
     dfaRstBlk();
     return(rc);
#else
    dfaSetBlk(file);
    result = dfaQueryHI(num);
    dfaRstBlk();
    return result;
#endif
}

#ifdef GCWINNT
/* Fetch the record matching the key. */
VOID FW_Btv::get(VOID *rec,const VOID *value,INT key)
#else
/* Read the matching record. */
void FW_Btv::getEQ(void *rec, void *key, int num)
#endif
{
#ifdef GCWINNT
     dfaSetBlk(dfa);
     dfaGetEQ(rec,value,key);
     dfaRstBlk();
#else
    dfaSetBlk(file);
    dfaGetEQ(rec, key, num);
    dfaRstBlk();
#endif
}

#ifdef GCWINNT
/* Read the next record. */
VOID FW_Btv::get_next(VOID *rec)
#else
/* Read the next record. */
void FW_Btv::getNX(void *rec)
#endif
{
#ifdef GCWINNT
     dfaSetBlk(dfa);
     dfaGetNX(rec);
     dfaRstBlk();
#else
    dfaSetBlk(file);
    dfaGetNX(rec);
    dfaRstBlk();
#endif
}

#ifdef GCWINNT
/* Read the preceding record. */
VOID FW_Btv::get_prev(VOID *rec)
#else
/* Read the preceding record. */
void FW_Btv::getPR(void *rec)
#endif
{
#ifdef GCWINNT
     dfaSetBlk(dfa);
     dfaGetPR(rec);
     dfaRstBlk();
#else
    dfaSetBlk(file);
    dfaGetPR(rec);
    dfaRstBlk();
#endif
}

#ifdef GCWINNT
/* Read the first key above the bound. */
VOID FW_Btv::get_greater(VOID *rec,const VOID *value,INT key)
#else
/* Read the first key above the bound. */
void FW_Btv::getGT(void *rec, void *key, int num)
#endif
{
#ifdef GCWINNT
     dfaSetBlk(dfa);
     dfaGetGT(rec,value,key);
     dfaRstBlk();
#else
    dfaSetBlk(file);
    dfaGetGT(rec, key, num);
    dfaRstBlk();
#endif
}

#ifdef GCWINNT
/* Read the first key at or above the bound. */
VOID FW_Btv::get_at_least(VOID *rec,const VOID *value,INT key)
#else
/* Read the first key at or above the bound. */
void FW_Btv::getGE(void *rec, void *key, int num)
#endif
{
#ifdef GCWINNT
     dfaSetBlk(dfa);
     dfaGetGE(rec,value,key);
     dfaRstBlk();
#else
    dfaSetBlk(file);
    dfaGetGE(rec, key, num);
    dfaRstBlk();
#endif
}

#ifdef GCWINNT
/* Read the last key below the bound. */
VOID FW_Btv::get_less(VOID *rec,const VOID *value,INT key)
#else
/* Read the last key below the bound. */
void FW_Btv::getLT(void *rec, void *key, int num)
#endif
{
#ifdef GCWINNT
     dfaSetBlk(dfa);
     dfaGetLT(rec,value,key);
     dfaRstBlk();
#else
    dfaSetBlk(file);
    dfaGetLT(rec, key, num);
    dfaRstBlk();
#endif
}

#ifdef GCWINNT
/* Read the last key at or below the bound. */
VOID FW_Btv::get_at_most(VOID *rec,const VOID *value,INT key)
#else
/* Read the last key at or below the bound. */
void FW_Btv::getLE(void *rec, void *key, int num)
#endif
{
#ifdef GCWINNT
     dfaSetBlk(dfa);
     dfaGetLE(rec,value,key);
     dfaRstBlk();
#else
    dfaSetBlk(file);
    dfaGetLE(rec, key, num);
    dfaRstBlk();
#endif
}

#ifdef GCWINNT
/* Read the first record. */
VOID FW_Btv::get_first(VOID *rec,INT key)
#else
/* Read the first record. */
void FW_Btv::getLO(void *rec, int num)
#endif
{
#ifdef GCWINNT
     dfaSetBlk(dfa);
     dfaGetLO(rec,key);
     dfaRstBlk();
#else
    dfaSetBlk(file);
    dfaGetLO(rec, num);
    dfaRstBlk();
#endif
}

#ifdef GCWINNT
/* Read the last record. */
VOID FW_Btv::get_last(VOID *rec,INT key)
#else
/* Read the last record. */
void FW_Btv::getHI(void *rec, int num)
#endif
{
#ifdef GCWINNT
     dfaSetBlk(dfa);
     dfaGetHI(rec,key);
     dfaRstBlk();
#else
    dfaSetBlk(file);
    dfaGetHI(rec, num);
    dfaRstBlk();
#endif
}

#ifdef GCWINNT
/* Retrieve the record at the current cursor. */
VOID FW_Btv::current(VOID *rec,INT key)
#else
/* Return the absolute record position. */
void FW_Btv::absRec(void *rec, int key)
#endif
{
#ifdef GCWINNT
     dfaSetBlk(dfa);
     dfaAbsRec(rec,key);
     dfaRstBlk();
#else
    dfaSetBlk(file);
    dfaAbsRec(rec, key);
    dfaRstBlk();
#endif
}

/* Close the database file. */
FW_Btv::~FW_Btv()
{
#ifdef GCWINNT
     if (dfa != NULL) {
          dfaClose(dfa);
     }
     dfa=NULL;
#else
    if (file != NULL) {
        dfaClose(file);
    }
    file = NULL;
#endif
}
