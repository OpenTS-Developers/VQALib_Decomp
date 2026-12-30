;******************************************************************************
;*                               O P E N  T S
;******************************************************************************
;* SPDX-License-Identifier: GPL-3.0-or-later
;* Copyright 2025 Electronic Arts Inc.
;* Copyright 2026 OpenTS contributors
;*
;* Contains material derived from Electronic Arts source code.
;* Modified by OpenTS contributors, 2026.
;* EA's GPLv3 Section 7 additional terms and supplemental warranty
;* disclaimers apply; see LICENSE.md.
;******************************************************************************

	.586P
	.MODEL FLAT, C
	.CODE

CODE_2BIT	EQU	0
CODE_4BIT	EQU	1
CODE_RAW	EQU	2
CODE_SILENCE	EQU	3
MAGICNUMBER	EQU	00000DEAFh
MAGICNUMBER2	EQU	0BABEBABEh

; Dune 2000 1.02 and 1.03 have the tables first, do not test the arguments for NULL and do not save the flags.
IFDEF DUNE_PATCH
OLDER_UNZAP	EQU	DUNE_PATCH LE 103
ELSE
OLDER_UNZAP	EQU	0
ENDIF

_2bitdecode EQU _VQA_2bitdecode
_4bitdecode EQU _VQA_4bitdecode

IFDEF ??version
	LOCALS	??	; TASM only.
ENDIF

IF	OLDER_UNZAP
_VQA_2bitdecode	DB	-2,-1,0,1
_VQA_4bitdecode	DB	-9,-8,-6,-5,-4,-3,-2,-1,0,1,2,3,4,5,6,8
ENDIF

	PUBLIC	AudioUnzap
	; D2K: 0x004B0480
	; TS: 0x006B4330
	; RA2: 0x00781130
	; YR: 0x007C7F20
	AudioUnzap PROC C USES ebx ecx edx esi edi, \
	\
	source:DWORD, \
	dest:DWORD, \
	count:DWORD

	LOCAL	previous:BYTE
	LOCAL	incount:DWORD

IFE	OLDER_UNZAP
	pushfd
	cld
ENDIF
	mov	[incount],0

IFE	OLDER_UNZAP
	cmp	[source],0
	je	??fini

	cmp	[dest],0
	je	??fini

	cmp	[count],0
	je	??fini

ENDIF
	mov	esi,[source]
	mov	edi,[dest]
	mov	ecx,[count]
	mov	dl,080h
IF	OLDER_UNZAP
	cld
ENDIF

??mainloop:
	cmp	ecx,0
	jle	??fini

	xor	eax,eax
	mov	al,[esi]
	inc	[incount]
	inc	esi
	shl	eax,2
	shr	al,2

	cmp	ah,CODE_RAW
	jne	short ??try4bit

	test	al,00100000b
	je	short ??justraw

	shl	al,3
	sar	al,3
	add	dl,al
	mov	[edi],dl
	dec	ecx
	inc	edi
	jmp	??mainloop

??justraw:
	mov	ebx,ecx
	xor	ah,ah
	inc	al
	mov	ecx,eax
	shr	ecx,1
	rep	movsw
	adc	ecx,ecx
	rep	movsb
	mov	ecx,ebx
	add	[incount],eax
	sub	ecx,eax
	dec	edi
	mov	dl,[edi]
	inc	edi
	jmp	??mainloop

??try4bit:
	inc	al
	cmp	ah,CODE_4BIT
	jne	short ??try2bit

??bit4loop:
	mov	ah,[esi]
	mov	bl,ah
	inc	[incount]
	inc	esi

	and	ebx,00001111b
	add	dl,[_4bitdecode+ebx]
	pushfd
	cmp	[_4bitdecode+ebx],0
	jl	short ??neg1

	popfd
	jnc	short ??ok1
	mov	dl,0FFh
	jmp	short ??ok1

??neg1:
	popfd
	jc	short ??ok1

	xor	dl,dl

??ok1:
	mov	dh,dl
	mov	bl,ah
	shr	bl,4
	add	dh,[_4bitdecode+ebx]
	pushfd
	cmp	[_4bitdecode+ebx],0
	jl	short ??neg2

	popfd
	jnc	short ??ok2

	mov	dh,0FFh
	jmp	short ??ok2

??neg2:
	popfd
	jc	short ??ok2

	xor	dh,dh

??ok2:
	mov	[edi],dx
	sub	ecx,2
	add	edi,2

	mov	dl,dh

	dec	al
	jnz	short ??bit4loop
	jmp	??mainloop

??try2bit:
	cmp	ah,CODE_2BIT
	jne	??zerodelta

??bit2loop:
	mov	ah,[esi]
	inc	[incount]
	inc	esi

	mov	bl,ah
	and	ebx,000011b
	add	dl,[_2bitdecode+ebx]
	pushfd
	cmp	[_2bitdecode+ebx],0
	jl	short ??neg3

	popfd
	jnc	short ??ok3

	mov	dl,0FFh
	jmp	short ??ok3

??neg3:
	popfd
	jc	short ??ok3
	xor	dl,dl

??ok3:
	mov	dh,dl
	ror	edx,8
	mov	bl,ah
	shr	ebx,2
	and	bl,00000011b
	add	dl,[_2bitdecode+ebx]
	pushfd
	cmp	[_2bitdecode+ebx],0
	jl	short ??neg4

	popfd
	jnc	short ??ok4

	mov	dl,0FFh
	jmp	short ??ok4

??neg4:
	popfd
	jc	short ??ok4

	xor	dl,dl

??ok4:
	mov	dh,dl
	ror	edx,8
	mov	bl,ah
	shr	ebx,4
	and	bl,00000011b
	add	dl,[_2bitdecode+ebx]
	pushfd
	cmp	[_2bitdecode+ebx],0
	jl	short ??neg5

	popfd
	jnc	short ??ok5

	mov	dl,0FFh
	jmp	short ??ok5

??neg5:
	popfd
	jc	short ??ok5

	xor	dl,dl

??ok5:
	mov	dh,dl
	ror	edx,8
	mov	bl,ah
	shr	ebx,6
	and	bl,00000011b
	add	dl,[_2bitdecode+ebx]
	pushfd
	cmp	[_2bitdecode+ebx],0
	jl	short ??neg6

	popfd
	jnc	short ??ok6

	mov	dl,0FFh
	jmp	short ??ok6

??neg6:
	popfd
	jc	short ??ok6

	xor	dl,dl

??ok6:
	ror	edx,8
	mov	[edi],edx
	sub	ecx,4
	add	edi,4

	rol	edx,8

	dec	al
	jnz	??bit2loop
	jmp	??mainloop

??zerodelta:
	xor	ebx,ebx
	mov	bl,al
	mov	al,dl
	sub	ecx,ebx
	xchg	ecx,ebx
	rep	stosb
	mov	ecx,ebx
	jmp	??mainloop

??fini:
IFE	OLDER_UNZAP
	popfd
ENDIF
	mov	eax,[incount]
	ret

	AudioUnzap	ENDP

IFE	OLDER_UNZAP
_2bitdecode	DB	-2,-1,0,1
_4bitdecode	DB	-9,-8,-6,-5,-4,-3,-2,-1,0,1,2,3,4,5,6,8
ENDIF

	END
