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

dwDiffTable equ VQA_dwDiffTable
wIndexTable equ VQA_wIndexTable
bNybbleTableLow equ VQA_bNybbleTableLow
bNybbleTableHigh equ VQA_bNybbleTableHigh

DPMI_INTR		equ	31h
IF_LOCKED_PM_CODE	equ	1h
IF_LOCKED_PM_DATA	equ	2h

	sCompInfo STRUC
dwPredicted		DD	?
wIndex			DW	?

dwPredicted2		DD	?
wIndex2			DW	?
	sCompInfo ENDS

	.DATA

INCLUDE		difftb.inc
INCLUDE		indextb.inc
INCLUDE		nybbtb.inc

	.CODE

	PUBLIC	VQA_sosCODECInitStream
	; D2K: 0x004AF650
	; TS: 0x006B3760
	; RA2: 0x00780560
	; YR: 0x007C7350
	VQA_sosCODECInitStream PROC NEAR \
	\
	sSOSInfo:DWORD

	assume eax:ptr sCompInfo

	mov	eax,[sSOSInfo]
	mov	[[eax].wIndex],0
	mov	[[eax].dwPredicted],0
	mov	[[eax].wIndex2],0
	mov	[[eax].dwPredicted2],0
	ret

	VQA_sosCODECInitStream ENDP

	PUBLIC	VQA_sosCODECDecompressData
	; D2K: 0x004AF671
	; TS: 0x006B3781
	; RA2: 0x00780581
	; YR: 0x007C7371
	VQA_sosCODECDecompressData PROC NEAR \
	\
	lpSource:DWORD, \
	lpDest:DWORD, \
	wBitSize:WORD, \
	wChannels:WORD, \
	wBytes:DWORD, \
	sSOSInfo:DWORD

	assume ebx:ptr sCompInfo

	push	esi
	push	edi
	push	ebx
	push	ecx
	push	edx

	mov	ebx,[sSOSInfo]
	mov	cx,[wBitSize]
	mov	dx,[wChannels]
	cmp	cx,8
	jne	??do16Bits

??do8Bits:
	cmp	dx,2
	jne	??not8Stereo
	jmp	??byeBye

??not8Stereo:
	cmp	dx,1
	jne	??byeBye
	jmp	??byeBye

??do16Bits:
	cmp	cx,16
	jne	??byeBye

	cmp	dx,2
	jne	??not16Stereo
	jmp	??decomp16Stereo

??not16Stereo:
	cmp	dx,1
	jne	??byeBye

	push	ebp
??decomp16Mono:
	push	ebx
	xor	edx,edx
	mov	eax,[[ebx].dwPredicted]
	mov	dx,[[ebx].wIndex]
	mov	esi,[lpSource]
	mov	edi,[lpDest]

	mov	ebp,[wBytes]
	cmp	ebp,16
	jl	??fixAlign16Mono0
	mov	ebx,esi
	and	ebx,03h
	jnz	??fixalign16Mono
??fixAlign16Mono0:
	push	ebp
	shr	ebp,4
	xor	ebx,ebx
	or	ebp,ebp
	jmp	??start16Mono
??fixalign16Mono:
	jmp	[DWORD PTR dwMono16AlignJmpTable+ebx*4]

	align	4
??fixAlign16Mono1:
	sub	ebp,12
	push	ebp
	shr	ebp,4
	xor	ebx,ebx
	inc	ebp
	jmp	??finish16Mono6
	align	4
??fixAlign16Mono2:
	sub	ebp,8
	push	ebp
	shr	ebp,4
	xor	ebx,ebx
	inc	ebp
	jmp	??finish16Mono4
	align	4
??fixAlign16Mono3:
	sub	ebp,4
	push	ebp
	shr	ebp,4
	xor	ebx,ebx
	inc	ebp
	jmp	??finish16Mono2
	align	4
??loop16Mono:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix1Smp16MonoO
	cmp	eax,0FFFF8000h
	jl	??fix1Smp16MonoU
??fixed1Smp16Mono:
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	mov	[edi],ax
??finish7Smp16Mono:
	mov	bl,ch
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix2Smp16MonoO
	cmp	eax,0FFFF8000h
	jl	??fix2Smp16MonoU
??fixed2Smp16Mono:
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	mov	[edi+02h],ax
	shr	ecx,16
??finish6Smp16Mono:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix3Smp16MonoO
	cmp	eax,0FFFF8000h
	jl	??fix3Smp16MonoU
