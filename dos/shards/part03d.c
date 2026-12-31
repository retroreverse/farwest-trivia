#include "common.h"
/* The shard crosses three original translation units. Build PART03_UNIT=7,
 * 8 and 9 separately so each object's DGROUP has its original selector.
 * Unit 10 contains segment 2 with DGROUP 9; unit 11 emits the CODE table. */
#ifndef PART03_UNIT
#define PART03_UNIT 9
#endif
extern void far DFSTHN(void);
extern void far DFTINJ(void);
#if PART03_UNIT == 9
/* Default virtual hooks. The unused self argument preserves their ABI. */
int far _loadds game_base_logon(void far *self) { return 0; }
void far _loadds game_base_enter(void far *self) { }
int far _loadds game_base_resume(void far *self) { return 1; }
int far _loadds game_base_input(void far *self) { return 1; }
int far _loadds game_base_post_input(void far *self) { return 1; }
int far _loadds game_base_status(void far *self) { return 0; }
int far _loadds game_base_poll(void far *self) { return 0; }
void far _loadds game_base_depart(void far *self) { }
void far _loadds game_base_hangup(void far *self) { }
void far _loadds game_base_midnight(void far *self) { DFSTHN(); }
int far _loadds game_base_inject(void far *self) { DFTINJ(); return 1; }
int far _loadds game_base_event(void far *self) { return 0; }
void far _loadds game_base_forget(void far *self) { }
void far _loadds game_base_update(void far *self) { }
void far _loadds game_base_cleanup(void far *self) { }
#endif

#if PART03_UNIT == 9
struct base_object { void (far * far */* +0x00 */ vtable)(void); };
extern void (far * far base_vtable[])(void);
extern void far * far memory_allocate(unsigned);
extern void far memory_release(void far *);
struct base_object far * far _loadds game_base_init(struct base_object far *self)
{
 if (self || (self = memory_allocate(4)) != 0) self->vtable = base_vtable;
 return self;
}
#pragma option -Z -Oe -Og
void far _loadds game_base_destroy(struct base_object far *self, int flags)
{
 _AX=flags;
 if(self) { self->vtable=base_vtable; if(_AX&1) memory_release(self); }
}
#pragma option -Od -Z-

#endif
#if PART03_UNIT == 8
/* Private data layout of the logging translation unit (NE segment 8). */
extern char near log_name[];
extern char near log_title[];
extern int near log_initialized;
extern char near log_buffer[];
/* DOS find-first and bounded copy use the original register-level ABI. */
int far _loadds dos_file_exists(char far *path)
{
 asm mov ax, 4e00h;
 asm xor cx, cx;
 asm lds dx, path;
 asm int 21h;
 asm jnc found;
 asm mov ax, 0;
 asm jmp done_find;
found:
 asm mov ax, 1;
done_find:
 asm jmp find_exit;
find_exit:
}
char far * far _loadds string_copy_zero_fill(char far *dest, long source, unsigned count)
{

 asm mov cx, count;
 asm jcxz finished;
 asm mov dx, ds;
 asm les bx, dest;
 asm lds si, source;
 asm jmp copy_byte;
next_byte:
 asm inc si;
 asm inc bx;
copy_byte:
 asm mov al, [si];
 asm dec cx;
 asm or al, al;
 asm jz clear_byte;
 asm mov es:[bx], al;
 asm or cx, cx;
 asm jnz next_byte;
 asm jmp clear_byte;
next_clear:
 asm inc bx;
 asm dec cx;
clear_byte:
 asm mov byte ptr es:[bx], 0;
 asm jcxz restore_ds;
 asm jmp next_clear;
restore_ds:
 asm mov ds, dx;
finished:
 return dest;
}
#pragma option -k-
void far _loadds log_initialize(long name, long title)
{
 if (!log_initialized) {
  string_copy_zero_fill(log_name, name, 80);
  string_copy_zero_fill(log_title, title, 80);
 }
 log_initialized = 1;
}

#endif

