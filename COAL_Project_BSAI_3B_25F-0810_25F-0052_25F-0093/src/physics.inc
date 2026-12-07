; ---- MAP ACCESS AND COLLISION PRIMITIVES ----
; -----------------------------------------------------------------------------
; Procedure : GetTile
; Purpose   : Returns the working-map tile code at world pixel coordinate (px, py).
; Inputs    : Stack: px (+6), py (+4)
; Outputs   : AX = tile code (0..17)
; Registers : AX
; -----------------------------------------------------------------------------
GetTile:
	push bp
	mov bp,sp
	PSH bx, dx
	mov ax,[bp+6]
	mov bx,[bp+4]
	cmp ax,0
	jl .solid
	cmp ax,LEVEL_PX
	jge .solid
	cmp bx,0
	jl .sky
	cmp bx,MAP_H*16
	jge .sky
	shr ax,4
	shr bx,4
	mov dx,bx
	shl bx,6
	shl dx,2
	sub bx,dx
	add bx,ax
	mov al,[wmap+bx]
	xor ah,ah
	jmp short .out
.solid:
	mov ax,T_GROUND
	jmp short .out
.sky:
	xor ax,ax
.out:
	POPS dx, bx, bp
	ret 4
; SolidRect(x, y, w, h) : AX = 1 if any solid tile (codes 1..10) intersects the rectangle  ret 8
; -----------------------------------------------------------------------------
; Procedure : SolidRect
; Purpose   : Checks whether any solid tile (codes 1..10) intersects the world-space bounding box.
; Inputs    : Stack: x (+10), y (+8), w (+6), h (+4)
; Outputs   : AX = 1 if solid tile intersects box, else 0
; Registers : AX
; -----------------------------------------------------------------------------
SolidRect:
	push bp
	mov bp,sp
	PSH bx, cx, dx, si, di
	mov ax,[bp+10]
	sar ax,4
	mov dx,ax
	mov ax,[bp+10]
	add ax,[bp+6]
	dec ax
	sar ax,4
	mov bx,ax
	mov ax,[bp+8]
	sar ax,4
	mov di,ax
	mov ax,[bp+8]
	add ax,[bp+4]
	dec ax
	sar ax,4
	mov cx,ax
.rowl:
	mov si,dx
.coll:
	mov ax,si
	shl ax,4
	push ax
	mov ax,di
	shl ax,4
	CALLP GetTile, ax
	cmp al,T_GROUND
	jb .nx
	cmp al,T_STAIR
	ja .nx
	mov ax,1
	jmp short .out
.nx:
	inc si
	cmp si,bx
	jle .coll
	inc di
	cmp di,cx
	jle .rowl
	xor ax,ax
.out:
	POPS di, si, dx, cx, bx, bp
	ret 8
; Overlap(x1,y1,w1,h1,x2,y2,w2,h2) : AX = 1 if the rectangles overlap   ret 16
; -----------------------------------------------------------------------------
; Procedure : Overlap
; Purpose   : Performs AABB rectangle-overlap test between two world-space bounding boxes.
; Inputs    : Stack: x1(+18), y1(+16), w1(+14), h1(+12), x2(+10), y2(+8), w2(+6), h2(+4)
; Outputs   : AX = 1 if rectangles overlap, else 0
; Registers : AX
; -----------------------------------------------------------------------------
Overlap:
	push bp
	mov bp,sp
	mov ax,[bp+18]
	add ax,[bp+14]
	cmp ax,[bp+10]
	jle .no
	mov ax,[bp+10]
	add ax,[bp+6]
	cmp ax,[bp+18]
	jle .no
	mov ax,[bp+16]
	add ax,[bp+12]
	cmp ax,[bp+8]
	jle .no
	mov ax,[bp+8]
	add ax,[bp+4]
	cmp ax,[bp+16]
	jle .no
	mov ax,1
	pop bp
	ret 16
.no:
	xor ax,ax
	pop bp
	ret 16
