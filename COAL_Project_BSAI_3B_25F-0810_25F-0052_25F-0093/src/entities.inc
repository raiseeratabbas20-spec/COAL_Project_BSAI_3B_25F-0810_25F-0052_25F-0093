; ---- BLOCKS, COINS, MUSHROOMS  (Module 12) ----
; -----------------------------------------------------------------------------
; Procedure : TriggerBlock
; Purpose   : Handles head-hit interaction on brick, coin '?' block, or mushroom '?' block in wmap.
; Inputs    : [hit_col], [hit_row], [hp]
; Outputs   : Updates wmap tile, awards score/coins, or spawns mushroom
; Registers : None
; -----------------------------------------------------------------------------
TriggerBlock:
	pusha
	mov ax,[hit_row]
	cmp ax,1
	jl .o
	cmp ax,MAP_H-1
	jg .o
	mov cx,[hit_col]
	cmp cx,0
	jl .o
	cmp cx,MAP_W-1
	jg .o
	mov bx,ax
	shl ax,6
	shl bx,2
	sub ax,bx
	add ax,cx
	mov bx,ax
	mov al,[wmap+bx]
	cmp al,T_BRICK
	je .brick
	cmp al,T_QCOIN
	je .qcoin
	cmp al,T_QMUSH
	je .qmush
	jmp short .o
.brick:
	cmp byte [hp],2
	jne .o
	mov byte [wmap+bx],T_SKY
	CALLP AddScore, word 50
	jmp short .o
.qcoin:
	mov byte [wmap+bx],T_EMPTY
	CALLP AddScore, word 200
	call AddCoin
	call SpawnCoinFx
	jmp short .o
.qmush:
	mov byte [wmap+bx],T_EMPTY
	call SpawnMushroom
.o:
	popa
	ret
; SpawnCoinFx : coin pop-up effect at [hit_col],[hit_row]
; -----------------------------------------------------------------------------
; Procedure : SpawnCoinFx
; Purpose   : Allocates a slot in fx table to animate a popping coin and '200' score popup above a '?' block.
; Inputs    : [hit_col], [hit_row]
; Outputs   : Initializes an active entry in [fx]
; Registers : None
; -----------------------------------------------------------------------------
SpawnCoinFx:
	pusha
	mov si,fx
	mov cx,4
.l:
	cmp byte [si],0
	je .f
	add si,8
	loop .l
	jmp short .o
.f:
	mov byte [si],1
	mov ax,[hit_col]
	shl ax,4
	mov [si+2],ax
	mov ax,[hit_row]
	shl ax,4
	mov [si+4],ax
	mov word [si+6],0
.o:
	popa
	ret
; UpdateFx : advance the effects
; -----------------------------------------------------------------------------
; Procedure : UpdateFx
; Purpose   : Advances frame timers on active coin/score pop-up effects and frees expired slots.
; Inputs    : [fx] table
; Outputs   : Updates [fx] timers
; Registers : None
; -----------------------------------------------------------------------------
UpdateFx:
	PSH cx, si
	mov si,fx
	mov cx,4
.l:
	cmp byte [si],0
	je .n
	inc word [si+6]
	cmp word [si+6],30
	jb .n
	mov byte [si],0
.n:
	add si,8
	loop .l
	POPS si, cx
	ret
; SpawnMushroom : mushroom on top of the block at [hit_col],[hit_row]
; -----------------------------------------------------------------------------
; Procedure : SpawnMushroom
; Purpose   : Spawns a walking Super Mushroom entity on top of a hit mushroom '?' block.
; Inputs    : [hit_col], [hit_row]
; Outputs   : Initializes an ET_MUSH slot in [enemies]
; Registers : None
; -----------------------------------------------------------------------------
SpawnMushroom:
	pusha
	mov si,enemies
	mov cx,E_COUNT
.l:
	cmp byte [si+E_TYPE],ET_NONE
	je .f
	add si,E_SIZE
	loop .l
	jmp short .o
