;*******************************************************************************
;*                                O P E N  T S
;*******************************************************************************
;* SPDX-License-Identifier: GPL-3.0-or-later
;* Copyright 2025 Electronic Arts Inc.
;* Copyright 2026 OpenTS contributors
;*
;* Contains material derived from Electronic Arts source code.
;* Modified by OpenTS contributors, 2026.
;* EA's GPLv3 Section 7 additional terms and supplemental warranty
;* disclaimers apply; see LICENSE.md.
;******************************************************************************

.386
.model flat, C

LOCALS	??

INCLUDE	vqaplay.i

.CODE

	GLOBAL C ASM_UnVQ1_4x4_Table:NEAR
	ASM_UnVQ1_4x4_Table PROC C USES ebx ecx edx esi edi

	ARG codebook:DWORD
	ARG pointers:DWORD
	ARG buffer:DWORD
	ARG blocksperrow:DWORD
	ARG numrows:DWORD
	ARG bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	unknown:DWORD
	LOCAL	entries:DWORD

;	mov	eax,[codebook]		;Adjust the codebook address so
;	sub	eax,4		; that the pointer offsets will
;	mov	[cb_offset],eax	; point directly at the codeword.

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

	shl	ebx,5
	add	ebx,[codebook]
	mov	eax,[ebx]
	mov	edx,[ebx+4]

	mov	[edi],eax
	mov	[edi+4],edx

	mov	eax,[ebx+8]
	mov	edx,[ebx+12]
	mov	[unknown],ebx
	mov	ebx,[bufwidth]
	mov	[edi+ebx],eax
	mov	[edi+ebx+4],edx

	mov	ebx,[unknown]
	mov	eax,[ebx+16]
	mov	edx,[ebx+20]
	mov	ebx,[bufwidth]
	shl	ebx,1
	mov	[edi+ebx],eax
	mov	[edi+ebx+4],edx

	mov	ebx,[unknown]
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
;	cmp	bx,SKIP_PTR		;Is this a skip block?
;	jne	??Draw_One_Color
;	add	edi,4		;Move to next dest block position
;	dec	ecx		;More blocks for this row?
;	jnz	short ??Not_finished_a_line
;	jmp	??Next_row

??Draw_One_Color:
	and	ebx,07FFFh
	shl	ebx,1
	mov	edx,[HicolorTable]
	mov	ax,[edx+ebx]
	mov	bx,ax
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
	jnz	??Not_finished_a_line ;jnz	short ??Not_finished_a_line

??Next_row:
	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??End_of_data:
	ret

	ASM_UnVQ1_4x4_Table ENDP

if 0

	GLOBAL C ASM_UnVQ1_4x2_Table:NEAR
	ASM_UnVQ1_4x2_Table PROC C USES ebx ecx edx esi edi

	ARG codebook:DWORD
	ARG pointers:DWORD
	ARG buffer:DWORD
	ARG blocksperrow:DWORD
	ARG numrows:DWORD
	ARG bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	unknown:DWORD
	LOCAL	entries:DWORD

;	mov	eax,[codebook]		;Adjust the codebook address so
;	sub	eax,4		; that the pointer offsets will
;	mov	[cb_offset],eax	; point directly at the codeword.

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

	shl	ebx,5
	add	ebx,[codebook]
	mov	eax,[ebx]
	mov	edx,[ebx+4]
	mov	[edi],eax
	mov	[edi+4],edx
	mov	eax,[ebx+16]
	mov	edx,[ebx+20]
	mov	ebx,[bufwidth]
	shl	ebx,1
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
;	cmp	bx,SKIP_PTR		;Is this a skip block?
;	jne	??Draw_One_Color
;	add	edi,4		;Move to next dest block position
;	dec	ecx		;More blocks for this row?
;	jnz	short ??Not_finished_a_line
;	jmp	??Next_row

