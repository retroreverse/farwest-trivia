#include "common.h"
/* These source-level settings recover the original register allocation,
 * common expressions, reload suppression and frame omission. The build
 * command remains -c -3 -ml -Od -W-. */
#pragma option -k-
#pragma option -Z
#pragma option -Oe
#pragma option -Og
/* Compile each recovered data-group section with PART07_GROUP=12, 13 or 14.
 * Near external data are resolved through part07_map.json, separately for
 * each original data group. Long ABI arguments retain 386 dword pushes. */
#ifndef PART07_GROUP
#define PART07_GROUP 12
#endif
extern int far FCLOSE(long);
extern unsigned far STRLEN(long);
#define STRLEN_ARGS(s) STRLEN((long)(s))
extern unsigned char far CTYPE[];
extern int far FND1ST(void far *, long, int);
#define FND1ST_ARGS(a,b,c) FND1ST((void far *)(a),(long)(b),c)
extern void far * far memory_allocate(unsigned);
extern void far memory_release(long);
#define memory_release_ARGS(s) memory_release((long)(s))
extern char far * far STGOPT(int);
extern char far * far STRUPR(long);
#define STRUPR_ARGS(s) STRUPR((long)(s))
extern void far STZCPY(char far *, char far *, int);
#define STZCPY_ARGS(a,b,c) STZCPY((char far *)(a),(char far *)(b),c)
extern void far GALFREE(long);
#define GALFREE_ARGS(s) GALFREE((long)(s))
extern int far NUMOPT(int, long);
#define NUMOPT_ARGS(n,lo,hi) NUMOPT(n, (long)(((unsigned long)(unsigned)(hi) << 16) | (unsigned)(lo)))
extern int far YNOPT(int);
extern int far TOKOPT(int, ...);
extern long far LNGOPT(int, long, long);
extern void far SETMEM(void far *, unsigned, char);
#define SETMEM_ARGS(a,b,c) SETMEM((void far *)(a),b,c)
char far * far _loadds string_trim_trailing(char far *);
int far _loadds dos_find_first(char far *);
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
struct game_config {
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
typedef char identity_size_is_107[(sizeof(struct identity_config) == 107) ? 1 : -1];
typedef char game_size_is_186[(sizeof(struct game_config) == 186) ? 1 : -1];
void far _loadds identity_config_load(struct identity_config far *);
void far _loadds game_config_load(struct game_config far *);
#if PART07_GROUP == 12
/* File closure, trailing-space removal, digit validation and file search. */
int far _loadds file_close_clear(long far *file)
{
    int result = 0;
    if (*file && !(result = FCLOSE(*file))) *file = 0;
    return result;
}
char far * far _loadds string_trim_trailing(char far *text)
{
    int i = STRLEN_ARGS(text) - 1;
    while ((CTYPE[(unsigned char)text[i] + 1] & 1) && i > 0)
        text[i--] = 0;
    return text;
}
int far _loadds string_is_digits(char far *text)
{
    int i = 0;
    while (text[i]) {
        if (!(CTYPE[(unsigned char)text[i] + 1] & 2)) return 0;
        ++i;
    }
    return 1;
}
int far _loadds dos_find_first(char far *pattern)
{
    char find_record[44];
    return FND1ST_ARGS(find_record, pattern, 16);
}
#endif
#if PART07_GROUP == 13
#include <dos.h>
void far * far _loadds identity_config_init(void far *self)
{
    if (!self) {
        /* The empty constructor body still leaves a conditional branch. */
        if ((self = memory_allocate(107)) != 0) {}
    }
    return self;
}
void far _loadds identity_config_load(struct identity_config far *self)
{
    char far *value;
    value = string_trim_trailing(STRUPR_ARGS(STGOPT(1)));
    STZCPY_ARGS(self->activation_code, value, 9);
    GALFREE_ARGS(value);
    value = string_trim_trailing(STRUPR_ARGS(STGOPT(3)));
    STZCPY_ARGS(self->edit_key, value, 16);
    GALFREE_ARGS(value);
    value = string_trim_trailing(STRUPR_ARGS(STGOPT(4)));
    STZCPY_ARGS(self->talk_key, value, 16);
    GALFREE_ARGS(value);
    value = string_trim_trailing(STRUPR_ARGS(STGOPT(5)));
    STZCPY_ARGS(self->sysop_key, value, 16);
    GALFREE_ARGS(value);
    value = string_trim_trailing(STRUPR_ARGS(STGOPT(6)));
    STZCPY_ARGS(self->error_key, value, 16);
    GALFREE_ARGS(value);
    value = string_trim_trailing(STRUPR_ARGS(STGOPT(7)));
    STZCPY_ARGS(self->score_key, value, 16);
    GALFREE_ARGS(value);
    value = string_trim_trailing(STRUPR_ARGS(STGOPT(8)));
    STZCPY_ARGS(self->exempt_key, value, 16);
    GALFREE_ARGS(value);
    self->credit_rate = NUMOPT_ARGS(2, -32767, 32767);
}
void far _loadds identity_config_destroy(void far *self, int destroy)
{
    /* Borland destructor ABI evaluates its hidden deletion flag in AX. */
    _AX = destroy;
    if (self && (_AX & 1)) memory_release_ARGS(self);
}
void far * far _loadds game_config_init(void far *self)
{
    if (!self) {
        if ((self = memory_allocate(186)) != 0) {}
    }
    return self;
}
extern char near schedule_sun_text_view[];
extern char near schedule_daily_te_view[];
extern char near schedule_weekly_t_view[];
extern char near schedule_month_te_view[];
extern char near schedule_semmth_t_view[];
extern char near schedule_quart_te_view[];
extern char near schedule_semianl_view[];
extern char near schedule_annual_t_view[];
extern char near schedule_mon_text_view[];
extern char near schedule_tue_text_view[];
extern char near schedule_wed_text_view[];
extern char near schedule_thu_text_view[];
extern char near schedule_fri_text_view[];
extern char near schedule_sat_text_view[];
extern char far *near weekdays07[];
extern char far *near hours07[];
void far _loadds game_config_load(struct game_config far *self)
{
    char far *value;
    int i;
    value = STGOPT(10);
    STZCPY_ARGS(self->prompt, value, 20);
    GALFREE_ARGS(value);
    self->profanity_check = YNOPT(11);
    value = string_trim_trailing(STRUPR_ARGS(STGOPT(14)));
    STZCPY_ARGS(self->category, value, 24);
    GALFREE_ARGS(value);
    self->top_players = NUMOPT_ARGS(22, 4, 50);
    self->audit = YNOPT(12); self->sysop_exempt = YNOPT(25);
    self->logon_message = YNOPT(13); self->show_top_players = YNOPT(23);
    self->clear_schedule = TOKOPT(26, schedule_daily_te_view, schedule_weekly_t_view, schedule_month_te_view, schedule_semmth_t_view, schedule_quart_te_view, schedule_semianl_view, schedule_annual_t_view, 0L);
    self->clear_weekday = TOKOPT(27, schedule_mon_text_view, schedule_tue_text_view, schedule_wed_text_view, schedule_thu_text_view, schedule_fri_text_view, schedule_sat_text_view, schedule_sun_text_view, 0L) % 7;
    self->next_enabled = YNOPT(15); self->next_alone = YNOPT(16);
    self->minimum_users = NUMOPT_ARGS(24, 1, 256); self->hint_delay = NUMOPT_ARGS(17, 5, 60);
    self->question_delay = NUMOPT_ARGS(18, 0, 30); self->difficulty = NUMOPT_ARGS(19, 1, 4);
    self->show_answer = YNOPT(20);
    value = STGOPT(21);
    STZCPY_ARGS(self->error_userid, value, 30);
    GALFREE_ARGS(value);
    if ((self->award_credits = YNOPT(28)) == 1) {
        i = 0;
        do {
            self->awards[i] = LNGOPT(i + 29, 0L, 1000000L);
            ++i;
        } while (i < 20);
    } else SETMEM_ARGS(self->awards, 80, 0);
}
char far * far _loadds game_config_text(struct game_config far *self)
{ return weekdays07[self->clear_schedule]; }
char far * far _loadds game_config_text_2(struct game_config far *self)
{ return hours07[self->clear_weekday]; }
void far _loadds game_config_destroy(void far *self, int destroy)
{
    /* Borland destructor ABI evaluates its hidden deletion flag in AX. */
    _AX = destroy;
    if (self && (_AX & 1)) memory_release_ARGS(self);
}
#endif
#if PART07_GROUP == 14
struct trivia_record { unsigned char far */* +0x00 */ flags; long /* +0x04 */ room; unsigned /* +0x08 */ status; };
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
extern struct trivia_record far * far *users07;
extern struct sdk_user far * far USER;
extern int far NTERMS;
extern int far MARGC;
extern int far USRNUM;
extern char far * far MARGV[];
extern char far * far UACOFF(int);
extern int far SAMEAS(long, long);
#define SAMEAS_ARGS(a,b) SAMEAS((long)(a),(long)(b))
extern int far SAMETO(char far *, long);
#define SAMETO_ARGS(a,b) SAMETO((char far *)(a),(long)(b))
extern void far STZCAT(char far *, long, int);
#define STZCAT_ARGS(a,b,c) STZCAT((char far *)(a),(long)(b),c)
extern void far PRFMLT(int, ...);
extern void far PMLT(char far *, ...);
extern void far SETMBK(long);
extern void far RSTMBK(void);
extern void far * far ALCZER(unsigned);
extern void far game_tick(long);
#define game_tick_ARGS(s) game_tick((long)(s))
extern long near message_block07;
extern void far * near pair_records07;
extern void far * near engine07;

extern char near module_all_text_view[];
extern char near module_fw_separat_view[];
extern char near module_fw_between_view[];
extern char near module_fw_players_view[];
extern char near module_keys_view[];
extern char near module_config_view[];
void far _loadds module_reload(void)
{
    SETMBK(message_block07);
    identity_config_load((struct identity_config far *)module_keys_view);
    game_config_load((struct game_config far *)module_config_view);
    GALFREE_ARGS(pair_records07);
    pair_records07 = ALCZER((((struct game_config near *)module_config_view)->top_players / 2) * 76);
    RSTMBK();
}
void far _loadds user_forget(int user, int flag) { users07[user]->flags[flag] |= 1; }
void far _loadds user_remember(int user, int flag) { users07[user]->flags[flag] &= 0xfe; }
int far _loadds user_is_forgotten(int user, int flag) { return users07[user]->flags[flag] & 1; }
void far _loadds user_ignore(int user, int flag) { users07[user]->flags[flag] |= 2; }
void far _loadds user_notice(int user, int flag) { users07[user]->flags[flag] &= 0xfd; }
int far _loadds user_is_ignored(int user, int flag) { return users07[user]->flags[flag] & 2; }
void far _loadds module_tick(void) { game_tick_ARGS(engine07); }

struct message_object;
struct message_methods {
    unsigned char far * (far */* +0x00 */ encode)(long, unsigned char far *);   /* fw_encode */
    int (far */* +0x04 */ check)(long, char far *);        /* fw_check */
};
struct message_object { struct message_methods far */* +0x00 */ methods; };
extern struct message_object far *near message07;
extern int near loader_kind07;
extern void (far *near proc07a)(void);
extern void (far *near proc07b)(void);
extern char far * far SPR(char far *, ...);
extern void far FWMSG(char far *, char far *, char far *, int, long, char far *);
extern void far log_append(char far *, char far *, char far *, char far *, int);
extern int far pascal DOSGETMODHANDLE(char far *, unsigned far *);
extern int far pascal DOSGETPROCADDR(unsigned, char far *, void far *);
extern void far game_select_category(long);
extern void far RTKICK(int, void (far *)(void));
extern void far runtime_initialize(void);
extern char far * far GMDNAM(char far *);
extern int far REGISTER_MODULE(char far *);
extern void far * far OPNMSG(char far *);
extern void far log_initialize(char far *, char far *);
extern void far * far user_flags_init(long);
extern void far * far channel_init(long, long);
extern void far * far preferences_init(long, char far *);
extern void far * far codec_construct_view(long);
extern void far * far game_init(long, long, long, long);
extern void far SHOCST(char far *, char far *);
extern int near module_number07;
extern void far *near context07;
extern void far *near database07;
extern char near module_sysop_text_view[];
extern char near module_farwest_te_view[];
extern char near module_invalid_te_view[];
extern char near module_separator_view[];
extern char near module_separator_vie_2[];
extern char near module_galme_dll_view[];
extern char near module_galme_text_view[];
extern char near module_getfid_tex_view[];
extern char near module_delayed_te_view[];
extern char near module_separator_vie_3[];
extern char near module_fw_ftriv_t_view[];
extern char near module_galmsg_tex_view[];
extern char near module_findsig_te_view[];
extern char near module_delayed_te_vi_2[];
extern char near module_delayed_te_vi_3[];
extern char near module_fw_ftriv_t_vi_2[];
extern char near module_shared_str_view[];
extern char near module_fw_ftriv_t_vi_3[];
extern char near module_farwest_bb_view[];
extern char near module_fw_log_log_view[];
extern char near module_fw_ftusr_t_view[];
extern char near module_invalid_te_vi_2[];
extern char near module_fw_trivia_view[];
void far _loadds module_start_services(void)
{
    unsigned module;
    int error;
    SETMBK(message_block07);
    if (!message07->methods->check((long)message07, ((struct identity_config near *)module_keys_view)->activation_code))
        FWMSG(module_sysop_text_view, module_farwest_te_view, module_invalid_te_view, 177, (long)SPR(module_separator_view, 25L), module_separator_vie_2);
    if (dos_find_first(module_galme_dll_view)) {
        if ((error = DOSGETMODHANDLE(module_galme_text_view, &module)) == 0) {
            if ((error = DOSGETPROCADDR(module, module_getfid_tex_view, &proc07a)) != 0)
                log_append(module_farwest_te_view, module_separator_vie_3, module_delayed_te_view, module_fw_ftriv_t_view, error);
            loader_kind07 = 1;
        } else goto failed;
    } else {
        if ((error = DOSGETMODHANDLE(module_galmsg_tex_view, &module)) == 0) {
            if ((error = DOSGETPROCADDR(module, module_findsig_te_view, &proc07b)) != 0)
                log_append(module_farwest_te_view, module_separator_vie_3, module_delayed_te_vi_2, module_fw_ftriv_t_view, error);
            loader_kind07 = 0;
        } else {
failed:
            log_append(module_farwest_te_view, module_separator_vie_3, module_delayed_te_vi_3, module_fw_ftriv_t_view, error);
        }
    }
    game_select_category((long)engine07);
    RSTMBK();
    RTKICK(1, module_tick);
}
void far _loadds module_initialize(void)
{
    int i;
    runtime_initialize();
    STZCPY_ARGS(module_shared_str_view, GMDNAM(module_fw_ftriv_t_vi_2), 25);
    module_number07 = REGISTER_MODULE(module_shared_str_view);
    message_block07 = (long)OPNMSG(module_fw_ftriv_t_vi_3);
    identity_config_load((struct identity_config far *)module_keys_view);
    game_config_load((struct game_config far *)module_config_view);
    log_initialize(module_fw_log_log_view, module_farwest_bb_view);
    users07 = ALCZER(NTERMS * 4);
    for (i = 0; i < NTERMS; ++i) users07[i] = user_flags_init(0L);
    context07 = channel_init(0L, (long)users07);
    database07 = preferences_init(0L, module_fw_ftusr_t_view);
    message07 = codec_construct_view(0L);
    engine07 = game_init(0L, (long)users07, (long)context07, (long)database07);
    if (!message07->methods->check((long)message07, ((struct identity_config near *)module_keys_view)->activation_code))
        SHOCST(module_fw_trivia_view, module_invalid_te_vi_2);
    pair_records07 = ALCZER((((struct game_config near *)module_config_view)->top_players / 2) * 76);
    RTKICK(1, module_start_services);
}

/* Resolve a possibly multiword user name; preserve the original error codes. */
int far _loadds command_find_user(int far *argument)
{
    char text[256];
    int selected, result = 0;
    int i, count;
    if (*argument == MARGC) return -4;
    else if (SAMEAS_ARGS(MARGV[*argument], module_all_text_view)) return -3;
    else {
        SETMEM_ARGS(text, 256, 0);
        do {
            STZCAT_ARGS(text, MARGV[(*argument)++], 256);
            count = 0;
            for (i = 0; i < NTERMS; ++i)
                if ((users07[i]->status & 1) && !(USER[i].flags & 0x4000L) &&
                    SAMETO_ARGS(text, UACOFF(i))) {
                    selected = i;
                    ++count;
                }
            STZCAT_ARGS(text, module_fw_separat_view, 256);
            if (!count) {
            } else if (count == 1) {
                result = 1;
                break;
            } else result = count;
        } while (*argument < MARGC && count > 1);
        if (result == 0) return -1;
        else if (result == 1) {
            while (*argument < MARGC) {
                STZCAT_ARGS(text, MARGV[*argument], 256);
                if (SAMETO_ARGS(text, UACOFF(selected))) {
                    STZCAT_ARGS(text, module_fw_separat_view, 256);
                    ++*argument;
                }
                else break;
            }
            return selected;
        } else return -2;
    }
}

/* Count eligible active trivia users. */
int far _loadds module_count_players(void)
{
    int count = 0, i;
    for (i = 0; i < NTERMS; ++i)
        if ((users07[i]->status & 1) && !(USER[i].flags & 0x4000L)) ++count;
    return count;
}
void far _loadds display_other_players(void)
{
    int i, count = module_count_players() + 1, position;
    if (count == 1) PRFMLT(53);
    else if (count == 2) {
        for (i = 0; i < NTERMS; ++i)
            if ((users07[i]->status & 1) && i != USRNUM && !(USER[i].flags & 0x4000L)) {
                PRFMLT(54, UACOFF(i));
                break;
            }
    } else if (count > 2) {
        position = 0;
        for (i = 0; i < NTERMS; ++i)
            if ((users07[i]->status & 1) && i != USRNUM && !(USER[i].flags & 0x4000L)) {
                if (position == count - 2) PRFMLT(55, UACOFF(i));
                else if (position == count - 3) PMLT(module_fw_between_view, UACOFF(i));
                else PMLT(module_fw_players_view, UACOFF(i));
                ++position;
            }
    }
}
#endif

