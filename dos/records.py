"""The module's records, whole, in place of the partial views the shards of src/ declare.

    apply(shard, text)

Each shard of src/ knows only the members its own functions use, under names of its own, and pads
the rest.  Together the shards, the option numbers of FW_FTRIV.MSG (the constructor sub_3_17dc and
sub_3_158d read each member with one option) and the SDK headers name every member.
"""
import re

# struct user, struct usracc and struct btvblk of the Worldgroup 2.0 SDK (16-bit)
SDK_USER = '''/* struct user of the SDK's majorbbs.h */
struct sdk_user {
    int class; int far *keys;
    int state, substt;              /* module in effect; its own state */
    int lofstt, usetmr, minut4, countr;
    int pfnacc;                     /* profanity accumulator */
    unsigned long flags;
    unsigned baud;
    int crdrat;                     /* credits consumed per minute */
    int nazapc, linlim;
    void far *cltptr; void (far *polrou)(void);
    char lcstat;
};
typedef char sdk_user_is_41[(sizeof(struct sdk_user) == 41) ? 1 : -1];'''
SDK_USRACC = '''/* struct usracc of the SDK's usracc.h, as far as the flags */
struct sdk_usracc {
    char userid[30], psword[10], usrnam[30], usrad1[30], usrad2[30], usrad3[30], usrad4[30], usrpho[16];
    char systyp, usrprf, ansifl;
    unsigned char scnwid;           /* screen width */
    char scnbrk, scnfse, age, sex;
    unsigned credat, usedat;
    int csicnt;
    unsigned flags;
};'''
SDK_BTVBLK = '''/* struct btvblk of the SDK's btvstf.h, as far as the record */
struct sdk_btvblk {
    char posblk[128];
    char far *filnam; int reclen; char far *key;
    struct sdk_usracc far *data;    /* the record buffer; here of the account file */
};'''
# D14:0057, read by sub_3_158d
KEYS = '''/* the keys and codes of the level 3 options */
struct identity_config {
    char edit_key[16];              /* GTCEDKY  */
    char talk_key[16];              /* GTCTLKKY */
    char sysop_key[16];             /* GTCSYSKY */
    char error_key[16];             /* FTERRKEY */
    char score_key[16];             /* FTHIGHKY */
    char exempt_key[16];            /* FTEXEMPT */
    int credit_rate;                /* GTCCRATE */
    char activation_code[9];        /* ACTCODE  */
};'''
# D14:00C2, read by sub_3_17dc
CONFIG = '''/* the level 4 options */
struct %s {
    char prompt[20];                /* GTCPRMPT */
    int profanity_check;            /* GTCPFCHK */
    char category[24];              /* FTCAT    */
    int top_players;                /* FTMAXHGH */
    int audit;                      /* FTVERAUD */
    int sysop_exempt;               /* FTSYSEXM */
    int logon_message;              /* FTLOGMSG */
    int show_top_players;           /* FTDSPETR */
    int clear_schedule;             /* FTCLRTOP: 1 daily, 2 weekly, ... 7 annual */
    int clear_weekday;              /* FTWEEKDY */
    int next_enabled;               /* FTNXTAVL */
    int next_alone;                 /* FTNXTONE */
    int minimum_users;              /* FTNUMUSR */
    int hint_delay;                 /* FTHDELAY */
    int question_delay;             /* FTQDELAY */
    int difficulty;                 /* FTDIFLVL */
    int show_answer;                /* FTSHANSR */
    char error_userid[30];          /* FTERRID  */
    int award_credits;              /* FTPAYOUT */
    long awards[20];                /* FTPAY1 ... FTPAY20 */
};'''
# 0x43a bytes, made by sub_2_0000
GAME = '''/* The game.  The members question to prompt are a record of the question server. */
struct %s {
    %s vtable;
    struct trivia_user far * far *users;
    long channel;                   /* sub_3_053b: who hears whom */
    long preferences;               /* sub_3_0089: the file of the users' preferences */
    long ranking;                   /* sub_3_0e1f: the score file */
    long randomizer;                /* sub_1_0cf2 */
    long question, reward;
    char category[0x18];
    unsigned char answer[0x50];
    char prompt[0x320];
    unsigned char hint[0x50];
    char selected_category[0x18];
    struct round_record far *rounds;    /* one for each channel */
    int ticks, finished, restart, hint_count, unavailable;
    long previous_question;
    char previous_category[0x18];
};'''
GAME_SIZE = '\ntypedef char trivia_context_is_43a[(sizeof(struct trivia_context) == 0x43a) ? 1 : -1];'
USER = '''struct trivia_user {
    unsigned char far *flags_by_user;
    long room;                      /* users hear those in the same room */
    unsigned %s;
};'''
ROUND = 'struct round_record { long score, question, detail; };'
METHODS = '''struct %s {
    unsigned char far * (far *encode)(long, unsigned char far *);   /* fw_encode */
    int (far *%s)(long, %s);        /* fw_check */
};'''

