/* FW_BTV.CPP: a Btrieve file; every call selects the file, does one operation and restores. */
#include "fw.h"

/* Open the record file and retain its name and handle. */
FW_Btv::FW_Btv(char *filename, int length)
{
    stzcpy(name, filename, sizeof(name));
    file = dfaOpen(filename, length, NULL);
}

/* Return the physical address of the current record. */
long FW_Btv::absolute()
{
    long result;  /* operation status */

    dfaSetBlk(file);
    result = dfaAbs();
    dfaRstBlk();
    return result;
}

/* Read a record at its absolute position. */
void FW_Btv::getAbs(void *rec, long pos, int key)
{
    dfaSetBlk(file);
    dfaGetAbs(rec, pos, key);
    dfaRstBlk();
}

/* Try to acquire the record at an absolute position. */
int FW_Btv::acqAbs(void *rec, long pos, int key)
{
    int result;  /* operation status */

    dfaSetBlk(file);
    result = dfaAcqAbs(rec, pos, key);
    dfaRstBlk();
    return result;
}

/* Read in physical order from the first record. */
int FW_Btv::stepLO(void *rec)
{
    int result;  /* operation status */

    dfaSetBlk(file);
    result = dfaStepLO(rec);
    dfaRstBlk();
    return result;
}

/* Read in physical order from the next record. */
int FW_Btv::stepNX(void *rec)
{
    int result;  /* operation status */

    dfaSetBlk(file);
    result = dfaStepNX(rec);
    dfaRstBlk();
    return result;
}

/* Read in physical order from the preceding record. */
int FW_Btv::stepPR(void *rec)
{
    int result;  /* operation status */

    dfaSetBlk(file);
    result = dfaStepPR(rec);
    dfaRstBlk();
    return result;
}

/* Read in physical order from the last record. */
int FW_Btv::stepHI(void *rec)
{
    int result;  /* operation status */

    dfaSetBlk(file);
    result = dfaStepHI(rec);
    dfaRstBlk();
    return result;
}

/* Add a record to the selected file. */
void FW_Btv::insert(void *rec)
{
    dfaSetBlk(file);
    dfaInsert(rec);
    dfaRstBlk();
}

/* Report a duplicate key on insertion. */
int FW_Btv::insertDup(void *rec)
{
    int result;  /* operation status */

    dfaSetBlk(file);
    result = dfaInsertDup(rec);
    dfaRstBlk();
    return result;
}

/* Insert a variable-length record. */
void FW_Btv::insertV(void *rec, int length)
{
    dfaSetBlk(file);
    dfaInsertV(rec, length);
    dfaRstBlk();
}

/* Write changes to the current record. */
void FW_Btv::update(void *rec)
{
    dfaSetBlk(file);
    dfaUpdate(rec);
    dfaRstBlk();
}

/* Report a duplicate key on update. */
int FW_Btv::updateDup(void *rec)
{
    int result;  /* operation status */

    dfaSetBlk(file);
    result = dfaUpdateDup(rec);
    dfaRstBlk();
    return result;
}

/* Update a variable-length record. */
void FW_Btv::updateV(void *rec, int length)
{
    dfaSetBlk(file);
    dfaUpdateV(rec, length);
    dfaRstBlk();
}

/* Return the length of the last record. */
int FW_Btv::lastLen()
{
    int result;  /* operation status */

    dfaSetBlk(file);
    result = dfaLastLen();
    dfaRstBlk();
    return result;
}

/* Delete the current record. */
void FW_Btv::remove()
{
    dfaSetBlk(file);
    dfaDelete();
    dfaRstBlk();
}

/* Position the index at the matching record. */
int FW_Btv::queryEQ(void *key, int num)
{
    int result;  /* operation status */

    dfaSetBlk(file);
    result = dfaQueryEQ(key, num);
    dfaRstBlk();
    return result;
}