; BodyMoveX(rec, off, w, h) : x += vx, then tile collision at the new position.
; -----------------------------------------------------------------------------
; Procedure : BodyMoveX
; Purpose   : Advances entity X by vx and resolves horizontal solid-tile collisions cleanly against tile edges.
; Inputs    : Stack: rec (+10), off (+8), w (+6), h (+4)
; Outputs   : AX = 1 if wall hit (vx zeroed), else 0
; Registers : AX
; -----------------------------------------------------------------------------
BodyMoveX:
	push bp
	mov bp,sp
	PSH bx, cx, dx, si
	mov si,[bp+10]
	mov ax,[si+E_VX]
	test ax,ax
	jz .none
	mov dx,ax
	lea bx,[si+E_XL]
	call AddVel
	call LoadWhole
	mov cx,ax
	add cx,[bp+8]
	lea bx,[si+E_YL]
	call LoadWhole
	sub ax,[bp+4]
	CALLP SolidRect, cx, ax, word [bp+6], word [bp+4]
	test ax,ax
	jz .none
	test dx,8000h
	jnz .left
	mov ax,cx
	add ax,[bp+6]
	dec ax
	sar ax,4
	shl ax,4
	sub ax,[bp+8]
	sub ax,[bp+6]
	jmp short .store
.left:
	mov ax,cx
	sar ax,4
	inc ax
	shl ax,4
	sub ax,[bp+8]
.store:
	lea bx,[si+E_XL]
	call StoreWhole
	mov word [si+E_VX],0
	mov ax,1
	jmp short .out
.none:
	xor ax,ax
.out:
	POPS si, dx, cx, bx, bp
	ret 8
; BodyMoveY(rec, off, w, h) : y += vy with tile collision.
; -----------------------------------------------------------------------------
; Procedure : BodyMoveY
; Purpose   : Advances entity Y by vy and resolves floor landing (returns 1) or ceiling hit (returns 2).
; Inputs    : Stack: rec (+10), off (+8), w (+6), h (+4)
; Outputs   : AX = 0 (none), 1 (floor), or 2 (ceiling)
; Registers : AX
; -----------------------------------------------------------------------------
BodyMoveY:
	push bp
	mov bp,sp
	PSH bx, cx, dx, si
	mov si,[bp+10]
	mov ax,[si+E_VY]
	test ax,ax
	jnz $+5
	jmp .none
	mov dx,ax
	lea bx,[si+E_YL]
	call AddVel
	call LoadWhole
	mov cx,ax
	sub ax,[bp+4]
	push ax
	lea bx,[si+E_XL]
	call LoadWhole
	add ax,[bp+8]
	mov bx,ax
	pop ax
	CALLP SolidRect, bx, ax, word [bp+6], word [bp+4]
	test ax,ax
	jz .none
	test dx,8000h
	jnz .head
	mov ax,cx
	dec ax
	sar ax,4
	shl ax,4
	lea bx,[si+E_YL]
	call StoreWhole
	mov word [si+E_VY],0
	mov ax,1
	jmp short .out
.head:
	mov ax,cx
	sub ax,[bp+4]
	sar ax,4
	mov [hit_row],ax
	push ax
	lea bx,[si+E_XL]
	call LoadWhole
	add ax,[bp+8]
	mov cx,[bp+6]
	shr cx,1
	add ax,cx
	sar ax,4
	mov [hit_col],ax
	pop ax
	inc ax
	shl ax,4
	add ax,[bp+4]
	lea bx,[si+E_YL]
	call StoreWhole
	mov word [si+E_VY],0
	mov ax,2
	jmp short .out
.none:
	xor ax,ax
.out:
	POPS si, dx, cx, bx, bp
	ret 8
; BodyProbe(rec, off, w) : AX = 1 if a solid tile is directly below the feet   ret 6
; -----------------------------------------------------------------------------
; Procedure : BodyProbe
; Purpose   : Tests 1 pixel below an entity's feet to determine if standing on solid ground.
; Inputs    : Stack: rec (+8), off (+6), w (+4)
; Outputs   : AX = 1 if grounded, else 0
; Registers : AX
; -----------------------------------------------------------------------------
BodyProbe:
	push bp
	mov bp,sp
	PSH bx, si
	mov si,[bp+8]
	lea bx,[si+E_XL]
	call LoadWhole
	add ax,[bp+6]
	push ax
	lea bx,[si+E_YL]
	call LoadWhole
	CALLP SolidRect, ax, word [bp+4], word 1
	POPS si, bx, bp
	ret 6
