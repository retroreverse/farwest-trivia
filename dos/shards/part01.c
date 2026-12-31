/* Separate recovered base-method translation unit; targets are in part01_map.json. */
struct fw_object;
extern void far fw_base_construct(long);
extern void far fw_base_destruct(struct fw_object far *,int);
#include "common.h"
/* Recovered support object prefixes. No unobserved fields are accessed. */
typedef void (far *fw_method)(void);
extern char far check_fw_hex_view, codec_key_view, memory_failure_so_view;
struct fw_object { fw_method far */* +0x00 */ vtable; char /* +0x04 */ file_name[80]; long /* +0x54 */ handle; };
extern fw_method far fw_base_vtable[], far fw_codec_vtable[], far fw_btv_vtable[];
extern unsigned char far fw_hex[];
extern void far * far fw_allocate(unsigned);
extern void far fw_release(long);
extern unsigned far STRLEN(long);
extern void far STZCPY(char far *, long, int);
extern int far SAMEAS(long, long);
extern char far BTURNO[];
extern long far OPNBTV(long, int);
extern long far ABSBTV(void);
extern void far GABBTV(long, long, int);
extern int far AABBTV(long, long, int);
extern void far INSBTV(long);
extern int far DINSBTV(long);
extern void far INVBTV(long,int);
extern void far UPDBTV(long);
extern int far DUPDBTV(long);
extern void far UPVBTV(long,int);
extern int far LLNBTV(void);
extern void far DELBTV(void);
extern int far QRYBTV(long,int,int);

struct fw_object far * far _loadds fw_base_init(struct fw_object far *self)
{
 if (self || (self=fw_allocate(14))!=0) self->vtable=fw_base_vtable;
 return self;
}
#pragma option -Z -Oe -Og
void far _loadds fw_base_destroy(struct fw_object far *self, int flags)
{
 _AX=flags;
 if (self) { self->vtable=fw_base_vtable; if (_AX&1) ((void (far *)(struct fw_object far *))fw_release)(self); }
}
#pragma option -Od -Z-

#pragma option -Z -Oe -Og
char far * far _loadds fw_reverse(long s)
{
 char temp;
 register int left=0;
 _DX=STRLEN(s)-1;
 if (left<(int)_DX) do {
  temp=((char far *)s)[left];
  ((char far *)s)[left]=((char far *)s)[_DX];
  left++;
  ((char far *)s)[_DX]=temp;
  _DX--;
 } while(left<(int)_DX);
 return (char far *)s;
}
#pragma option -Od -Z-

#pragma option -Z -Oe -Og
char far * far _loadds fw_swap_halves(char far *s)
{
 int right,left; char temp;
 right=STRLEN((long)s)/2;
 for(left=0;s[right];left++,right++) { temp=s[left]; s[left]=s[right]; s[right]=temp; }
 return s;
}
#pragma option -Od -Z-

#pragma option -Z -Oe -Og
struct fw_object far * far _loadds fw_codec_init(struct fw_object far *self)
{
 if (self || (self=fw_allocate(14))!=0) { fw_base_construct((long)self); self->vtable=fw_codec_vtable; }
 return self;
}
#pragma option -Od -Z-

#pragma option -Z -Oe -Og
unsigned char far * far _loadds fw_encode(long self, unsigned char far *s)
{
 ((void (far *)(long))fw_swap_halves)((long)s); fw_reverse((long)s);
 s[2]=(s[2]<<2)^0x12; s[3]=(s[3]>>2)^0x12;
 s[4]=(s[4]>>3)^0x12; s[5]=(s[5]<<1)^0x12;
 ((unsigned char far *)self)[4]=fw_hex[(s[2]&0xf0)>>4]; ((unsigned char far *)self)[5]=fw_hex[s[2]&15];
 ((unsigned char far *)self)[6]=fw_hex[(s[3]&0xf0)>>4]; ((unsigned char far *)self)[7]=fw_hex[s[3]&15];
 ((unsigned char far *)self)[8]=fw_hex[(s[4]&0xf0)>>4]; ((unsigned char far *)self)[9]=fw_hex[s[4]&15];
 ((unsigned char far *)self)[10]=fw_hex[(s[5]&0xf0)>>4]; ((unsigned char far *)self)[11]=fw_hex[s[5]&15];
 ((unsigned char far *)self)[12]=0;
 return (unsigned char far *)self+4;
}
#pragma option -Od -Z-

