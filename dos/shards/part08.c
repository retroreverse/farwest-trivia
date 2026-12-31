#if defined(FW_PART08_C_ONLY) == defined(FW_PART08_ASM_ONLY)
#error Select exactly one part08 build unit; see build/part08/REPORT.md
#endif
/* All part08 callbacks are C; the verifier compiles this file once with
 * FW_PART08_C_ONLY. */
#ifndef FW_PART08_ASM_ONLY
#include "common.h"
#include <dos.h>
/* Original frameless callbacks omit the standard BP frame. */
#pragma option -k-

/* Fixed DGROUP objects and pointers; mapped explicitly in part08_map.json. */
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
extern char near module_keys_view_2[], module_config_view_2[];
#define KEYS ((struct identity_config near *)module_keys_view_2)
struct fw_dispatch;
typedef void (far *fw_method)(long);
struct fw_dispatch { fw_method far */* +0x00 */ methods; };
extern long near fw_dispatch_object;
extern long near fw_aux_object;
extern void far fw_object_start(void far *);
extern void far fw_object_reset(void far *);
extern void far fw_object_stop(void far *, int);
extern void far fw_object_close(void far *, int);
extern void far fw_aux_update(long, long);








extern long near fw_message_block, fw_other_object, fw_main_object;
extern long near fw_user_array;
extern int far NTERMS;
extern void far CLSMSG(long);
extern void far GALFREE(long);
extern void far fw_delete_dispatch(long, int);
extern void far fw_delete_main(long, int);
extern void far fw_delete_user(long, int);
extern void far fw_runtime_cleanup(void);



/* struct user of the SDK's majorbbs.h */
struct sdk_user {
    int /* +0x00 */ class; int far */* +0x02 */ keys;
    int /* +0x06 */ state, /* +0x08 */ substt;              /* module in effect; its own state */
    int /* +0x0A */ lofstt, /* +0x0C */ usetmr, /* +0x0E */ minut4, /* +0x10 */ countr;
    int /* +0x12 */ pfnacc;                     /* profanity accumulator */
    unsigned long /* +0x14 */ flags;
    unsigned /* +0x18 */ baud;
    int /* +0x1A */ crdrat;                     /* credits consumed per minute */
    int /* +0x1C */ nazapc, /* +0x1E */ linlim;
    void far */* +0x20 */ cltptr; void (far */* +0x24 */ polrou)(void);
    char /* +0x28 */ lcstat;
};
typedef char sdk_user_is_41[(sizeof(struct sdk_user) == 41) ? 1 : -1];
struct fw_trivia_user { long /* +0x00 */ flags; long /* +0x04 */ room; int /* +0x08 */ state; };
extern int far USRNUM;
extern struct sdk_user far * far USRPTR;
extern int far fw_activity_allowed(void);
extern void far PRFMLT(int, ...);
extern void far fw_main_refresh(long);
extern void far RSTRXF(void);
extern void far BTUINJ(int, int);
extern void far SETMEM(long, int, int);



extern void far BTUXNF(int, long);
extern void far PMLT(const char far *, ...);

extern unsigned far OUTBSZ;
extern unsigned far BTUOBA(int);
extern void far SETMBK(long);
extern void far * far fw_next_activity(void);
extern long far fw_activity_key(int, int);
extern int far HASKEY(long);
extern void far STZCPY(char far *, long, int);
extern void far fw_setmem_string(void far *, int, int);

/* The activity ABI is a far pointer split into offset and selector words.
 * DX still holds the selector after the assignment/null test. */






extern long far USAPTR;
extern char near fw_leave_format[];
extern long far fw_aux_name(long, long);
extern void far fw_main_depart(long);
/* Retain selector loads across adjacent expressions, as in the original. */






/* User lookup and trivia statistics display. */
extern int far MARGC;
extern long far MARGV[];
extern char far UIDXRF[];
extern char near fw_word_separator[], fw_kind_one[], fw_kind_other[], fw_empty_text[];
extern void far STZCAT(char far *, long, int);
extern void far fw_normalize_name(char far *);
extern int far fw_valid_name(char far *);
extern int far HDLUID(char far *);
extern char far * far fw_aux_lookup(long, char far *);
extern int far fw_aux_kind(long, char far *);
extern long far fw_aux_stat(long, char far *);
extern void far CLRMLT(void);


/* These same-segment entries return far. The Pascal argument supplies CS
 * after the near CALL's return offset; RETF consumes both words. */
int far _loadds command_find_user(int far *);
int far _loadds module_count_players(void);
void far _loadds display_other_players(void);
extern int far STATUS;
extern void far OUTMLT(int);
extern void far RSTMBK(void);



extern struct sdk_user far * far USER;
extern long far UACOFF(int);
extern char near fw_players_between[], fw_players_last[];


/* RETF consumes the pushed CS; callers retire the remaining four-byte
 * pointer argument through _SP before reading the integer result in _AX. */

