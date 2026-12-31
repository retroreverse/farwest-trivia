	.386p
	ifndef	??version
?debug	macro
	endm
publicdll macro	name
	public	name
	endm
$comm	macro	name,dist,size,count
	comm	dist name:BYTE:count*size
	endm
	else
$comm	macro	name,dist,size,count
	comm	dist name[size]:BYTE:count
	endm
	endif
	?debug	V 300h
	?debug	S "random.c"
	?debug	C E974A5965D0872616E646F6D2E63
RANDOM_TEXT	segment byte public use16 'CODE'
RANDOM_TEXT	ends
	assume	cs:RANDOM_TEXT,ds:RANDOM_DATA
RANDOM_DATA	segment word public use16 'FAR_DATA'
d@	label	byte
d@w	label	word
b@	label	byte
b@w	label	word
RANDOM_DATA	ends
RANDOM_TEXT	segment byte public use16 'CODE'
   ;	
   ;	unsigned long far * far _loadds random_init_clock(unsigned long far *self)
   ;	
	assume	cs:RANDOM_TEXT
_random_init_clock	proc	far
	push	bp
	mov	bp,sp
	push	ds
	mov	ax,RANDOM_DATA
	mov	ds,ax
   ;	
   ;	{
   ;	 if (self || (self=memory_allocate(4))) {
   ;	
	cmp	dword ptr [bp+6],large 0
	jne	short @1@86
	push	4
	call	far ptr _memory_allocate
	pop	cx
	mov	word ptr [bp+8],dx
	mov	word ptr [bp+6],ax
	or	ax,dx
	je	short @1@254
@1@86:
   ;	
   ;	  
   ;	/* seed: the DOS clock, hours and minutes in the high word, seconds and hundredths below */
   ;	  asm mov ah, 2ch;
   ;	
 	mov	 ah, 2ch
   ;	
   ;	  asm int 21h;
   ;	
 	int	 21h
   ;	
   ;	  asm shl ecx, 16;
   ;	
 	shl	 ecx, 16
   ;	
   ;	  asm mov cx, dx;
   ;	
 	mov	 cx, dx
   ;	
   ;	  asm les bx, self;
   ;	
 	les	 bx, [bp+6]
   ;	
   ;	  asm mov es:[bx], ecx;
   ;	
 	mov	 es:[bx], ecx
@1@254:
   ;	
   ;	 }
   ;	 return self;
   ;	
	mov	dx,word ptr [bp+8]
	mov	ax,word ptr [bp+6]
	jmp	short @1@282
@1@282:
   ;	
   ;	}
   ;	
	pop	ds
	pop	bp
	ret	
_random_init_clock	endp
   ;	
   ;	unsigned long far * far _loadds random_init_seed(unsigned long far *self, unsigned long seed)
   ;	
	assume	cs:RANDOM_TEXT
_random_init_seed	proc	far
	push	bp
	mov	bp,sp
	push	ds
	mov	ax,RANDOM_DATA
	mov	ds,ax
   ;	
   ;	{
   ;	 if (self || (self=memory_allocate(4))) *self=seed;
   ;	
	cmp	dword ptr [bp+6],large 0
	jne	short @2@86
	push	4
	call	far ptr _memory_allocate
	pop	cx
	mov	word ptr [bp+8],dx
	mov	word ptr [bp+6],ax
	or	ax,dx
	je	short @2@114
@2@86:
	les	bx,dword ptr [bp+6]
	mov	eax,dword ptr [bp+10]
	mov	dword ptr es:[bx],eax
@2@114:
   ;	
   ;	 return self;
   ;	
	mov	dx,word ptr [bp+8]
	mov	ax,word ptr [bp+6]
	jmp	short @2@142
@2@142:
   ;	
   ;	}
   ;	
	pop	ds
	pop	bp
	ret	
_random_init_seed	endp
   ;	
   ;	unsigned long far _loadds random_next(unsigned long far *self)
   ;	
	assume	cs:RANDOM_TEXT
_random_next	proc	far
	push	bp
	mov	bp,sp
	push	ds
	mov	ax,RANDOM_DATA
	mov	ds,ax
   ;	
   ;	{
   ;	 
   ;	/* seed = seed * 16807 % 2147483647, through the 64-bit product */
   ;	 asm les bx, self;
   ;	
 	les	 bx, [bp+6]
   ;	
   ;	 asm mov edx, 41A7h;
   ;	
 	mov	 edx, 41A7h
   ;	
   ;	 asm mov eax, es:[bx];
   ;	
 	mov	 eax, es:[bx]
   ;	
   ;	 asm mul edx;
   ;	
 	mul	 edx
   ;	
   ;	 asm mov ecx, 7FFFFFFFh;
   ;	
 	mov	 ecx, 7FFFFFFFh
   ;	
   ;	 asm div ecx;
   ;	
 	div	 ecx
   ;	
   ;	 asm mov es:[bx], edx;
   ;	
 	mov	 es:[bx], edx
   ;	
   ;	 return *self;
   ;	
	les	bx,dword ptr [bp+6]
	mov	eax,dword ptr es:[bx]
	shld	edx,eax,16
	jmp	short @3@254
@3@254:
   ;	
   ;	}
   ;	
	pop	ds
	pop	bp
	ret	
_random_next	endp
   ;	
   ;	void far _loadds random_destroy(void far *self, int flags)
   ;	
	assume	cs:RANDOM_TEXT
_random_destroy	proc	far
	push	bp
	mov	bp,sp
	push	ds
	mov	ax,RANDOM_DATA
	mov	ds,ax
   ;	
   ;	{
   ;	 /* (sic) Borland pseudo-registers retain the original register lifetime and evaluation order. */
   ;	 _AX=flags;
   ;	
	mov	ax,word ptr [bp+10]
   ;	
   ;	 if (self && (_AX&1)) memory_release((long)self);
   ;	
	cmp	dword ptr [bp+6],large 0
	je	short @4@114
	test	ax,1
	je	short @4@114
	push	dword ptr [bp+6]
	call	far ptr _memory_release
	add	sp,4
@4@114:
   ;	
   ;	}
   ;	
	pop	ds
	pop	bp
	ret	
_random_destroy	endp
	?debug	C E9
	?debug	C FA00000000
RANDOM_TEXT	ends
RANDOM_DATA	segment word public use16 'FAR_DATA'
s@	label	byte
RANDOM_DATA	ends
RANDOM_TEXT	segment byte public use16 'CODE'
RANDOM_TEXT	ends
	public	_random_destroy
	public	_random_next
	public	_random_init_seed
	public	_random_init_clock
	extrn	_memory_release:far
	extrn	_memory_allocate:far
_s@	equ	s@
	end
