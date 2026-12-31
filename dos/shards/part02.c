/* Recovered support routines, NE 1:08B6..0DF5. */
#include "common.h"
extern int far QNPBTV(int);
extern int far QRYBTV(long,int,int);
extern void far GETBTV(long,long,int,int);
extern long far ABSBTV(int,...);
extern void far GABBTV(long,long);
extern void far CLSBTV(long);
extern void far * far ALCMEM(unsigned);
extern void far GALFREE(long);
void far * far _loadds memory_allocate(unsigned);
void far _loadds memory_release(long);

int far _loadds btv_query_next(struct fw_btv_context far *self)
{
 int result;
 SETBTV(self->handle);
 result=QNPBTV(56);
 RSTBTV();
 return result;
}

int far _loadds btv_query_previous(struct fw_btv_context far *self)
{
 int result;
 SETBTV(self->handle);
 result=QNPBTV(57);
 RSTBTV();
 return result;
}

int far _loadds btv_query_greater(struct fw_btv_context far *self, long key, int index)
{
 int result;
 SETBTV(self->handle);
 result=QRYBTV(key,index,58);
 RSTBTV();
 return result;
}

int far _loadds btv_query_greater_equal(struct fw_btv_context far *self, long key, int index)
{
 int result;
 SETBTV(self->handle);
 result=QRYBTV(key,index,59);
 RSTBTV();
 return result;
}

int far _loadds btv_query_less(struct fw_btv_context far *self, long key, int index)
{
 int result;
 SETBTV(self->handle);
 result=QRYBTV(key,index,60);
 RSTBTV();
 return result;
}

int far _loadds btv_query_less_equal(struct fw_btv_context far *self, long key, int index)
{
 int result;
 SETBTV(self->handle);
 result=QRYBTV(key,index,61);
 RSTBTV();
 return result;
}

int far _loadds btv_query_first(struct fw_btv_context far *self, int index)
{
 int result;
 SETBTV(self->handle);
 result=QRYBTV(0L,index,62);
 RSTBTV();
 return result;
}

int far _loadds btv_query_last(struct fw_btv_context far *self, int index)
{
 int result;
 SETBTV(self->handle);
 result=QRYBTV(0L,index,63);
 RSTBTV();
 return result;
}

void far _loadds btv_get_equal(struct fw_btv_context far *self, long record, long key, int index)
{
 SETBTV(self->handle);
 GETBTV(record,key,index,5);
 RSTBTV();
}

void far _loadds btv_get_next(struct fw_btv_context far *self, long record)
{
 SETBTV(self->handle);
 ((void (far *)(long,long,long))GETBTV)(record,0L,0x0006ffffL);
 RSTBTV();
}

void far _loadds btv_get_previous(struct fw_btv_context far *self, long record)
{
 SETBTV(self->handle);
 ((void (far *)(long,long,long))GETBTV)(record,0L,0x0007ffffL);
 RSTBTV();
}

void far _loadds btv_get_greater(struct fw_btv_context far *self, long record, long key, int index)
{
 SETBTV(self->handle);
 GETBTV(record,key,index,8);
 RSTBTV();
}

void far _loadds btv_get_greater_equal(struct fw_btv_context far *self, long record, long key, int index)
{
 SETBTV(self->handle);
 GETBTV(record,key,index,9);
 RSTBTV();
}

void far _loadds btv_get_less(struct fw_btv_context far *self, long record, long key, int index)
{
 SETBTV(self->handle);
 GETBTV(record,key,index,10);
 RSTBTV();
}

void far _loadds btv_get_less_equal(struct fw_btv_context far *self, long record, long key, int index)
{
 SETBTV(self->handle);
 GETBTV(record,key,index,11);
 RSTBTV();
}

void far _loadds btv_get_first(struct fw_btv_context far *self, long record, int index)
{
 SETBTV(self->handle);
 GETBTV(record,0L,index,12);
 RSTBTV();
}

void far _loadds btv_get_last(struct fw_btv_context far *self, long record, int index)
{
 SETBTV(self->handle);
 GETBTV(record,0L,index,13);
 RSTBTV();
}

void far _loadds btv_get_current(struct fw_btv_context far *self, long record, int index)
{
 SETBTV(self->handle);
 /* BC31 evaluates arguments right-to-left. The outer index word also supplies
  * ABSBTV's index, and remains for the single ten-byte caller cleanup. */
 ((void (far *)(long,long,int))GABBTV)(record,((long (far *)(void))ABSBTV)(),index);
 RSTBTV();
}

extern void far * far dispatch_table;
extern char far memory_failure_so_view;

#pragma option -Z -Oe -Og
void far _loadds btv_destroy(struct fw_btv_context far *self, int flags)
{
 register int destroy=flags;
 if (self) { *(void far * far *)self=&dispatch_table; if (self->handle) CLSBTV(self->handle); self->handle=0; if (destroy&1) ((void(far *)(struct fw_btv_context far *))memory_release)(self); }
}
#pragma option -Od -Z-


unsigned long far * far _loadds random_init_clock(unsigned long far *self)
{
 if (self || (self=memory_allocate(4))) {
  
/* seed: the DOS clock, hours and minutes in the high word, seconds and hundredths below */
  asm mov ah, 2ch;
  asm int 21h;
  asm shl ecx, 16;
  asm mov cx, dx;
  asm les bx, self;
  asm mov es:[bx], ecx;
 }
 return self;
}

unsigned long far * far _loadds random_init_seed(unsigned long far *self, unsigned long seed)
{
 if (self || (self=memory_allocate(4))) *self=seed;
 return self;
}

unsigned long far _loadds random_next(unsigned long far *self)
{
 
/* seed = seed * 16807 % 2147483647, through the 64-bit product */
 asm les bx, self;
 asm mov edx, 41A7h;
 asm mov eax, es:[bx];
 asm mul edx;
 asm mov ecx, 7FFFFFFFh;
 asm div ecx;
 asm mov es:[bx], edx;
 return *self;
}

void far _loadds random_destroy(void far *self, int flags)
{
 _AX=flags;
 if (self && (_AX&1)) memory_release((long)self);
}

void far * far _loadds memory_allocate(unsigned size)
{
 return ALCMEM(size);
}

void far _loadds memory_release(long self)
{
 GALFREE((long)self);
}