??Draw_One_Color:
	and	ebx,07FFFh
	shl	ebx,1
	mov	edx,[HicolorTable]
	mov	ax,[edx+ebx]
	mov	bx,ax
	shl	eax,16
	mov	ax,bx

	mov	[edi],eax
	mov	[edi+4],eax

	mov	ebx,[bufwidth]
	add	ebx,[bufwidth]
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

	ASM_UnVQ1_4x2_Table ENDP
endif

	IF	VQABLOCK_4X2

	GLOBAL C UnVQ_4x2:NEAR
	UnVQ_4x2 PROC C USES ebx ecx edx esi edi

	ARG codebook:DWORD
	ARG pointers:DWORD
	ARG buffer:DWORD
	ARG blocksperrow:DWORD
	ARG numrows:DWORD
	ARG bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	entries:DWORD

;	mov	eax,[codebook]		;Adjust the codebook address so
;	sub	eax,4		; that the pointer offsets will
;	mov	[cb_offset],eax	; point directly at the codeword.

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
;	cmp	bx,SKIP_PTR		;Is this a skip block?
;	jne	??Draw_One_Color
;	add	edi,4		;Move to next dest block position
;	dec	ecx		;More blocks for this row?
;	jnz	short ??Not_finished_a_line
;	jmp	??Next_row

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

	GLOBAL C UnVQ_4x4:NEAR
	UnVQ_4x4 PROC C USES ebx ecx edx esi edi

	ARG codebook:DWORD
	ARG pointers:DWORD
	ARG buffer:DWORD
	ARG blocksperrow:DWORD
	ARG numrows:DWORD
	ARG bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	entries:DWORD

;	mov	eax,[codebook]		;Adjust the codebook address so
;	sub	eax,4		; that the pointer offsets will
;	mov	[cb_offset],eax	; point directly at the codeword.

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
;	cmp	bx,SKIP_PTR		;Is this a skip block?
;	jne	??Draw_One_Color
;	add	edi,4		;Move to next dest block position
;	dec	ecx		;More blocks for this row?
;	jnz	short ??Not_finished_a_line
;	jmp	??Next_row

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

	GLOBAL C UnVQ_4x4_HALF:NEAR
	UnVQ_4x4_HALF PROC C USES ebx ecx edx esi edi

	ARG codebook:DWORD
	ARG pointers:DWORD
	ARG buffer:DWORD
	ARG blocksperrow:DWORD
	ARG numrows:DWORD
	ARG bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	entries:DWORD

;	mov	eax,[codebook]		;Adjust the codebook address so
;	sub	eax,4		; that the pointer offsets will
;	mov	[cb_offset],eax	; point directly at the codeword.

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
;	cmp	bx,SKIP_PTR		;Is this a skip block?
;	jne	??Draw_One_Color
;	add	edi,4		;Move to next dest block position
;	dec	ecx		;More blocks for this row?
;	jnz	short ??Not_finished_a_line
;	jmp	??Next_row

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

if 0

	GLOBAL C UnVQ_4x2_HALF:NEAR
	UnVQ_4x2_HALF PROC C USES ebx ecx edx esi edi

	ARG codebook:DWORD
	ARG pointers:DWORD
	ARG buffer:DWORD
	ARG blocksperrow:DWORD
	ARG numrows:DWORD
	ARG bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	entries:DWORD

;	mov	eax,[codebook]		;Adjust the codebook address so
;	sub	eax,4		; that the pointer offsets will
;	mov	[cb_offset],eax	; point directly at the codeword.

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
;	cmp	bx,SKIP_PTR		;Is this a skip block?
;	jne	??Draw_One_Color
;	add	edi,4		;Move to next dest block position
;	dec	ecx		;More blocks for this row?
;	jnz	short ??Not_finished_a_line
;	jmp	??Next_row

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
endif

	GLOBAL C UnVQ1_C1_4x4:NEAR
	UnVQ1_C1_4x4 PROC C USES ebx ecx edx esi edi

	ARG codebook:DWORD
	ARG pointers:DWORD
	ARG buffer:DWORD
	ARG blocksperrow:DWORD
	ARG numrows:DWORD
	ARG bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	unknown:DWORD
	LOCAL	entries:DWORD

