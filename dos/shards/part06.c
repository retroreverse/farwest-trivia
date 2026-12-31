/* Recovered Farwest support methods, NE segment 3. */
#include "common.h"
#pragma option -Z
#pragma option -Oe
/* Suppress redundant loads and use the recovered register allocation.
 * The command-line baseline remains -c -3 -ml -Od -W-. */
struct recipient { unsigned char far */* +0x00 */ flags; long /* +0x04 */ room; unsigned /* +0x08 */ status; };
struct audience { struct recipient far * far */* +0x00 */ users; };
extern int far USRNUM;
extern int far NTERMS;
extern void far OUTMLT(int);
extern void far CLRMLT(void);
extern long far UACOFF(int);
extern int far UHSKEY(long, long);
extern void far release_object(long);

void far _loadds channel_flush_others(struct audience far *self)
{
 int current;
 register int i;
 for (i=0; i<NTERMS; ++i)
  if ((self->users[i]->status & 1) && self->users[current=USRNUM]->room == self->users[i]->room && current != i)
   OUTMLT(i);
 CLRMLT();
}

void far _loadds channel_flush_others_2(struct audience far *self)
{
 int current;
 register int i;
 for (i=0; i<NTERMS; ++i)
  if ((self->users[i]->status & 1)
      && self->users[current=USRNUM]->room == self->users[i]->room
      && current != i
      && !(self->users[i]->flags[USRNUM] & 1))
   OUTMLT(i);
 CLRMLT();
}

void far _loadds channel_flush_keyed(struct audience far *self, long key)
{
 int current;
 register int i;
 for (i=0; i<NTERMS; ++i)
  if ((self->users[i]->status & 1)
      && self->users[current=USRNUM]->room == self->users[i]->room
      && current != i
      && !(self->users[i]->flags[USRNUM] & 1)
      && UHSKEY(UACOFF(i), key))
   OUTMLT(i);
 CLRMLT();
}

void far _loadds channel_flush_keyed_2(struct audience far *self, long key)
{
 int current;
 register int i;
 for (i=0; i<NTERMS; ++i)
  if ((self->users[i]->status & 1)
      && self->users[current=USRNUM]->room == self->users[i]->room
      && current != i
      && !(self->users[i]->flags[USRNUM] & 2)
      && !(self->users[i]->flags[USRNUM] & 1)
      && UHSKEY(UACOFF(i), key))
   OUTMLT(i);
 CLRMLT();
}

void far _loadds channel_flush_except(struct audience far *self, int excluded)
{
 int current;
 register int i;
 for (i=0; i<NTERMS; ++i)
  if ((self->users[i]->status & 1)
      && self->users[current=USRNUM]->room == self->users[i]->room
      && current != i
      && i != excluded
      && !(self->users[i]->flags[USRNUM] & 1))
   OUTMLT(i);
 CLRMLT();
}

void far _loadds channel_flush_except_2(struct audience far *self, int excluded, long key)
{
 int current;
 register int i;
 for (i=0; i<NTERMS; ++i)
  if ((self->users[i]->status & 1)
      && self->users[current=USRNUM]->room == self->users[i]->room
      && current != i
      && i != excluded
      && !(self->users[i]->flags[USRNUM] & 1)
      && UHSKEY(UACOFF(i), key))
   OUTMLT(i);
 CLRMLT();
}

void far _loadds channel_flush_except_3(struct audience far *self, int excluded, long key)
{
 int current;
 register int i;
 for (i=0; i<NTERMS; ++i)
  if ((self->users[i]->status & 1)
      && self->users[current=USRNUM]->room == self->users[i]->room
      && current != i
      && i != excluded
      && !(self->users[i]->flags[USRNUM] & 1)
      && !(self->users[i]->flags[USRNUM] & 2)
      && UHSKEY(UACOFF(i), key))
   OUTMLT(i);
 CLRMLT();
}

void far _loadds channel_flush_user(struct audience far *self, int user)
{
 if (!(self->users[user]->flags[USRNUM] & 1) && self->users[USRNUM]->room == self->users[user]->room) OUTMLT(user);
 CLRMLT();
}

void far _loadds channel_flush_user_2(struct audience far *self, int user, long key)
{
 if (!(self->users[user]->flags[USRNUM] & 1)
      && self->users[USRNUM]->room == self->users[user]->room
      && UHSKEY(UACOFF(user), key)) OUTMLT(user);
 CLRMLT();
}