.f:
	mov byte [si+E_TYPE],ET_MUSH
	mov byte [si+E_STATE],ES_WALK
	mov ax,[hit_col]
	shl ax,4
	lea bx,[si+E_XL]
	call StoreWhole
	mov ax,[hit_row]
	shl ax,4
	lea bx,[si+E_YL]
	call StoreWhole
	mov word [si+E_VX],MUSH_V
	mov word [si+E_VY],0
	mov word [si+E_TIMER],0
.o:
	popa
	ret
; CollectCoins : map coins (tile 11) overlapping Mario are collected (+200, coins+1)
; -----------------------------------------------------------------------------
; Procedure : CollectCoins
; Purpose   : Checks tiles overlapping Mario's bounding box for free map coins (T_COIN) and collects them.
; Inputs    : [mario] bounds, [wmap]
; Outputs   : Replaces T_COIN with T_SKY, adds +200 score and +1 coin
; Registers : None
; -----------------------------------------------------------------------------
CollectCoins:
	pusha
	lea bx,[mario+E_XL]
	call LoadWhole
	mov si,ax
	add si,2
	mov ax,si
	add ax,11
	sar ax,4
	mov [t_tx1],ax
	sar si,4
	mov [t_tx0],si
	call MarioH
	mov cx,ax
	lea bx,[mario+E_YL]
	call LoadWhole
	mov dx,ax
	dec dx
	sar dx,4
	mov [t_ty1],dx
	sub ax,cx
	sar ax,4
	mov di,ax
.rowl:
	cmp di,1
	jl .nextrow
	cmp di,MAP_H-1
	jg .nextrow
	mov si,[t_tx0]
.coll:
	cmp si,0
	jl .nextcol
	cmp si,MAP_W-1
	jg .nextcol
	mov ax,di
	mov bx,ax
	shl ax,6
	shl bx,2
	sub ax,bx
	add ax,si
	mov bx,ax
	cmp byte [wmap+bx],T_COIN
	jne .nextcol
	mov byte [wmap+bx],T_SKY
	CALLP AddScore, word 200
	call AddCoin
.nextcol:
	inc si
	cmp si,[t_tx1]
	jle .coll
.nextrow:
	inc di
	cmp di,[t_ty1]
	jle .rowl
	popa
	ret
; ---- ENEMIES AND SHELLS  (Module 11) ----
; -----------------------------------------------------------------------------
; Procedure : SetWalkV
; Purpose   : Sets initial horizontal walking velocity according to entity type (Goomba, Koopa, Mushroom).
; Inputs    : SI = pointer to entity record
; Outputs   : [SI+E_VX] set to -GOOMBA_V, -KOOPA_V, or +MUSH_V
; Registers : None
; -----------------------------------------------------------------------------
SetWalkV:
	push ax
	mov al,[si+E_TYPE]
	cmp al,ET_GOOMBA
	jne .k
	mov ax,-GOOMBA_V
	jmp short .s
.k:
	cmp al,ET_KOOPA
	jne .m
	mov ax,-KOOPA_V
	jmp short .s
.m:
	mov ax,MUSH_V
.s:
	mov [si+E_VX],ax
	pop ax
	ret
; EnemyDist : SI = self, DI = other.  AX = 1 if |dx| < 16 and |dy| < 8.  DX = other.x - self.x
; -----------------------------------------------------------------------------
; Procedure : EnemyDist
; Purpose   : Checks if two active entities are within collision range (|dx|<16 and |dy|<8).
; Inputs    : SI = self entity pointer, DI = other entity pointer
; Outputs   : AX = 1 if colliding (DX = other.x - self.x), else 0
; Registers : AX, DX
; -----------------------------------------------------------------------------
EnemyDist:
	PSH bx, cx
	lea bx,[di+E_XL]
	call LoadWhole
	mov cx,ax
	lea bx,[si+E_XL]
	call LoadWhole
	sub cx,ax
	lea bx,[di+E_YL]
	call LoadWhole
	push ax
	lea bx,[si+E_YL]
	call LoadWhole
	pop bx
	sub ax,bx
	mov dx,cx
	test ax,ax
	jns .a
	neg ax
.a:
	cmp ax,8
	jge .no
	mov ax,cx
	test ax,ax
	jns .b
	neg ax