extern int far UHSKEY(long, char far *);
extern void far channel_flush_use_view(long,int);
extern void far channel_flush_exc_view(long,int);


extern char far * far fw_import_FW_ACT_4(long,int);
extern int far OTHUSN;
extern int far SAMETO(long,char far *);
extern void far channel_flush_key_view(long,long);
extern void far channel_flush_exc_vi_2(long,int,long);
extern void far channel_flush_use_vi_2(long,int,long);


/* 4:17B0: far input callback. */

extern char near module_number_view[];
extern void far log_append_view(char far *, char far *, ...);
extern void far game_show_user_sc_view(long, long);
extern long far fw_import_FW_QSERV_3(void);
extern char far * far SPR(char far *, ...);
extern void far preferences_set_e_view(long, long, char far *);
extern void far preferences_set_e_vi_2(long, long, char far *);
extern void far preferences_set_n_view(long, long, char far *);
extern void far preferences_set_m_view(long, long, int);
extern void far BTUPMT(int, int);
extern int far SAMEAS(char far *, char far *);
extern void far * far fw_import_FW_ACT_3(int far *);
extern void far channel_flush_oth_vi_3(long);
extern void far SHOCST(char far *, char far *, ...);
extern void far BYENOW(int);
extern int far PFNLVL;
extern void far RSTRIN(void);
extern char far INPUT[];
extern int far STRLEN(char far *);
extern int far TOUPPER(int);
extern void far BTUMIL(int, int);
#define D14(off) (module_number_view + (off))
#define IN_SESSION ((struct sdk_user far *)USRPTR)
#define IN_USER (((struct fw_trivia_user far * far *)fw_user_array)[USRNUM])
#define IN_ARGV ((char far * far *)MARGV)
#define IN_ARG0(off) SAMEAS(IN_ARGV[0], D14(off))
#define IN_ARG1(off) SAMEAS(IN_ARGV[1], D14(off))
#define IN_METHOD(n) ((int (far *)(long))((struct fw_dispatch far *)fw_dispatch_object)->methods[n])(fw_dispatch_object)
#define IN_OPTION() ((int (far *)(long, char far *))((struct fw_dispatch far *)fw_other_object)->methods[1])(fw_other_object, KEYS->activation_code)
#define IN_KIND_TEXT() (fw_aux_kind(fw_aux_object, (char far *)USAPTR) == 1 ? D14(0x374) : D14(0x377))
#define IN_SHOW_STATS() PRFMLT(0x43, fw_aux_lookup(fw_aux_object, (char far *)USAPTR), fw_aux_stat(fw_aux_object, (char far *)USAPTR), fw_aux_name(fw_aux_object, USAPTR), IN_KIND_TEXT())
#define IN_GENDER_TEXT() (((char far *)USAPTR)[0xd5] == 'M' ? D14(0x4be) : D14(0x4c2))
#define IN_RESUME() PRFMLT(IN_SESSION->substt = 0x44); IN_SESSION->flags &= ~1L; IN_SESSION->flags &= ~0x2000L; BTUMIL(USRNUM, 0)
#define IN_EDIT(n) PRFMLT(IN_SESSION->substt = (n)); PRFMLT(0x4e); IN_SESSION->flags |= 1L; IN_SESSION->flags |= 0x2000L; BTUMIL(USRNUM, 0x4e)
/* Definitions follow in original segment-4 address order (077F..2DB1) so
 * that same-unit far calls assemble to the original PUSH CS/CALL NEAR. */