void far _loadds channel_flush_user_3(struct audience far *self, int user, long key)
{
 if (!(self->users[user]->flags[USRNUM] & 1)
      && self->users[USRNUM]->room == self->users[user]->room
      && !(self->users[user]->flags[USRNUM] & 2)
      && UHSKEY(UACOFF(user), key)) OUTMLT(user);
 CLRMLT();
}

void far _loadds channel_flush_self(void)
{
 OUTMLT(USRNUM);
 CLRMLT();
}

void far _loadds channel_destroy(void far *self, int arg)
{
 /* The generated deleting-destructor ABI keeps the flag in AX.
  * Borland pseudo-register syntax preserves its accumulator TEST encoding. */
 _AX=arg;
 if (self && (_AX & 1)) release_object((long)self);
}

/* Score record and per-user Btrieve cursor. Offsets are observed in the DLL. */
struct score_record { char /* +0x00 */ name[30]; unsigned long /* +0x1E */ score, /* +0x22 */ high; };
struct score_cursor { long /* +0x00 */ position; int /* +0x04 */ key; };
struct score_file {
 void far */* +0x00 */ dispatch;
 char /* +0x04 */ file_name[80]; long /* +0x54 */ handle;
 struct score_record /* +0x58 */ record;
 struct score_cursor far */* +0x7E */ cursors;
};
typedef char score_file_size[(sizeof(struct score_file)==0x82)?1:-1];
typedef void (far *score_destructor)(struct score_file far *, int);
extern score_destructor far score_dispatch[1];
extern void far * far allocate_object(unsigned);
extern void far * far ALCZER(unsigned);
extern void far base_construct(long, long, int);
extern int far find_record(long, long, int);
extern int far read_record(long, void far *, int);
extern void far update_record(long, void far *);
extern void far update_record_words(struct score_file far *, void far *);
extern void far insert_record(struct score_file far *, void far *);
extern int far seek_record(long, int);
extern long far record_position(long);
extern int far first_record(long, int);
extern int far next_record(long);
extern int far advance_record(long);
extern void far finish_record(long);
extern int far seek_position(long, void far *, long, int);
extern void far delete_record(long, int, long);
extern void far base_destroy(long, int);
extern void far * far STZCPY(void far *, long, int);
extern void far SETMEM(void far *, int, int);
extern void far GALFREE(long);
extern void far report_cursor(char *, char *, char *, int, int);
extern char cursor_message[], cursor_file[], cursor_context[];

struct score_file far * far _loadds scores_init(struct score_file far *self, long path)
{
 if (self || (self=allocate_object(0x82)) != 0) {
  base_construct((long)self,path,0x26);
  self->dispatch=(void far *)score_dispatch;
  self->cursors=ALCZER(NTERMS * sizeof(struct score_cursor));
 }
 return self;
}
void far _loadds scores_add(struct score_file far *self, long name, unsigned long amount)
{
 if (find_record((long)self,name,0)) {
  read_record((long)self,&self->record,0);
  self->record.score+=amount;
  if (self->record.score > self->record.high)
   self->record.high=self->record.score;
  update_record((long)self,&self->record);
 } else {
  STZCPY(&self->record,name,30);
  self->record.score=amount;
  self->record.high=amount;
  insert_record(self,&self->record);
 }
}
#pragma option -Z-
struct score_record far * far _loadds scores_find(struct score_file far *self, long name)
{
 if (find_record((long)self,name,0)) {
  read_record((long)self,&self->record,0);
  return &self->record;
 }
 {
  SETMEM(&self->record,0x26,0);
  return 0;
 }
}
struct score_record far * far _loadds scores_seek(struct score_file far *self, int key)
{
 if (seek_record((long)self,key)) {
  read_record((long)self,&self->record,key);
  self->cursors[USRNUM].position=record_position((long)self);
  self->cursors[USRNUM].key=key;
  return &self->record;
 }
 {
  SETMEM(&self->record,0x26,0);
  return 0;
 }
}
struct score_record far * far _loadds scores_next(struct score_file far *self)
{
 /* Cache the byte offset because Borland evaluates the key argument first. */
 int user;
 if (seek_position((long)self,&self->record,((struct score_cursor far *)((char far *)self->cursors+user))->position,((struct score_cursor far *)((char far *)self->cursors+(user=USRNUM*6)))->key)) {
  if (next_record((long)self)) {
   read_record((long)self,&self->record,self->cursors[USRNUM].key);
   self->cursors[USRNUM].position=record_position((long)self);
   return &self->record;
  }
 } else {
  report_cursor(cursor_message,cursor_file,cursor_context,USRNUM,self->cursors[USRNUM].key);
 }
 SETMEM(&self->record,0x26,0);
 return 0;
}
#pragma option -Z
int far _loadds scores_delete(struct score_file far *self, long name)
{
 int result=0;
 if (find_record((long)self,name,0)) {
  delete_record((long)self,0,0L);
  finish_record((long)self);
  result=1;
 }
 return result;
}
long far _loadds scores_clear_current(struct score_file far *self)
{
 long count=0;
 if (first_record((long)self,0)) do {
  ++count;
  read_record((long)self,&self->record,0);
  self->record.score=0;
  update_record_words(self,&self->record);
 } while (advance_record((long)self));
 return count;
}
long far _loadds scores_clear_high(struct score_file far *self)
{
 long count=0;
 if (first_record((long)self,0)) do {
  ++count;
  read_record((long)self,&self->record,0);
  self->record.high=0;
  update_record_words(self,&self->record);
 } while (advance_record((long)self));
 return count;
}
void far _loadds scores_destroy(struct score_file far *self, int arg)
{
 register int flags=arg;
 if (self) {
  self->dispatch=(void far *)score_dispatch;
  GALFREE((long)self->cursors);
  base_destroy((long)self,0);
  if (flags & 1) release_object((long)self);
 }
}