;	mov	eax,[codebook]		;Adjust the codebook address so
;	sub	eax,4		; that the pointer offsets will
;	mov	[cb_offset],eax	; point directly at the codeword.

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
	mov	[unknown],ebx
	mov	ebx,[bufwidth]
	mov	[edi+ebx],eax
	mov	[edi+ebx+4],edx

	mov	ebx,[unknown]
	mov	eax,[ebx+16]
	mov	edx,[ebx+20]
	mov	ebx,[bufwidth]
	shl	ebx,1
	mov	[edi+ebx],eax
	mov	[edi+ebx+4],edx
	mov	ebx,[unknown]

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
;	cmp	bx,SKIP_PTR		;Is this a skip block?
;	jne	??Draw_One_Color
;	add	edi,4		;Move to next dest block position
;	dec	ecx		;More blocks for this row?
;	jnz	short ??Not_finished_a_line
;	jmp	??Next_row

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
	jnz	??Not_finished_a_line; jnz	short ??Not_finished_a_line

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

if 0

	GLOBAL C UnVQ1_C1_4x2:NEAR
	UnVQ1_C1_4x2 PROC C USES ebx ecx edx esi edi

	ARG codebook:DWORD
	ARG pointers:DWORD
	ARG buffer:DWORD
	ARG blocksperrow:DWORD
	ARG numrows:DWORD
	ARG bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	unknown:DWORD
	LOCAL	entries:DWORD

;	mov	eax,[codebook]		;Adjust the codebook address so
;	sub	eax,4		; that the pointer offsets will
;	mov	[cb_offset],eax	; point directly at the codeword.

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
;	cmp	bx,SKIP_PTR		;Is this a skip block?
;	jne	??Draw_One_Color
;	add	edi,4		;Move to next dest block position
;	dec	ecx		;More blocks for this row?
;	jnz	short ??Not_finished_a_line
;	jmp	??Next_row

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
endif

	GLOBAL C UnVQ_4x8:NEAR
	UnVQ_4x8 PROC C USES ebx ecx edx esi edi

	ARG codebook:DWORD
	ARG pointers:DWORD
	ARG buffer:DWORD
	ARG blocksperrow:DWORD
	ARG numrows:DWORD
	ARG bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	entries:DWORD

;	mov	eax,[codebook]		;Adjust the codebook address so
;	sub	eax,4		; that the pointer offsets will
;	mov	[cb_offset],eax	; point directly at the codeword.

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
;	cmp	bx,SKIP_PTR		;Is this a skip block?
;	jne	??Draw_One_Color
;	add	edi,4		;Move to next dest block position
;	dec	ecx		;More blocks for this row?
;	jnz	short ??Not_finished_a_line
;	jmp	??Next_row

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
	jnz	??Not_finished_a_line ;jnz	short ??Not_finished_a_line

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

	GLOBAL C UnVQ_8x4:NEAR
	UnVQ_8x4 PROC C USES ebx ecx edx esi edi

	ARG codebook:DWORD
	ARG pointers:DWORD
	ARG buffer:DWORD
	ARG blocksperrow:DWORD
	ARG numrows:DWORD
	ARG bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	entries:DWORD

;	mov	eax,[codebook]		;Adjust the codebook address so
;	sub	eax,4		; that the pointer offsets will
;	mov	[cb_offset],eax	; point directly at the codeword.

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
;	cmp	bx,SKIP_PTR		;Is this a skip block?
;	jne	??Draw_One_Color
;	add	edi,4		;Move to next dest block position
;	dec	ecx		;More blocks for this row?
;	jnz	short ??Not_finished_a_line
;	jmp	??Next_row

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
	jnz	??Not_finished_a_line ;jnz	short ??Not_finished_a_line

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