??fixed3Smp16Mono:
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	mov	[edi+04h],ax
??finish5Smp16Mono:
	mov	bl,cl
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix4Smp16MonoO
	cmp	eax,0FFFF8000h
	jl	??fix4Smp16MonoU
??fixed4Smp16Mono:
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	mov	[edi+06h],ax
??finish4Smp16Mono:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix5Smp16MonoO
	cmp	eax,0FFFF8000h
	jl	??fix5Smp16MonoU
??fixed5Smp16Mono:
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	mov	[edi+08h],ax
??finish3Smp16Mono:
	mov	bl,ch
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix6Smp16MonoO
	cmp	eax,0FFFF8000h
	jl	??fix6Smp16MonoU
??fixed6Smp16Mono:
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	mov	[edi+0Ah],ax
??finish2Smp16Mono:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix7Smp16MonoO
	cmp	eax,0FFFF8000h
	jl	??fix7Smp16MonoU
??fixed7Smp16Mono:
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	mov	[edi+0Ch],ax
??finish1Smp16Mono:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix8Smp16MonoO
	cmp	eax,0FFFF8000h
	jl	??fix8Smp16MonoU
??fixed8Smp16Mono:
	mov	[edi+0Eh],ax
	add	esi,04h
	add	edi,10h
	dec	ebp
??start16Mono:
	jng	??cleanup16Mono
	mov	ecx,[esi]
	mov	bl,cl
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	jmp	??loop16Mono

??cleanup16Mono:
	jnz	??done16Mono
	pop	ecx
	shr	ecx,1
	and	ecx,07h
	jmp	[DWORD PTR dwMono16JmpTable+ecx*4]
??done16Mono:
	pop	ebx
	pop	ebp
	mov	[[ebx].dwPredicted],eax
	mov	[[ebx].wIndex],dx
	mov	eax,[wBytes]
??byeBye:
	pop	edx
	pop	ecx
	pop	ebx
	pop	edi
	pop	esi
	ret
	align	4
??fix1Smp16MonoO:
	mov	eax,00007FFFh
	jmp	??fixed1Smp16Mono

	align	4
??fix1Smp16MonoU:
	mov	eax,0FFFF8000h
	jmp	??fixed1Smp16Mono

	align	4
??fix2Smp16MonoO:
	mov	eax,00007FFFh
	jmp	??fixed2Smp16Mono

	align	4
??fix2Smp16MonoU:
	mov	eax,0FFFF8000h
	jmp	??fixed2Smp16Mono

	align	4
??fix3Smp16MonoO:
	mov	eax,00007FFFh
	jmp	??fixed3Smp16Mono

	align	4
??fix3Smp16MonoU:
	mov	eax,0FFFF8000h
	jmp	??fixed3Smp16Mono

	align	4
??fix4Smp16MonoO:
	mov	eax,00007FFFh
	jmp	??fixed4Smp16Mono

	align	4
??fix4Smp16MonoU:
	mov	eax,0FFFF8000h
	jmp	??fixed4Smp16Mono

	align	4
??fix5Smp16MonoO:
	mov	eax,00007FFFh
	jmp	??fixed5Smp16Mono

	align	4
??fix5Smp16MonoU:
	mov	eax,0FFFF8000h
	jmp	??fixed5Smp16Mono

	align	4
??fix6Smp16MonoO:
	mov	eax,00007FFFh
	jmp	??fixed6Smp16Mono

	align	4
??fix6Smp16MonoU:
	mov	eax,0FFFF8000h
	jmp	??fixed6Smp16Mono

	align	4
??fix7Smp16MonoO:
	mov	eax,00007FFFh
	jmp	??fixed7Smp16Mono

	align	4
??fix7Smp16MonoU:
	mov	eax,0FFFF8000h
	jmp	??fixed7Smp16Mono

	align	4
??fix8Smp16MonoO:
	mov	eax,00007FFFh
	jmp	??fixed8Smp16Mono

	align	4
??fix8Smp16MonoU:
	mov	eax,0FFFF8000h
	jmp	??fixed8Smp16Mono
	align	4
??finish16Mono1:
	xor	ecx,ecx
	mov	ch,[esi]
	shl	ch,4
	mov	bl,ch
	sub	edi,0Eh
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	jmp	??finish1Smp16Mono

	align	4
??finish16Mono2:
	xor	ecx,ecx
	mov	ch,[esi]
	mov	bl,ch
	sub	edi,0Ch
	sub	esi,3
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	jmp	??finish2Smp16Mono

	align	4