CONFIG_OF = {
    'part04': dict(rows='top_players', option_f2='audit', charge='sysop_exempt', option_f6='logon_message',
                   show_scores='show_top_players', mode='clear_schedule', option_fc='clear_weekday',
                   show_extra='next_enabled', solo='next_alone', restart_delay='question_delay',
                   hint_mode='difficulty', option_text='error_userid', option_12a='award_credits',
                   prizes='awards'),
    'part05': dict(count='top_players', logging='audit', announce='logon_message',
                   frequency='clear_schedule', weekday='clear_weekday', awards='award_credits',
                   credits='awards'),
    'part07': dict(title='prompt', enabled='profanity_check', key='category', limit='top_players',
                   option30='audit', option32='sysop_exempt', option34='logon_message',
                   option36='show_top_players', weekday='clear_schedule', hour='clear_weekday',
                   option3c='next_enabled', option3e='next_alone', option40='minimum_users',
                   option42='hint_delay', option44='question_delay', option46='difficulty',
                   option48='show_answer', text='error_userid', prizes_enabled='award_credits',
                   prizes='awards'),
}


def once(t, a, b, n=1):
    assert t.count(a) == n, (t.count(a), a)
    return t.replace(a, b)


def record(t, tag, new):
    """The definition of struct tag, replaced."""
    t, n = re.subn(r'^struct %s \{.*?\};' % tag, lambda m: new, t, flags=re.M | re.S)
    assert n == 1, (tag, n)
    return t


def members(t, before, names):
    """before: a pattern for what stands before the member."""
    t, n = re.subn(r'(%s)(%s)\b' % (before, '|'.join(names)), lambda m: m.group(1) + names[m.group(2)], t)
    assert n, before
    return t


# members of the two option records, for the shards that reach them by address or by offset
KEY_AT = {0: 'edit_key', 0x10: 'talk_key', 0x20: 'sysop_key', 0x30: 'error_key', 0x40: 'score_key',
          0x50: 'exempt_key', 0x62: 'activation_code'}


def key_members(t, name, distance):
    """name + 0x30 -> KEYS->error_key"""
    macro = '#define KEYS ((struct identity_config %s *)%s)\n' % (distance, name)
    t, n = re.subn(r'\b%s ?\+ ?0x([0-9a-f]+)\b' % name,
                   lambda m: 'KEYS->' + KEY_AT[int(m.group(1), 16)] if int(m.group(1), 16) in KEY_AT else m.group(0), t)
    assert n, name
    return t, macro


def common(t):
    t = once(t, 'struct fw_btv_context { char unknown_00[0x54]; long handle; };',
             'struct fw_btv_context { void far *vtable; char file_name[80]; long handle; };')
    return once(t, '/* Observed context prefix; 0054 is a 32-bit Btrieve handle argument.',
                "/* A Btrieve file, made by fw_btv_init; the handle is the host's struct btvblk far *.")


def part01(t):
    return once(once(t, 'char text[80]; long handle;', 'char file_name[80]; long handle;'),
                'self->text', 'self->file_name')