int far _loadds fw_check(unsigned char far *self, const char far *value)
{
 char name[10];
 STZCPY(name,(long)BTURNO,9);
 return SAMEAS((long)value,(long)fw_encode((long)self,(unsigned char far *)name));
}
#pragma option -Z -Oe -Og
void far _loadds fw_codec_destroy(struct fw_object far *self, int flags)
{
 register int destroy=flags;
 if (self) { self->vtable=fw_codec_vtable; fw_base_destruct(self,0); if (destroy&1) fw_release((long)self); }
}
#pragma option -Od -Z-

struct fw_object far * far _loadds fw_btv_init(struct fw_object far *self,const char far *name,int mode)
{
 if (self || (self=fw_allocate(88))!=0) { self->vtable=fw_btv_vtable; STZCPY(self->file_name,(long)name,80); *(void far * far *)&self->handle=((void far * (far *)(long,int))OPNBTV)((long)name,mode); }
 return self;
}
long far _loadds fw_absolute(struct fw_btv_context far *self)
{
 long result; SETBTV(self->handle); result=ABSBTV(); RSTBTV(); return result;
}
void far _loadds fw_get_absolute(struct fw_btv_context far *self,long record,long position,int key)
{
 SETBTV(self->handle); GABBTV(record,position,key); RSTBTV();
}
int far _loadds fw_access_absolute(struct fw_btv_context far *self,long record,long position,int key)
{
 int result; SETBTV(self->handle); result=AABBTV(record,position,key); RSTBTV(); return result;
}

int far _loadds fw_step33(struct fw_btv_context far *self,long record)
{
 int result; SETBTV(self->handle); result=STPBTV(record,33); RSTBTV(); return result;
}

int far _loadds fw_step24(struct fw_btv_context far *self,long record)
{
 int result; SETBTV(self->handle); result=STPBTV(record,24); RSTBTV(); return result;
}

int far _loadds fw_step35(struct fw_btv_context far *self,long record)
{
 int result; SETBTV(self->handle); result=STPBTV(record,35); RSTBTV(); return result;
}

int far _loadds fw_step34(struct fw_btv_context far *self,long record)
{
 int result; SETBTV(self->handle); result=STPBTV(record,34); RSTBTV(); return result;
}

void far _loadds fw_insert(struct fw_btv_context far *self,long record)
{
 SETBTV(self->handle); INSBTV(record); RSTBTV();
}

int far _loadds fw_insert_checked(struct fw_btv_context far *self,long record)
{
 int result; SETBTV(self->handle); result=DINSBTV(record); RSTBTV(); return result;
}

void far _loadds fw_insert_variable(struct fw_btv_context far *self,long record,int key)
{
 SETBTV(self->handle); INVBTV(record,key); RSTBTV();
}

void far _loadds fw_update(struct fw_btv_context far *self,long record)
{
 SETBTV(self->handle); UPDBTV(record); RSTBTV();
}

int far _loadds fw_update_checked(struct fw_btv_context far *self,long record)
{
 int result; SETBTV(self->handle); result=DUPDBTV(record); RSTBTV(); return result;
}

void far _loadds fw_update_variable(struct fw_btv_context far *self,long record,int key)
{
 SETBTV(self->handle); UPVBTV(record,key); RSTBTV();
}

int far _loadds fw_record_length(struct fw_btv_context far *self)
{
 int result; SETBTV(self->handle); result=LLNBTV(); RSTBTV(); return result;
}

void far _loadds fw_delete(struct fw_btv_context far *self)
{
 SETBTV(self->handle); DELBTV(); RSTBTV();
}

int far _loadds fw_query55(struct fw_btv_context far *self,long record,int key)
{
 int result; SETBTV(self->handle); result=QRYBTV(record,key,55); RSTBTV(); return result;
}