??finish16Mono3:
	xor	ecx,ecx
	mov	cx,[esi]
	shl	cx,4
	mov	bl,cl
	sub	edi,0Ah
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	jmp	??finish3Smp16Mono

	align	4
??finish16Mono4:
	xor	ecx,ecx
	mov	cx,[esi]
	mov	bl,cl
	sub	edi,08h
	sub	esi,2
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	jmp	??finish4Smp16Mono

	align	4
??finish16Mono5:
	xor	ecx,ecx
	mov	cl,[esi+2]
	shl	ecx,16
	mov	cx,[esi]
	mov	bl,cl
	shr	ecx,4
	shl	bl,4
	sub	edi,06h
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	jmp	??finish5Smp16Mono

	align	4
??finish16Mono6:
	xor	ecx,ecx
	mov	cl,[esi+2]
	shl	ecx,16
	mov	cx,[esi]
	mov	bl,cl
	shr	ecx,8
	sub	esi,1
	sub	edi,04h
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	jmp	??finish6Smp16Mono

	align	4
??finish16Mono7:
	xor	ecx,ecx
	mov	ecx,[esi]
	shl	ecx,4
	mov	bl,cl
	sub	edi,02h
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	jmp	??finish7Smp16Mono
			align 4

dwMono16JmpTable	DD	??done16Mono
			DD	??finish16Mono1
			DD	??finish16Mono2
			DD	??finish16Mono3
			DD	??finish16Mono4
			DD	??finish16Mono5
			DD	??finish16Mono6
			DD	??finish16Mono7

			align 4
dwMono16AlignJmpTable	DD	??fixAlign16Mono0
			DD	??fixAlign16Mono1
			DD	??fixAlign16Mono2
			DD	??fixAlign16Mono3

??decomp16Stereo:

??decomp16StereoLeft:
	push	ebp
??decomp16Left:
	push	ebx
	xor	edx,edx
	mov	eax,[[ebx].dwPredicted]
	mov	dx,[[ebx].wIndex]
	mov	esi,[lpSource]
	mov	edi,[lpDest]

	mov	ebp,[wBytes]
	shr	ebp,1
	cmp	ebp,16
	jl	??fixAlign16Left0
	mov	ebx,esi
	and	ebx,03h
	jnz	??fixalign16Left
??fixAlign16Left0:
	push	ebp
	shr	ebp,4
	xor	ebx,ebx
	or	ebp,ebp
	jmp	??start16Left
??fixalign16Left:
	jmp	[DWORD PTR dwLeft16AlignJmpTable+ebx*4]

	align	4
??fixAlign16Left1:
	sub	ebp,12
	push	ebp
	shr	ebp,4
	xor	ebx,ebx
	inc	ebp
	jmp	??finish16Left6
	align	4
??fixAlign16Left2:
	sub	ebp,8
	push	ebp
	shr	ebp,4
	xor	ebx,ebx
	inc	ebp
	jmp	??finish16Left4
	align	4
??fixAlign16Left3:
	sub	ebp,4
	push	ebp
	shr	ebp,4
	xor	ebx,ebx
	inc	ebp
	jmp	??finish16Left2
	align	4
??loop16Left:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix1Smp16LeftO
	cmp	eax,0FFFF8000h
	jl	??fix1Smp16LeftU
??fixed1Smp16Left:
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	mov	[edi],ax
??finish7Smp16Left:
	mov	bl,ch
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix2Smp16LeftO
	cmp	eax,0FFFF8000h
	jl	??fix2Smp16LeftU
??fixed2Smp16Left:
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	mov	[edi+2*02h],ax
	shr	ecx,16
??finish6Smp16Left:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix3Smp16LeftO
	cmp	eax,0FFFF8000h
	jl	??fix3Smp16LeftU
??fixed3Smp16Left:
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	mov	[edi+2*04h],ax
??finish5Smp16Left:
	mov	bl,cl
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix4Smp16LeftO
	cmp	eax,0FFFF8000h
	jl	??fix4Smp16LeftU
??fixed4Smp16Left:
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	mov	[edi+2*06h],ax
??finish4Smp16Left:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix5Smp16LeftO
	cmp	eax,0FFFF8000h
	jl	??fix5Smp16LeftU
??fixed5Smp16Left:
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	mov	[edi+2*08h],ax
??finish3Smp16Left:
	mov	bl,ch
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix6Smp16LeftO
	cmp	eax,0FFFF8000h
	jl	??fix6Smp16LeftU