.b:
	cmp ax,16
	jge .no
	mov ax,1
	jmp short .o
.no:
	xor ax,ax
.o:
	POPS cx, bx
	ret
; UpdateEnemies : walks the record table once per frame
; -----------------------------------------------------------------------------
; Procedure : UpdateEnemies
; Purpose   : Iterates over all 10 enemy/item slots and updates each active entity via UpdateOneEnemy.
; Inputs    : [enemies] table
; Outputs   : Updates all active enemies, shells, and mushrooms
; Registers : None
; -----------------------------------------------------------------------------
UpdateEnemies:
	PSH cx, si
	mov si,enemies
	mov cx,E_COUNT
.l:
	cmp byte [si+E_TYPE],ET_NONE
	je .n
	CALLP UpdateOneEnemy, si
.n:
	add si,E_SIZE
	loop .l
	POPS si, cx
	ret
; UpdateOneEnemy(rec)   ret 2
; -----------------------------------------------------------------------------
; Procedure : UpdateOneEnemy
; Purpose   : Updates activation, patrol turning, Koopa ledge check, shell sliding kills, and gravity for one entity.
; Inputs    : Stack: rec (+4)
; Outputs   : Updates entity state, position, velocity, and removals
; Registers : None
; -----------------------------------------------------------------------------
UpdateOneEnemy:
	push bp
	mov bp,sp
	pusha
	mov si,[bp+4]
	mov al,[si+E_STATE]
	cmp al,ES_IDLE
	jne .active
	lea bx,[si+E_XL]
	call LoadWhole
	mov dx,[camx]
	add dx,336
	cmp ax,dx
	jl $+5
	jmp .ret
	mov byte [si+E_STATE],ES_WALK
	call SetWalkV
	jmp .ret
.active:
	cmp al,ES_FLAT
	jne .nf
	dec word [si+E_TIMER]
	jz $+5
	jmp .ret
	mov byte [si+E_TYPE],ET_NONE
	jmp .ret
.nf:
	cmp word [si+E_TIMER],0
	je .nt
	dec word [si+E_TIMER]
.nt:
	lea bx,[si+E_XL]
	call LoadWhole
	mov dx,[camx]
	sub dx,32
	cmp ax,dx
	jge $+5
	jmp .remove
	mov dx,[si+E_VX]
	test dx,dx
	jz .vert
	CALLP BodyMoveX, si, word 0, word 16, word 16
	test ax,ax
	jz .nohit
	neg dx
	mov [si+E_VX],dx
.nohit:
	cmp byte [si+E_TYPE],ET_KOOPA
	jne .vert
	cmp byte [si+E_STATE],ES_WALK
	jne .vert
	lea bx,[si+E_YL]
	call LoadWhole
	mov di,ax
	lea bx,[si+E_XL]
	call LoadWhole
	CALLP SolidRect, ax, di, word 16, word 1
	test ax,ax
	jz .vert
	lea bx,[si+E_XL]
	call LoadWhole
	cmp word [si+E_VX],0
	jl .lk
	add ax,16
	jmp short .chk
.lk:
	dec ax
.chk:
	CALLP SolidRect, ax, di, word 1, word 1
	test ax,ax
	jnz .vert
	neg word [si+E_VX]
.vert:
	cmp byte [si+E_STATE],ES_WALK
	jne .noturn
	cmp byte [si+E_TYPE],ET_MUSH
	je .noturn
	mov di,enemies
	mov cx,E_COUNT
.bl:
	cmp di,si
	je .bn
	mov al,[di+E_TYPE]
	cmp al,ET_GOOMBA
	je .bt
	cmp al,ET_KOOPA
	jne .bn
.bt:
	mov al,[di+E_STATE]
	cmp al,ES_IDLE
	je .bn
	cmp al,ES_FLAT
	je .bn
	call EnemyDist
	test ax,ax
	jz .bn
	cmp word [si+E_VX],0
	jl .vl
	test dx,dx
	jl .bn
	jmp short .turn
.vl:
	test dx,dx
	jge .bn