#if PART03_UNIT == 7
extern char near unknown_source[];
extern char near unknown_topic[];
extern char near pure_virtual_message[];
extern int far log_append(long, long, long, ...);
#pragma option -k-
void far _loadds memory_report_failure(void)
{
 log_append((long)(char far *)unknown_source,
            (long)(char far *)unknown_topic,
            (long)(char far *)pure_virtual_message);
}
#endif
#if PART03_UNIT == 8
extern void far * far FOPEN(char far *, char far *);
extern int far FPRINTF(long, char far *, ...);
extern int far FCLOSE(long);
extern unsigned far NOW(void);
extern unsigned far TODAY(void);
extern long far NCTIME(unsigned);
extern long far NCEDAT(unsigned);
extern int far VSPRINTF(char far *, long, char far *);
extern char near mode_append[], mode_write[], log_prefix[], line_format[];
extern char near header_rule[], header_file[], header_date[];
extern char near header_comments[], header_support[], header_warning[];
#pragma option -Z -Oe -Og
int far _loadds log_append(long source, long topic, long format, ...)
{
 void far *file;
 char far *arguments;
 register int result;
 if (dos_file_exists(log_name)) {
  if ((file=FOPEN(log_name, mode_append)) != 0) {
append_record:
   FPRINTF((long)file,log_prefix,NCEDAT(TODAY()),NCTIME(NOW()),source,topic);
   /* Construct the 16:16 stack varargs pointer without widening it. */
   arguments=(char far *)(&format+1);
   VSPRINTF(log_buffer,format,arguments);
   result=FPRINTF((long)file,line_format,log_buffer);
   FCLOSE((long)file);
   goto return_result;
  } return -1;
 } else {
  if ((file=FOPEN(log_name,mode_write)) != 0) {
   ((int (far *)(void far *,char far *))FPRINTF)(file,header_rule);
   FPRINTF((long)file,header_file,log_name);
   FPRINTF((long)file,header_date,NCEDAT(TODAY()));
   FPRINTF((long)file,header_rule);
   FPRINTF((long)file,header_comments);
   FPRINTF((long)file,header_support,log_title);
   FPRINTF((long)file,header_warning);
   FPRINTF((long)file,header_rule);
   goto append_record;
  } return -1;
 }
return_result:
 return result;
}
#pragma option -Od -Z-

void far _loadds log_shutdown(void)
{
 if (log_initialized) { }
 log_initialized = 0;
}
#endif

#if PART03_UNIT == 10
#include <dos.h>
/* Recovered game object fields, through the last constructor write. */
struct trivia_user {
    unsigned char far */* +0x00 */ flags_by_user;
    long /* +0x04 */ room;                      /* users hear those in the same room */
    unsigned /* +0x08 */ flags;
};
struct round_record { long /* +0x00 */ score, /* +0x04 */ question, /* +0x08 */ detail; };
/* The game.  The members question to prompt are a record of the question server. */
struct game_object {
    void (far * far */* +0x00 */ vtable)(void);
    struct trivia_user far * far */* +0x04 */ users;
    long /* +0x08 */ channel;                   /* channel_init: who hears whom */
    long /* +0x0C */ preferences;               /* preferences_init: the file of the users' preferences */
    long /* +0x10 */ ranking;                   /* scores_init: the score file */
    long /* +0x14 */ randomizer;                /* random_init_clock */
    long /* +0x18 */ question, /* +0x1C */ reward;
    char /* +0x20 */ category[0x18];
    unsigned char /* +0x38 */ answer[0x50];
    char /* +0x88 */ prompt[0x320];
    unsigned char /* +0x3A8 */ hint[0x50];
    char /* +0x3F8 */ selected_category[0x18];
    struct round_record far */* +0x410 */ rounds;    /* one for each channel */
    int /* +0x414 */ ticks, /* +0x416 */ finished, /* +0x418 */ restart, /* +0x41A */ hint_count, /* +0x41C */ unavailable;
    long /* +0x41E */ previous_question;
    char /* +0x422 */ previous_category[0x18];
};
struct service_object;
struct service_vtable {
    unsigned char far * (far */* +0x00 */ encode)(long, unsigned char far *);   /* fw_encode */
    int (far */* +0x04 */ check)(long, char far *);        /* fw_check */
};
struct service_object { struct service_vtable far */* +0x00 */ vtable; };
extern struct service_object far * far service;
extern int far USRNUM;
extern int far NTERMS;
extern char near init_title[], init_demo[], init_full[], high_file[];
extern char near default_error_user[], error_format[], error_class[], error_file[];
/* the keys and codes of the level 3 options */
struct identity_config {
    char /* +0x00 */ edit_key[16];              /* GTCEDKY  */
    char /* +0x10 */ talk_key[16];              /* GTCTLKKY */
    char /* +0x20 */ sysop_key[16];             /* GTCSYSKY */
    char /* +0x30 */ error_key[16];             /* FTERRKEY */
    char /* +0x40 */ score_key[16];             /* FTHIGHKY */
    char /* +0x50 */ exempt_key[16];            /* FTEXEMPT */
    int /* +0x60 */ credit_rate;                /* GTCCRATE */
    char /* +0x62 */ activation_code[9];        /* ACTCODE  */
};
/* the level 4 options */
struct trivia_config {
    char /* +0x00 */ prompt[20];                /* GTCPRMPT */
    int /* +0x14 */ profanity_check;            /* GTCPFCHK */
    char /* +0x16 */ category[24];              /* FTCAT    */
    int /* +0x2E */ top_players;                /* FTMAXHGH */
    int /* +0x30 */ audit;                      /* FTVERAUD */
    int /* +0x32 */ sysop_exempt;               /* FTSYSEXM */
    int /* +0x34 */ logon_message;              /* FTLOGMSG */
    int /* +0x36 */ show_top_players;           /* FTDSPETR */
    int /* +0x38 */ clear_schedule;             /* FTCLRTOP: 1 daily, 2 weekly, ... 7 annual */
    int /* +0x3A */ clear_weekday;              /* FTWEEKDY */
    int /* +0x3C */ next_enabled;               /* FTNXTAVL */
    int /* +0x3E */ next_alone;                 /* FTNXTONE */
    int /* +0x40 */ minimum_users;              /* FTNUMUSR */
    int /* +0x42 */ hint_delay;                 /* FTHDELAY */
    int /* +0x44 */ question_delay;             /* FTQDELAY */
    int /* +0x46 */ difficulty;                 /* FTDIFLVL */
    int /* +0x48 */ show_answer;                /* FTSHANSR */
    char /* +0x4A */ error_userid[30];          /* FTERRID  */
    int /* +0x68 */ award_credits;              /* FTPAYOUT */
    long /* +0x6A */ awards[20];                /* FTPAY1 ... FTPAY20 */
};
extern struct identity_config far keys;
extern struct trivia_config far config;
extern void (far * far game_vtable[])(void);
extern void far * far memory_allocate(unsigned);
extern void far base_construct(long);
extern void far SHOCST(char far *, char far *);
extern void far SETMEM(void far *, unsigned, int);
extern void far * far scores_init(long, char far *);
extern void far * far random_init_clock(long);
extern void far * far ALCZER(unsigned);
extern int far QSERV_TEST(char far *);
extern void far STZCPY(char far *, char far *, unsigned);
extern void far MSG_ERROR(char far *, char far *, char far *, int,
                         char far *, char far *);
