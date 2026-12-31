/* Verified function reconstruction: consult build/part05/report.json for exact verification.
 * Command-line flags: -c -3 -ml -Od -W-. Local -Z pragmas are explicit.
 * K&R definitions preserve the observed unprototyped 16:16 call ABI. */
#include "common.h"
/* Recovered object prefixes; all offsets below are observed in this shard. */
struct flags { unsigned char far */* +0x00 */ bits; long /* +0x04 */ room; unsigned /* +0x08 */ state; };
struct channel { struct flags far * far */* +0x00 */ users; };
struct record { void far */* +0x00 */ vtable; char /* +0x04 */ file_name[80]; long /* +0x54 */ handle; char /* +0x58 */ key[30]; int /* +0x76 */ mode; char /* +0x78 */ text1[240], /* +0x168 */ text2[240], /* +0x258 */ text3[240]; };
extern void far * far fw_alloc(unsigned);
extern void far fw_delete(long);
extern void far * far ALCZER(unsigned);
extern void far GALFREE(long);
extern int far NTERMS;
extern int far USRNUM;
extern int far SAMEAS(char far *, long);
extern void far SETMEM(void far *, unsigned, int);
extern void far STZCPY(char far *, long, unsigned);
extern void far OUTMLT(int);
extern void far CLRMLT(void);
extern void far base_ctor(long, long, unsigned);
extern int far base_find(long, long, int);
extern void far base_update();
extern void far base_insert(long, char far *);
extern void far base_replace(long, char far *);
extern void far base_remove(long);
extern void far base_dtor(struct record far *, int);
extern void (far * far record_vtable[])(void);

struct flags far * far _loadds user_flags_init(struct flags far *p)
{
    if (p || (p = (struct flags far *)fw_alloc(10))) { p->state = 0; p->bits = ALCZER(NTERMS); }
    return p;
}
void far _loadds user_flags_destroy(struct flags far *p, int flags)
{
    register int destroy = flags;
    if (p) { GALFREE((long)p->bits); if (destroy & 1) fw_delete((long)p); }
}
struct record far * far _loadds preferences_init(struct record far *p, long handle)
{
    if (p || (p = (struct record far *)fw_alloc(0x348))) { base_ctor((long)p, handle, 0x2f0); p->vtable = record_vtable; }
    return p;
}
int far _loadds preferences_load(struct record far *p, char far *key)
{
    register int found = 1;
    if (!SAMEAS(p->key,(long)key)) {
        if (base_find((long)p,(long)key,0)) base_update((long)p, (long)p->key, 0);
        else { SETMEM(p->key,0x2f0,0); found=0; }
    }
    return found;
}
void far _loadds preferences_save(struct record far *);
void far _loadds preferences_save(struct record far *p)
{
    if (base_find((long)p,(long)p->key,0)) { base_update((long)p,0,0L); base_replace((long)p,p->key); }
    else base_insert((long)p,p->key);
}
void far _loadds preferences_set_entry(struct record far *p, char far *key, char far *text)
{
    if (!((int (far *)(long,long))preferences_load)((long)p,(long)key)) { SETMEM(p->key,0x2f0,0); STZCPY(p->key,(long)key,30); }
    STZCPY(p->text1,(long)text,240); ((void (far *)())preferences_save)((long)p);
}
void far _loadds preferences_set_exit(struct record far *p, char far *key, char far *text)
{
    if (!((int (far *)(long,long))preferences_load)((long)p,(long)key)) { SETMEM(p->key,0x2f0,0); STZCPY(p->key,(long)key,30); }
    STZCPY(p->text2,(long)text,240); ((void (far *)())preferences_save)((long)p);
}
void far _loadds preferences_set_name(struct record far *p, char far *key, char far *text)
{
    if (!((int (far *)(long,long))preferences_load)((long)p,(long)key)) { SETMEM(p->key,0x2f0,0); STZCPY(p->key,(long)key,30); }
    STZCPY(p->text3,(long)text,240); ((void (far *)())preferences_save)((long)p);
}
extern char err0[], err15[], err21[];
extern void far fw_error(char far *,char far *,char far *,...);
#pragma option -Z -Oe -Og
void far _loadds preferences_set_mode(struct record far *p, char far *key, int mode)
{
    register int value=mode;
    if (value>=0 && value<=1) {
        if (!((int (far *)(long,long))preferences_load)((long)p,(long)key)) { ((void (far *)(void far *,unsigned,char))SETMEM)(p->key,0x2f0,0); STZCPY(p->key,(long)key,30); }
        p->mode=value;
        ((void (far *)(struct record far *))preferences_save)(p);

    } else fw_error(err0,err15,err21,value);
}
#pragma option -Od -Z-