; ---- MARIO  (Modules 9, 10, 12) ----
; -----------------------------------------------------------------------------
; Procedure : ResetMario
; Purpose   : Places Mario at level start (32, 160) as Small Mario (HP=1) with zeroed velocity.
; Inputs    : None
; Outputs   : Resets mario record, hp, facing, onground, pose, chain, invuln
; Registers : None
; -----------------------------------------------------------------------------
ResetMario:
	PSH ax, bx
	lea bx,[mario+E_XL]
	mov ax,START_X
	call StoreWhole
	lea bx,[mario+E_YL]
	mov ax,GROUND_Y
	call StoreWhole
	mov word [mario+E_VX],0
	mov word [mario+E_VY],0
	mov byte [facing],0
	mov byte [onground],1
	mov byte [hp],1
	mov word [invuln],0
	mov byte [chain],0
	mov byte [pose],0
	mov byte [animc],0
	mov byte [jbuf],0
	POPS bx, ax
	ret
; UpdateMario : horizontal speed, gravity, jump, one-axis-at-a-time tile collision
; -----------------------------------------------------------------------------
; Procedure : UpdateMario
; Purpose   : Updates Mario's horizontal acceleration/friction, variable jump, gravity, collision, and pose.
; Inputs    : Key tables [keys]/[keyp], [mario] record
; Outputs   : Updates [mario] position/velocity, [onground], [pose]
; Registers : None
; -----------------------------------------------------------------------------
UpdateMario:
	pusha
	lea bx,[mario+E_YL]
	call LoadWhole
	mov [prevfeet],ax
	mov bx,MAXWALK
	cmp byte [keys+K_LSHIFT],0
	je .m1
	mov bx,MAXRUN
.m1:
	mov dx,[mario+E_VX]
	mov al,[keys+K_RIGHT]
	mov ah,[keys+K_LEFT]
	cmp al,ah
	je .fric
	test al,al
	jz .goleft
	mov byte [facing],0
	cmp dx,0
	jge .ra
	add dx,ACCEL
.ra:
	add dx,ACCEL
	cmp dx,bx
	jle .vxdone
	mov dx,bx
	jmp short .vxdone
.goleft:
	mov byte [facing],1
	cmp dx,0
	jle .la
	sub dx,ACCEL
.la:
	sub dx,ACCEL
	neg bx
	cmp dx,bx
	jge .vxdone
	mov dx,bx
	jmp short .vxdone
.fric:
	cmp dx,0
	je .vxdone
	jl .fneg
	sub dx,FRICTION
	jge .vxdone
	xor dx,dx
	jmp short .vxdone
.fneg:
	add dx,FRICTION
	jle .vxdone
	xor dx,dx
.vxdone:
	mov [mario+E_VX],dx
	mov al,[keyp+K_SPACE]
	or al,[keyp+K_UP]
	or al,[keyp+K_Z]
	or al,[keyp+K_X]
	or al,[keyp+K_CTRL]
	mov byte [keyp+K_SPACE],0
	mov byte [keyp+K_UP],0
	mov byte [keyp+K_Z],0
	mov byte [keyp+K_X],0
	mov byte [keyp+K_CTRL],0
	test al,al
	jz .nobuf
	mov byte [jbuf],6
.nobuf:
	cmp byte [jbuf],0
	je .nojump
	dec byte [jbuf]
	cmp byte [onground],0
	je .nojump
	mov byte [jbuf],0
	mov word [mario+E_VY],JUMPV
	mov byte [onground],0
.nojump:
	mov al,[keys+K_SPACE]
	or al,[keys+K_UP]
	or al,[keys+K_Z]
	or al,[keys+K_X]
	or al,[keys+K_CTRL]
	mov bx,[mario+E_VY]
	cmp bx,0
	jge .nocut
	test al,al
	jnz .nocut
	cmp bx,CUTOFF
	jge .nocut
	mov word [mario+E_VY],CUTOFF
.nocut:
	mov ax,[mario+E_VY]
	add ax,GRAVITY
	cmp ax,MAXFALL
	jle .g1
	mov ax,MAXFALL
.g1:
	mov [mario+E_VY],ax
	call MarioH
	mov si,ax
	CALLP BodyMoveX, word mario, word 2, word 12, si
	lea bx,[mario+E_XL]
	call LoadWhole
	cmp ax,[camx]
	jge .le1
	mov ax,[camx]
	call StoreWhole
	mov word [mario+E_VX],0
