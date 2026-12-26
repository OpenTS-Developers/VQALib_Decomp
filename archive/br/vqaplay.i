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

;*---------------------------------------------------------------------------
;* CONDITIONAL COMPILATION FLAGS
;*---------------------------------------------------------------------------

	IF	PHARLAP_TNT

VQASTANDALONE	EQU	0	;Stand alone player
VQAMONO_ON	EQU	1	;Mono display output enable/disable
VQAAUDIO_ON	EQU	0	;Audio playback enable/disable
VQAVIDEO_ON	EQU	0	;Video manager enable/disable
VQAMCGA_ON	EQU	1	;MCGA enable/disable
VQAXMODE_ON	EQU	0	;Xmode enable/disable
VQAVESA_ON	EQU	0	;VESA enable/disable
VQABLOCK_2X2	EQU	0	;2x2 block decode enable/disable
VQABLOCK_2X3	EQU	0	;2x3 block decode enable/disable
VQABLOCK_4X2	EQU	1	;4x2 block decode enable/disable
VQABLOCK_4X4	EQU	0	;4x4 block decode enable/disable
VQABLOCK_WOOFER	EQU	0

	ELSE

VQASTANDALONE	EQU	0	;Stand alone player
VQAMONO_ON	EQU	0	;Mono display output enable/disable
VQAAUDIO_ON	EQU	0	;Audio playback enable/disable
VQAVIDEO_ON	EQU	0	;Video manager enable/disable
VQAMCGA_ON	EQU	0	;MCGA enable/disable
VQAXMODE_ON	EQU	0	;Xmode enable/disable
VQAVESA_ON	EQU	0	;VESA enable/disable
VQABLOCK_2X2	EQU	0	;2x2 block decode enable/disable
VQABLOCK_2X3	EQU	0	;2x3 block decode enable/disable
VQABLOCK_4X2	EQU	1	;4x2 block decode enable/disable
VQABLOCK_4X4	EQU	1	;4x4 block decode enable/disable
VQABLOCK_WOOFER	EQU	0

	ENDIF

if 0
EXTERN C ASM_UnVQ1_4x4_Table:NEAR
EXTERN C ASM_UnVQ1_4x2_Table:NEAR
EXTERN C UnVQ_4x2:NEAR
EXTERN C UnVQ_4x4:NEAR
EXTERN C UnVQ_4x4_HALF:NEAR
EXTERN C UnVQ_4x2_HALF:NEAR
EXTERN C UnVQ1_C1_4x4:NEAR
EXTERN C UnVQ1_C1_4x2:NEAR
EXTERN C UnVQ_4x8:NEAR
EXTERN C UnVQ_8x4:NEAR
EXTERN C HicolorTable:DWORD ; USHORT * [65535-1];
endif

if 1
GLOBAL C ASM_UnVQ1_4x4_Table:NEAR
GLOBAL C ASM_UnVQ1_4x2_Table:NEAR
GLOBAL C UnVQ_4x2:NEAR
GLOBAL C UnVQ_4x4:NEAR
GLOBAL C UnVQ_4x4_HALF:NEAR
GLOBAL C UnVQ_4x2_HALF:NEAR
GLOBAL C UnVQ1_C1_4x4:NEAR
GLOBAL C UnVQ1_C1_4x2:NEAR
GLOBAL C UnVQ_4x8:NEAR
GLOBAL C UnVQ_8x4:NEAR
GLOBAL C HicolorTable:DWORD ; USHORT * [65535-1];
endif