#pragma option -Z-
char far * far _loadds preferences_get_entry(struct record far *p, char far *key)
{
    if (((int (far *)(long,long))preferences_load)((long)p,(long)key)) return p->text1;
    SETMEM(p->key,0x2f0,0); return 0;
}
char far * far _loadds preferences_get_exit(struct record far *p, char far *key)
{
    if (((int (far *)(long,long))preferences_load)((long)p,(long)key)) return p->text2;
    SETMEM(p->key,0x2f0,0); return 0;
}
char far * far _loadds preferences_get_name(struct record far *p, char far *key)
{
    if (((int (far *)(long,long))preferences_load)((long)p,(long)key)) return p->text3;
    SETMEM(p->key,0x2f0,0); return 0;
}
int far _loadds preferences_get_mode(struct record far *p, char far *key)
{
    if (((int (far *)(long,long))preferences_load)((long)p,(long)key)) return p->mode;
    SETMEM(p->key,0x2f0,0); return 0;
}
int far _loadds preferences_delete(struct record far *p, char far *key)
{
    register int found=0;
    if (base_find((long)p,(long)key,0)) { base_update((long)p,0,0L); base_remove((long)p); found=1; }
    return found;
}
/* Borland register-load elimination reproduces the destructor ABI. */
#pragma option -Z
void far _loadds preferences_destroy(struct record far *p, int flags)
{
    register int destroy = flags;
    if (p) { p->vtable=record_vtable; base_dtor(p,0); if (destroy&1) fw_delete((long)p); }
}
#pragma option -Z-
struct channel far * far _loadds channel_init(struct channel far *p, long users)
{
    if (p || (p=(struct channel far *)fw_alloc(4))) p->users=(struct flags far * far *)users;
    return p;
}
void far _loadds channel_flush_room(struct channel far *p)
{
    register int i;
    for(i=0;i<NTERMS;i++)
        if ((p->users[i]->state&1) && p->users[USRNUM]->room==p->users[i]->room) OUTMLT(i);
    CLRMLT();
}
void far _loadds channel_flush_heard(struct channel far *p)
{
    register int i;
    for(i=0;i<NTERMS;i++)
        if ((p->users[i]->state&1) && p->users[USRNUM]->room==p->users[i]->room && !(p->users[i]->bits[USRNUM]&1)) OUTMLT(i);
    CLRMLT();
}