def part03(t):
    t = record(t, 'game_object', USER % 'flags' + '\n' + ROUND + '\n'
               + GAME % ('game_object', 'void (far * far *') )
    t = once(t, 'void (far * far * vtable;', 'void (far * far *vtable)(void);')
    a = t.index('struct game_object far * far _loadds sub_2_0000('); b = t.index('#endif', a)
    names = dict(config='users', questions='channel', scores='preferences', report='ranking', users='randomizer',
                 question_data='question', answer_data='hint', error_user='selected_category', terminals='rounds',
                 state='ticks', substate='finished', active='restart', reserved='hint_count', error='unavailable',
                 timestamp='previous_question', report_data='previous_category')
    body = re.sub(r'\b(%s)\b(?!\()' % '|'.join(names), lambda m: names[m.group(1)], t[a:b])
    body = once(body, 'self->users=users;', 'self->users=(struct trivia_user far * far *)users;')
    body = once(body, 'self->ranking=sub_3', 'self->ranking=(long)sub_3')
    body = once(body, 'self->randomizer=sub_1', 'self->randomizer=(long)sub_1')
    body = once(body, 'SETMEM)(self->question,', 'SETMEM)(&self->question,')
    t = t[:a] + body + t[b:]
    # the option records themselves, for three of their members
    t = once(t, 'extern int far debug_enabled;\n', '')
    t = once(t, 'extern char far status_key[];\n', '')
    t = once(t, 'extern char far error_source[];\n', KEYS + '\n' + CONFIG % 'trivia_config'
             + '\nextern struct identity_config far keys;\nextern struct trivia_config far config;\n')
    t = once(t, 'if (debug_enabled)', 'if (config.audit)')
    t = once(t, 'service,status_key)', 'service,keys.activation_code)')
    t = once(t, 'error_source)', 'config.category)')
    t = once(t, 'error_source,', 'config.category,')
    t = record(t, 'service_vtable', METHODS % ('service_vtable', 'check', 'char far *'))
    return once(t, 'service->vtable->test(', 'service->vtable->check(')


def part04(t):
    t = record(t, 'trivia_user', USER % 'flags')
    t = record(t, 'trivia_context', GAME % ('trivia_context', 'void far *') + GAME_SIZE)
    t = record(t, 'bbs_user', SDK_USER)
    t = record(t, 'trivia_config', CONFIG % 'trivia_config')
    t = record(t, 'settings_vtable', METHODS % ('settings_vtable', 'check', 'const char far *'))
    t = record(t, 'account_record', SDK_USRACC)
    t = t.replace('struct bbs_user far', 'struct sdk_user far').replace('struct account_record far', 'struct sdk_usracc far')
    t = t.replace('settings->methods->lookup(', 'settings->methods->check(')
    t = once(t, '->pending = 0', '->room = 0')
    t = t.replace('USRPTR->state', 'USRPTR->substt')
    t, macro = key_members(t, 'keys', 'far')
    t = once(t, 'extern char far keys[];\n', KEYS + '\nextern char far keys[];\n' + macro)
    t = once(t, '(char far *)&config+0x16,(char far *)&config+0x4a', 'config.category,config.error_userid')
    return members(t, r'\bconfig\.', CONFIG_OF['part04'])


def part05(t):
    t = record(t, 'record', 'struct record { void far *vtable; char file_name[80]; long handle; '
                            'char key[30]; int mode; char text1[240], text2[240], text3[240]; };')
    t = record(t, 'score', 'struct score { char name[30]; long points, high; };')
    t = record(t, 'timer', USER % 'flags' + '\n' + ROUND)
    t = record(t, 'game', GAME % ('game', 'void far *'))
    t = record(t, 'settings', CONFIG % 'settings')
    t = once(t, 'timers[USRNUM].remaining', 'rounds[USRNUM].score')
    t = members(t, r'\bp->', dict(scores='ranking', service='randomizer', timers='rounds'))
    return members(t, r'\bconfig\.', CONFIG_OF['part05'])


def part06(t):
    t = record(t, 'score_file', 'struct score_file {\n void far *dispatch;\n char file_name[80]; long handle;\n'
                                ' struct score_record record;\n struct score_cursor far *cursors;\n};')
    t = record(t, 'display_user', SDK_USRACC)
    t = once(t, 'extern struct display_user far', 'extern struct sdk_usracc far')
    t = once(t, 'USAPTR->width', 'USAPTR->scnwid')
    t = record(t, 'account_record', SDK_BTVBLK)
    t = once(t, 'struct account_file { char prefix[0x8a]; struct account_record far *record; };\n', '')
    t = once(t, 'extern struct account_file far', 'extern struct sdk_btvblk far')
    return once(t, 'ACCBB->record->flags', 'ACCBB->data->flags')


