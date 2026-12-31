#define COMMAND_TEXT(off) (game_separator_view+(off)-0x43)
#define COMMAND_LOG(file,line) ((void(far *)(char far *,char far *,char far *,char far *,int,char far *))log_error)(game_error_class_view,game_separator_view,COMMAND_TEXT(file),game_fw_ftgam_cpp_view,line,config.error_userid)
#define COMMAND_SEND_ONE() p04_fw_msg_4(config.error_userid,game_error_class_view,COMMAND_TEXT(0x2e4),0xb2,l2as_view(question.id),question.category,question.prompt,question.answer,USAPTR,input_view,0)
#define COMMAND_SEND_TWO() p04_fw_msg_4(config.error_userid,game_error_class_view,COMMAND_TEXT(0x2e4),0xb3,l2as_view(detail.id),detail.category,l2as_view(question.id),question.category,question.prompt,question.answer,USAPTR,input_view,0)
#define COMMAND_FAIL() p04_fw_msg_4(COMMAND_TEXT(0x5e),game_error_class_view,COMMAND_TEXT(0x344),0xb4,config.error_userid,0);shocst_view(COMMAND_TEXT(0x355),COMMAND_TEXT(0x36e),USAPTR,config.error_userid);PRFMLT(0x98)
#include <dos.h>
/* Recovered configuration words and shared selector argument ABI. */
#define CFG_WORD(off) (*(int far *)MK_FP((_AX=FP_SEG((off)==0xb7 ? keys : (char far *)&config)),FP_OFF(keys+(off)-0x57)))
#define REPORT_KEY(off) ((char far *)MK_FP(_AX,FP_OFF(keys+(off))))
#include "common.h"
/* The original member ABI pushes its 16:16 context as a 386 dword. */
#define SELF ((struct trivia_context far *)context)

/* Instruction-exact shard reconstruction; see build/part04/report.json.
 * Recovered methods retain assembly where Borland chooses different encodings.
 * Recovered prefixes only; no allocation depends on these partial layouts. */