#pragma option -k- -Z -Oe -Og
void far _loadds display_players(void)
{
 register int user;
 register int selection;
 int seen;
 selection=module_count_players();
 if(selection==1) { PRFMLT(0x35); }
 else if(selection==2) {
  for(user=0;user<NTERMS;user++)
   if((((struct fw_trivia_user far * far *)fw_user_array)[user]->state&1) && user!=USRNUM && !(USER[user].flags&0x4000L)) {
    PRFMLT(0x36,UACOFF(user)); return;
   }
 } else if(selection>2) {
  seen=0;
  for(user=0;user<NTERMS;user++) {
   if((((struct fw_trivia_user far * far *)fw_user_array)[user]->state&1) && user!=USRNUM && !(USER[user].flags&0x4000L)) {
    if(selection-2==seen) PRFMLT(0x37,UACOFF(user));
    else if(selection-3==seen) PMLT(fw_players_between,UACOFF(user));
    else PMLT(fw_players_last,UACOFF(user));
    seen++;
   }
  }
 }
}
void far _loadds display_player_list(void)
{
 if (USRPTR->flags&0x4000L) display_other_players();
 else display_players();
}
#pragma option -Od -Z- -k-
void far _loadds session_enter(void)
{
    USRPTR->substt = 1;
    BTUXNF(USRNUM, 0x130000L);
    PMLT(module_config_view_2);
    ((struct fw_trivia_user far * far *)fw_user_array)[USRNUM]->state |= 1;
}
int far _loadds activity_list(void)
{
    char names[3][24];
    void far *activity;
    int count = 0;
    int finished = 0;
    if (BTUOBA(USRNUM) >= OUTBSZ - 144) {
        SETMBK(fw_message_block);
        while (count < 3) {
            if ((activity = fw_next_activity()) != 0) {
                if (HASKEY(fw_activity_key((int)activity, _DX))) {
                    STZCPY(names[count], (long)activity, 24);
                    ++count;
                    continue;
                }
            } else {
                fw_setmem_string(names[count], 24, 0);
                ++count;
                finished = 1;
            }
        }
        PRFMLT(0x5b, names[0], names[1], names[2]);
        if (!finished) {
            BTUINJ(USRNUM, 0xf0);
            return -1;
        }
    } else {
        BTUINJ(USRNUM, 0xf0);
        return -1;
    }
    session_enter();
    return 0;
}
#pragma option -k- -Z -Oe -Og
void far _loadds command_forget(void)
{
 int argument=1;
 register int target;
 target=command_find_user(&argument);
 if(target==-4) { }
 else if(target==-3) { }
 else if(target==-2) { PRFMLT(0x5d,MARGV[1]); fw_main_refresh(fw_main_object); }
 else if(target==-1) { PRFMLT(0x5c); fw_main_refresh(fw_main_object); }
 else if(target==USRNUM) { PRFMLT(0x5e); }
 else if(UHSKEY(UACOFF(target),module_keys_view_2+0x317)) { PRFMLT(0x5f,UACOFF(target)); }
 else {
  ((unsigned char far *)((struct fw_trivia_user far * far *)fw_user_array)[USRNUM]->flags)[target]|=1;
  PRFMLT(0x60,UACOFF(target));
 }
}
void far _loadds command_remember(void)
{
 int argument=1;
 int target;
 target=command_find_user(&argument);
 if(target==-4) { }
 else if(target==-3) { }
 else if(target==-2) { PRFMLT(0x5d,MARGV[1]); fw_main_refresh(fw_main_object); }
 else if(target==-1) { PRFMLT(0x5c); fw_main_refresh(fw_main_object); }
 else {
  ((unsigned char far *)((struct fw_trivia_user far * far *)fw_user_array)[USRNUM]->flags)[target]&=~1;
  PRFMLT(0x64,UACOFF(target));
 }
}
void far _loadds command_ignore(void)
{
 int argument=1;
 register int target;
 target=command_find_user(&argument);
 if(target==-4) { }
 else if(target==-3) { }
 else if(target==-2) { PRFMLT(0x5d,MARGV[1]); fw_main_refresh(fw_main_object); }
 else if(target==-1) { PRFMLT(0x5c); fw_main_refresh(fw_main_object); }
 else if(target==USRNUM) { PRFMLT(0x61); }
 else if(UHSKEY(UACOFF(target),module_keys_view_2+0x317)) { PRFMLT(0x5f,UACOFF(target)); }
 else {
  ((unsigned char far *)((struct fw_trivia_user far * far *)fw_user_array)[USRNUM]->flags)[target]|=2;
  PRFMLT(0x63,UACOFF(target));
 }
}
void far _loadds command_notice(void)
{
 int argument=1;
 int target;
 target=command_find_user(&argument);
 if(target==-4) { }
 else if(target==-3) { }
 else if(target==-2) { PRFMLT(0x5d,MARGV[1]); fw_main_refresh(fw_main_object); }
 else if(target==-1) { PRFMLT(0x5c); fw_main_refresh(fw_main_object); }
 else {
  ((unsigned char far *)((struct fw_trivia_user far * far *)fw_user_array)[USRNUM]->flags)[target]&=~2;
  PRFMLT(0x65,UACOFF(target));
 }
}
#pragma option -Od -Z- -k-
void far _loadds command_lookup_name(void)
{
    char name[256];
    int arg;
    fw_setmem_string(name, 256, 0);
    for (arg = 2; arg < MARGC; ++arg) {
        STZCAT(name, MARGV[arg], 256);
        STZCAT(name, (long)fw_word_separator, 256);
    }
    fw_normalize_name(name);
    if (fw_valid_name(name)) {
        if (!HDLUID(name)) {
            if (fw_aux_lookup(fw_aux_object, UIDXRF + 16)) {
                PRFMLT(0x3e, UIDXRF + 16,
                    fw_aux_lookup(fw_aux_object, UIDXRF + 16),
                    fw_aux_stat(fw_aux_object, UIDXRF + 16),
                    fw_aux_name(fw_aux_object, (long)(UIDXRF + 16)),
                    fw_aux_kind(fw_aux_object, UIDXRF + 16) == 1
                        ? fw_kind_one : fw_kind_other);
                return;
            }
            PRFMLT(0x3f, name, fw_empty_text);
            return;
        } else {
            CLRMLT();
            goto unknown_name;
        }
    } else {
unknown_name:
        PRFMLT(0x40, name);
    }
}
#pragma option -k- -Z -Oe -Og
void far _loadds command_direct_message(int argument)
{
 char message[256];
 register int target;
 if(USRPTR->flags&0x4000L) {
  PRFMLT(0x67); fw_main_refresh(fw_main_object);
 } else {
  target=command_find_user(&argument);
  switch((int)_AX) {
   case -1: PRFMLT(0x5c); fw_main_refresh(fw_main_object); break;
   case -2: PRFMLT(0x5d,MARGV[0]); fw_main_refresh(fw_main_object); break;
   case -3: break;
   case -4: break;
   default:
    if(argument<MARGC) {
     ((void(far *)(void far *,int,char))fw_setmem_string)(message,256,0);
     while(argument<MARGC) {
      STZCAT(message,MARGV[argument++],256);
      STZCAT(message,(long)fw_word_separator,256);
     }
     PRFMLT(0x55,USAPTR,message);
     PMLT(module_config_view_2);
     channel_flush_use_view(fw_main_object,target);
     PRFMLT(0x52,UACOFF(target));
     fw_main_refresh(fw_main_object);
    }
    break;
  }
 }
}
void far _loadds command_private_message(void)
{
 int argument=0;
 char message[256];
 register int target;
 if(USRPTR->flags&0x4000L) {
  PRFMLT(0x68); fw_main_refresh(fw_main_object);
 } else {
  target=command_find_user(&argument);
  switch((int)_AX) {
   case -1: PRFMLT(0x5c); fw_main_refresh(fw_main_object); break;
   case -2: PRFMLT(0x5d,MARGV[0]); fw_main_refresh(fw_main_object); break;
   case -3: break;
   case -4: break;
   default:
    if(argument<MARGC) {
     ((void(far *)(void far *,int,char))fw_setmem_string)(message,256,0);
     while(argument<MARGC) {
      STZCAT(message,MARGV[argument++],256);
      STZCAT(message,(long)fw_word_separator,256);
     }
     PRFMLT(0x56,USAPTR,message);
     PMLT(module_config_view_2);
     channel_flush_use_view(fw_main_object,target);
     PRFMLT(0x57,USAPTR,UACOFF(target),message);
     PMLT(module_config_view_2);
     channel_flush_exc_view(fw_main_object,target);
     PRFMLT(0x53,UACOFF(target));
     fw_main_refresh(fw_main_object);
    }
    break;
  }
 }
}
void far _loadds command_activity(long activity,int argument)
{
 char far *text;
 char message[256];
 register int scan;
 register int target;
 if(USRPTR->flags&0x4000L) {
  PRFMLT(0x66); fw_main_refresh(fw_main_object);
 } else {
  scan=argument;
  target=command_find_user(&argument);
  switch((int)_AX) {
   case -1:
    --argument;
    ((void(far *)(void far *,int,char))fw_setmem_string)(message,256,0);
    while(argument<MARGC) {
     STZCAT(message,MARGV[argument++],256);
     STZCAT(message,(long)fw_word_separator,256);
    }
    fw_normalize_name(message);
    text=fw_import_FW_ACT_4(activity,0);
    if(*text) {
     if(*message) PMLT(module_keys_view_2+0x324,text,message);
     else PMLT(module_keys_view_2+0x327,text);
     PMLT(module_config_view_2);
     channel_flush_key_view(fw_main_object,((long(far *)(long))fw_activity_key)(activity));
    }
    text=fw_import_FW_ACT_4(activity,1);
    if(*text) {
     if(*message) PMLT(module_keys_view_2+0x324,text,message);
     else PMLT(module_keys_view_2+0x327,text);
     fw_main_refresh(fw_main_object);
    }
    break;
   case -2:
    PRFMLT(0x5d,MARGV[scan]); fw_main_refresh(fw_main_object);
    break;
   case -3:
    OTHUSN=target;
    text=fw_import_FW_ACT_4(activity,5);
    if(*text) {
     ((void(far *)(void far *,int,char))fw_setmem_string)(message,256,0);
     ++argument;
     while(argument<MARGC) {
      STZCAT(message,MARGV[argument++],256);
      STZCAT(message,(long)fw_word_separator,256);
     }
     fw_normalize_name(message);
     if(*message) PMLT(module_keys_view_2+0x32b,text,message);
     else PMLT(module_keys_view_2+0x327,text);
     PMLT(module_config_view_2);
     channel_flush_key_view(fw_main_object,((long(far *)(long))fw_activity_key)(activity));
    }
    OTHUSN=target;
    text=fw_import_FW_ACT_4(activity,6);
    if(*text) { PMLT(module_keys_view_2+0x327,text); fw_main_refresh(fw_main_object); }
    break;
   case -4:
    text=fw_import_FW_ACT_4(activity,0);
    if(*text) {
     PMLT(module_keys_view_2+0x327,text);
     PMLT(module_config_view_2);
     channel_flush_key_view(fw_main_object,((long(far *)(long))fw_activity_key)(activity));
    }
    text=fw_import_FW_ACT_4(activity,1);
    if(*text) { PMLT(module_keys_view_2+0x327,text); fw_main_refresh(fw_main_object); }
    break;
   default:
    if(argument<MARGC && SAMETO(MARGV[argument],module_keys_view_2+0x340)) { scan=argument; ++scan; }
    else scan=argument;
    ((void(far *)(void far *,int,char))fw_setmem_string)(message,256,0);
    while(scan<MARGC) {
     STZCAT(message,MARGV[scan++],256);
     STZCAT(message,(long)fw_word_separator,256);
    }
    OTHUSN=target;
    text=fw_import_FW_ACT_4(activity,2);
    if(argument<MARGC) {
     if(!SAMETO(MARGV[argument],module_keys_view_2+0x340) && *text) {
      if(*message) PMLT(module_keys_view_2+0x32b,text,message);
      else PMLT(module_keys_view_2+0x327,text);
      PMLT(module_config_view_2);
      channel_flush_exc_vi_2(fw_main_object,OTHUSN,((long(far *)(long))fw_activity_key)(activity));
     }
    } else if(*text) {
     if(*message) PMLT(module_keys_view_2+0x32b,text,message);
     else PMLT(module_keys_view_2+0x327,text);
     PMLT(module_config_view_2);
     channel_flush_exc_vi_2(fw_main_object,OTHUSN,((long(far *)(long))fw_activity_key)(activity));
    }
    OTHUSN=target;
    text=fw_import_FW_ACT_4(activity,3);
    if(*text) {
     if(*message) PMLT(module_keys_view_2+0x32b,text,message);
     else PMLT(module_keys_view_2+0x327,text);
     if(argument<MARGC && SAMETO(MARGV[argument],module_keys_view_2+0x340)) PRFMLT(0x69);
     PMLT(module_config_view_2);
     channel_flush_use_vi_2(fw_main_object,OTHUSN,((long(far *)(long))fw_activity_key)(activity));
    }
    OTHUSN=target;
    text=fw_import_FW_ACT_4(activity,4);
    if(*text) {
     PMLT(module_keys_view_2+0x327,text);
     if(argument<MARGC && SAMETO(MARGV[argument],module_keys_view_2+0x340)) PRFMLT(0x69);
     fw_main_refresh(fw_main_object);
    }
    break;
  }
 }
}
#pragma option -Od -Z- -k-
void far _loadds activity_enter(void)
{
    if (!fw_activity_allowed()) {
        PRFMLT(0x59);
        fw_main_refresh(fw_main_object);
    } else {
        ((struct fw_trivia_user far * far *)fw_user_array)[USRNUM]->state &= ~1;
        RSTRXF();
        PRFMLT(0x5a);
        fw_main_refresh(fw_main_object);
        USRPTR->substt = 0x7d00;
        BTUINJ(USRNUM, 0xf0);
    }
}
void far _loadds module_enter(void)
{
    ((struct fw_dispatch far *)fw_dispatch_object)->methods[0](fw_dispatch_object);
    return;
}
#pragma option -k -Z -Oe -Og
int far _loadds module_input(void)
{
    void far *activity;
    int argument;
    SETMBK(fw_message_block);
    if (IN_SESSION->flags & 0x8000L) {
        switch (IN_SESSION->substt) {
        case 0:
        case 1:
            break;
        case 0x44:
        case 0x49:
            PRFMLT(IN_SESSION->substt);
            break;
        case 0x7d00:
            session_enter();
            OUTMLT(USRNUM);
            return 1;
        default:
            if (!IN_METHOD(2)) {
                log_append_view(D14(0x190), D14(0x1da), D14(0x3a0), IN_SESSION->substt);
                goto failed;
            }
            break;
        }
    } else if (IN_SESSION->flags & 2L) {
        switch (IN_SESSION->substt) {
        case 0:
        case 1:
            break;
        case 0x44:
        case 0x49:
            PRFMLT(IN_SESSION->substt);
            break;
        case 0x7d00:
            break;
        default:
            if (!IN_METHOD(3)) {
                log_append_view(D14(0x190), D14(0x1da), D14(0x3e1), IN_SESSION->substt);
                goto failed;
            }
            break;
        }
    } else if (MARGC == 0) {
        switch (IN_SESSION->substt) {
        case 0:
            break;
        case 1:
            game_show_user_sc_view(fw_dispatch_object, USAPTR);
            display_player_list();
            PRFMLT(0x9a);
            break;
        case 0x44:
            IN_SHOW_STATS();
            PRFMLT(0x44);
            break;
        case 0x49:
            PRFMLT(IN_SESSION->substt);
            break;
        case 0x4b:
        case 0x4c:
        case 0x4d:
            PRFMLT(0x4f);
            IN_RESUME();
            break;
        case 0x7d00:
            session_enter();
            OUTMLT(USRNUM);
            return 1;
        default:
            if (!IN_METHOD(4)) {
                log_append_view(D14(0x190), D14(0x1da), D14(0x422), D14(0x225), IN_SESSION->substt);
                goto failed;
            }
            break;
        }
    } else {
        switch (IN_SESSION->substt) {
        case 0:
            if (!IN_OPTION()) {
                if (fw_import_FW_QSERV_3() == 25L)
                    PRFMLT(0x32, D14(2), SPR(D14(0x1b7), 25L), D14(0x1bb));
                else
                    PRFMLT(0x33, D14(2));
                fw_main_refresh(fw_main_object);
            }
            if (!fw_aux_lookup(fw_aux_object, (char far *)USAPTR)) {
                preferences_set_e_view(fw_aux_object, USAPTR, SPR(D14(0x45f), USAPTR, D14(2)));
                preferences_set_e_vi_2(fw_aux_object, USAPTR, SPR(D14(0x476), USAPTR, D14(2)));
                preferences_set_n_view(fw_aux_object, USAPTR, SPR(D14(0x48a), USAPTR, D14(2)));
                preferences_set_m_view(fw_aux_object, USAPTR, 0);
            }
            IN_USER->state |= 1;
            IN_USER->room = 0;
            if (fw_aux_kind(fw_aux_object, (char far *)USAPTR))
                IN_USER->state |= 2;
            IN_SESSION->substt = 1;
            if (!(IN_SESSION->flags & 0x4000L)) {
                PMLT(D14(0x37e), fw_aux_lookup(fw_aux_object, (char far *)USAPTR));
                PMLT(module_config_view_2);
                fw_main_depart(fw_main_object);
            }
            if (KEYS->credit_rate != -1)
                IN_SESSION->crdrat = KEYS->credit_rate;
            BTUXNF(USRNUM, 0x130000L);
            PRFMLT(0x34, USAPTR, D14(2));
            display_player_list();
            BTUPMT(USRNUM, 0);
            IN_METHOD(1);
            break;
        case 1:
            if (IN_METHOD(5))
                break;
            else if (MARGC == 1) {
                if (IN_ARG0(0x4a7) || IN_ARG0(0x4a9)) {
                    IN_USER->state &= ~1;
                    if (!(IN_SESSION->flags & 0x4000L)) {
                        PMLT(D14(0x37e), fw_aux_stat(fw_aux_object, (char far *)USAPTR));
                        PMLT(module_config_view_2);
                        fw_main_depart(fw_main_object);
                    }
                    RSTRXF();
                    IN_METHOD(7);
                    return 0;
                } else if (IN_ARG0(0x4ae) || IN_ARG0(0x4b3)) {
                    break;
                } else if (IN_ARG0(0x4b6) || IN_ARG0(0x4bb)) {
                    if (HASKEY((long)(char far *)KEYS->edit_key)) {
                        if (IN_OPTION()) {
                            IN_USER->state &= ~1;
                            IN_USER->state |= 4;
                            if (!(IN_SESSION->flags & 0x4000L)) {
                                PRFMLT(0x42, USAPTR, IN_GENDER_TEXT(), D14(2));
                                PMLT(module_config_view_2);
                                fw_main_depart(fw_main_object);
                            }
                            IN_SHOW_STATS();
                            PRFMLT(IN_SESSION->substt = 0x44);
                        } else
                            PRFMLT(0xae);
                    } else
                        PRFMLT(0x45);
                    break;
                }
            } else if (MARGC > 1) {
                if (IN_ARG0(0x4c6)) {
                    command_forget();
                    break;
                } else if (IN_ARG0(0x4cd)) {
                    command_remember();
                    break;
                } else if (IN_ARG0(0x4d6)) {
                    command_ignore();
                    break;
                } else if (IN_ARG0(0x4dd)) {
                    command_notice();
                    break;
                } else if (IN_ARG0(0x4e4)) {
                    if (HASKEY((long)(char far *)(KEYS->sysop_key))) {
                        if (IN_OPTION()) {
                            if (MARGC > 2 && IN_ARG1(0x4e8)) {
                                command_lookup_name();
                                break;
                            }
                        } else
                            PRFMLT(0xad);
                    }
                } else if (IN_ARG0(0x4ed) || IN_ARG0(0x4f4)) {
                    if (IN_ARG1(0x374)) {
                        preferences_set_m_view(fw_aux_object, USAPTR, 1);
                        IN_USER->state |= 2;
                        PRFMLT(0x3c);
                    } else if (IN_ARG1(0x377)) {
                        preferences_set_m_view(fw_aux_object, USAPTR, 0);
                        IN_USER->state &= ~2;
                        PRFMLT(0x3d);
                    } else if (IN_ARG1(0x4f7))
                        activity_enter();
                    else
                        PRFMLT(0x41);
                    break;
                } else if (IN_ARG0(0x4fc) && IN_ARG1(0x504)) {
                    if (HASKEY((long)(char far *)(KEYS->talk_key)))
                        command_direct_message(2);
                    else
                        PRFMLT(0x58);
                    break;
                } else if (*IN_ARGV[0] == '/') {
                    if (HASKEY((long)(char far *)(KEYS->talk_key))) {
                        IN_ARGV[0] = IN_ARGV[0] + 1;
                        command_direct_message(0);
                    } else
                        PRFMLT(0x58);
                    break;
                } else if (*IN_ARGV[0] == '>') {
                    if (HASKEY((long)(char far *)(KEYS->talk_key))) {
                        IN_ARGV[0] = IN_ARGV[0] + 1;
                        command_private_message();
                    } else
                        PRFMLT(0x58);
                    break;
                }
            }
            if ((IN_USER->state & 2) && (activity = fw_import_FW_ACT_3(&argument)) != 0) {
                ((void (far *)(void far *, int))command_activity)(activity, argument);
                break;
            }
            if (((struct trivia_config near *)module_config_view_2)->profanity_check) {
                if (IN_SESSION->pfnacc > 12) {
                    if (!(IN_SESSION->flags & 0x4000L)) {
                        PRFMLT(0x3a, USAPTR);
                        PMLT(module_config_view_2);
                        channel_flush_oth_vi_3(fw_main_object);
                    }
                    IN_USER->state &= ~1;
                    SHOCST(D14(0x507), D14(0x523), D14(0x190), UACOFF(USRNUM));
                    BYENOW(0x3b);
                    return 1;
                } else if (PFNLVL >= 2 && IN_SESSION->pfnacc > 7) {
                    PRFMLT(0x38);
                    fw_main_refresh(fw_main_object);
                    break;
                } else if (PFNLVL > 2) {
                    PRFMLT(0x39);
                    fw_main_refresh(fw_main_object);
                    break;
                }
            }
            if (HASKEY((long)(char far *)(KEYS->talk_key))) {
                RSTRIN();
                if (IN_SESSION->flags & 0x4000L) {
                    PRFMLT(0x50);
                    fw_main_refresh(fw_main_object);
                } else {
                    PRFMLT(0x54, USAPTR, INPUT);
                    PMLT(module_config_view_2);
                    fw_main_depart(fw_main_object);
                    PRFMLT(0x51);
                }
            } else
                PRFMLT(0x58);
            break;
        case 0x44:
            if (MARGC == 1 && STRLEN(IN_ARGV[0]) == 1) {
                switch (TOUPPER((unsigned char)*IN_ARGV[0])) {
                case 'X':
                    IN_USER->state |= 1;
                    IN_USER->state &= ~4;
                    IN_SESSION->substt = 1;
                    if (!(IN_SESSION->flags & 0x4000L)) {
                        PRFMLT(0x48, USAPTR, IN_GENDER_TEXT(), D14(2));
                        PMLT(module_config_view_2);
                        fw_main_depart(fw_main_object);
                    }
                    PRFMLT(0x47, D14(2));
                    display_player_list();
                    break;
                case '1':
                    IN_EDIT(0x4b);
                    break;
                case '2':
                    IN_EDIT(0x4c);
                    break;
                case '3':
                    IN_EDIT(0x4d);
                    break;
                case '4':
                    PRFMLT(IN_SESSION->substt = 0x49);
                    break;
                default:
                    PRFMLT(0x46);
                    PRFMLT(0x44);
                }
            } else {
                PRFMLT(0x46);
                PRFMLT(0x44);
            }
            break;
        case 0x49:
            if (MARGC == 1) {
                if (IN_ARG0(0x4a7))
                    PRFMLT(IN_SESSION->substt = 0x44);
                else if (IN_ARG0(0x53c) || IN_ARG0(0x39e)) {
                    preferences_set_m_view(fw_aux_object, USAPTR, 1);
                    IN_USER->state |= 2;
                    PRFMLT(IN_SESSION->substt = 0x44);
                } else if (IN_ARG0(0x540) || IN_ARG0(0x375)) {
                    preferences_set_m_view(fw_aux_object, USAPTR, 0);
                    IN_USER->state &= ~2;
                    PRFMLT(IN_SESSION->substt = 0x44);
                } else {
                    PRFMLT(0x4a);
                    PRFMLT(0x49);
                }
            } else {
                PRFMLT(0x4a);
                PRFMLT(0x49);
            }
            break;
        case 0x4b:
            if (MARGC == 1 && IN_ARG0(0x4a7))
                PRFMLT(0x4f);
            else {
                RSTRIN();
                preferences_set_e_view(fw_aux_object, USAPTR, INPUT);
            }
            IN_RESUME();
            break;
        case 0x4c:
            if (MARGC == 1 && IN_ARG0(0x4a7))
                PRFMLT(0x4f);
            else {
                RSTRIN();
                preferences_set_e_vi_2(fw_aux_object, USAPTR, INPUT);
            }
            IN_RESUME();
            break;
        case 0x4d:
            if (MARGC == 1 && IN_ARG0(0x4a7))
                PRFMLT(0x4f);
            else {
                RSTRIN();
                preferences_set_n_view(fw_aux_object, USAPTR, INPUT);
            }
            IN_RESUME();
            break;
        case 0x7d00:
            break;
        default:
            if (!IN_METHOD(6)) {
                log_append_view(D14(0x190), D14(0x1da), D14(0x543), D14(0x225), IN_SESSION->substt);
failed:
                IN_USER->state &= ~1;
                RSTRXF();
                return 0;
            }
            break;
        }
    }
    if (IN_SESSION->substt == 1 && IN_SESSION->state == *(int near *)module_number_view)
        PMLT(module_config_view_2);
    OUTMLT(USRNUM);
    CLRMLT();
    return 1;
}
#pragma option -Od -Z- -k-
void far _loadds module_midnight(void)
{
    ((struct fw_dispatch far *)fw_dispatch_object)->methods[10](fw_dispatch_object);
    return;
}
#pragma option -k- -Z -Oe -Og
void far _loadds module_status(void)
{
 SETMBK(fw_message_block);
 if (STATUS==0xf0) {
  switch (USRPTR->substt) {
   case 0x7d00:
    if (activity_list()==-1) { }
    OUTMLT(USRNUM);
    break;
   default:
    ((struct fw_dispatch far *)fw_dispatch_object)->methods[9](fw_dispatch_object);
  }
 } else ((struct fw_dispatch far *)fw_dispatch_object)->methods[9](fw_dispatch_object);
 RSTMBK();
}
#pragma option -Od -Z- -k-
#pragma option -Z
void far _loadds module_depart(void)
{

    if ((((struct fw_trivia_user far * far *)fw_user_array)[USRNUM]->state & 1)
        && !(USRPTR->flags & 0x4000L)) {
        SETMBK(fw_message_block);
        PMLT(fw_leave_format, fw_aux_name(fw_aux_object, USAPTR));
        PMLT(module_config_view_2);
        fw_main_depart(fw_main_object);
    }
    {
    int user;
    int first_index, second_index;
    for (user = 0; user < NTERMS; ++user) {
        first_index = USRNUM;
        fw_users[user]->flags[first_index] &= ~1;
        second_index = USRNUM;
        fw_users[user]->flags[second_index] &= ~2;
    }
    }
    SETMEM(((struct fw_trivia_user far * far *)fw_user_array)[USRNUM]->flags, NTERMS, 0);
    ((struct fw_trivia_user far * far *)fw_user_array)[USRNUM]->state = 0;
    ((struct fw_trivia_user far * far *)fw_user_array)[USRNUM]->room = 0;
    ((struct fw_dispatch far *)fw_dispatch_object)->methods[12](fw_dispatch_object);
}
#pragma option -Od -Z- -k-
void far _loadds module_hangup(void)
{
    SETMEM(((struct fw_trivia_user far * far *)fw_user_array)[USRNUM]->flags,
           NTERMS, 0);
    ((struct fw_trivia_user far * far *)fw_user_array)[USRNUM]->state = 0;
    ((struct fw_trivia_user far * far *)fw_user_array)[USRNUM]->room = 0;
    ((struct fw_dispatch far *)fw_dispatch_object)->methods[11](fw_dispatch_object);
    return;
}
void far _loadds module_cleanup(void)
{
    ((struct fw_dispatch far *)fw_dispatch_object)->methods[13](fw_dispatch_object);
}
void far _loadds module_forget(long value)
{
    fw_aux_update(fw_aux_object, value);
    ((void (far *)(long, long))
        ((struct fw_dispatch far *)fw_dispatch_object)->methods[14])(fw_dispatch_object, value);
}
void far _loadds module_shutdown(void)
{
    int user;
    if (fw_message_block) {
        CLSMSG(fw_message_block);
        fw_message_block = 0;
    }
    if (fw_dispatch_object) {
        fw_delete_dispatch(fw_dispatch_object, 3);
        fw_dispatch_object = 0;
    }
    if (fw_other_object) {
        if (fw_other_object) {
            ((void (far *)(long, int))
                ((struct fw_dispatch far *)fw_other_object)->methods[2])
                (fw_other_object, 3);
            goto other_deleted;
        }
other_deleted:
        fw_other_object = 0;
    }
    if (fw_aux_object) {
        if (fw_aux_object) {
            ((void (far *)(long, int))
                ((struct fw_dispatch far *)fw_aux_object)->methods[0])
                (fw_aux_object, 3);
            goto aux_deleted;
        }
aux_deleted:
        fw_aux_object = 0;
    }
    if (fw_main_object) {
        fw_delete_main(fw_main_object, 3);
        fw_main_object = 0;
    }
    if (fw_user_array) {
        for (user = 0; user < NTERMS; ++user)
            fw_delete_user(((long far *)fw_user_array)[user], 3);
        GALFREE(fw_user_array);
        fw_user_array = 0;
    }
    fw_runtime_cleanup();
}
void far _loadds module_options(void)
{
    fw_object_start(module_keys_view_2);
    fw_object_reset(module_config_view_2);
}
void far _loadds module_destroy_options(void)
{
    fw_object_stop(module_config_view_2, 2);
    fw_object_close(module_keys_view_2, 2);
}
#endif
