#ifndef FW_COMMON_H
#define FW_COMMON_H
/* BC++ 3.1 -3 -ml -Od. Recovered ABI subset, not a complete module ABI.
 * Unknown fields and globals must be recovered before new shard code uses them.
 * far pointers are 16:16; int=16 bits, long=32 bits. */
typedef char fw_int_is_16[(sizeof(int)==2)?1:-1];
typedef char fw_long_is_32[(sizeof(long)==4)?1:-1];
typedef char fw_farptr_is_32[(sizeof(void far *)==4)?1:-1];
/* Observed prefix only: do not allocate or use sizeof as original record size. */
struct fw_flag_record { unsigned char far */* +0x00 */ flags; };
/* NE data segment 14, offset 003F; first pointer indexes user records. */
extern struct fw_flag_record far * far *fw_users;
void far _loadds fw_flag1_set(int user, int flag);
void far _loadds fw_flag1_clear(int user, int flag);
int far _loadds fw_flag1_test(int user, int flag);
void far _loadds fw_flag2_set(int user, int flag);
void far _loadds fw_flag2_clear(int user, int flag);
int far _loadds fw_flag2_test(int user, int flag);
/* A Btrieve file, made by fw_btv_init; the handle is the host's struct btvblk far *.
 * long arguments preserve the original 386 dword pushes. These are recovered
 * ABI declarations, not an assertion of the original SDK's source types. */
struct fw_btv_context { void far */* +0x00 */ vtable; char /* +0x04 */ file_name[80]; long /* +0x54 */ handle; };
extern void far SETBTV(long);       /* MAJORBBS ordinal 534 */
extern int far STPBTV(long, int);   /* MAJORBBS ordinal 569 */
extern void far RSTBTV(void);       /* MAJORBBS ordinal 505 */
int far _loadds fw_step33(struct fw_btv_context far *, long);
int far _loadds fw_step24(struct fw_btv_context far *, long);
#endif