def part07(t):
    t = record(t, 'identity_config', KEYS)
    t = record(t, 'game_config', CONFIG % 'game_config')
    a = t.index('void far _loadds sub_3_158d(struct identity_config far *self)'); b = t.index('void far _loadds sub_3_1787(', a)
    t = t[:a] + members(t[a:b], 'self->', dict(
        tag='activation_code', name='edit_key', address1='talk_key', address2='sysop_key', city='error_key',
        state='score_key', zip='exempt_key', number='credit_rate')) + t[b:]
    a = t.index('void far _loadds sub_3_17dc(struct game_config far *self)\n{'); b = t.index('void far _loadds sub_3_1a78(', a)
    t = t[:a] + members(t[a:b], 'self->', CONFIG_OF['part07']) + t[b:]
    t = record(t, 'trivia_record', 'struct trivia_record { unsigned char far *flags; long room; unsigned status; };')
    t = record(t, 'sdk_user', SDK_USER)
    t = once(t, 'extern int near pair_limit07;\n', '')
    t = once(t, 'extern char near text14_00b9[];\n', '')
    t = once(t, 'pair_limit07 / 2', '((struct game_config near *)text14_00c2)->top_players / 2', 2)
    t = once(t, 'message07, text14_00b9)', 'message07, ((struct identity_config near *)text14_0057)->activation_code)', 2)
    return record(t, 'message_methods', METHODS % ('message_methods', 'check', 'char far *')).replace(
        'message07->methods->open(', 'message07->methods->check(')


def part08(t):
    t = record(t, 'fw_session', SDK_USER)
    t = once(t, 'struct fw_trivia_user { long flags; long value; int state; };',
             'struct fw_trivia_user { long flags; long room; int state; };')
    for tag in ('fw_bbs_session', 'fw_input_session'):
        t = record(t, tag, '')
    t = re.sub(r'\bstruct fw_(bbs_|input_)?session\b', 'struct sdk_user', t)
    t = members(t, r'(?:USRPTR|IN_SESSION)->', dict(
        owner='state', state='substt', level='pfnacc', options='flags', transfer='crdrat'))
    t = once(t, 'extern int near fw_data_14_00b7, fw_data_14_00d6;\n', '')
    t = once(t, '(char far *)fw_embedded_57)', '(char far *)fw_embedded_57 + 0x0)')
    t, macro = key_members(t, 'fw_embedded_57', 'near')
    t = t.replace('fw_data_14_00b7', 'KEYS->credit_rate')
    t = once(t, 'fw_data_14_00d6', '((struct trivia_config near *)fw_embedded_c2)->profanity_check')
    t = once(t, 'extern char near fw_embedded_57[], fw_embedded_c2[];\n', KEYS + '\n' + CONFIG % 'trivia_config'
             + '\nextern char near fw_embedded_57[], fw_embedded_c2[];\n' + macro)
    t = members(t, r'USER\[\w+\]\.', dict(options='flags'))
    return members(t, r'(?:IN_USER|\[USRNUM\])->', dict(value='room'))


# names the edits above add to a shard: (segment, offset)
SYMBOLS = {'part03': {'_keys': (14, 0x57), '_config': (14, 0xc2)}}
DROPPED = {'part03': ('_debug_enabled', '_status_key', '_error_source'), 'part07': ('_pair_limit07', '_text14_00b9'),
           'part08': ('_fw_data_14_00b7', '_fw_data_14_00d6')}


def symbols(shard, table):
    for name, (segment, offset) in SYMBOLS.get(shard, {}).items():
        table[name] = dict(segment=segment, offset=offset)
    for name in DROPPED.get(shard, ()): del table[name]


def apply(shard, t):
    import polish
    result = globals()[shard](t) if shard in globals() else t
    return polish.offsets(result)