.turn:
	neg word [si+E_VX]
	jmp short .noturn
.bn:
	add di,E_SIZE
	loop .bl
.noturn:
	cmp byte [si+E_STATE],ES_SLIDE
	jne .nokill
	mov di,enemies
	mov cx,E_COUNT
.kl:
	cmp di,si
	je .kn
	mov al,[di+E_TYPE]
	cmp al,ET_GOOMBA
	je .kt
	cmp al,ET_KOOPA
	jne .kn
.kt:
	cmp byte [di+E_STATE],ES_IDLE
	je .kn
	call EnemyDist
	test ax,ax
	jz .kn
	mov byte [di+E_TYPE],ET_NONE
	CALLP AddScore, word 500
.kn:
	add di,E_SIZE
	loop .kl
.nokill:
	mov ax,[si+E_VY]
	add ax,GRAVITY
	cmp ax,MAXFALL
	jle .g
	mov ax,MAXFALL
.g:
	mov [si+E_VY],ax
	CALLP BodyMoveY, si, word 0, word 16, word 16
	CALLP BodyProbe, si, word 0, word 16
	test ax,ax
	jz .air
	cmp word [si+E_VY],0
	jl .air
	mov word [si+E_VY],0
	mov byte [si+E_YL],0
.air:
	lea bx,[si+E_YL]
	call LoadWhole
	cmp ax,260
	jle .ret
.remove:
	mov byte [si+E_TYPE],ET_NONE
.ret:
	popa
	pop bp
	ret 2
; ResolveEntities : Mario against enemies, shells and mushrooms (Section 5.6)
; -----------------------------------------------------------------------------
; Procedure : ResolveEntities
; Purpose   : Tests AABB overlap between Mario and every active enemy/shell/mushroom and dispatches HandleContact.
; Inputs    : [mario], [enemies]
; Outputs   : Resolves stomps, damage, shell kicks, and mushroom collection
; Registers : None
; -----------------------------------------------------------------------------
ResolveEntities:
	pusha
	mov si,enemies
	mov cx,E_COUNT
.l:
	cmp byte [si+E_TYPE],ET_NONE
	je .n
	mov al,[si+E_STATE]
	cmp al,ES_IDLE
	je .n
	cmp al,ES_FLAT
	je .n
	lea bx,[si+E_XL]
	call LoadWhole
	inc ax
	mov [t_ex],ax
	lea bx,[si+E_YL]
	call LoadWhole
	sub ax,16
	mov [t_ey],ax
	lea bx,[mario+E_XL]
	call LoadWhole
	add ax,2
	mov [t_mx],ax
	call MarioH
	mov [t_mh],ax
	lea bx,[mario+E_YL]
	call LoadWhole
	sub ax,[t_mh]
	mov [t_my],ax
	CALLP Overlap, word [t_mx], word [t_my], word 12, word [t_mh], word [t_ex], word [t_ey], word 14, word 16
	test ax,ax
	jz .n
	call HandleContact
	cmp byte [state],ST_PLAYING
	jne .out
.n:
	add si,E_SIZE
	dec cx
	jnz .l
.out:
	popa
	ret
; IsStomp : AX = 1 if Mario is falling and his previous feet were above the upper half
; -----------------------------------------------------------------------------
; Procedure : IsStomp
; Purpose   : Determines whether Mario's overlap counts as a stomp (falling and previous feet above enemy midpoint).
; Inputs    : [mario+E_VY], [prevfeet], [t_ey]
; Outputs   : AX = 1 if stomp, else 0
; Registers : AX, DX
; -----------------------------------------------------------------------------
IsStomp:
	xor ax,ax
	cmp word [mario+E_VY],0
	jle .o
	mov dx,[t_ey]
	add dx,8
	cmp [prevfeet],dx
	jg .o
	mov ax,1
.o:
	ret