??fixed6Smp16Left:
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	mov	[edi+2*0Ah],ax
??finish2Smp16Left:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix7Smp16LeftO
	cmp	eax,0FFFF8000h
	jl	??fix7Smp16LeftU
??fixed7Smp16Left:
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	mov	[edi+2*0Ch],ax
??finish1Smp16Left:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix8Smp16LeftO
	cmp	eax,0FFFF8000h
	jl	??fix8Smp16LeftU
??fixed8Smp16Left:
	mov	[edi+2*0Eh],ax
	add	esi,04h
	add	edi,2*10h
	dec	ebp
??start16Left:
	jng	??cleanup16Left
	mov	ecx,[esi]
	mov	bl,cl
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	jmp	??loop16Left

??cleanup16Left:
	jnz	??done16Left
	pop	ecx
	shr	ecx,1
	and	ecx,07h
	jmp	[DWORD PTR dwLeft16JmpTable+ecx*4]
??done16Left:
	pop	ebx
	pop	ebp
	mov	[[ebx].dwPredicted],eax
	mov	[[ebx].wIndex],dx
;	mov	eax,[wBytes]
	jmp ??decomp16StereoRight
	align	4
??fix1Smp16LeftO:
	mov	eax,00007FFFh
	jmp	??fixed1Smp16Left

	align	4
??fix1Smp16LeftU:
	mov	eax,0FFFF8000h
	jmp	??fixed1Smp16Left

	align	4
??fix2Smp16LeftO:
	mov	eax,00007FFFh
	jmp	??fixed2Smp16Left

	align	4
??fix2Smp16LeftU:
	mov	eax,0FFFF8000h
	jmp	??fixed2Smp16Left

	align	4
??fix3Smp16LeftO:
	mov	eax,00007FFFh
	jmp	??fixed3Smp16Left

	align	4
??fix3Smp16LeftU:
	mov	eax,0FFFF8000h
	jmp	??fixed3Smp16Left

	align	4
??fix4Smp16LeftO:
	mov	eax,00007FFFh
	jmp	??fixed4Smp16Left

	align	4
??fix4Smp16LeftU:
	mov	eax,0FFFF8000h
	jmp	??fixed4Smp16Left

	align	4
??fix5Smp16LeftO:
	mov	eax,00007FFFh
	jmp	??fixed5Smp16Left

	align	4
??fix5Smp16LeftU:
	mov	eax,0FFFF8000h
	jmp	??fixed5Smp16Left

	align	4
??fix6Smp16LeftO:
	mov	eax,00007FFFh
	jmp	??fixed6Smp16Left

	align	4
??fix6Smp16LeftU:
	mov	eax,0FFFF8000h
	jmp	??fixed6Smp16Left

	align	4
??fix7Smp16LeftO:
	mov	eax,00007FFFh
	jmp	??fixed7Smp16Left

	align	4
??fix7Smp16LeftU:
	mov	eax,0FFFF8000h
	jmp	??fixed7Smp16Left

	align	4
??fix8Smp16LeftO:
	mov	eax,00007FFFh
	jmp	??fixed8Smp16Left

	align	4
??fix8Smp16LeftU:
	mov	eax,0FFFF8000h
	jmp	??fixed8Smp16Left
	align	4
??finish16Left1:
	xor	ecx,ecx
	mov	ch,[esi]
	shl	ch,4
	mov	bl,ch
	sub	edi,2*0Eh
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	jmp	??finish1Smp16Left

	align	4
??finish16Left2:
	xor	ecx,ecx
	mov	ch,[esi]
	mov	bl,ch
	sub	edi,2*0Ch
	sub	esi,3
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	jmp	??finish2Smp16Left

	align	4
??finish16Left3:
	xor	ecx,ecx
	mov	cx,[esi]
	shl	cx,4
	mov	bl,cl
	sub	edi,2*0Ah
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	jmp	??finish3Smp16Left

	align	4
??finish16Left4:
	xor	ecx,ecx
	mov	cx,[esi]
	mov	bl,cl
	sub	edi,2*08h
	sub	esi,2
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	jmp	??finish4Smp16Left

	align	4
??finish16Left5:
	xor	ecx,ecx
	mov	cl,[esi+2]
	shl	ecx,16
	mov	cx,[esi]
	mov	bl,cl
	shr	ecx,4
	shl	bl,4
	sub	edi,2*06h
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	jmp	??finish5Smp16Left

	align	4
