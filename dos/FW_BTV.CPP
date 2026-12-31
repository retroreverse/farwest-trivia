/* FW_BTV.CPP: a Btrieve file; every call selects the file, does one operation and restores. */
#include "fw.h"

FW_Btv::FW_Btv(char *filename, int length)
{
    stzcpy(name, filename, sizeof(name));
    file = dfaOpen(filename, length, NULL);
}

long FW_Btv::absolute()
{
    long result;

    dfaSetBlk(file);
    result = dfaAbs();
    dfaRstBlk();
    return result;
}

void FW_Btv::getAbs(void *rec, long pos, int key)
{
    dfaSetBlk(file);
    dfaGetAbs(rec, pos, key);
    dfaRstBlk();
}

int FW_Btv::acqAbs(void *rec, long pos, int key)
{
    int result;

    dfaSetBlk(file);
    result = dfaAcqAbs(rec, pos, key);
    dfaRstBlk();
    return result;
}

int FW_Btv::stepLO(void *rec)
{
    int result;

    dfaSetBlk(file);
    result = dfaStepLO(rec);
    dfaRstBlk();
    return result;
}

int FW_Btv::stepNX(void *rec)
{
    int result;

    dfaSetBlk(file);
    result = dfaStepNX(rec);
    dfaRstBlk();
    return result;
}

int FW_Btv::stepPR(void *rec)
{
    int result;

    dfaSetBlk(file);
    result = dfaStepPR(rec);
    dfaRstBlk();
    return result;
}

int FW_Btv::stepHI(void *rec)
{
    int result;

    dfaSetBlk(file);
    result = dfaStepHI(rec);
    dfaRstBlk();
    return result;
}

void FW_Btv::insert(void *rec)
{
    dfaSetBlk(file);
    dfaInsert(rec);
    dfaRstBlk();
}

int FW_Btv::insertDup(void *rec)
{
    int result;

    dfaSetBlk(file);
    result = dfaInsertDup(rec);
    dfaRstBlk();
    return result;
}

void FW_Btv::insertV(void *rec, int length)
{
    dfaSetBlk(file);
    dfaInsertV(rec, length);
    dfaRstBlk();
}

void FW_Btv::update(void *rec)
{
    dfaSetBlk(file);
    dfaUpdate(rec);
    dfaRstBlk();
}

int FW_Btv::updateDup(void *rec)
{
    int result;

    dfaSetBlk(file);
    result = dfaUpdateDup(rec);
    dfaRstBlk();
    return result;
}

void FW_Btv::updateV(void *rec, int length)
{
    dfaSetBlk(file);
    dfaUpdateV(rec, length);
    dfaRstBlk();
}

int FW_Btv::lastLen()
{
    int result;

    dfaSetBlk(file);
    result = dfaLastLen();
    dfaRstBlk();
    return result;
}

void FW_Btv::remove()
{
    dfaSetBlk(file);
    dfaDelete();
    dfaRstBlk();
}

int FW_Btv::queryEQ(void *key, int num)
{
    int result;

    dfaSetBlk(file);
    result = dfaQueryEQ(key, num);
    dfaRstBlk();
    return result;
}

int FW_Btv::queryNX()
{
    int result;

    dfaSetBlk(file);
    result = dfaQueryNX();
    dfaRstBlk();
    return result;
}

int FW_Btv::queryPR()
{
    int result;

    dfaSetBlk(file);
    result = dfaQueryPR();
    dfaRstBlk();
    return result;
}

int FW_Btv::queryGT(void *key, int num)
{
    int result;

    dfaSetBlk(file);
    result = dfaQueryGT(key, num);
    dfaRstBlk();
    return result;
}

int FW_Btv::queryGE(void *key, int num)
{
    int result;

    dfaSetBlk(file);
    result = dfaQueryGE(key, num);
    dfaRstBlk();
    return result;
}

int FW_Btv::queryLT(void *key, int num)
{
    int result;

    dfaSetBlk(file);
    result = dfaQueryLT(key, num);
    dfaRstBlk();
    return result;
}

int FW_Btv::queryLE(void *key, int num)
{
    int result;

    dfaSetBlk(file);
    result = dfaQueryLE(key, num);
    dfaRstBlk();
    return result;
}

int FW_Btv::queryLO(int num)
{
    int result;

    dfaSetBlk(file);
    result = dfaQueryLO(num);
    dfaRstBlk();
    return result;
}

int FW_Btv::queryHI(int num)
{
    int result;

    dfaSetBlk(file);
    result = dfaQueryHI(num);
    dfaRstBlk();
    return result;
}

void FW_Btv::getEQ(void *rec, void *key, int num)
{
    dfaSetBlk(file);
    dfaGetEQ(rec, key, num);
    dfaRstBlk();
}

void FW_Btv::getNX(void *rec)
{
    dfaSetBlk(file);
    dfaGetNX(rec);
    dfaRstBlk();
}

void FW_Btv::getPR(void *rec)
{
    dfaSetBlk(file);
    dfaGetPR(rec);
    dfaRstBlk();
}

void FW_Btv::getGT(void *rec, void *key, int num)
{
    dfaSetBlk(file);
    dfaGetGT(rec, key, num);
    dfaRstBlk();
}

void FW_Btv::getGE(void *rec, void *key, int num)
{
    dfaSetBlk(file);
    dfaGetGE(rec, key, num);
    dfaRstBlk();
}

void FW_Btv::getLT(void *rec, void *key, int num)
{
    dfaSetBlk(file);
    dfaGetLT(rec, key, num);
    dfaRstBlk();
}

void FW_Btv::getLE(void *rec, void *key, int num)
{
    dfaSetBlk(file);
    dfaGetLE(rec, key, num);
    dfaRstBlk();
}

void FW_Btv::getLO(void *rec, int num)
{
    dfaSetBlk(file);
    dfaGetLO(rec, num);
    dfaRstBlk();
}

void FW_Btv::getHI(void *rec, int num)
{
    dfaSetBlk(file);
    dfaGetHI(rec, num);
    dfaRstBlk();
}

void FW_Btv::absRec(void *rec, int key)
{
    dfaSetBlk(file);
    dfaAbsRec(rec, key);
    dfaRstBlk();
}

FW_Btv::~FW_Btv()
{
    if (file != NULL) {
        dfaClose(file);
    }
    file = NULL;
}
