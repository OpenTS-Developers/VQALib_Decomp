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

IFDEF ??version
	LOCALS	??	; TASM only.
ENDIF

; Dune 2000 1.02 and 1.03 lack the old decoder and save the segment registers.
IFDEF DUNE_PATCH
OLDER_LCW	EQU	DUNE_PATCH LE 103
ELSE
OLDER_LCW	EQU	0
ENDIF

IFE	OLDER_LCW
; D2K: 0x004B0220
; TS: 0x006B4520
; RA2: 0x00781320
; YR: 0x007C8110
OLD_VQA_LCW_Uncompress proc C USES ebx ecx edx esi edi source:DWORD, dest:DWORD, _length:DWORD

	LOCAL a1stdest:DWORD
	LOCAL maxlen:DWORD
	LOCAL lastbyte:DWORD
	LOCAL lastcom:DWORD
	LOCAL lastcom1:DWORD

	mov	esi,[source]
	mov	edi,[dest]
	mov	edx,[_length]

	mov	[a1stdest],edi
	add	edx,edi
	mov	[lastbyte],edx
	cld
	mov	ebx,esi

??loop:
	mov	eax,[lastbyte]
	sub	eax,edi
	jz	short ??out

	mov	[maxlen],eax
	mov	esi,ebx

	lodsb
	or	al,al
	js	short ??notshort

	mov	ah,al
	and	ah,0Fh
	sub	ecx,ecx
	mov	ch,al
	shr	ch,4
	mov	cl,ch
	xor	ch,ch
	add	ecx,3

	cmp	ecx,[maxlen]
	jbe	short ??rsok

	mov	ecx,[maxlen]

??rsok:
	lodsb
	mov	ebx,esi
	mov	esi,edi
	sub	esi,eax

	rep	movsb

	jmp	??loop

??notshort:
	test	al,40h
	jne	short ??notlength

	cmp	al,80h
	je	short ??out

	mov	cl,al
	and	ecx,3Fh

	cmp	ecx,[maxlen]
	jbe	short ??lenok

	mov	ecx,[maxlen]

??lenok:
	rep movsb

	mov	ebx,esi
	jmp	??loop

??out:
      	mov	eax,edi
	sub	eax,[a1stdest]
	jmp	short ??exit

??notlength:
	mov	cl,al
	and	ecx,3Fh
	add	ecx,3

	cmp	al,0FEh
	jne	short ??notrunlength

	sub	eax,eax
	lodsw
	mov	ecx,eax
	sub	eax,eax
	lodsb
	mov	ebx,esi

	cmp	ecx,[maxlen]
	jbe	short ??runlenok

	mov	ecx,[maxlen]

??runlenok:
	rep	stosb
	jmp	??loop

??notrunlength:
	cmp	al,0FFh
	jne	short ??notlong

	sub	eax,eax
	lodsw
	mov	ecx,eax

??notlong:
	lodsw
	mov	ebx,esi
	add	eax,[a1stdest]
	mov	esi,eax
	cmp	ecx,[maxlen]
	jbe	short ??runok

	mov	ecx,[maxlen]

??runok:
	rep	movsb
	jmp	??loop

??exit:
	mov	eax,edi
	mov	ebx,[dest]
	sub	eax,ebx

	ret

OLD_VQA_LCW_Uncompress endp

ENDIF

	PUBLIC	VQA_LCW_Uncompress

; D2K: 0x004B02EB
; TS: 0x006B45EB
; RA2: 0x007813EB
; YR: 0x007C81DB
IF	OLDER_LCW
VQA_LCW_Uncompress proc C USES ebx ecx edx es edi ds esi, source:DWORD, dest:DWORD, _length:DWORD
ELSE
VQA_LCW_Uncompress proc C USES ebx ecx edx edi esi, source:DWORD, dest:DWORD, _length:DWORD
ENDIF

	LOCAL a1stdest:DWORD
	LOCAL maxlen:DWORD
	LOCAL lastbyte:DWORD
	LOCAL lastcom:DWORD
	LOCAL lastcom1:DWORD

	mov	edi,[dest]
	mov	esi,[source]
	mov	edx,[_length]

	mov	al,[esi]
	or	al,al
	jz ??rel

	mov	[a1stdest],edi
	add	edx,edi
	mov	[lastbyte],edx
	cld
	mov	ebx,esi

