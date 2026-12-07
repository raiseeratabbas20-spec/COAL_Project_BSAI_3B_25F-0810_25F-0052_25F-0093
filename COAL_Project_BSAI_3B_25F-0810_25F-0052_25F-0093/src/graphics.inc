; ---- GRAPHICS PRIMITIVES  (frame buffer) ----
; -----------------------------------------------------------------------------
; Procedure : ClearFrame
; Purpose   : Fills top 192 scanlines of off-screen buffer with sky color and bottom 8 scanlines with black.
; Inputs    : [fbseg] frame buffer segment
; Outputs   : Cleared 320x200 frame buffer in [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
ClearFrame:
	PSH ax, cx, di, es
	cld
	mov es,[fbseg]
	xor di,di
	mov ax,(C_SKY<<8)|C_SKY
	mov cx,SCR_W*192/2
	rep stosw
	xor ax,ax
	mov cx,SCR_W*8/2
	rep stosw
	POPS es, di, cx, ax
	ret
; FlipFrame : copies the frame buffer to video memory with one REP MOVSW
; -----------------------------------------------------------------------------
; Procedure : FlipFrame
; Purpose   : Copies entire 64,000-byte off-screen frame buffer to VGA segment 0A000h using REP MOVSW.
; Inputs    : [fbseg] frame buffer segment
; Outputs   : VGA Mode 13h video memory updated
; Registers : None
; -----------------------------------------------------------------------------
FlipFrame:
	PSH ax, cx, si, di, ds, es
	cld
	mov ax,[fbseg]
	mov ds,ax
	mov ax,0A000h
	mov es,ax
	xor si,si
	xor di,di
	mov cx,32000
	rep movsw
	POPS es, ds, di, si, cx, ax
	ret
; PutPixel(x, y, colour)   ret 6
; -----------------------------------------------------------------------------
; Procedure : PutPixel
; Purpose   : Plots a single clipped pixel into the off-screen frame buffer at (x, y).
; Inputs    : Stack: x (+8), y (+6), colour (+4)
; Outputs   : Pixel written at [fbseg : y*320 + x]
; Registers : None
; -----------------------------------------------------------------------------
PutPixel:
	push bp
	mov bp,sp
	PSH ax, bx, di, es
	mov ax,[bp+8]
	mov bx,[bp+6]
	cmp ax,SCR_W
	jae .out
	cmp bx,SCR_H
	jae .out
	mov es,[fbseg]
	mov di,bx
	shl di,8
	shl bx,6
	add di,bx
	add di,ax
	mov al,[bp+4]
	mov [es:di],al
.out:
	POPS es, di, bx, ax, bp
	ret 6
; FillRect(x, y, w, h, colour)  - clipped to the screen   ret 10
; -----------------------------------------------------------------------------
; Procedure : FillRect
; Purpose   : Draws a screen-clipped solid rectangle into the off-screen frame buffer using REP STOSB.
; Inputs    : Stack: x (+12), y (+10), w (+8), h (+6), colour (+4)
; Outputs   : Filled rectangle in [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
FillRect:
	push bp
	mov bp,sp
	PSH ax, bx, cx, dx, di, es
	cld
	mov ax,[bp+12]
	mov bx,[bp+10]
	mov cx,[bp+8]
	mov dx,[bp+6]
	cmp ax,0
	jge .x1
	add cx,ax
	xor ax,ax
.x1:
	mov di,ax
	add di,cx
	cmp di,SCR_W
	jle .x2
	mov cx,SCR_W
	sub cx,ax
.x2:
	cmp cx,0
	jle .out
	cmp bx,0
	jge .y1
	add dx,bx
	xor bx,bx
.y1:
	mov di,bx
	add di,dx
	cmp di,SCR_H
	jle .y2
	mov dx,SCR_H
	sub dx,bx
.y2:
	cmp dx,0
	jle .out
	mov di,bx
	shl di,8
	shl bx,6
	add di,bx
	add di,ax
	mov es,[fbseg]
	mov al,[bp+4]
.row:
	PSH cx, di
	rep stosb
	POPS di, cx
	add di,SCR_W
	dec dx
	jnz .row
.out:
	POPS es, di, dx, cx, bx, ax, bp
	ret 10
; DrawSprite(x, y, ptr, flags, height)  ret 10
; -----------------------------------------------------------------------------
; Procedure : DrawSprite
; Purpose   : Blits a 16xH sprite with transparency (index 0), horizontal mirroring, and 4-edge screen clipping.
; Inputs    : Stack: x (+12), y (+10), ptr (+8), flags (+6), height (+4)
; Outputs   : Sprite pixels drawn to [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
DrawSprite:
	push bp
	mov bp,sp
	pusha
	push es
	sub sp,8
	cld
	mov es,[fbseg]
	mov ax,[bp+12]
	xor cx,cx
	cmp ax,0
	jge .c0
	mov cx,ax
	neg cx
.c0:
	mov dx,SCR_W
	sub dx,ax
	cmp dx,16
	jle .c1
	mov dx,16
.c1:
	cmp cx,dx
	jl $+5
	jmp .done
	mov [bp-20],cx
	sub dx,cx
	mov [bp-22],dx
	mov bx,[bp+10]
	xor cx,cx
	cmp bx,0
	jge .r0
	mov cx,bx
	neg cx
.r0:
	mov dx,SCR_H
	sub dx,bx
	cmp dx,[bp+4]
	jle .r1
	mov dx,[bp+4]
.r1:
	cmp cx,dx
	jge .done
	sub dx,cx
	mov [bp-24],dx
	mov ax,bx
	add ax,cx
	mov di,ax
	shl di,8
	shl ax,6
	add di,ax
	add di,[bp+12]
	add di,[bp-20]
	mov si,cx
	shl si,4
	add si,[bp+8]
	test word [bp+6],1
	jnz .mir
	add si,[bp-20]
	mov dx,1
	jmp short .go
.mir:
	add si,15
	sub si,[bp-20]
	mov dx,-1
.go:
	mov bx,ctab
.rowl:
	PSH si, di
	mov cx,[bp-22]
.px:
	mov al,[si]
	add si,dx
	xlatb
	test al,al
	jz .skip
	mov [es:di],al
.skip:
	inc di
	loop .px
	POPS di, si
	add si,16
	add di,SCR_W
	dec word [bp-24]
	jnz .rowl
.done:
	add sp,8
	pop es
	popa
	pop bp
	ret 10
; DrawGlyph(x, y, seg, off, colour, scale)  - 8x8 bit-mapped glyph   ret 12
; -----------------------------------------------------------------------------
; Procedure : DrawGlyph
; Purpose   : Renders an 8x8 monochrome bitmap character scaled by integer factor using FillRect.
; Inputs    : Stack: x (+14), y (+12), seg (+10), off (+8), colour (+6), scale (+4)
; Outputs   : Scaled glyph drawn to [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
DrawGlyph:
	push bp
	mov bp,sp
	pusha
	push es
	mov es,[bp+10]
	mov si,[bp+8]
	mov di,[bp+12]
	xor dx,dx
.row:
	mov al,[es:si]
	inc si
	mov ah,80h
	mov bx,[bp+14]
	mov cx,8
.col:
	test al,ah
	jz .skip
	CALLP FillRect, bx, di, word [bp+4], word [bp+4], word [bp+6]
.skip:
	add bx,[bp+4]
	shr ah,1
	loop .col
	add di,[bp+4]
	inc dx
	cmp dx,8
	jb .row
	pop es
	popa
	pop bp
	ret 12
; DrawString(x, y, ptr, colour, scale)   zero-terminated, uses the BIOS 8x8 font   ret 10
; -----------------------------------------------------------------------------
; Procedure : DrawString
; Purpose   : Renders a null-terminated ASCII string using the BIOS 8x8 ROM font.
; Inputs    : Stack: x (+12), y (+10), ptr (+8), colour (+6), scale (+4)
; Outputs   : String drawn to [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
DrawString:
	push bp
	mov bp,sp
	pusha
	mov si,[bp+8]
	mov bx,[bp+12]
.ch:
	mov al,[si]
	test al,al
	jz .out
	inc si
	xor ah,ah
	shl ax,3
	add ax,[fontoff]
	CALLP DrawGlyph, bx, word [bp+10], word [fontseg], ax, word [bp+6], word [bp+4]
	mov ax,[bp+4]
	shl ax,3
	add bx,ax
	jmp .ch
.out:
	popa
	pop bp
	ret 10
; DrawStringC(y, ptr, colour, scale)  - horizontally centred   ret 8
; -----------------------------------------------------------------------------
; Procedure : DrawStringC
; Purpose   : Measures string length and draws it horizontally centered on the 320-pixel screen.
; Inputs    : Stack: y (+10), ptr (+8), colour (+6), scale (+4)
; Outputs   : Centered string drawn to [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
DrawStringC:
	push bp
	mov bp,sp
	pusha
	mov si,[bp+8]
	xor cx,cx
.len:
	cmp byte [si],0
	je .got
	inc si
	inc cx
	jmp .len
.got:
	mov ax,cx
	shl ax,3
	mov bx,[bp+4]
	mul bx
	mov bx,SCR_W
	sub bx,ax
	shr bx,1
	CALLP DrawString, bx, word [bp+10], word [bp+8], word [bp+6], word [bp+4]
	popa
	pop bp
	ret 8
; DrawNumber(x, y, lo, hi, digits, colour, scale) - zero padded decimal of 32-bit hi:lo
; -----------------------------------------------------------------------------
; Procedure : DrawNumber
; Purpose   : Converts a 32-bit unsigned integer (hi:lo) to zero-padded decimal digits via repeated div by 10.
; Inputs    : Stack: x (+16), y (+14), lo (+12), hi (+10), digits (+8), colour (+6), scale (+4)
; Outputs   : Zero-padded decimal string drawn to [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
DrawNumber:
	push bp
	mov bp,sp
	pusha
	mov si,[bp+12]
	mov di,[bp+10]
	mov cx,[bp+8]
	mov bx,10
.div:
	mov ax,di
	xor dx,dx
	div bx
	mov di,ax
	mov ax,si
	div bx
	mov si,ax
	push dx
	loop .div
	mov cx,[bp+8]
	mov bx,[bp+16]
.pr:
	pop ax
	add al,'0'
	xor ah,ah
	shl ax,3
	add ax,[fontoff]
	CALLP DrawGlyph, bx, word [bp+14], word [fontseg], ax, word [bp+6], word [bp+4]
	mov ax,[bp+4]
	shl ax,3
	add bx,ax
	loop .pr
	popa
	pop bp
	ret 14
; ---------------------------------------------------------------------------
; -----------------------------------------------------------------------------
; Procedure : LoadWhole
; Purpose   : Extracts the 16-bit signed whole-pixel coordinate from a 24-bit 8.8 fixed-point pair.
; Inputs    : BX = pointer to 4-byte fixed-point position
; Outputs   : AX = whole pixel coordinate
; Registers : AX
; -----------------------------------------------------------------------------
LoadWhole:
	push dx
	mov ax,[bx]
	mov dx,[bx+2]
	mov al,ah
	mov ah,dl
	pop dx
	ret
; StoreWhole : BX -> pair, AX = whole pixels (fraction cleared).  AX preserved
; -----------------------------------------------------------------------------
; Procedure : StoreWhole
; Purpose   : Stores a 16-bit whole-pixel coordinate into a 24-bit fixed-point pair with zeroed fraction.
; Inputs    : BX = pointer to fixed-point pair, AX = whole pixels
; Outputs   : Updates [BX] and [BX+2]
; Registers : None (AX preserved)
; -----------------------------------------------------------------------------
StoreWhole:
	PSH ax, dx
	mov dx,ax
	mov al,dh
	cbw
	mov [bx+2],ax
	mov ah,dl
	xor al,al
	mov [bx],ax
	POPS dx, ax
	ret
; AddVel : BX -> pair, AX = signed 8.8 velocity ; pair += velocity.  AX preserved
; -----------------------------------------------------------------------------
; Procedure : AddVel
; Purpose   : Adds a signed 8.8 fixed-point velocity to a 24-bit fixed-point position using ADD/ADC.
; Inputs    : BX = pointer to fixed-point position, AX = signed 8.8 velocity
; Outputs   : [BX..BX+3] += sign-extended AX
; Registers : None (AX preserved)
; -----------------------------------------------------------------------------
AddVel:
	PSH ax, dx
	cwd
	add [bx],ax
	adc [bx+2],dx
	POPS dx, ax
	ret