; BounceMario : bounce up after a stomp, feet on top of the enemy
; -----------------------------------------------------------------------------
; Procedure : BounceMario
; Purpose   : Applies upward stomp bounce velocity (higher if Space is held) and places feet atop enemy.
; Inputs    : [keys+K_SPACE], [t_ey]
; Outputs   : Updates [mario+E_VY], [mario+E_YL], clears [onground]
; Registers : None
; -----------------------------------------------------------------------------
BounceMario:
	PSH ax, bx
	mov ax,BOUNCE
	cmp byte [keys+K_SPACE],0
	je .b
	mov ax,BOUNCE_HI
.b:
	mov [mario+E_VY],ax
	lea bx,[mario+E_YL]
	mov ax,[t_ey]
	call StoreWhole
	mov byte [onground],0
	POPS bx, ax
	ret
; AddStomp : score by stomp-chain table, then chain + 1
; -----------------------------------------------------------------------------
; Procedure : AddStomp
; Purpose   : Awards consecutive stomp-chain points from stomptab (or 1-UP at 11+) and increments [chain].
; Inputs    : [chain]
; Outputs   : Updates [score] or [lives], increments [chain]
; Registers : None
; -----------------------------------------------------------------------------
AddStomp:
	PSH ax, bx
	mov bl,[chain]
	xor bh,bh
	cmp bl,10
	jae .up
	shl bx,1
	CALLP AddScore, word [stomptab+bx]
	jmp short .inc
.up:
	call AddLife
.inc:
	cmp byte [chain],200
	jae .o
	inc byte [chain]
.o:
	POPS bx, ax
	ret
; KickShell : SI -> shell ; slide away from Mario, with a short grace time
; -----------------------------------------------------------------------------
; Procedure : KickShell
; Purpose   : Transitions a stationary Koopa shell into ES_SLIDE moving away from Mario with 8-frame grace.
; Inputs    : SI = shell record pointer, [mario+E_XL]
; Outputs   : Sets ES_SLIDE, [SI+E_VX] = +/-SHELL_V, [SI+E_TIMER] = 8
; Registers : None
; -----------------------------------------------------------------------------
KickShell:
	PSH ax, bx, cx
	lea bx,[mario+E_XL]
	call LoadWhole
	mov cx,ax
	lea bx,[si+E_XL]
	call LoadWhole
	mov byte [si+E_STATE],ES_SLIDE
	mov word [si+E_TIMER],KICK_GRACE
	mov word [si+E_VX],SHELL_V
	cmp cx,ax
	jl .o
	mov word [si+E_VX],-SHELL_V
.o:
	POPS cx, bx, ax
	ret
; HandleContact : SI -> enemy overlapping Mario
; -----------------------------------------------------------------------------
; Procedure : HandleContact
; Purpose   : Dispatches contact outcome between Mario and an overlapping entity (mushroom, shell, or enemy).
; Inputs    : SI = overlapping entity record pointer
; Outputs   : Updates Mario HP, score, enemy state, or triggers HurtMario
; Registers : None
; -----------------------------------------------------------------------------
HandleContact:
	pusha
	cmp byte [si+E_TYPE],ET_MUSH
	jne .enemy
	CALLP AddScore, word 1000
	mov byte [hp],2
	mov byte [si+E_TYPE],ET_NONE
	jmp .out
.enemy:
	cmp byte [si+E_STATE],ES_SHELL
	jne .moving
	cmp word [si+E_TIMER],0
	jne .out
	CALLP AddScore, word 400
	call KickShell
	call IsStomp
	test ax,ax
	jz .out
	call BounceMario
	jmp .out
.moving:
	cmp word [si+E_TIMER],0
	jne .out
	call IsStomp
	test ax,ax
	jz .hurt
	call AddStomp
	cmp byte [si+E_TYPE],ET_GOOMBA
	jne .koopa
	mov byte [si+E_STATE],ES_FLAT
	mov word [si+E_TIMER],FLAT_TIME
	mov word [si+E_VX],0
	jmp short .b
.koopa:
	cmp byte [si+E_STATE],ES_SLIDE
	jne .k2
	mov word [si+E_TIMER],KICK_GRACE
.k2:
	mov byte [si+E_STATE],ES_SHELL
	mov word [si+E_VX],0
.b:
	call BounceMario
	jmp short .out
.hurt:
	call HurtMario
.out:
	popa
	ret