??loop:
	mov	eax,[lastbyte]
	sub	eax,edi
	jz	short ??out

	js	short ??noop

	mov	[maxlen],eax
	mov	esi,ebx
	sub	eax,eax
	lodsb
	or	al,al
	js	short ??notshort

	mov	ah,al
	and	ah,0Fh
	sub	ecx,ecx
	mov	cl,al
	shr	cl,4
	add	ecx,3

	cmp	ecx,[maxlen]
	jbe	short ??rsok

	mov	ecx,[maxlen]

??rsok:
	lodsb
	mov	ebx,esi
	mov	esi,edi
	sub	esi,eax

	rep	movsb

	jmp	??loop

??notshort:
	test	al,40h
	jne	short ??notlength

	cmp	al,80h
	je	short ??out

	mov	cl,al
	and	ecx,3Fh

	cmp	ecx,[maxlen]
	jbe	short ??lenok

	mov	ecx,[maxlen]

??lenok:
	rep movsb

	mov	ebx,esi
	jmp	??loop

??noop:
	nop

??out:
      	mov	eax,edi
	sub	eax,[a1stdest]
	jmp	short ??end

??notlength:
	mov	cl,al
	and	ecx,3Fh
	add	ecx,3

	cmp	al,0FEh
	jne	short ??notrunlength

	sub	eax,eax
	lodsw
	mov	ecx,eax
	sub	eax,eax
	lodsb
	mov	ebx,esi

	cmp	ecx,[maxlen]
	jbe	short ??runlenok

	mov	ecx,[maxlen]

??runlenok:
	rep	stosb
	jmp	??loop

??notrunlength:
	cmp	al,0FFh
	jne	short ??notlong

	sub	eax,eax
	lodsw
	mov	ecx,eax

??notlong:
	lodsw
	mov	ebx,esi
	add	eax,[a1stdest]
	mov	esi,eax
	cmp	ecx,[maxlen]
	jbe	short ??runok

	mov	ecx,[maxlen]

??runok:
	rep	movsb
	jmp	??loop

??end:
	mov	eax,edi
	mov	ebx,[dest]
	sub	eax,ebx
	jmp ??exit

??rel:
	lodsb
	mov	[a1stdest],edi
	add	edx,edi
	mov	[lastbyte],edx
	cld
	mov	ebx,esi

??rel_loop:
	mov	eax,[lastbyte]
	sub	eax,edi
	jz	short ??rel_out

	mov	[maxlen],eax
	mov	esi,ebx
	sub	eax,eax
	lodsb
	or	al,al
	js	short ??rel_notshort

	mov	ah,al
	and	ah,0Fh
	sub	ecx,ecx
	mov	cl,al
	shr	cl,4
	add	ecx,3

	cmp	ecx,[maxlen]
	jbe	short ??rel_rsok

	mov	ecx,[maxlen]

??rel_rsok:
	lodsb
	mov	ebx,esi
	mov	esi,edi
	sub	esi,eax

	rep	movsb

	jmp	??rel_loop

??rel_notshort:
	test	al,40h
	jne	short ??rel_notlength

	cmp	al,80h
	je	short ??rel_out

	mov	cl,al
	and	ecx,3Fh

	cmp	ecx,[maxlen]
	jbe	short ??rel_lenok

	mov	ecx,[maxlen]

??rel_lenok:
	rep movsb

	mov	ebx,esi
	jmp	??rel_loop

??rel_out:
      	mov	eax,edi
	sub	eax,[a1stdest]
	jmp	short ??end

??rel_notlength:
	mov	cl,al
	and	ecx,3Fh
	add	ecx,3

	cmp	al,0FEh
	jne	short ??rel_notrunlength

	sub	eax,eax
	lodsw
	mov	ecx,eax
	sub	eax,eax
	lodsb
	mov	ebx,esi

	cmp	ecx,[maxlen]
	jbe	short ??rel_runlenok

	mov	ecx,[maxlen]

??rel_runlenok:
	rep	stosb
	jmp	??rel_loop

??rel_notrunlength:
	cmp	al,0FFh
	jne	short ??rel_notlong

	sub	eax,eax
	lodsw
	mov	ecx,eax

??rel_notlong:
	lodsw
	mov	ebx,esi
	mov	esi,edi
	sub	esi,eax
	cmp	ecx,[maxlen]
	jbe	short ??rel_runok

	mov	ecx,[maxlen]

??rel_runok:
	rep	movsb
	jmp	??rel_loop

	jmp	??end

??exit:
	ret

VQA_LCW_Uncompress endp

	END
