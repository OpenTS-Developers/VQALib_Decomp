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

.586
.model flat, C

PHARLAP_TNT equ 0
VQABLOCK_4X2	EQU	1
VQABLOCK_4X4	EQU	1

.CODE
IFDEF ??version
	LOCALS	??	; TASM only.
ENDIF

	IF	VQABLOCK_4X2

	PUBLIC UnVQ_4x2
	; D2K: 0x004A6590
	; TS: 0x006B3150
	; RA2: 0x0077FF50
	; YR: 0x007C6D40
	UnVQ_4x2 PROC C USES ebx ecx edx esi edi, \
	\
	codebook:DWORD, \
	pointers:DWORD, \
	buffer:DWORD, \
	blocksperrow:DWORD, \
	numrows:DWORD, \
	bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	entries:DWORD

;	mov	[cb_offset],eax

	mov	eax,[bufwidth]
	shl	eax,1
	mov	[rowoffset],eax

	mov	esi,[pointers]
	mov	eax,[numrows]
	mul	[blocksperrow]
	mov	[entries],eax
	add	eax,esi
	mov	[data_end],eax

	mov	edi,[buffer]
	mov	[edi_startval],edi

??Start_row:
	mov	ecx,[blocksperrow]

??Not_finished_a_line:
	mov	eax,[entries]
	xor	ebx,ebx
	mov	bh,[esi + eax]
	mov	bl,[esi]
	inc	esi

	cmp	bh,0FFh
	je	short ??One_color

	shl	ebx,3
	add	ebx,[codebook]
	mov	eax,[ebx]
	mov	edx,[ebx+4]
	mov	ebx,[bufwidth]
	mov	[edi],eax
	mov	[edi+ebx],edx

	add	edi,4
	dec	ecx
	jnz	short ??Not_finished_a_line

	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??One_color:
;	cmp	bx,SKIP_PTR

??Draw_One_Color:
	mov	bh,bl
	mov	ax,bx
	rol	eax,16
	mov	ax,bx
	mov	ebx,[bufwidth]
	mov	[edi],eax
	mov	[edi+ebx],eax

	add	edi,4
	dec	ecx
	jnz	short ??Not_finished_a_line

??Next_row:
	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??End_of_data:
	ret

	UnVQ_4x2 ENDP
	ENDIF

	IF	VQABLOCK_4X4

	PUBLIC UnVQ_4x4
	; D2K: 0x004A6626
	; TS: 0x006B31E6
	; RA2: 0x0077FFE6
	; YR: 0x007C6DD6
	UnVQ_4x4 PROC C USES ebx ecx edx esi edi, \
	\
	codebook:DWORD, \
	pointers:DWORD, \
	buffer:DWORD, \
	blocksperrow:DWORD, \
	numrows:DWORD, \
	bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	entries:DWORD

;	mov	[cb_offset],eax

	mov	eax,[bufwidth]
	shl	eax,2
	mov	[rowoffset],eax

	mov	esi,[pointers]
	mov	eax,[numrows]
	mul	[blocksperrow]
	mov	[entries],eax
	add	eax,esi
	mov	[data_end],eax

	IF	PHARLAP_TNT
	push	es
	les	edi,[FWORD buffer]
	ELSE
	mov	edi,[buffer]
	ENDIF

	mov	[edi_startval],edi

??Start_row:
	mov	ecx,[blocksperrow]

??Not_finished_a_line:
	mov	eax,[entries]
	xor	ebx,ebx
	mov	bh,[esi + eax]
	mov	bl,[esi]
	inc	esi

	cmp	bh,0FFh
	je	short ??One_color

	shl	ebx,4
	add	ebx,[codebook]
	mov	eax,[ebx]
	mov	edx,[ebx+4]

	IF	PHARLAP_TNT
	mov	[es:edi],eax
	ELSE
	mov	[edi],eax
	ENDIF

	mov	eax,ebx
	mov	ebx,[bufwidth]

	IF	PHARLAP_TNT
	mov	[es:edi+ebx],edx
	ELSE
	mov	[edi+ebx],edx
	ENDIF

	mov	ebx,eax
	mov	eax,[ebx+8]
	mov	edx,[ebx+12]
	mov	ebx,[bufwidth]
	shl	ebx,1

	IF	PHARLAP_TNT
	mov	[es:edi+ebx],eax
	ELSE
	mov	[edi+ebx],eax
	ENDIF

	add	ebx,[bufwidth]

	IF	PHARLAP_TNT
	mov	[es:edi+ebx],edx
	ELSE
	mov	[edi+ebx],edx
	ENDIF

	add	edi,4
	dec	ecx
	jnz	short ??Not_finished_a_line

	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??One_color:
;	cmp	bx,SKIP_PTR

??Draw_One_Color:
	mov	bh,bl
	mov	ax,bx
	rol	eax,16
	mov	ax,bx

	IF	PHARLAP_TNT
	mov	[es:edi],eax
	mov	ebx,[bufwidth]
	mov	[es:edi+ebx],eax
	ELSE
	mov	[edi],eax
	mov	ebx,[bufwidth]
	mov	[edi+ebx],eax
	ENDIF

	add	ebx,[bufwidth]

	IF	PHARLAP_TNT
	mov	[es:edi+ebx],eax
	ELSE
	mov	[edi+ebx],eax
	ENDIF

	add	ebx,[bufwidth]

	IF	PHARLAP_TNT
	mov	[es:edi+ebx],eax
	ELSE
	mov	[edi+ebx],eax
	ENDIF

	add	edi,4
	dec	ecx
	jnz	??Not_finished_a_line

??Next_row:
	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??End_of_data:
	IF	PHARLAP_TNT
	pop	es
	ENDIF

	ret

	UnVQ_4x4 ENDP
	ENDIF

	PUBLIC UnVQ_4x4_HALF
	; D2K: 0x004A66E4
	; TS: 0x006B32A4
	; RA2: 0x007800A4
	; YR: 0x007C6E94
	UnVQ_4x4_HALF PROC C USES ebx ecx edx esi edi, \
	\
	codebook:DWORD, \
	pointers:DWORD, \
	buffer:DWORD, \
	blocksperrow:DWORD, \
	numrows:DWORD, \
	bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	entries:DWORD

;	mov	[cb_offset],eax

	mov	eax,[bufwidth]
	shl	eax,1
	mov	[rowoffset],eax

	mov	esi,[pointers]
	mov	eax,[numrows]
	mul	[blocksperrow]
	mov	[entries],eax
	add	eax,esi
	mov	[data_end],eax

	IF	PHARLAP_TNT
	push	es
	les	edi,[FWORD buffer]
	ELSE
	mov	edi,[buffer]
	ENDIF

	mov	[edi_startval],edi

??Start_row:
	mov	ecx,[blocksperrow]

??Not_finished_a_line:
	mov	eax,[entries]
	xor	ebx,ebx
	mov	bh,[esi + eax]
	mov	bl,[esi]
	inc	esi

	cmp	bh,0FFh
	je	short ??One_color

	shl	ebx,4
	add	ebx,[codebook]
	mov	al,[ebx]
	mov	ah,[ebx+2]

	IF	PHARLAP_TNT
	mov	[es:edi],ax
	ELSE
	mov	[edi],ax
	ENDIF

	mov	al,[ebx+8]
	mov	ah,[ebx+10]
	mov	ebx,[bufwidth]

	IF	PHARLAP_TNT
	mov	[es:edi+ebx],ax
	ELSE
	mov	[edi+ebx],ax
	ENDIF

	add	edi,2
	dec	ecx
	jnz	short ??Not_finished_a_line

	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??One_color:
;	cmp	bx,SKIP_PTR

??Draw_One_Color:
	mov	bh,bl
	mov	ax,bx

	IF	PHARLAP_TNT
	mov	[es:edi],ax
	mov	ebx,[bufwidth]
	mov	[es:edi+ebx],ax
	ELSE
	mov	[edi],ax
	mov	ebx,[bufwidth]
	mov	[edi+ebx],ax
	ENDIF

	add	edi,2
	dec	ecx
	jnz	short ??Not_finished_a_line

??Next_row:
	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??End_of_data:
	IF	PHARLAP_TNT
	pop	es
	ENDIF

	ret

	UnVQ_4x4_HALF ENDP

	PUBLIC UnVQ_4x2_HALF
	; D2K: 0x004A677E
	; TS: 0x006B333E
	; RA2: 0x0078013E
	; YR: 0x007C6F2E
	UnVQ_4x2_HALF PROC C USES ebx ecx edx esi edi, \
	\
	codebook:DWORD, \
	pointers:DWORD, \
	buffer:DWORD, \
	blocksperrow:DWORD, \
	numrows:DWORD, \
	bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	entries:DWORD