??finish16Left6:
	xor	ecx,ecx
	mov	cl,[esi+2]
	shl	ecx,16
	mov	cx,[esi]
	mov	bl,cl
	shr	ecx,8
	sub	esi,1
	sub	edi,2*04h
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	jmp	??finish6Smp16Left

	align	4
??finish16Left7:
	xor	ecx,ecx
	mov	ecx,[esi]
	shl	ecx,4
	mov	bl,cl
	sub	edi,2*02h
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	jmp	??finish7Smp16Left
			align 4

dwLeft16JmpTable	DD	??done16Left
			DD	??finish16Left1
			DD	??finish16Left2
			DD	??finish16Left3
			DD	??finish16Left4
			DD	??finish16Left5
			DD	??finish16Left6
			DD	??finish16Left7

			align 4
dwLeft16AlignJmpTable	DD	??fixAlign16Left0
			DD	??fixAlign16Left1
			DD	??fixAlign16Left2
			DD	??fixAlign16Left3

??decomp16StereoRight:
	push	ebp
??decomp16Right:
	push	ebx
	mov	esi,[lpSource]
	mov	edi,[lpDest]

	add	edi,2
	mov	edx,[wBytes]
	shr	edx,3
	add	esi,edx

	xor	edx,edx
	mov	eax,[[ebx].dwPredicted2]
	mov	dx,[[ebx].wIndex2]

	mov	ebp,[wBytes]
	shr	ebp,1
	cmp	ebp,16
	jl	??fixAlign16Right0
	mov	ebx,esi
	and	ebx,03h
	jnz	??fixalign16Right
??fixAlign16Right0:
	push	ebp
	shr	ebp,4
	xor	ebx,ebx
	or	ebp,ebp
	jmp	??start16Right
??fixalign16Right:
	jmp	[DWORD PTR dwRight16AlignJmpTable+ebx*4]

	align	4
??fixAlign16Right1:
	sub	ebp,12
	push	ebp
	shr	ebp,4
	xor	ebx,ebx
	inc	ebp
	jmp	??finish16Right6
	align	4
??fixAlign16Right2:
	sub	ebp,8
	push	ebp
	shr	ebp,4
	xor	ebx,ebx
	inc	ebp
	jmp	??finish16Right4
	align	4
??fixAlign16Right3:
	sub	ebp,4
	push	ebp
	shr	ebp,4
	xor	ebx,ebx
	inc	ebp
	jmp	??finish16Right2
	align	4
??loop16Right:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix1Smp16RightO
	cmp	eax,0FFFF8000h
	jl	??fix1Smp16RightU
??fixed1Smp16Right:
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	mov	[edi],ax
??finish7Smp16Right:
	mov	bl,ch
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix2Smp16RightO
	cmp	eax,0FFFF8000h
	jl	??fix2Smp16RightU
??fixed2Smp16Right:
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	mov	[edi+2*02h],ax
	shr	ecx,16
??finish6Smp16Right:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix3Smp16RightO
	cmp	eax,0FFFF8000h
	jl	??fix3Smp16RightU
??fixed3Smp16Right:
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	mov	[edi+2*04h],ax
??finish5Smp16Right:
	mov	bl,cl
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix4Smp16RightO
	cmp	eax,0FFFF8000h
	jl	??fix4Smp16RightU
??fixed4Smp16Right:
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	mov	[edi+2*06h],ax
??finish4Smp16Right:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix5Smp16RightO
	cmp	eax,0FFFF8000h
	jl	??fix5Smp16RightU
??fixed5Smp16Right:
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	mov	[edi+2*08h],ax
??finish3Smp16Right:
	mov	bl,ch
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix6Smp16RightO
	cmp	eax,0FFFF8000h
	jl	??fix6Smp16RightU
??fixed6Smp16Right:
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	mov	[edi+2*0Ah],ax
??finish2Smp16Right:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix7Smp16RightO
	cmp	eax,0FFFF8000h
	jl	??fix7Smp16RightU
??fixed7Smp16Right:
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	mov	[edi+2*0Ch],ax
??finish1Smp16Right:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix8Smp16RightO
	cmp	eax,0FFFF8000h
	jl	??fix8Smp16RightU
??fixed8Smp16Right:
	mov	[edi+2*0Eh],ax
	add	esi,04h
	add	edi,2*10h
	dec	ebp
??start16Right:
	jng	??cleanup16Right
	mov	ecx,[esi]
	mov	bl,cl
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	jmp	??loop16Right

??cleanup16Right:
	jnz	??done16Right
	pop	ecx
	shr	ecx,1
	and	ecx,07h
	jmp	[DWORD PTR dwRight16JmpTable+ecx*4]