struct trivia_user {
    unsigned char far */* +0x00 */ flags_by_user;
    long /* +0x04 */ room;                      /* users hear those in the same room */
    unsigned /* +0x08 */ flags;
};
struct round_record { long /* +0x00 */ score, /* +0x04 */ question, /* +0x08 */ detail; };
/* The game.  The members question to prompt are a record of the question server. */
struct trivia_context {
    void far * /* +0x00 */ vtable;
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
typedef char trivia_context_is_43a[(sizeof(struct trivia_context) == 0x43a) ? 1 : -1];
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
struct settings_object;
struct settings_vtable {
    unsigned char far * (far */* +0x00 */ encode)(long, unsigned char far *);   /* fw_encode */
    int (far */* +0x04 */ check)(long, const char far *);        /* fw_check */
};
struct settings_object { struct settings_vtable far */* +0x00 */ methods; };
extern struct settings_object far * far settings;
extern char near game_separator_view[], game_default_error_view[], game_error_class_view[], game_file_line_fw_view[], game_fw_ftgam_cpp_view[];
extern char near game_separator_view_2[], game_separator_view_3[], game_none_text_view[], game_separator_view_4[], game_none_text_2_view[], game_separator_view_5[];
extern char near game_list_text_view[], game_fw_gtgam_view[], game_separator_view_6[];
extern void far BTUMIL(int, int);
extern char far module_name[];
extern unsigned char far _CTYPE[];
extern void far STZCPY(char far *, const char far *, int);
extern void far SETMEM(void far *, int, int);
extern void far MEMCPY(void far *, long, int);
extern void far CLEAR_RECORDS(long, int, int);
extern void far SETMBK(long);
extern void far PMLT(const char far *, ...);
extern void far STZCAT(char far *, long, int);
extern char far * far SPR(const char far *, ...);
struct score_record { char /* +0x00 */ name[30]; long /* +0x1E */ score, /* +0x22 */ high; };
extern struct score_record far * far score_scratch;
extern struct score_record far * far score_seek(long, int);
extern struct score_record far * far score_next(long);
extern struct score_record far * far player_seek(long, int);
extern struct score_record far * far player_next(long);
extern struct score_record far * far score_find(long, long);
extern char far * far ordinal_text(int);
extern int far ONSYSN(long, int);
extern int far OTHUSN;
extern struct sdk_user far * far OTHUSP;
extern int far MARGC;
extern char far * far MARGV[];
extern char far UIDXRF[];
extern void far normalize(char far *);
extern int far valid_name(char far *);
extern int far HDLUID(char far *);
extern int far SAMEAS(const char far *, const char far *);
extern char far * far STRUPR(char far *);
extern int far qserv_has(const char far *);
extern char far * far qserv_next(const char far *);
void far _loadds game_show_user_score(long, long);
extern long far qserv_count(void);
extern int far qserv_ready(void);
extern void far qserv_category(void far *, const char far *);
extern unsigned long far random_next(long);
extern void far log_error(const char far *, const char far *, const char far *, const char far *, int);
extern long far message_book;
extern void far tick_callback(void);
extern void far RTKICK(int, void (far *)(void));
void far _loadds game_fetch_question(long);
void far _loadds game_start_question(long);
void far _loadds game_reveal_hint(long);
void far _loadds game_tick(long);
extern struct sdk_user far * far USER;
extern struct sdk_user far * far USRPTR;
extern int far USRNUM;
extern struct trivia_config far config;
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
extern char far keys[];
#define KEYS ((struct identity_config far *)keys)
extern void far PRFMLT(int message, ...);
extern int far HASKEY(const char far *key);
extern void far qserv_get(void far *record, long question);
void far _loadds game_show_scores(long context);

struct command_question { long /* +0x00 */ id,/* +0x04 */ reward; char /* +0x08 */ category[24],/* +0x20 */ answer[80],/* +0x70 */ prompt[800]; };
extern int far NTERMS;
extern void far OUTMLT(int user);
extern void far CLRMLT(void);

void far _loadds game_flush_players(long context);
void far _loadds game_clear_next_votes(long context);
void far _loadds game_fetch_question(long context);
void far _loadds game_start_question(long context);
void far _loadds game_reveal_hint(long context);
void far _loadds game_tick(long context);
void far _loadds game_show_high_scores(long context);
void far _loadds game_show_scores(long context);
int far _loadds game_count_players(long context);
void far _loadds game_show_help(long context);
void far _loadds game_show_user_score(long context, long name);
void far _loadds game_show_awards(long context);
void far _loadds game_find_user_score(long context);
void far _loadds game_change_category(long context);
void far _loadds game_show_question_ids(long context);
void far _loadds game_enter(long context);
int far _loadds game_resume(long context);
void far _loadds game_show_version(long context);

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
extern void far award_score(long, long, long);

/* 2:01F8: deliver the accumulated message to active trivia users. */

void far _loadds game_show_players(long context);
void far _loadds game_show_configuration(long context);
void far _loadds game_vote_next(long context);
int far _loadds game_handle_input(long context);
int far _loadds game_finish_report(long context);
extern long far uacoff_view(int);
extern char far * far getmsg_view(int);
extern char far * far boolean_text_view(int);
extern char far * far game_config_text_view(long);
extern char far * far game_config_text_vie_2(long);
extern void far * far alczer_view(unsigned);
extern void far sprintf_view(long,char far *,...);
extern void far galfree_view(long);
extern void far channel_flush_sel_view(long);
extern void far channel_flush_oth_view(long);
extern void far channel_flush_roo_view(long);
extern void far rstrin_view(void);
extern char far input_view[];
extern void far channel_flush_oth_vi_2(long);
extern void far parsin_view(void);
extern void far display_centered_view(void);
extern int far string_is_digits_view(char far *);
extern long far atol_view(char far *);
extern void far shocst_view(char far *,char far *,...);
extern void far game_write_score_view(long);
extern void far game_pay_awards_view(long);
extern void far scores_clear_curr_view(long);
extern int far toupper_view(int);
extern int far module_uses_new_a_view;
extern int (far * far module_send_mail_view)(char far *);
extern char far * far l2as_view(long);
extern void far p04_fw_msg_4(char far *,char far *,char far *,int,...);
extern int (far * far module_find_recip_view)(char far *);

void far _loadds game_flush_players(long context)
{
    int user;
    for (user = 0; user < NTERMS; ++user)
        if (SELF->users[user]->flags & 1)
            OUTMLT(user);
    CLRMLT();
}

void far _loadds game_clear_next_votes(long context)
{
    int user;
    for (user = 0; user < NTERMS; ++user)
        SELF->users[user]->flags &= ~8;
}

#pragma option -Z -Oe -Og
void far _loadds game_fetch_question(long context)
{
    if (qserv_ready()) {
    /* Preserve the member-call ABI and its shared selector register. */

        if (settings->methods->check((long)settings,KEYS->activation_code))
            qserv_category(&SELF->question, SELF->selected_category);
        else
            qserv_get(&SELF->question, random_next(SELF->randomizer) % 25UL + 1);
        if (SELF->question == 0) {
            PRFMLT(0x75);
            PMLT((char far *)&config);
            log_error(game_error_class_view, game_separator_view, game_file_line_fw_view, game_fw_ftgam_cpp_view, 0x79);
            return;
        }
    } else {
        SELF->unavailable = 1;
    }

}
#pragma option -Od -Z-


/* 2:0347: instruction-level reconstruction; Borland owns the frame. */
#pragma option -Z -Oe -Og
void far _loadds game_start_question(long context)
{
    register int i;
    unsigned char ch;
    SETMBK(message_book);
    SELF->hint_count = 0;
    if (SELF->question) {
        SELF->previous_question = SELF->question;
        STZCPY(SELF->previous_category, SELF->category, 0x18);
    }
    game_fetch_question(context);
    ((void (far *)(void far *,int,char))SETMEM)(SELF->hint, 0x50, 0);
    for (i = 0; SELF->answer[i]; ++i) {
        ch = SELF->answer[i];
        if ((_CTYPE[ch + 1] & 0x40) || (_CTYPE[ch + 1] & 1)) {
            _AL=ch;
            SELF->hint[i] = _AL;
        }
        else
            SELF->hint[i] = '.';
    }
    PRFMLT(0x76, SELF->prompt, SELF->hint);
    PMLT((char far *)&config);
    game_flush_players(context);
    game_clear_next_votes(context);
}
#pragma option -Od -Z-


#pragma option -Z -Oe -Og
void far _loadds game_reveal_hint(long context)
{
    int i, position;
    volatile unsigned char ch;
    SETMBK(message_book);
    if (SELF->hint_count == 3) {
        if (config.show_answer)
            PRFMLT(0x77, SELF->prompt, SELF->answer);
        else
            PRFMLT(0x78);
        game_start_question(context);
    } else {
        switch (config.difficulty) {
        case 1:
        case 2:
        case 3:
            position = 0;
            for (i = 0; i <= SELF->hint_count; ++i) {
                if (SELF->answer[position] == ' ' || (_CTYPE[SELF->answer[position] + 1] & 0x40))
                    ++position;
                ++position;
            }
            --position;
            for (i = position; SELF->answer[i]; ++i) {
                ch = SELF->answer[i];
                if (_AL == SELF->answer[position]) SELF->hint[i] = _AL;
            }
            break;
        case 4:
            position = 0;
            for (i = 0; i <= SELF->hint_count; ++i) {
                if (SELF->answer[position] == ' ' || (_CTYPE[SELF->answer[position] + 1] & 0x40))
                    ++position;
                ++position;
            }
            i=0;
            if(i<position) do {
                SELF->hint[i] = SELF->answer[i];
                ++i;
            } while(i<position);
            break;
        default:
            break;
        }
        PRFMLT(0x79, SELF->hint_count + 1, SELF->prompt, SELF->hint);
        PMLT((char far *)&config);
        game_flush_players(context);
        ++SELF->hint_count;
    }
}
#pragma option -Od -Z-


/* 2:05F4: instruction-level reconstruction; Borland owns the frame. */
#pragma option -Z -Oe -Og
void far _loadds game_tick(long context)
{
    if (!SELF->restart) {
        if (!SELF->finished) {
            if (SELF->ticks < config.hint_delay)
                ++SELF->ticks;
            else {
                SELF->ticks = 0;
                ((void(far *)(struct trivia_context far *))game_reveal_hint)(SELF);
            }
        } else {
            ++SELF->restart;
            if (!config.question_delay) {
                ((void(far *)(struct trivia_context far *))game_tick)(SELF);
            } else {
                RTKICK(config.question_delay, tick_callback);
            }
            return;
        }
    } else {
        SELF->ticks = 0;
        SELF->finished = 0;
        SELF->restart = 0;
        ((void(far *)(struct trivia_context far *))game_start_question)(SELF);
    }
    if (!SELF->unavailable) RTKICK(1, tick_callback);
}
#pragma option -Od -Z-


void far _loadds game_show_high_scores(long context)
{
    int i;
    struct score_record far *record;
    PRFMLT(0x6e, config.top_players / 2 * 2);
    if ((record = score_seek(SELF->ranking, 2)) != 0) {
        for (i = 0; i < config.top_players / 2 * 2; ++i) {
            if (record) MEMCPY(&score_scratch[i], (long)record, 0x26);
            else SETMEM(&score_scratch[i], 0x26, 0);
            record = score_next(SELF->ranking);
        }
    } else {
        CLEAR_RECORDS((long)score_scratch, config.top_players / 2 * 0x4c, 0);
    }
    for (i = 0; i < (int)(_CX = config.top_players) / 2; ++i) {
        if (*score_scratch[i].name)
            PRFMLT(0x6f, i + 1, score_scratch[i].name,
                SPR(game_separator_view_3, score_scratch[i].high), i + (int)_CX / 2 + 1,
                score_scratch[i + (int)(_CX = config.top_players) / 2].name,
                SPR(game_separator_view_3, score_scratch[i + (int)_CX / 2].high));
        else
            PRFMLT(0x6f, i + 1, game_separator_view_2, game_separator_view_2 + 2,
                i + (int)_CX / 2 + 1, game_separator_view_2, game_separator_view_2 + 2);
    }
    PRFMLT(0x71);
}

void far _loadds game_show_scores(long context)
{
    int i;
    struct score_record far *record;
    volatile int byte_offset;
    if ((record = score_seek(SELF->ranking, 2)) != 0)
        PRFMLT(0x6d, (long)record, SPR(game_separator_view_3, record->high), config.top_players / 2 * 2);
    else
        PRFMLT(0x6d, game_none_text_view, game_separator_view_4, config.top_players / 2 * 2);
    if ((record = score_seek(SELF->ranking, 1)) != 0) {
        for (i = 0; i < config.top_players / 2 * 2; ++i) {
            if (record) MEMCPY(&score_scratch[i], (long)record, 0x26);
            else SETMEM(&score_scratch[i], 0x26, 0);
            record = score_next(SELF->ranking);
        }
    } else {
        CLEAR_RECORDS((long)score_scratch, config.top_players / 2 * 0x4c, 0);
    }
    for (i = 0; i < (int)(_CX = config.top_players) / 2; ++i) {
        if (*(char far *)((char far *)score_scratch + (byte_offset = i * 0x26))
            && ((struct score_record far *)((char far *)score_scratch + byte_offset))->score)
            PRFMLT(0x6f, i + 1, score_scratch[i].name,
                SPR(game_separator_view_3, score_scratch[i].score), i + (int)_CX / 2 + 1,
                score_scratch[i + (int)(_CX = config.top_players) / 2].score ? score_scratch[i + (int)_CX / 2].name : game_separator_view_2,
                SPR(game_separator_view_3, score_scratch[i + (int)_CX / 2].score));
        else
            PRFMLT(0x6f, i + 1, game_separator_view_2, game_separator_view_2 + 2,
                i + (int)_CX / 2 + 1, game_separator_view_2, game_separator_view_2 + 2);
    }
    PRFMLT(0x70, (int)_CX / 2 * 2);
}

int far _loadds game_count_players(long context)
{
    int count = 0;
    int user;
    for (user = 0; user < NTERMS; ++user)
        if ((SELF->users[user]->flags & 1) && !(USER[user].flags & 0x4000L))
            ++count;
    return count;
}

/* 2:0BB2: strict byte-exact Borland C; see DEASM_NEXT_REPORT.md. */
#pragma option -Od -Z -Oe -Og
void far _loadds game_show_players(volatile long context)
{
 char status[50];
 register int user;
 PRFMLT(0x88);
 for(user=0;user<NTERMS;user++) {
  if((!(USER[user].flags&0x4000L) && (SELF->users[user]->flags&1))
      || (SELF->users[user]->flags&4) || (SELF->users[user]->flags&16)) {
   PRFMLT(0x89,
    (unsigned char)(SELF->users[USRNUM]->flags_by_user[user]&2 ? '+' : ' '),
    (unsigned char)(SELF->users[USRNUM]->flags_by_user[user]&1 ? '*' : ' '),
    (unsigned char)(SELF->users[user]->flags&8 ? 'N' : ' '),
    ((long(far *)(int))uacoff_view)(user),SPR(game_separator_view_4+4,SELF->rounds[user].score));
   if(SELF->users[user]->flags&4) STZCPY(status,((char far *(far *)(int))getmsg_view)(0x8d),50);
   else if(SELF->users[user]->flags&16) STZCPY(status,((char far *(far *)(int))getmsg_view)(0x8e),50);
   else STZCPY(status,((char far *(far *)(int))getmsg_view)(0x8f),50);
   PRFMLT(0x8a,status);
  }
 }
 PRFMLT(0x8b);
 if(config.next_enabled) PRFMLT(0x8c);
}
#pragma option -Od -Z-


void far _loadds game_show_help(long context)
{
    PRFMLT(0x9b);
    if (HASKEY(KEYS->error_key)) PRFMLT(0x9c);
    PRFMLT(0x9d);
    if (config.next_enabled) PRFMLT(0x9e);
    if (config.award_credits) PRFMLT(0x9f);
    PRFMLT(0xa0);
    if (HASKEY(KEYS->error_key)) PRFMLT(0xa1);
    if (HASKEY(KEYS->sysop_key)) PRFMLT(0xa2);
}

/* 2:0E22: strict byte-exact Borland C; see DEASM_NEXT_REPORT.md. */
#pragma option -Od -Z
void far _loadds game_show_configuration(long context)
{
 void far *buffer;
 PRFMLT(0xa5,REPORT_KEY(0x62),REPORT_KEY(0),REPORT_KEY(0x10),REPORT_KEY(0x20),REPORT_KEY(0x40),REPORT_KEY(0x30),REPORT_KEY(0x50),
  CFG_WORD(0xb7),(char far *)&config,boolean_text_view(CFG_WORD(0xd6)),config.top_players,
  boolean_text_view(config.audit),boolean_text_view(config.logon_message),boolean_text_view(config.show_top_players),
  boolean_text_view(config.minimum_users),config.hint_delay,config.question_delay,config.difficulty,
  boolean_text_view(config.show_answer),boolean_text_view(config.sysop_exempt),boolean_text_view(config.next_enabled),
  config.next_enabled ? SPR(game_separator_view_4+9,boolean_text_view(config.next_alone)) : game_separator_view_2,
  game_config_text_vie_2((long)&config),
  config.clear_schedule==2 ? SPR(game_separator_view_4+0x32,game_config_text_view((long)MK_FP(_AX,FP_OFF(&config)))) : game_separator_view_2,
  config.category,config.error_userid,boolean_text_view(config.award_credits));
 if(config.award_credits) {
  buffer=alczer_view(0x800);
  sprintf_view((long)buffer,getmsg_view(0xa6),
   config.awards[0],config.awards[1],config.awards[2],config.awards[3],config.awards[4],
   config.awards[5],config.awards[6],config.awards[7],config.awards[8],config.awards[9],
   config.awards[10],config.awards[11],config.awards[12],config.awards[13],config.awards[14],
   config.awards[15],config.awards[16],config.awards[17],config.awards[18],config.awards[19]);
  PMLT(game_separator_view_4+0x2f,(long)buffer);
  galfree_view((long)buffer);
 }
 PRFMLT(0xa7);
}
#pragma option -Od -Z-


/* 2:109F: strict byte-exact Borland C; see DEASM_NEXT_REPORT.md. */
#pragma option -Od -Z
void far _loadds game_award_answer(long context)
{
 int offset;
    if (game_count_players(context) >= config.minimum_users && HASKEY(KEYS->score_key)
        && (!config.sysop_exempt || !(USAPTR->flags & 1))
        && (!HASKEY(KEYS->exempt_key) || (USAPTR->flags & 1))) {
        award_score(SELF->ranking, (long)USAPTR, SELF->reward);
        _EAX=*(long far *)((char far *)SELF->rounds+(offset=USRNUM*12));
          /* Keep the full 32-bit sum in the compiler accumulator. */
          _EAX+=SELF->reward;
          *(long far *)((char far *)SELF->rounds+offset)=_EAX;
    }
}
#pragma option -Od -Z-


/* 2:1176: strict byte-exact Borland C; see DEASM_NEXT_REPORT.md. */
#pragma option -Od -Z
void far _loadds game_vote_next(long context)
{
 int offset;
 if((*(struct trivia_user far * far *)((char far *)SELF->users+(offset=USRNUM*4)))->flags&8) {
waiting:
  PRFMLT(0x91);
  ((void(far *)(long))channel_flush_sel_view)(SELF->channel);
 } else {
  (*(struct trivia_user far * far *)((char far *)SELF->users+offset))->flags|=8;
  for(_CX=0;NTERMS>(int)_CX;_CX++) {
   if((SELF->users[_CX]->flags&1) && !(USER[_CX].flags&0x4000L) && !(SELF->users[_CX]->flags&8)) {
    PRFMLT(0x92,USAPTR);
    ((void(far *)(long))channel_flush_oth_view)(SELF->channel);
    goto waiting;
   }
  }
  SELF->hint_count=0;
  SELF->restart=1;
  SELF->previous_question=SELF->question;
  STZCPY(SELF->previous_category,SELF->category,24);
  ((void(far *)(void far *,int,char))SETMEM)(&SELF->question,0x390,0);
  game_clear_next_votes(context);
  PRFMLT(0x93);
  ((void(far *)(long))channel_flush_roo_view)(SELF->channel);
 }
}
#pragma option -Od -Z-


/* 2:12D3: instruction-level reconstruction; Borland owns the frame. */
#pragma option -Z -Oe -Og
void far _loadds game_show_user_score(long context, long name)
{
    struct score_record far *record;
    if ((record = score_find(SELF->ranking, name)) != 0) {
        if (ONSYSN(name, 1)) {
            if (OTHUSP->flags & 0x4000L) {
                SELF->rounds[OTHUSN].score = 0;
                PRFMLT(0x7c, game_separator_view_2 + 2, SPR(game_separator_view_3, record->score), SPR(game_separator_view_3, record->high));
            } else {
                PRFMLT(0x7c, SPR(game_separator_view_3, SELF->rounds[OTHUSN].score),
                    SPR(game_separator_view_3, record->score), SPR(game_separator_view_3, record->high));
            }
        } else {
            PRFMLT(0x7c, game_separator_view_2 + 2, SPR(game_separator_view_3, record->score), SPR(game_separator_view_3, record->high));
        }
    } else {
        PRFMLT(0x7c, game_separator_view_2 + 2, game_separator_view_2 + 2, game_separator_view_2 + 2);
    }
}
#pragma option -Od -Z-


void far _loadds game_show_awards(long context)
{
    int rank = 0;
    struct score_record far *record;
    PRFMLT(0x72);
    if (config.awards[0] && (record = player_seek(SELF->ranking, 1)) != 0) {
        do {
            if (record->score)
                PRFMLT(0x73, ordinal_text(++rank), (long)record, SPR(game_separator_view_3, config.awards[rank]));
        } while (rank < 20 && config.awards[rank] && (record = player_next(SELF->ranking)) != 0);
    }
    PRFMLT(0x74);
}

/* 2:14EB: instruction-level reconstruction; Borland owns the frame. */
#pragma option -Z -Oe -Og
void far _loadds game_find_user_score(long context)
{
    int i;
    char name[0x100];
    ((void (far *)(void far *,int,char))SETMEM)(name, 0x100, 0);
    for (i = 2; i < MARGC; ++i) {
        STZCAT(name, (long)MARGV[i], 0x100);
        STZCAT(name, (long)(char far *)game_separator_view_2, 0x100);
    }
    normalize(name);
    if (valid_name(name)) {
        if (!HDLUID(name)) {
            PRFMLT(0x7d, UIDXRF + 0x10);
            ((void(far *)(struct trivia_context far *,long))game_show_user_score)(SELF,(long)(UIDXRF+0x10));
            return;
        }
        CLRMLT();
        goto invalid_name;
    } else {
invalid_name:
        PRFMLT(0x40, name);
    }
}
#pragma option -Od -Z-


void far _loadds game_change_category(long context)
{
    int i;
    char category[0x18];
    char command[0x100];
    SETMEM(command, 0x100, 0);
    for (i = 2; i < MARGC; ++i) {
        STZCAT(command, (long)MARGV[i], 0x100);
        STZCAT(command, (long)(char far *)game_separator_view_2, 0x100);
    }
    normalize(command);
    if (SAMEAS(command, game_list_text_view)) {
        PRFMLT(0xab);
        STZCPY(category, game_default_error_view, 0x18);
        while (*category) {
            PRFMLT(0xac, category);
            STZCPY(category, qserv_next(category), 0x18);
        }
    } else {
        if (qserv_has(STRUPR(command))) {
            STZCPY(SELF->selected_category, command, 0x18);
            PRFMLT(0xaa, command);
        } else {
            PRFMLT(0xa9, command);
        }
    }
}

#pragma option -Z -Oe -Og
void far _loadds game_begin_error_report(long context, long question, long detail)
{
    char record[0x390];
    if (question) {
        qserv_get(record, question);
        if (*(long *)record) {
            PRFMLT(0x94);
            PRFMLT(USRPTR->substt = 0x95, record + 0x70);
            PRFMLT(0x4e);
            SELF->rounds[USRNUM].question = question;
            SELF->rounds[USRNUM].detail = detail;
            SELF->users[USRNUM]->flags &= ~1;
            SELF->users[USRNUM]->flags |= 0x10;
            /* The BBS user pointer remains in BX across the two flag writes. */
            USRPTR->flags|=1UL;
            USRPTR->flags|=0x2000UL;
            BTUMIL(USRNUM, 0x4e);
            return;
        }
        log_error(game_error_class_view, game_separator_view, game_fw_gtgam_view, game_fw_ftgam_cpp_view, 0x243);
        return;
    } else {
        PRFMLT(0x99);
    }
}
#pragma option -Od -Z-


void far _loadds game_show_question_ids(long context)
{
    PRFMLT(0x86,
        SELF->previous_question == 0 ? game_none_text_2_view : SPR(game_separator_view_5, SELF->previous_question),
        SELF->previous_question == 0 ? game_separator_view_4 : SELF->previous_category,
        SELF->question == 0 ? game_none_text_2_view : SPR(game_separator_view_5, SELF->question),
        SELF->question == 0 ? game_separator_view_4 : SELF->category);
}

void far _loadds game_enter(long context)
{
    if (config.next_enabled) PRFMLT(0x6a);
    if (HASKEY(KEYS->error_key)) PRFMLT(0x6b);
    SELF->users[USRNUM]->room = 0;
    if (config.show_top_players) game_show_scores(context);
}

int far _loadds game_resume(long context)
{
    int handled = 1;
    char record[0x390];
    switch (USRPTR->substt) {
    case 0x95:
        qserv_get(record, SELF->rounds[USRNUM].question);
        if (*(long *)record) {
            PRFMLT(USRPTR->substt = 0x95, record + 0x70);
            PRFMLT(0x4e);
            goto resumed;
        }
        break;
    default:
        handled = 0;
        break;
    }
resumed:
    return handled;
}

/* 2:19D5: command and answer handler, Borland C.
 * The two calls to game_write_score_view and game_pay_awards_view are forward far calls inside
 * the original translation unit.  The compiler emits them as 9A far calls;
 * TLINK 5.1 rewrites a far call whose target lies in the same unpacked code
 * segment to NOP / PUSH CS / CALL near, which is what the linked DLL holds at
 * 2:2215 and 2:2221.  See REMAINING.md. */
#pragma option -Z -Oe -Og
#define GS(off) (game_separator_view+((off)-0x43))
#define ARG0(off) SAMEAS(MARGV[0],GS(off))
#define ARG1(off) SAMEAS(MARGV[1],GS(off))
#define OPTION_ON() settings->methods->check((long)settings,KEYS->activation_code)
#define WHO() ((long(far *)(int))uacoff_view)(USRNUM)
int far _loadds game_handle_input(long context)
{
    int handled = 1;
    int i;
    rstrin_view();
    if (!SELF->finished && SAMEAS(input_view, SELF->answer)) {
        if (!(USRPTR->flags & 0x4000L)) {
            if (!(SELF->users[USRNUM]->flags & 8)) {
                game_award_answer(context);
                PRFMLT(0x81, USAPTR, SELF->answer);
                channel_flush_oth_vi_2(SELF->channel);
                PRFMLT(0x82);
                PRFMLT(0x83);
                SELF->previous_question = SELF->question;
                STZCPY(SELF->previous_category, SELF->category, 0x18);
                ((void (far *)(void far *,int,char))SETMEM)(&SELF->question, 0x390, 0);
                SELF->hint_count = 0;
                SELF->finished = 1;
                ((void(far *)(struct trivia_context far *))game_clear_next_votes)(SELF);
            } else
                PRFMLT(0x80);
        } else
            PRFMLT(0x7e);
    } else {
        parsin_view();
        if (MARGC == 1) {
            if (ARG0(0x18b) || ARG0(0x18d)) {
                if (SELF->question)
                    PRFMLT(0x79, SELF->hint_count, SELF->prompt, SELF->hint);
                else
                    PRFMLT(0x7a);
            } else if (ARG0(0x195) || ARG0(0x197))
                game_show_scores(context);
            else if (ARG0(0x19c) || ARG0(0x19e))
                game_show_high_scores(context);
            else if (ARG0(0x1a3) || ARG0(0x1a8))
                game_show_players(context);
            else if (ARG0(0x1a6) || ARG0(0x1ab)) {
                if (config.next_enabled) {
                    if (!(USRPTR->flags & 0x4000L)) {
                        if (config.next_alone || game_count_players(context) > 1)
                            game_vote_next(context);
                        else
                            PRFMLT(0x90);
                    } else
                        PRFMLT(0x7f);
                } else
                    handled = 0;
            } else if (ARG0(0x1b0) || ARG0(0x1b2)) {
                if (HASKEY(KEYS->error_key))
                    game_begin_error_report(context, SELF->question, SELF->previous_question);
                else
                    handled = 0;
            } else if (ARG0(0x1a9) || ARG0(0x1b8))
                game_show_user_score(context, (long)USAPTR);
            else if (ARG0(0x1be) || ARG0(0x1c0)) {
                if (config.award_credits)
                    game_show_awards(context);
                else
                    handled = 0;
            } else if (ARG0(0x1c7) || ARG0(0x1c9))
                game_show_question_ids(context);
            else if (ARG0(0x1cc) || ARG0(0x1ce))
                game_show_help(context);
            else if (ARG0(0x1d3))
                PRFMLT(0xa3);
            else if (ARG0(0x1d9) || ARG0(0x1db))
                display_centered_view();
            else
                handled = 0;
        } else if (MARGC == 2) {
            if (ARG0(0x1b0) || ARG0(0x1b2)) {
                if (HASKEY(KEYS->error_key)) {
                    if (OPTION_ON()) {
                        if (ARG1(0x1e3) || ARG1(0x1eb))
                            game_begin_error_report(context, SELF->question, SELF->previous_question);
                        else if (ARG1(0x1ed) || ARG1(0x1be))
                            game_begin_error_report(context, SELF->previous_question, -1L);
                        else if (string_is_digits_view(MARGV[1]))
                            game_begin_error_report(context, atol_view(MARGV[1]), -1L);
                        else if (ARG1(0x1ce) || ARG1(0x1cc))
                            PRFMLT(0xa4, config.error_userid);
                        else
                            handled = 0;
                    } else
                        PRFMLT(0xaf);
                } else
                    handled = 0;
            } else if (ARG0(0x1f6)) {
                if (HASKEY(KEYS->sysop_key)) {
                    if (ARG1(0x1cc) || ARG1(0x1ce))
                        PRFMLT(0x85);
                    else if (OPTION_ON()) {
                        if (ARG1(0x1fa)) {
                            PMLT(GS(0x201), SELF->answer);
                            shocst_view(GS(0x205), GS(0x21c), WHO());
                        } else if (ARG1(0x1ab)) {
                            SELF->hint_count = 0;
                            SELF->restart = 1;
                            SELF->previous_question = SELF->question;
                            STZCPY(SELF->previous_category, SELF->category, 0x18);
                            ((void (far *)(void far *,int,char))SETMEM)(&SELF->question, 0x390, 0);
                            game_clear_next_votes(context);
                            shocst_view(GS(0x24b), GS(0x260), WHO());
                        } else if (ARG1(0x28d)) {
                            game_write_score_view(context);
                            game_pay_awards_view(context);
                            scores_clear_curr_view(SELF->ranking);
                            shocst_view(GS(0x293), GS(0x2a9), WHO());
                            for (_DX = 0; NTERMS > (int)_DX; _DX++)
                                SELF->rounds[_DX].score = 0;
                            PRFMLT(0x84);
                            goto command_done;
                        } else if (ARG1(0x2d2))
                            game_show_configuration(context);
                        else if (ARG1(0x2d9))
                            PRFMLT(0xa8, SELF->selected_category);
                        else
                            handled = 0;
                    } else
                        PRFMLT(0xad);
                } else
                    handled = 0;
            } else
                handled = 0;
        } else if (MARGC >= 3) {
            if (ARG0(0x1f6)) {
                if (HASKEY(KEYS->sysop_key)) {
                    if (OPTION_ON()) {
                        if (ARG1(0x1b8))
                            game_find_user_score(context);
                        else if (ARG1(0x2d9))
                            game_change_category(context);
                        else
                            handled = 0;
                    } else
                        PRFMLT(0xad);
                } else
                    handled = 0;
            } else
                handled = 0;
        } else
            handled = 0;
command_done:
        if (!handled) {
            rstrin_view();
            if (!SELF->finished) {
                if (config.difficulty == 1 || config.difficulty == 2) {
                    for (i = 0; SELF->answer[i]; i++) {
                        if (toupper_view(((unsigned char far *)input_view)[i]) ==
                            toupper_view(SELF->answer[i]))
                            SELF->hint[i] = SELF->answer[i];
                        else if (config.difficulty == 2)
                            break;
                    }
                }
            }
            parsin_view();
        }
    }
    return handled;
}
#pragma option -Od -Z-

#pragma option -Od -Z -Oe -Og
int far _loadds game_finish_report(volatile long context)
{
 struct command_question question;
 struct command_question detail;
 register int result=1;
 switch(USRPTR->substt) {
 case 0x95:
  if(MARGC==1 && SAMEAS(MARGV[0],COMMAND_TEXT(0x2e2))) PRFMLT(0x97);
  else {
   rstrin_view();
   qserv_get(&question,SELF->rounds[USRNUM].question);
   if(SELF->rounds[USRNUM].detail!=-1L) qserv_get(&detail,SELF->rounds[USRNUM].detail);
   if(question.id && config.error_userid[0]) {
    if(config.error_userid[0]=='/') {
     if(module_uses_new_a_view) {
      if(module_send_mail_view(config.error_userid+1)) {
       if(SELF->rounds[USRNUM].detail==-1L) COMMAND_SEND_ONE();
       else COMMAND_SEND_TWO();
      } else { COMMAND_LOG(0x2fa,0x356); COMMAND_FAIL(); }
     } else {
      if(module_find_recip_view(config.error_userid)!=0x7ffe) {
       if(SELF->rounds[USRNUM].detail==-1L) COMMAND_SEND_ONE();
       else COMMAND_SEND_TWO();
      } else { COMMAND_LOG(0x2fa,0x363); COMMAND_FAIL(); }
     }
    } else {
     if(module_uses_new_a_view) {
      if(valid_name(config.error_userid) || module_send_mail_view(config.error_userid)) {
       if(SELF->rounds[USRNUM].detail==-1L) COMMAND_SEND_ONE();
       else COMMAND_SEND_TWO();
       shocst_view(COMMAND_TEXT(0x355),COMMAND_TEXT(0x39e),USAPTR);
       PRFMLT(0x96);
      } else { COMMAND_LOG(0x3c1,0x374); COMMAND_FAIL(); }
     } else {
      if(valid_name(config.error_userid) || module_find_recip_view(config.error_userid)!=0x7ffe) {
       if(SELF->rounds[USRNUM].detail==-1L) COMMAND_SEND_ONE();
       else COMMAND_SEND_TWO();
       shocst_view(COMMAND_TEXT(0x355),COMMAND_TEXT(0x39e),USAPTR);
       PRFMLT(0x96);
      } else { COMMAND_LOG(0x3c1,0x383); COMMAND_FAIL(); }
     }
    }
   }
  }
  USRPTR->substt=1;
  SELF->users[USRNUM]->flags|=1;
  SELF->users[USRNUM]->flags&=~16;
  USRPTR->flags&=~1UL;
  USRPTR->flags&=~0x2000UL;
  BTUMIL(USRNUM,0);
  break;
 default:result=0;break;
 }
 return result;
}
#pragma option -Od -Z-


#pragma option -Z -Oe -Og
void far _loadds game_show_version(long context)
{
    /* Preserve the member-call ABI and its shared selector register. */

    if (settings->methods->check((long)settings,KEYS->activation_code))
        PRFMLT(0x87);
    else if (qserv_count() == 25L)
        PRFMLT(0x32, module_name, SPR(game_separator_view_3, 25L), game_separator_view_6);
    else
        PRFMLT(0x33, module_name);
    OUTMLT(USRNUM);
    CLRMLT();
}
#pragma option -Od -Z-