;	mov	[cb_offset],eax

	mov	eax,[bufwidth]
	shl	eax,1
	mov	[rowoffset],eax

	mov	esi,[pointers]
	mov	eax,[numrows]
	mul	[blocksperrow]
	mov	[entries],eax
	add	eax,esi
	mov	[data_end],eax

	IF	PHARLAP_TNT
	push	es
	les	edi,[FWORD buffer]
	ELSE
	mov	edi,[buffer]
	ENDIF

	mov	[edi_startval],edi

??Start_row:
	mov	ecx,[blocksperrow]

??Not_finished_a_line:
	mov	eax,[entries]
	xor	ebx,ebx
	mov	bh,[esi + eax]
	mov	bl,[esi]
	inc	esi

	cmp	bh,0FFh
	je	short ??One_color

	shl	ebx,3
	add	ebx,[codebook]
	mov	al,[ebx]
	mov	ah,[ebx+2]

	IF	PHARLAP_TNT
	mov	[es:edi],ax
	ELSE
	mov	[edi],ax
	ENDIF

	mov	al,[ebx+8]
	mov	ah,[ebx+10]

	IF	PHARLAP_TNT
	mov	ebx,[bufwidth]
	mov	[es:edi+ebx],ax
	ELSE
	mov	ebx,[bufwidth]
	mov	[edi+ebx],ax
	ENDIF

	add	edi,2
	dec	ecx
	jnz	short ??Not_finished_a_line

	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??One_color:
;	cmp	bx,SKIP_PTR

??Draw_One_Color:
	mov	bh,bl
	mov	ax,bx

	IF	PHARLAP_TNT
	mov	[es:edi],ax
	mov	ebx,[bufwidth]
	mov	[es:edi+ebx],ax
	ELSE
	mov	[edi],ax
	mov	ebx,[bufwidth]
	mov	[edi+ebx],ax
	ENDIF

	add	edi,2
	dec	ecx
	jnz	short ??Not_finished_a_line

??Next_row:
	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??End_of_data:
	ret

	UnVQ_4x2_HALF ENDP

	PUBLIC UnVQ1_C1_4x4
	; D2K: 0x004A6818
	; TS: 0x006B33D8
	; RA2: 0x007801D8
	; YR: 0x007C6FC8
	UnVQ1_C1_4x4 PROC C USES ebx ecx edx esi edi, \
	\
	codebook:DWORD, \
	pointers:DWORD, \
	buffer:DWORD, \
	blocksperrow:DWORD, \
	numrows:DWORD, \
	bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	cb_offset:DWORD
	LOCAL	entries:DWORD

;	mov	[cb_offset],eax

	shl	[bufwidth],1
	mov	eax,[bufwidth]
	shl	eax,2
	mov	[rowoffset],eax

	mov	esi,[pointers]
	mov	eax,[numrows]
	mul	[blocksperrow]
	mov	[entries],eax
	add	eax,esi
	mov	[data_end],eax

	IF	PHARLAP_TNT
	push	es
	les	edi,[FWORD buffer]
	ELSE
	mov	edi,[buffer]
	ENDIF

	mov	[edi_startval],edi

??Start_row:
	mov	ecx,[blocksperrow]

??Not_finished_a_line:
	mov	eax,[entries]
	xor	ebx,ebx
	mov	bh,[esi + eax]
	mov	bl,[esi]
	inc	esi

	test	bh,080h
	js	short ??One_color

	shl	ebx,5
	add	ebx,[codebook]
	mov	eax,[ebx]
	mov	edx,[ebx+4]

	mov	[edi],eax
	mov	[edi+4],edx

	mov	eax,[ebx+8]
	mov	edx,[ebx+12]
	mov	[cb_offset],ebx
	mov	ebx,[bufwidth]
	mov	[edi+ebx],eax
	mov	[edi+ebx+4],edx

	mov	ebx,[cb_offset]
	mov	eax,[ebx+16]
	mov	edx,[ebx+20]
	mov	ebx,[bufwidth]
	shl	ebx,1
	mov	[edi+ebx],eax
	mov	[edi+ebx+4],edx
	mov	ebx,[cb_offset]

	mov	eax,[ebx+24]
	mov	edx,[ebx+28]
	mov	ebx,[bufwidth]
	shl	ebx,1
	add	ebx,[bufwidth]
	mov	[edi+ebx],eax
	mov	[edi+ebx+4],edx

	add	edi,8
	dec	ecx
	jnz	short ??Not_finished_a_line

	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??One_color:
;	cmp	bx,SKIP_PTR

??Draw_One_Color:
	and	bx,07FFFh
	mov	ax,bx
	shl	eax,16
	mov	ax,bx

	mov	[edi],eax
	mov	[edi+4],eax

	mov	ebx,[bufwidth]

	mov	[edi+ebx],eax
	mov	[edi+ebx+4],eax

	add	ebx,[bufwidth]

	mov	[edi+ebx],eax
	mov	[edi+ebx+4],eax

	add	ebx,[bufwidth]

	mov	[edi+ebx],eax
	mov	[edi+ebx+4],eax

	add	edi,8
	dec	ecx
	jnz	??Not_finished_a_line

??Next_row:
	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??End_of_data:
	ret

	UnVQ1_C1_4x4 ENDP

	PUBLIC UnVQ1_C1_4x2
	; D2K: 0x004A6914
	; TS: 0x006B34D4
	; RA2: 0x007802D4
	; YR: 0x007C70C4
	UnVQ1_C1_4x2 PROC C USES ebx ecx edx esi edi, \
	\
	codebook:DWORD, \
	pointers:DWORD, \
	buffer:DWORD, \
	blocksperrow:DWORD, \
	numrows:DWORD, \
	bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	cb_offset:DWORD
	LOCAL	entries:DWORD

;	mov	[cb_offset],eax

	shl	[bufwidth],1
	mov	eax,[bufwidth]
	shl	eax,1
	mov	[rowoffset],eax

	mov	esi,[pointers]
	mov	eax,[numrows]
	mul	[blocksperrow]
	mov	[entries],eax
	add	eax,esi
	mov	[data_end],eax

	mov	edi,[buffer]
	mov	[edi_startval],edi

??Start_row:
	mov	ecx,[blocksperrow]

??Not_finished_a_line:
	mov	eax,[entries]
	xor	ebx,ebx
	mov	bh,[esi + eax]
	mov	bl,[esi]
	inc	esi

	test	bh,080h
	js	short ??One_color

	shl	ebx,4
	add	ebx,[codebook]
	mov	eax,[ebx]
	mov	edx,[ebx+4]

	mov	[edi],eax
	mov	[edi+4],edx

	mov	eax,[ebx+8]
	mov	edx,[ebx+12]

	mov	ebx,[bufwidth]

	mov	[edi+ebx],eax
	mov	[edi+ebx+4],edx

	add	edi,8
	dec	ecx
	jnz	short ??Not_finished_a_line

	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??One_color:
;	cmp	bx,SKIP_PTR

??Draw_One_Color:
	and bx,07FFFh
	mov ax,bx
	shl	eax,16
	mov	ax,bx

	mov	[edi],eax
	mov	[edi+4],eax

	mov	ebx,[bufwidth]

	mov	[edi+ebx],eax
	mov	[edi+ebx+4],eax

	add	edi,8
	dec	ecx
	jnz	short ??Not_finished_a_line

??Next_row:
	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??End_of_data:
	ret

	UnVQ1_C1_4x2 ENDP

	PUBLIC UnVQ_4x8
	; D2K: 0x004A69C4
	; TS: 0x006B3584
	; RA2: 0x00780384
	; YR: 0x007C7174
	UnVQ_4x8 PROC C USES ebx ecx edx esi edi, \
	\
	codebook:DWORD, \
	pointers:DWORD, \
	buffer:DWORD, \
	blocksperrow:DWORD, \
	numrows:DWORD, \
	bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	entries:DWORD

;	mov	[cb_offset],eax

	mov	eax,[bufwidth]
	shl	eax,3
	mov	[rowoffset],eax

	mov	esi,[pointers]
	mov	eax,[numrows]
	mul	[blocksperrow]
	mov	[entries],eax
	add	eax,esi
	mov	[data_end],eax

	mov	edi,[buffer]
	mov	[edi_startval],edi

??Start_row:
	mov	ecx,[blocksperrow]