/* Display helpers use the next original data group (NE segment 12). */
extern char *banner_lines[];
/* struct usracc of the SDK's usracc.h, as far as the flags */
struct sdk_usracc {
    char /* +0x00 */ userid[30], /* +0x1E */ psword[10], /* +0x28 */ usrnam[30], /* +0x46 */ usrad1[30], /* +0x64 */ usrad2[30], /* +0x82 */ usrad3[30], /* +0xA0 */ usrad4[30], /* +0xBE */ usrpho[16];
    char /* +0xCE */ systyp, /* +0xCF */ usrprf, /* +0xD0 */ ansifl;
    unsigned char /* +0xD1 */ scnwid;           /* screen width */
    char /* +0xD2 */ scnbrk, /* +0xD3 */ scnfse, /* +0xD4 */ age, /* +0xD5 */ sex;
    unsigned /* +0xD6 */ credat, /* +0xD8 */ usedat;
    int /* +0xDA */ csicnt;
    unsigned /* +0xDC */ flags;
};
extern struct sdk_usracc far * far USAPTR;
extern unsigned far STRLEN(long);
extern char far * far SPR(char *, ...);
extern void far PMLT(long, char *, long);
extern char banner_format[], banner_prefix[];
extern char answer_yes[], answer_no[], number_one[], number_two[], number_three[];
extern char number_format[], number_suffix[], number_buffer[];
extern void far STZCAT(char *, char *, int);

#pragma option -k-
void far _loadds display_centered_banner(void)
{
 int i;
 for (i=0; *banner_lines[i]; ++i)
  PMLT((long)SPR(banner_format,37,(USAPTR->scnwid-STRLEN((long)banner_lines[i]))/2,37),banner_prefix,(long)banner_lines[i]);
}
#pragma option -k
char far * far _loadds boolean_text(int value)
{
 return value ? answer_yes : answer_no;
}
char far * far _loadds ordinal_text(int value)
{
 switch (value) {
 case 1: STZCPY(number_buffer,(long)(char far *)number_one,16); break;
 case 2: STZCPY(number_buffer,(long)(char far *)number_two,16); break;
 case 3: STZCPY(number_buffer,(long)(char far *)number_three,16); break;
 default:
  STZCPY(number_buffer,(long)SPR(number_format,value),16);
  STZCAT(number_buffer,number_suffix,16);
  break;
 }
 return number_buffer;
}
/* struct btvblk of the SDK's btvstf.h, as far as the record */
struct sdk_btvblk {
    char /* +0x00 */ posblk[128];
    char far */* +0x80 */ filnam; int /* +0x84 */ reclen; char far */* +0x86 */ key;
    struct sdk_usracc far */* +0x8A */ data;    /* the record buffer; here of the account file */
};
extern struct sdk_btvblk far * far ACCBB;
extern int far OBTBTV(long, long, long);
int far _loadds account_exists(long name)
{
 int result=0;
 SETBTV((long)ACCBB);
 if (OBTBTV(0L,name,0x50000L) && !(ACCBB->data->flags & 8)) result=1;
 RSTBTV();
 return result;
}


/* Original inline table at 3:1304. The verifier maps this separate OMF
 * data contribution into its original CODE span without altering bytes. */