.le1:
	cmp ax,MAXX
	jle .le2
	mov ax,MAXX
	call StoreWhole
	mov word [mario+E_VX],0
.le2:
	CALLP BodyMoveY, word mario, word 2, word 12, si
	cmp ax,2
	jne .noblk
	call TriggerBlock
.noblk:
	CALLP BodyProbe, word mario, word 2, word 12
	test ax,ax
	jz .air
	cmp word [mario+E_VY],0
	jl .air
	mov word [mario+E_VY],0
	mov byte [mario+E_YL],0
	mov byte [onground],1
	mov byte [chain],0
	jmp short .pitchk
.air:
	mov byte [onground],0
.pitchk:
	lea bx,[mario+E_YL]
	call LoadWhole
	sub ax,si
	cmp ax,192
	jl .pose
	call KillMarioPit
.pose:
	cmp byte [onground],0
	jne .gr
	mov byte [pose],2
	jmp short .pd
.gr:
	cmp word [mario+E_VX],0
	jne .mv
	mov byte [pose],0
	mov byte [animc],0
	jmp short .pd
.mv:
	inc byte [animc]
	mov al,[animc]
	shr al,2
	and al,1
	mov byte [pose],0
	jz .pd
	mov byte [pose],1
.pd:
	popa
	ret
; UpdateCamera : Section 5.3 rule, once per frame after Mario moved
; -----------------------------------------------------------------------------
; Procedure : UpdateCamera
; Purpose   : Advances one-way scrolling camera when Mario passes screen X=160 and enforces left screen wall.
; Inputs    : [mario] X, [camx]
; Outputs   : Updates [camx] (clamped 0..CAM_MAX) and clamps Mario X >= [camx]
; Registers : None
; -----------------------------------------------------------------------------
UpdateCamera:
	pusha
	lea bx,[mario+E_XL]
	call LoadWhole
	mov dx,ax
	sub dx,[camx]
	cmp dx,HALF_SCR
	jle .wall
	mov dx,ax
	sub dx,HALF_SCR
	cmp dx,CAM_MAX
	jle .c1
	mov dx,CAM_MAX
.c1:
	cmp dx,[camx]
	jle .wall
	mov [camx],dx
.wall:
	cmp ax,[camx]
	jge .o
	mov ax,[camx]
	call StoreWhole
	mov word [mario+E_VX],0
.o:
	popa
	ret
; KillMario / KillMarioPit : start the DYING state (hop first, or straight fall for pits)
; -----------------------------------------------------------------------------
; Procedure : KillMario
; Purpose   : Transitions game state to ST_DYING with an upward death hop (enemy/time death).
; Inputs    : None
; Outputs   : [state] = ST_DYING, [mario+E_VY] = DEATHHOP
; Registers : None
; -----------------------------------------------------------------------------
KillMario:
	cmp byte [state],ST_DYING
	je .o
	mov byte [state],ST_DYING
	mov word [dytimer],0
	mov word [mario+E_VX],0
	mov word [mario+E_VY],DEATHHOP
.o:
	ret
; -----------------------------------------------------------------------------
; Procedure : KillMarioPit
; Purpose   : Transitions game state to ST_DYING without upward hop when Mario falls into a pit.
; Inputs    : None
; Outputs   : [state] = ST_DYING, downward fall continues
; Registers : None
; -----------------------------------------------------------------------------
KillMarioPit:
	cmp byte [state],ST_DYING
	je .o
	mov byte [state],ST_DYING
	mov word [dytimer],0
	mov word [mario+E_VX],0
	cmp word [mario+E_VY],0
	jge .o
	mov word [mario+E_VY],0
.o:
	ret
; HurtMario : Section 5.7
; -----------------------------------------------------------------------------
; Procedure : HurtMario
; Purpose   : Applies enemy damage: shrinks Super Mario to Small with 2s invulnerability, or kills Small Mario.
; Inputs    : [hp], [invuln]
; Outputs   : Decrements [hp] + sets [invuln]=60, or calls KillMario
; Registers : None
; -----------------------------------------------------------------------------
HurtMario:
	cmp word [invuln],0
	jne .o
	cmp byte [hp],2
	jne .die
	mov byte [hp],1
	mov word [invuln],INVULN_TIME
	ret
.die:
	call KillMario
.o:
	ret
