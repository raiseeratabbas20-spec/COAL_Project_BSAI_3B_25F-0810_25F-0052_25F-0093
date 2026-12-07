; =============================================================================
; SUPER MARIO ENGINE - Main Entry & Module Integration (EL-2003 COAL Project)
; Team: Seerat Abbas (25F-0810), Ammar Haider (25F-0052), Abdul Wahab (25F-0093)
; Build: nasm -f bin src/mario.asm -o MARIO.COM
; =============================================================================

%include "src/defs.inc"

; ---- PROGRAM ENTRY ----
start:
	cld
	mov [psp_seg],cs
	mov bx,1000h
	mov ah,4Ah
	int 21h
	jc .nomem
	mov bx,0FA0h
	mov ah,48h
	int 21h
	jc .nomem
	mov [fbseg],ax
	jmp short .memok
.nomem:
	mov dx,msg_nomem
	mov ah,9
	int 21h
	mov ax,4C01h
	int 21h
.memok:
	mov ax,0013h
	int 10h
	PSH bp, es
	mov ax,1130h
	mov bh,3
	int 10h
	mov ax,es
	mov bx,bp
	POPS es, bp
	mov [fontseg],ax
	mov [fontoff],bx
	push cs
	pop es
	mov ax,1012h
	xor bx,bx
	mov cx,NUM_COLORS
	mov dx,palette
	int 10h
	call InitCharTab
	call InitMap
	mov byte [state],ST_TITLE
	mov byte [menuidx],0
	mov word [score],0
	mov word [score+2],0
	call ClearKeys
	mov ax,3509h
	int 21h
	mov [oldint09],bx
	mov [oldint09+2],es
	mov ax,3508h
	int 21h
	mov [oldint08],bx
	mov [oldint08+2],es
	push cs
	pop es
	cli
	mov ax,2509h
	mov dx,Int09Handler
	int 21h
	mov ax,2508h
	mov dx,Int08Handler
	int 21h
	mov al,36h
	out 43h,al
	mov al,(39321 & 0FFh)
	out 40h,al
	mov al,(39321 >> 8)
	out 40h,al
	sti
	mov ax,[ticks]
	mov [lastticks],ax
; ------------------------------ main loop ------------------------------------
MainLoop:
.wait:
	mov ax,[ticks]
	cmp ax,[lastticks]
	jne .go
	hlt
	jmp .wait
.go:
	mov [lastticks],ax
	cmp byte [state],ST_EXIT
	je QuitGame
	xor bh,bh
	mov bl,[state]
	shl bx,1
	call word [statetab+bx]
	cmp byte [state],ST_EXIT
	je QuitGame
	jmp MainLoop
; ----------------------------- clean exit ------------------------------------
QuitGame:
	cli
	mov al,36h
	out 43h,al
	xor al,al
	out 40h,al
	out 40h,al
	push ds
	mov dx,[oldint08]
	mov ax,[oldint08+2]
	mov ds,ax
	mov ax,2508h
	int 21h
	pop ds
	push ds
	mov dx,[oldint09]
	mov ax,[oldint09+2]
	mov ds,ax
	mov ax,2509h
	int 21h
	pop ds
	sti
	mov ax,0003h
	int 10h
	mov ax,[fbseg]
	mov es,ax
	mov ah,49h
	int 21h
	push cs
	pop es
	mov dx,msg_bye
	mov ah,9
	int 21h
	mov ax,4C00h
	int 21h

%include "src/interrupts.inc"
%include "src/graphics.inc"
%include "src/physics.inc"
%include "src/entities.inc"
%include "src/states.inc"
%include "src/assets.inc"