/* Game object and report records, with only observed fields named. */
struct score { char /* +0x00 */ name[30]; long /* +0x1E */ points, /* +0x22 */ high; };
struct trivia_user {
    unsigned char far */* +0x00 */ flags_by_user;
    long /* +0x04 */ room;                      /* users hear those in the same room */
    unsigned /* +0x08 */ flags;
};
struct round_record { long /* +0x00 */ score, /* +0x04 */ question, /* +0x08 */ detail; };
/* The game.  The members question to prompt are a record of the question server. */
struct game {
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
/* the level 4 options */
struct settings {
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
extern struct settings far config;
extern long far message_bank;
extern struct score far * far ranking;
extern void far SETMBK(long);
extern void far RSTMBK(void);
extern void far PRFMLT(int);
extern void far SHOCST(char far *,char far *);
extern char far * far L2AS(long);
extern void far ADDCRD(long,long,int);
extern char far * far rank_name(int);
extern void far send_award(long,char far *,char far *,int,long,long);
extern struct score far * far scores_first(long,int);
extern struct score far * far scores_next(long);
extern int far scores_find(long,long);
extern void far scores_reset(long);
extern void far service_dtor(long,int);
extern void far game_base_dtor(long,int);
extern void (far * far game_vtable[])(void);
extern int far TODAY(void);
extern int far DAYTODAY(void);
extern int far NOW(void);
extern char far * far NCEDAT(int);
extern char far * far NCTIME(int);
extern int far RENAME(char far *,char far *);
extern void far * far FOPEN(char far *,char far *);
extern void far FPRINTF();
extern void far MEMCPY(void far *,long,unsigned);
extern char far * far SPR(char far *,...);
extern void far * far FGETS(char far *,int,long);
extern int far UNLINK(char far *);
extern void far close_file(long far *);
extern char report_strings[];
extern char far shared_string[];
/* Offsets are retained for strings whose source spelling is not yet named. */
#define S(n) ((char far *)(report_strings+(n)))
#define SHARED ((char far *)shared_string)

int far _loadds game_logon(void) {
    SETMBK(message_bank);
    if(config.logon_message) PRFMLT(0x6c);
    OUTMLT(USRNUM);
    return 0;
}
void far _loadds game_reset_round_score(struct game far *p) {
    p->rounds[USRNUM].score=0L;
}
/* These game methods retain Borland register-load elimination. */
#pragma option -Z
void far _loadds game_pay_awards(struct game far *p) {
    struct score far *row;
    register int i;
    register int user;
    if (config.award_credits && (row=scores_first(p->ranking,1))) {
        user=USRNUM; USRNUM=-1; SHOCST(S(0x40c),S(0x41f)); USRNUM=user;
        for(i=0;i<20 && i<(config.top_players/2)*2;i++) {
            if(row && row->points && config.awards[i]) {
                USRNUM=-1; ADDCRD((long)row,(long)L2AS(config.awards[i]),0); USRNUM=user;
                SETMBK(message_bank);
                send_award((long)row,SHARED,S(0x444),0xb6,(long)rank_name(i+1),(long)L2AS(config.awards[i]));
                RSTMBK();
            }
            row=scores_next(p->ranking);
        }
    }
}
/* Instruction-level report writer. Stack slots retain the recovered file,
 * input, row, index offset, and 256-byte line buffer layout. */
#if 0 /* Recovered C algorithm; exact instruction selection follows below. */
void far _loadds game_write_score_report(struct game far *p) {
    void far *file;
    void far *input;
    struct score far *row;
    int offset;
    char line[256];
    register int i;
    if(RENAME(S(0x452),S(0x45f))==-1) fw_error(S(0x64),S(0x43),S(0x46c),S(0x452),S(0x45f));
    if(file=FOPEN(S(0x452),S(0x4aa))) {
        FPRINTF(file,S(0x203));
        FPRINTF((long)file,S(0x4ad),NCEDAT(TODAY()));
        FPRINTF((long)file,S(0x4b7),NCTIME(NOW()));
        FPRINTF((long)file,S(0x203)); FPRINTF((long)file,S(0x4c1)); FPRINTF((long)file,S(0x203));
        FPRINTF((long)file,S(0x4f4),(config.top_players/2)*2); FPRINTF((long)file,S(0x53f)); FPRINTF((long)file,S(0x589));
        if(row=scores_first(p->ranking,1)) {
            for(i=0;i<(config.top_players/2)*2;i++) {
                if(row) MEMCPY(&ranking[i],(long)row,38);
                else SETMEM(&ranking[i],38,(int)0);
                row=scores_next(p->ranking);
            }
        } else SETMEM(ranking,(config.top_players/2)*76,0);
        for(i=0;i<config.top_players/2;i++) {
            offset=i*38;
            if(ranking[i].name[0] && ((struct score far *)((char far *)ranking+offset))->points)
                FPRINTF((long)file,S(0x5d3),i+1,ranking[i].name,SPR(S(0xd8),ranking[i].points),i<20?SPR(S(0xd8),config.awards[i]):S(0x182));
            else FPRINTF((long)file,S(0x5d3),i+1,S(0xdc),S(0xde),S(0xde));
            if(ranking[i+config.top_players/2].name[0] && ranking[i+config.top_players/2].points)
                FPRINTF((long)file,S(0x5ea),i+config.top_players/2+1,ranking[i+config.top_players/2].name,SPR(S(0xd8),ranking[i+config.top_players/2].points),i+config.top_players/2<20?SPR(S(0xd8),config.awards[i+config.top_players/2]):S(0x182));
            else FPRINTF((long)file,S(0x5ea),i+config.top_players/2+1,S(0xdc),S(0xde),S(0xde));
        }
        FPRINTF((long)file,S(0x600)); FPRINTF((long)file,S(0x203)); FPRINTF((long)file,S(0x64a));
        if(input=FOPEN(S(0x45f),S(0x2f7))) {
            while(FGETS(line,255,(long)input)) FPRINTF((long)file,S(0x114),line);
            close_file((long far *)&input);
        } else fw_error(S(0x64),S(0x43),S(0x691),S(0x45f));
        if(UNLINK(S(0x45f))==-1) fw_error(S(0x64),S(0x43),S(0x6ce),S(0x45f));
        close_file((long far *)&file);
    } else fw_error(S(0x64),S(0x43),S(0x704),S(0x452));
}
#endif
#pragma option -Od -Z -Oe -Og
void far _loadds game_write_score_report(struct game far *p) {
    void far *file;
    void far *input;
    struct score far *row;
    char line[256];
    register int i;
    if(RENAME(S(0x452),S(0x45f))==-1) fw_error(S(0x64),S(0x43),S(0x46c),S(0x452),S(0x45f));
    if(file=FOPEN(S(0x452),S(0x4aa))) {
        FPRINTF(file,S(0x203));
        FPRINTF((long)file,S(0x4ad),NCEDAT(TODAY()));
        FPRINTF((long)file,S(0x4b7),NCTIME(NOW()));
        FPRINTF((long)file,S(0x203)); FPRINTF((long)file,S(0x4c1)); FPRINTF((long)file,S(0x203));
        FPRINTF((long)file,S(0x4f4),(config.top_players/2)*2); FPRINTF((long)file,S(0x53f)); FPRINTF((long)file,S(0x589));
        if(row=scores_first(p->ranking,1)) {
            for(i=0;i<(config.top_players/2)*2;i++) {
                if(row) MEMCPY(&ranking[i],(long)row,38);
                else ((void(far *)(void far *,unsigned,char))SETMEM)(&ranking[i],38,(int)0);
                row=scores_next(p->ranking);
            }
        } else ((void(far *)(void far *,unsigned,char))SETMEM)(ranking,(config.top_players/2)*76,0);
        for(i=0;i<config.top_players/2;i++) {
            if(ranking[i].name[0] && ranking[i].points)
                FPRINTF((long)file,S(0x5d3),i+1,ranking[i].name,SPR(S(0xd8),ranking[i].points),i<20?SPR(S(0xd8),config.awards[i]):S(0x182));
            else FPRINTF((long)file,S(0x5d3),i+1,S(0xdc),S(0xde),S(0xde));
            if(ranking[i+config.top_players/2].name[0] && ranking[i+config.top_players/2].points)
                FPRINTF((long)file,S(0x5ea),i+config.top_players/2+1,ranking[i+config.top_players/2].name,SPR(S(0xd8),ranking[i+config.top_players/2].points),i+config.top_players/2<20?SPR(S(0xd8),config.awards[i+config.top_players/2]):S(0x182));
            else FPRINTF((long)file,S(0x5ea),i+config.top_players/2+1,S(0xdc),S(0xde),S(0xde));
        }
        FPRINTF((long)file,S(0x600)); FPRINTF((long)file,S(0x203)); FPRINTF((long)file,S(0x64a));
        if(input=FOPEN(S(0x45f),S(0x2f7))) {
            while(FGETS(line,255,(long)input)) FPRINTF((long)file,S(0x114),line);
            close_file((long far *)&input);
        } else fw_error(S(0x64),S(0x43),S(0x691),S(0x45f));
        if(UNLINK(S(0x45f))==-1) fw_error(S(0x64),S(0x43),S(0x6ce),S(0x45f));
        close_file((long far *)&file);
    } else fw_error(S(0x64),S(0x43),S(0x704),S(0x452));
}
#pragma option -Od -Z-

#pragma option -Od
#pragma option -Z
void far _loadds game_midnight(struct game far *p) {
    register int date=TODAY();
    USRNUM=-2;
    if(config.audit) SHOCST(S(0x2f),S(0x741));
    switch(config.clear_schedule) {
    case 0: return;
    case 1: break;
    case 2: if(DAYTODAY()!=config.clear_weekday) return; break;
    case 3: if((date&31)!=1) return; break;
    case 4: if((date&31)!=1 || ((date>>5)&15)%2!=1) return; break;
    case 5: if((date&31)!=1 || ((date>>5)&15)%3!=1) return; break;
    case 6: if((date&31)!=1 || ((date>>5)&15)%6!=1) return; break;
    case 7: if((date&31)!=1 || ((date>>5)&15)!=1) return; break;
    default: return;
    }
    USRNUM=0;
    game_write_score_report(p); game_pay_awards(p); scores_reset(p->ranking);
    USRNUM=-2; SHOCST(S(0x74b),S(0x76b));
}
void far _loadds game_delete_user_score(struct game far *p,long key) {
    if(!scores_find(p->ranking,key)) { }
}
void far _loadds game_destroy(struct game far *p, int flags)
{
    register int destroy = flags;
    if(p) {
        p->vtable=game_vtable;
        if(config.audit) { USRNUM=-1; SHOCST(S(0x2f),S(0x794)); }
        service_dtor(p->randomizer,3);
        if(p->ranking) {
            (**(void (far * far * far *)(long,int))p->ranking)(p->ranking,3);
        } else { }
        GALFREE((long)p->rounds); game_base_dtor((long)p,0);
        if(destroy&1) fw_delete((long)p);
    }
}