#pragma option -Z -Oe -Og
struct game_object far * far _loadds game_init(struct game_object far *self,
                                               long users,long channel,long preferences)
{
 if (self || (self=memory_allocate(0x43a))!=0) {
  base_construct((long)self);
  self->vtable=game_vtable;
  if (config.audit) {
   USRNUM=-1;
   if (!service->vtable->check((long)service,keys.activation_code))
   SHOCST(init_demo,init_title);
   else
    SHOCST(init_full,init_title);
  }
  /* The original implicit-this sequence keeps ES:BX across these stores. */
  self->users=(struct trivia_user far * far *)users;
  self->channel=channel;
  self->preferences=preferences;
  self->restart=1;
  self->finished=0;
  self->ticks=0;
  ((void (far *)(void far *,unsigned,char))SETMEM)(&self->question,0x390,0);
  ((void (far *)(void far *,unsigned,char))SETMEM)(self->hint,0x50,0);
  self->previous_question=0;
  ((void (far *)(void far *,unsigned,char))SETMEM)(self->previous_category,0x18,0);
  self->unavailable=0;
  self->ranking=(long)scores_init(0,high_file);
  self->randomizer=(long)random_init_clock(0);
  self->rounds=ALCZER(NTERMS*12);
 }
 return self;
}
#pragma option -Od -Z-

void far _loadds game_select_category(struct game_object far *self)
{
 if (QSERV_TEST(config.category))
  STZCPY(self->selected_category,config.category,0x18);
 else {
  STZCPY(self->selected_category,default_error_user,0x18);
  MSG_ERROR(error_format,error_class,error_file,0xb5,error_class,self->selected_category);
 }
}
#endif

#if PART03_UNIT == 11
/* The 60 bytes following the base destructor are data in the CODE segment. */
extern int far game_base_logon(void far *);
extern void far game_base_enter(void far *);
extern int far game_base_resume(void far *);
extern int far game_base_input(void far *);
extern int far game_base_post_input(void far *);
extern int far game_base_status(void far *);
extern int far game_base_poll(void far *);
extern void far game_base_depart(void far *);
extern void far game_base_hangup(void far *);
extern void far game_base_midnight(void far *);
extern int far game_base_inject(void far *);
extern int far game_base_event(void far *);
extern void far game_base_forget(void far *);
extern void far game_base_update(void far *);
extern void far game_base_cleanup(void far *);
#define VIRTUAL_ENTRY(f) ((void (far *)(void))(f))
void (far * far base_vtable[])(void) = {
 VIRTUAL_ENTRY(game_base_logon), VIRTUAL_ENTRY(game_base_enter),
 VIRTUAL_ENTRY(game_base_resume), VIRTUAL_ENTRY(game_base_input),
 VIRTUAL_ENTRY(game_base_post_input), VIRTUAL_ENTRY(game_base_status),
 VIRTUAL_ENTRY(game_base_poll), VIRTUAL_ENTRY(game_base_depart),
 VIRTUAL_ENTRY(game_base_hangup), VIRTUAL_ENTRY(game_base_midnight),
 VIRTUAL_ENTRY(game_base_inject), VIRTUAL_ENTRY(game_base_event),
 VIRTUAL_ENTRY(game_base_forget), VIRTUAL_ENTRY(game_base_update),
 VIRTUAL_ENTRY(game_base_cleanup)
};
#endif