/* Position the index at the next record. */
int FW_Btv::queryNX()
{
    int result;  /* operation status */

    dfaSetBlk(file);
    result = dfaQueryNX();
    dfaRstBlk();
    return result;
}

/* Position the index at the preceding record. */
int FW_Btv::queryPR()
{
    int result;  /* operation status */

    dfaSetBlk(file);
    result = dfaQueryPR();
    dfaRstBlk();
    return result;
}

/* Position the index at the first key above the bound. */
int FW_Btv::queryGT(void *key, int num)
{
    int result;  /* operation status */

    dfaSetBlk(file);
    result = dfaQueryGT(key, num);
    dfaRstBlk();
    return result;
}

/* Position the index at the first key at or above the bound. */
int FW_Btv::queryGE(void *key, int num)
{
    int result;  /* operation status */

    dfaSetBlk(file);
    result = dfaQueryGE(key, num);
    dfaRstBlk();
    return result;
}

/* Position the index at the last key below the bound. */
int FW_Btv::queryLT(void *key, int num)
{
    int result;  /* operation status */

    dfaSetBlk(file);
    result = dfaQueryLT(key, num);
    dfaRstBlk();
    return result;
}

/* Position the index at the last key at or below the bound. */
int FW_Btv::queryLE(void *key, int num)
{
    int result;  /* operation status */

    dfaSetBlk(file);
    result = dfaQueryLE(key, num);
    dfaRstBlk();
    return result;
}

/* Position the index at the first record. */
int FW_Btv::queryLO(int num)
{
    int result;  /* operation status */

    dfaSetBlk(file);
    result = dfaQueryLO(num);
    dfaRstBlk();
    return result;
}

/* Position the index at the last record. */
int FW_Btv::queryHI(int num)
{
    int result;  /* operation status */

    dfaSetBlk(file);
    result = dfaQueryHI(num);
    dfaRstBlk();
    return result;
}

/* Read the matching record. */
void FW_Btv::getEQ(void *rec, void *key, int num)
{
    dfaSetBlk(file);
    dfaGetEQ(rec, key, num);
    dfaRstBlk();
}

/* Read the next record. */
void FW_Btv::getNX(void *rec)
{
    dfaSetBlk(file);
    dfaGetNX(rec);
    dfaRstBlk();
}

/* Read the preceding record. */
void FW_Btv::getPR(void *rec)
{
    dfaSetBlk(file);
    dfaGetPR(rec);
    dfaRstBlk();
}

/* Read the first key above the bound. */
void FW_Btv::getGT(void *rec, void *key, int num)
{
    dfaSetBlk(file);
    dfaGetGT(rec, key, num);
    dfaRstBlk();
}

/* Read the first key at or above the bound. */
void FW_Btv::getGE(void *rec, void *key, int num)
{
    dfaSetBlk(file);
    dfaGetGE(rec, key, num);
    dfaRstBlk();
}

/* Read the last key below the bound. */
void FW_Btv::getLT(void *rec, void *key, int num)
{
    dfaSetBlk(file);
    dfaGetLT(rec, key, num);
    dfaRstBlk();
}

/* Read the last key at or below the bound. */
void FW_Btv::getLE(void *rec, void *key, int num)
{
    dfaSetBlk(file);
    dfaGetLE(rec, key, num);
    dfaRstBlk();
}

/* Read the first record. */
void FW_Btv::getLO(void *rec, int num)
{
    dfaSetBlk(file);
    dfaGetLO(rec, num);
    dfaRstBlk();
}

/* Read the last record. */
void FW_Btv::getHI(void *rec, int num)
{
    dfaSetBlk(file);
    dfaGetHI(rec, num);
    dfaRstBlk();
}

/* Return the absolute record position. */
void FW_Btv::absRec(void *rec, int key)
{
    dfaSetBlk(file);
    dfaAbsRec(rec, key);
    dfaRstBlk();
}

/* Close the database file. */
FW_Btv::~FW_Btv()
{
    if (file != NULL) {
        dfaClose(file);
    }
    file = NULL;
}