??done16Right:
	pop	ebx
	pop	ebp
	mov	[[ebx].dwPredicted2],eax
	mov	[[ebx].wIndex2],dx
	mov	eax,[wBytes]
	jmp	??byeBye
	align	4
??fix1Smp16RightO:
	mov	eax,00007FFFh
	jmp	??fixed1Smp16Right

	align	4
??fix1Smp16RightU:
	mov	eax,0FFFF8000h
	jmp	??fixed1Smp16Right

	align	4
??fix2Smp16RightO:
	mov	eax,00007FFFh
	jmp	??fixed2Smp16Right

	align	4
??fix2Smp16RightU:
	mov	eax,0FFFF8000h
	jmp	??fixed2Smp16Right

	align	4
??fix3Smp16RightO:
	mov	eax,00007FFFh
	jmp	??fixed3Smp16Right

	align	4
??fix3Smp16RightU:
	mov	eax,0FFFF8000h
	jmp	??fixed3Smp16Right

	align	4
??fix4Smp16RightO:
	mov	eax,00007FFFh
	jmp	??fixed4Smp16Right

	align	4
??fix4Smp16RightU:
	mov	eax,0FFFF8000h
	jmp	??fixed4Smp16Right

	align	4
??fix5Smp16RightO:
	mov	eax,00007FFFh
	jmp	??fixed5Smp16Right

	align	4
??fix5Smp16RightU:
	mov	eax,0FFFF8000h
	jmp	??fixed5Smp16Right

	align	4
??fix6Smp16RightO:
	mov	eax,00007FFFh
	jmp	??fixed6Smp16Right

	align	4
??fix6Smp16RightU:
	mov	eax,0FFFF8000h
	jmp	??fixed6Smp16Right

	align	4
??fix7Smp16RightO:
	mov	eax,00007FFFh
	jmp	??fixed7Smp16Right

	align	4
??fix7Smp16RightU:
	mov	eax,0FFFF8000h
	jmp	??fixed7Smp16Right

	align	4
??fix8Smp16RightO:
	mov	eax,00007FFFh
	jmp	??fixed8Smp16Right

	align	4
??fix8Smp16RightU:
	mov	eax,0FFFF8000h
	jmp	??fixed8Smp16Right
	align	4
??finish16Right1:
	xor	ecx,ecx
	mov	ch,[esi]
	shl	ch,4
	mov	bl,ch
	sub	edi,2*0Eh
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	jmp	??finish1Smp16Right

	align	4
??finish16Right2:
	xor	ecx,ecx
	mov	ch,[esi]
	mov	bl,ch
	sub	edi,2*0Ch
	sub	esi,3
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	jmp	??finish2Smp16Right

	align	4
??finish16Right3:
	xor	ecx,ecx
	mov	cx,[esi]
	shl	cx,4
	mov	bl,cl
	sub	edi,2*0Ah
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	jmp	??finish3Smp16Right

	align	4
??finish16Right4:
	xor	ecx,ecx
	mov	cx,[esi]
	mov	bl,cl
	sub	edi,2*08h
	sub	esi,2
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	jmp	??finish4Smp16Right

	align	4
??finish16Right5:
	xor	ecx,ecx
	mov	cl,[esi+2]
	shl	ecx,16
	mov	cx,[esi]
	mov	bl,cl
	shr	ecx,4
	shl	bl,4
	sub	edi,2*06h
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	jmp	??finish5Smp16Right

	align	4
??finish16Right6:
	xor	ecx,ecx
	mov	cl,[esi+2]
	shl	ecx,16
	mov	cx,[esi]
	mov	bl,cl
	shr	ecx,8
	sub	esi,1
	sub	edi,2*04h
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	jmp	??finish6Smp16Right

	align	4
??finish16Right7:
	xor	ecx,ecx
	mov	ecx,[esi]
	shl	ecx,4
	mov	bl,cl
	sub	edi,2*02h
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	jmp	??finish7Smp16Right
			align 4

dwRight16JmpTable	DD	??done16Right
			DD	??finish16Right1
			DD	??finish16Right2
			DD	??finish16Right3
			DD	??finish16Right4
			DD	??finish16Right5
			DD	??finish16Right6
			DD	??finish16Right7

			align 4
dwRight16AlignJmpTable	DD	??fixAlign16Right0
			DD	??fixAlign16Right1
			DD	??fixAlign16Right2
			DD	??fixAlign16Right3

	VQA_sosCODECDecompressData	ENDP

	END