??Not_finished_a_line:
	mov	eax,[entries]
	xor	ebx,ebx
	mov	bl,[esi]
	mov	bh,[esi + eax]
	inc	esi

	cmp	bh,0FFh
	je	short ??One_color

	shl	ebx,5
	add	ebx,[codebook]
	mov	eax,[ebx]
	mov	edx,[bufwidth]

	mov	[edi],eax

	mov	eax,[ebx+4]
	mov	[edi+edx],eax

	shl	edx,1

	mov	eax,[ebx+8]
	mov	[edi+edx],eax

	add	edx,[bufwidth]

	mov	eax,[ebx+12]
	mov	[edi+edx],eax

	add	edx,[bufwidth]

	mov	eax,[ebx+16]
	mov	[edi+edx],eax

	add	edx,[bufwidth]

	mov	eax,[ebx+20]
	mov	[edi+edx],eax

	add	edx,[bufwidth]

	mov	eax,[ebx+24]
	mov	[edi+edx],eax

	add	edx,[bufwidth]

	mov	eax,[ebx+28]
	mov	[edi+edx],eax

	add	edi,4
	dec	ecx
	jnz	short ??Not_finished_a_line

	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??One_color:
;	cmp	bx,SKIP_PTR

??Draw_One_Color:
	mov	bh,bl
	mov	ax,bx
	rol	eax,16
	mov	ax,bx
	mov	ebx,[bufwidth]

	mov	[edi],eax

	mov	[edi+ebx],eax

	shl	ebx,1
	mov	[edi+ebx],eax

	add	ebx,[bufwidth]
	mov	[edi+ebx],eax

	add	ebx,[bufwidth]
	mov	[edi+ebx],eax

	add	ebx,[bufwidth]
	mov	[edi+ebx],eax

	add	ebx,[bufwidth]
	mov	[edi+ebx],eax

	add	ebx,[bufwidth]
	mov	[edi+ebx],eax

	add	edi,4
	dec	ecx
	jnz	??Not_finished_a_line

??Next_row:
	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??End_of_data:
	ret

	UnVQ_4x8 ENDP

	PUBLIC UnVQ_8x4
	; D2K: 0x004A6ABA
	; TS: 0x006B367A
	; RA2: 0x0078047A
	; YR: 0x007C726A
	UnVQ_8x4 PROC C USES ebx ecx edx esi edi, \
	\
	codebook:DWORD, \
	pointers:DWORD, \
	buffer:DWORD, \
	blocksperrow:DWORD, \
	numrows:DWORD, \
	bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	entries:DWORD

;	mov	[cb_offset],eax

	mov	eax,[bufwidth]
	shl	eax,2
	mov	[rowoffset],eax

	mov	esi,[pointers]
	mov	eax,[numrows]
	mul	[blocksperrow]
	mov	[entries],eax
	add	eax,esi
	mov	[data_end],eax

	mov	edi,[buffer]
	mov	[edi_startval],edi

??Start_row:
	mov	ecx,[blocksperrow]

??Not_finished_a_line:
	mov	eax,[entries]
	xor	ebx,ebx
	mov	bl,[esi]
	mov	bh,[esi + eax]
	inc	esi

	cmp	bh,0FFh
	je	short ??One_color

	shl	ebx,5
	add	ebx,[codebook]
	mov	eax,[ebx]
	mov	edx,[bufwidth]

	mov	[edi],eax

	mov	eax,[ebx+4]
	mov	[edi+4],eax

	mov	eax,[ebx+8]
	mov	[edi+edx],eax

	mov	eax,[ebx+12]
	mov	[edi+edx+4],eax

	shl	edx,1

	mov	eax,[ebx+16]
	mov	[edi+edx],eax

	mov	eax,[ebx+20]
	mov	[edi+edx+4],eax

	add	edx,[bufwidth]

	mov	eax,[ebx+24]
	mov	[edi+edx],eax

	mov	eax,[ebx+28]
	mov	[edi+edx+4],eax

	add	edi,8
	dec	ecx
	jnz	short ??Not_finished_a_line

	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??One_color:
;	cmp	bx,SKIP_PTR

??Draw_One_Color:
	mov	bh,bl
	mov	ax,bx
	rol	eax,16
	mov	ax,bx
	mov	ebx,[bufwidth]

	mov	[edi],eax
	mov	[edi+4],eax

	mov	[edi+ebx],eax
	mov	[edi+ebx+4],eax

	shl	ebx,1

	mov	[edi+ebx],eax
	mov	[edi+ebx+4],eax

	add	ebx,[bufwidth]

	mov	[edi+ebx],eax
	mov	[edi+ebx+4],eax

	add	edi,8
	dec	ecx
	jnz	??Not_finished_a_line

??Next_row:
	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??End_of_data:
	ret

	UnVQ_8x4 ENDP

END
