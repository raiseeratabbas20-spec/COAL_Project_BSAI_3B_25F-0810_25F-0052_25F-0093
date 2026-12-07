; ---- INTERRUPT HANDLERS ----
; -----------------------------------------------------------------------------
; Procedure : Int08Handler
; Purpose   : Custom PIT timer ISR (~30 Hz). Increments tick counter and chains to BIOS INT 08h at 18.2 Hz.
; Inputs    : None (hardware IRQ 0)
; Outputs   : Increments [ticks], sends EOI or chains to [oldint08]
; Registers : None (all registers restored)
; -----------------------------------------------------------------------------
Int08Handler:
	PSH ax, ds, cs
	pop ds
	inc word [ticks]
	mov al,[chainacc]
	add al,3
	cmp al,5
	jb .nochain
	sub al,5
	mov [chainacc],al
	POPS ds, ax
	jmp far [cs:oldint08]
.nochain:
	mov [chainacc],al
	mov al,20h
	out 20h,al
	POPS ds, ax
	iret
; Int09Handler : own keyboard handler. Reads port 60h, keeps a 128-byte key-state
; -----------------------------------------------------------------------------
; Procedure : Int09Handler
; Purpose   : Custom keyboard ISR reading scan codes from port 60h, handling E0h prefix and updating keys/keyp tables.
; Inputs    : Hardware scan code on I/O port 60h
; Outputs   : Updates [keys+scancode] and [keyp+scancode]
; Registers : None (all registers restored)
; -----------------------------------------------------------------------------
Int09Handler:
	PSH ax, bx, ds, cs
	pop ds
	in al,60h
	cmp al,0E0h
	je .prefix
	cmp al,0E1h
	je .prefix
	mov ah,[e0flag]
	mov byte [e0flag],0
	mov bl,al
	and bl,7Fh
	test ah,ah
	jz .real
	cmp bl,2Ah
	je .done
	cmp bl,36h
	je .done
.real:
	xor bh,bh
	test al,80h
	jnz .release
	cmp byte [keys+bx],0
	jne .held
	mov byte [keyp+bx],1
.held:
	mov byte [keys+bx],1
	jmp short .done
.release:
	mov byte [keys+bx],0
	jmp short .done
.prefix:
	mov byte [e0flag],1
.done:
	mov al,20h
	out 20h,al
	POPS ds, bx, ax
	iret
; ClearKeys : clears key state and pressed tables.  Changes: none
; -----------------------------------------------------------------------------
; Procedure : ClearKeys
; Purpose   : Zeroes both the 128-byte held-key table (keys) and 128-byte pressed-edge table (keyp).
; Inputs    : None
; Outputs   : keys[0..127] = 0, keyp[0..127] = 0
; Registers : None
; -----------------------------------------------------------------------------
ClearKeys:
	PSH ax, cx, di, es, cs
	pop es
	cld
	mov di,keys
	mov cx,128
	xor ax,ax
	rep stosw
	POPS es, di, cx, ax
	ret
; ClearPressed : clears only the "pressed" edge table.  Changes: none
; -----------------------------------------------------------------------------
; Procedure : ClearPressed
; Purpose   : Zeroes only the 128-byte edge-triggered key-pressed table (keyp).
; Inputs    : None
; Outputs   : keyp[0..127] = 0
; Registers : None
; -----------------------------------------------------------------------------
ClearPressed:
	PSH ax, cx, di, es, cs
	pop es
	cld
	mov di,keyp
	mov cx,64
	xor ax,ax
	rep stosw
	POPS es, di, cx, ax
	ret
