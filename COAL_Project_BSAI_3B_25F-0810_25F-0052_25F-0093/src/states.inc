; ---- SCORE, COINS, LIVES   (Module 13) ----
; -----------------------------------------------------------------------------
; Procedure : AddScore
; Purpose   : Adds points to the 32-bit score using ADD/ADC and clamps maximum score to 999,999.
; Inputs    : Stack: points (+4)
; Outputs   : Updates 32-bit [score]
; Registers : None
; -----------------------------------------------------------------------------
AddScore:
	push bp
	mov bp,sp
	push ax
	mov ax,[bp+4]
	add [score],ax
	adc word [score+2],0
	cmp word [score+2],0Fh
	jb .ok
	ja .clamp
	cmp word [score],423Fh
	jbe .ok
.clamp:
	mov word [score+2],0Fh
	mov word [score],423Fh
.ok:
	POPS ax, bp
	ret 2
; AddLife : lives + 1 (max 99)
; -----------------------------------------------------------------------------
; Procedure : AddLife
; Purpose   : Increments [lives] by 1, clamped at maximum 99.
; Inputs    : None
; Outputs   : [lives] = min([lives]+1, 99)
; Registers : None
; -----------------------------------------------------------------------------
AddLife:
	cmp byte [lives],99
	jae .o
	inc byte [lives]
.o:
	ret
; AddCoin : coins + 1 ; at 100 coins -> coins = 0 and one extra life
; -----------------------------------------------------------------------------
; Procedure : AddCoin
; Purpose   : Increments [coins]; at 100 coins resets [coins] to 0 and awards a 1-UP via AddLife.
; Inputs    : None
; Outputs   : Updates [coins] and optionally [lives]
; Registers : None
; -----------------------------------------------------------------------------
AddCoin:
	inc byte [coins]
	cmp byte [coins],100
	jb .o
	mov byte [coins],0
	call AddLife
.o:
	ret
; MarioH : AX = height of Mario's current form (16 small, 32 super)
; -----------------------------------------------------------------------------
; Procedure : MarioH
; Purpose   : Returns Mario's current hitbox/sprite height based on health state.
; Inputs    : [hp] (1 = Small, 2 = Super)
; Outputs   : AX = 16 (Small) or 32 (Super)
; Registers : AX
; -----------------------------------------------------------------------------
MarioH:
	mov ax,16
	cmp byte [hp],2
	jne .o
	mov ax,32
.o:
	ret
; ---- LEVEL / GAME RESET  (Module 15) ----
; -----------------------------------------------------------------------------
; Procedure : ResetLevel
; Purpose   : Restores working map, enemy table, effects, Mario, camera, and 300s clock for a new life.
; Inputs    : None
; Outputs   : Full level state reset while keeping score, coins, and lives
; Registers : None
; -----------------------------------------------------------------------------
ResetLevel:
	PSH ax, cx, si, di, es, cs
	pop es
	cld
	call ResetMap
	mov si,enemies_init
	mov di,enemies
	mov cx,(E_COUNT*E_SIZE)/2
	rep movsw
	mov di,fx
	mov cx,16
	xor ax,ax
	rep stosw
	call ResetMario
	mov word [camx],0
	mov word [time],LEVEL_TIME
	mov word [secacc],0
	mov word [flagy],36
	mov word [winphase],0
	mov word [wintimer],0
	call ClearPressed
	POPS es, di, si, cx, ax
	ret
; NewGame : score 0, coins 0, lives 3, then the level
; -----------------------------------------------------------------------------
; Procedure : NewGame
; Purpose   : Resets score, coins, and lives (3), calls ResetLevel, and enters ST_PLAYING.
; Inputs    : None
; Outputs   : Starts fresh game in ST_PLAYING
; Registers : None
; -----------------------------------------------------------------------------
NewGame:
	mov word [score],0
	mov word [score+2],0
	mov byte [coins],0
	mov byte [lives],3
	call ResetLevel
	mov byte [state],ST_PLAYING
	ret
; ---- STATE HANDLERS  (Module 14) ----
; -----------------------------------------------------------------------------
; Procedure : St_Title
; Purpose   : State handler for Title screen: processes Up/Down/Enter/Esc menu navigation and renders title.
; Inputs    : [keyp], [menuidx]
; Outputs   : Transitions to ST_PLAYING or ST_EXIT
; Registers : AX
; -----------------------------------------------------------------------------
St_Title:
	cmp byte [keyp+K_UP],0
	je .nu
	mov byte [keyp+K_UP],0
	mov byte [menuidx],0
.nu:
	cmp byte [keyp+K_DOWN],0
	je .nd
	mov byte [keyp+K_DOWN],0
	mov byte [menuidx],1
.nd:
	cmp byte [keyp+K_ESC],0
	je .ne
	mov byte [keyp+K_ESC],0
	mov byte [state],ST_EXIT
	ret
.ne:
	cmp byte [keyp+K_ENTER],0
	je .draw
	mov byte [keyp+K_ENTER],0
	cmp byte [menuidx],0
	jne .exit
	call NewGame
	ret
.exit:
	mov byte [state],ST_EXIT
	ret
.draw:
	call DrawTitle
	call FlipFrame
	ret
; ---- PLAYING ----
; -----------------------------------------------------------------------------
; Procedure : St_Playing
; Purpose   : State handler for active gameplay: runs frame pipeline, timers, flag pole check, camera, and render.
; Inputs    : [keyp], [mario], [enemies], [time]
; Outputs   : Advances gameplay by 1 tick; transitions on pause, death, or flag touch
; Registers : AX, BX
; -----------------------------------------------------------------------------
St_Playing:
	cmp byte [keyp+K_ESC],0
	je .noesc
	mov byte [keyp+K_ESC],0
	mov byte [state],ST_TITLE
	mov byte [menuidx],0
	ret
.noesc:
	cmp byte [keyp+K_P],0
	je .nop
	mov byte [keyp+K_P],0
	mov byte [state],ST_PAUSED
	jmp .draw
.nop:
	cmp byte [keyp+K_F1],0
	je .d1
	mov byte [keyp+K_F1],0
	mov word [time],5
	mov word [secacc],0
.d1:
	cmp byte [keyp+K_F2],0
	je .d2
	mov byte [keyp+K_F2],0
	mov byte [coins],99
.d2:
	cmp byte [keyp+K_F3],0
	je .d3
	mov byte [keyp+K_F3],0
	mov byte [hp],2
.d3:
	call UpdateMario
	call UpdateEnemies
	call ResolveEntities
	call CollectCoins
	cmp byte [state],ST_PLAYING
	je $+5
	jmp .draw
	add word [secacc],SEC_STEP
	cmp word [secacc],SEC_LIMIT
	jb .t1
	sub word [secacc],SEC_LIMIT
	dec word [time]
	jnz .t1
	call KillMario
.t1:
	cmp word [invuln],0
	je .t2
	dec word [invuln]
.t2:
	cmp byte [state],ST_PLAYING
	je $+5
	jmp .draw
	lea bx,[mario+E_XL]
	call LoadWhole
	add ax,14
	cmp ax,POLE_X
	jl .camera
	lea bx,[mario+E_YL]
	call LoadWhole
	dec ax
	sar ax,4
	mov bx,100
	cmp ax,8
	jge .pts
	mov bx,400
	cmp ax,6
	jge .pts
	mov bx,800
	cmp ax,5
	jge .pts
	mov bx,2000
	cmp ax,4
	jge .pts
	mov bx,5000
.pts:
	CALLP AddScore, bx
	mov byte [state],ST_WIN
	mov word [winphase],0
	mov word [wintimer],0
	mov word [invuln],0
	mov word [mario+E_VX],0
	mov word [mario+E_VY],0
	mov byte [facing],0
	mov byte [pose],0
	lea bx,[mario+E_XL]
	mov ax,POLE_X-8
	call StoreWhole
	jmp .draw
.camera:
	call UpdateCamera
	call UpdateFx
.draw:
	call DrawWorld
	cmp byte [state],ST_PAUSED
	jne .fl
	call DrawPauseBox
.fl:
	call FlipFrame
	ret
; ---- PAUSED ----
; -----------------------------------------------------------------------------
; Procedure : St_Paused
; Purpose   : State handler for Paused state: freezes simulation/clock and waits for P (resume) or Esc (title).
; Inputs    : [keyp]
; Outputs   : Transitions to ST_PLAYING or ST_TITLE
; Registers : None
; -----------------------------------------------------------------------------
St_Paused:
	cmp byte [keyp+K_ESC],0
	je .ne
	mov byte [keyp+K_ESC],0
	mov byte [state],ST_TITLE
	mov byte [menuidx],0
	ret
.ne:
	cmp byte [keyp+K_P],0
	je .d
	mov byte [keyp+K_P],0
	mov byte [state],ST_PLAYING
.d:
	call DrawWorld
	cmp byte [state],ST_PAUSED
	jne .f
	call DrawPauseBox
.f:
	call FlipFrame
	ret
; ---- DYING : death animation, no collisions ----
; -----------------------------------------------------------------------------
; Procedure : St_Dying
; Purpose   : State handler for death animation: drops Mario off screen with gravity, then goes to LifeLost/GameOver.
; Inputs    : [dytimer], [mario+E_VY], [lives]
; Outputs   : Decrements [lives]; transitions to ST_LIFELOST or ST_GAMEOVER
; Registers : AX
; -----------------------------------------------------------------------------
St_Dying:
	inc word [dytimer]
	mov byte [pose],2
	mov ax,[mario+E_VY]
	add ax,GRAVITY
	cmp ax,MAXFALL
	jle .g
	mov ax,MAXFALL
.g:
	mov [mario+E_VY],ax
	lea bx,[mario+E_YL]
	call AddVel
	call UpdateFx
	cmp word [dytimer],30
	jb .draw
	lea bx,[mario+E_YL]
	call LoadWhole
	cmp ax,210
	jl .chk
	jmp short .done
.chk:
	cmp word [dytimer],150
	jb .draw
.done:
	mov word [lltimer],0
	dec byte [lives]
	jnz .ll
	mov byte [state],ST_GAMEOVER
	jmp short .draw
.ll:
	mov byte [state],ST_LIFELOST
.draw:
	cmp byte [state],ST_DYING
	jne .o
	call DrawWorld
	call FlipFrame
.o:
	ret
; ---- LIFE LOST ----
; -----------------------------------------------------------------------------
; Procedure : St_LifeLost
; Purpose   : State handler for 2-second Life-Lost screen before resetting level and resuming play.
; Inputs    : [lltimer]
; Outputs   : Calls ResetLevel and transitions to ST_PLAYING after 60 ticks
; Registers : None
; -----------------------------------------------------------------------------
St_LifeLost:
	inc word [lltimer]
	cmp word [lltimer],60
	jb .d
	call ResetLevel
	mov byte [state],ST_PLAYING
	ret
.d:
	call DrawLifeLost
	call FlipFrame
	ret
; ---- WIN SEQUENCE : slide down the pole, walk to the castle ----
; -----------------------------------------------------------------------------
; Procedure : St_Win
; Purpose   : State handler for Flag Pole sequence: slides Mario down pole, walks to castle, awards time bonus.
; Inputs    : [winphase], [wintimer], [time]
; Outputs   : Adds time*50 bonus and transitions to ST_COMPLETE
; Registers : AX, BX
; -----------------------------------------------------------------------------
St_Win:
	inc word [wintimer]
	cmp word [winphase],0
	jne .p1
	lea bx,[mario+E_YL]
	call LoadWhole
	add ax,3
	cmp ax,POLE_BASE_Y
	jl .s0
	mov ax,POLE_BASE_Y
	mov word [winphase],1
	mov word [wintimer],0
.s0:
	call StoreWhole
	cmp word [flagy],128
	jge .draw
	add word [flagy],3
	jmp .draw
.p1:
	cmp word [winphase],1
	jne .p2
	cmp word [wintimer],12
	jb .draw
	mov word [winphase],2
	lea bx,[mario+E_XL]
	mov ax,POLE_X+16
	call StoreWhole
	lea bx,[mario+E_YL]
	mov ax,GROUND_Y
	call StoreWhole
	jmp .draw
.p2:
	lea bx,[mario+E_XL]
	call LoadWhole
	inc ax
	call StoreWhole
	mov bl,byte [wintimer]
	shr bl,2
	and bl,1
	mov byte [pose],bl
	cmp ax,926
	jl .draw
	mov ax,[score]
	mov [lc_pre],ax
	mov ax,[score+2]
	mov [lc_pre+2],ax
	mov ax,[time]
	mov bx,50
	mul bx
	mov [lc_bonus],ax
	CALLP AddScore, ax
	mov byte [state],ST_COMPLETE
	call ClearPressed
	ret
.draw:
	call DrawWorld
	call FlipFrame
	ret
; ---- LEVEL COMPLETE ----
; -----------------------------------------------------------------------------
; Procedure : St_Complete
; Purpose   : State handler for Level Complete screen: waits for Enter to return to Title screen.
; Inputs    : [keyp+K_ENTER]
; Outputs   : Transitions to ST_TITLE
; Registers : None
; -----------------------------------------------------------------------------
St_Complete:
	cmp byte [keyp+K_ENTER],0
	je .d
	mov byte [keyp+K_ENTER],0
	mov byte [state],ST_TITLE
	mov byte [menuidx],0
	ret
.d:
	call DrawComplete
	call FlipFrame
	ret
; ---- GAME OVER ----
; -----------------------------------------------------------------------------
; Procedure : St_GameOver
; Purpose   : State handler for Game Over screen: waits for Enter or Esc to return to Title screen.
; Inputs    : [keyp]
; Outputs   : Transitions to ST_TITLE
; Registers : None
; -----------------------------------------------------------------------------
St_GameOver:
	cmp byte [keyp+K_ENTER],0
	jne .go
	cmp byte [keyp+K_ESC],0
	je .d
.go:
	mov byte [keyp+K_ENTER],0
	mov byte [keyp+K_ESC],0
	mov byte [state],ST_TITLE
	mov byte [menuidx],0
	ret
.d:
	call DrawGameOver
	call FlipFrame
	ret
; -----------------------------------------------------------------------------
; Procedure : St_Exit
; Purpose   : No-op state handler prior to QuitGame vector restoration.
; Inputs    : None
; Outputs   : None
; Registers : None
; -----------------------------------------------------------------------------
St_Exit:
	ret
; ---- RENDERING ----
; -----------------------------------------------------------------------------
; Procedure : DrawWorld
; Purpose   : Composites sky, visible map tiles, flag, entities, pop-up effects, Mario, and HUD into frame buffer.
; Inputs    : All world state variables
; Outputs   : Complete gameplay frame rendered in [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
DrawWorld:
	call ClearFrame
	call DrawMap
	call DrawFlag
	call DrawEntities
	call DrawFx
	call DrawMario
	call DrawHUD
	ret
; DrawMap : visible 20 columns + 1 partial column, scrolled by camx mod 16
; -----------------------------------------------------------------------------
; Procedure : DrawMap
; Purpose   : Renders the 20 visible tile columns + 1 partial column scrolled smoothly by camx mod 16.
; Inputs    : [camx], [wmap], [tilespr]
; Outputs   : Visible level tiles drawn to [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
DrawMap:
	pusha
	mov ax,[camx]
	mov dx,ax
	and dx,15
	mov [t_off],dx
	shr ax,4
	mov si,ax
	xor di,di
.cl:
	cmp si,MAP_W
	jge .done
	mov ax,di
	shl ax,4
	sub ax,[t_off]
	mov dx,ax
	mov cx,1
.rl:
	mov bx,cx
	shl bx,6
	mov ax,cx
	shl ax,2
	sub bx,ax
	add bx,si
	mov al,[wmap+bx]
	test al,al
	jz .nr
	cmp al,T_GROUND
	jne .ns
	cmp cx,11
	jne .ns
	mov al,18
.ns:
	xor ah,ah
	mov bx,ax
	shl bx,1
	mov bx,[tilespr+bx]
	push dx
	mov ax,cx
	shl ax,4
	CALLP DrawSprite, ax, bx, word 0, word 16
.nr:
	inc cx
	cmp cx,MAP_H
	jb .rl
	inc si
	inc di
	cmp di,21
	jb .cl
.done:
	popa
	ret
; DrawFlag : the white flag on the pole
; -----------------------------------------------------------------------------
; Procedure : DrawFlag
; Purpose   : Draws the descending white triangular flag on the end-of-level flagpole.
; Inputs    : [flagy], [camx]
; Outputs   : Flag drawn to [fbseg] if visible
; Registers : None
; -----------------------------------------------------------------------------
DrawFlag:
	pusha
	mov ax,POLE_X+7
	sub ax,[camx]
	mov si,ax
	cmp si,-20
	jle .o
	cmp si,340
	jge .o
	mov cx,6
	mov di,[flagy]
	mov bx,13
	mov dx,si
	sub dx,14
.l:
	CALLP FillRect, dx, di, bx, word 2, word C_WHITE
	inc dx
	inc dx
	sub bx,2
	add di,2
	loop .l
.o:
	popa
	ret
; DrawEntities : enemies, shells, mushrooms (only those on the screen)
; -----------------------------------------------------------------------------
; Procedure : DrawEntities
; Purpose   : Renders visible enemies, shells, and mushrooms with animation and horizontal direction mirroring.
; Inputs    : [enemies], [camx], [ticks]
; Outputs   : Visible entities drawn to [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
DrawEntities:
	pusha
	mov si,enemies
	mov cx,E_COUNT
.l:
	cmp byte [si+E_TYPE],ET_NONE
	je .n
	lea bx,[si+E_XL]
	call LoadWhole
	sub ax,[camx]
	mov [t_x],ax
	cmp ax,-16
	jle .n
	cmp ax,SCR_W
	jge .n
	lea bx,[si+E_YL]
	call LoadWhole
	sub ax,16
	mov [t_y],ax
	xor dx,dx
	mov al,[si+E_TYPE]
	cmp al,ET_GOOMBA
	je .goomba
	cmp al,ET_KOOPA
	je .koopa
	mov bx,spr_mush
	jmp short .draw
.goomba:
	mov bx,spr_goomba_flat
	cmp byte [si+E_STATE],ES_FLAT
	je .draw
	mov bx,spr_goomba
	mov dx,[ticks]
	shr dx,3
	and dx,1
	jmp short .draw
.koopa:
	mov bx,spr_shell
	cmp byte [si+E_STATE],ES_SHELL
	je .draw
	cmp byte [si+E_STATE],ES_SLIDE
	je .draw
	mov bx,spr_koopa
	cmp word [si+E_VX],0
	jle .draw
	mov dx,1
.draw:
	CALLP DrawSprite, word [t_x], word [t_y], bx, dx, word 16
.n:
	add si,E_SIZE
	dec cx
	jz $+5
	jmp .l
	popa
	ret
; DrawFx : coin pop-ups and the "200" score pop-up
; -----------------------------------------------------------------------------
; Procedure : DrawFx
; Purpose   : Renders rising coin sprites and '200' score pop-ups above triggered '?' blocks.
; Inputs    : [fx], [camx]
; Outputs   : Active pop-ups drawn to [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
DrawFx:
	pusha
	mov si,fx
	mov cx,4
.l:
	cmp byte [si],0
	je .n
	mov ax,[si+2]
	sub ax,[camx]
	mov dx,[si+4]
	sub dx,16
	mov bx,[si+6]
	cmp bx,12
	jae .txt
	shl bx,2
	sub dx,bx
	CALLP DrawSprite, ax, dx, word spr_coin, word 0, word 16
	jmp short .n
.txt:
	sub dx,48
	CALLP DrawNumber, ax, dx, word 200, word 0, word 3, word C_WHITE, word 1
.n:
	add si,8
	dec cx
	jnz .l
	popa
	ret
; DrawMario : form/pose sprite, mirrored when facing left, blinking while invulnerable
; -----------------------------------------------------------------------------
; Procedure : DrawMario
; Purpose   : Draws Mario's current form/pose sprite with mirroring and alternate-frame invulnerability blink.
; Inputs    : [mario], [hp], [pose], [facing], [invuln], [camx]
; Outputs   : Mario sprite drawn to [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
DrawMario:
	pusha
	cmp word [invuln],0
	je .vis
	test word [invuln],1
	jnz .o
.vis:
	lea bx,[mario+E_XL]
	call LoadWhole
	sub ax,[camx]
	mov si,ax
	call MarioH
	mov cx,ax
	lea bx,[mario+E_YL]
	call LoadWhole
	sub ax,cx
	mov di,ax
	xor bh,bh
	mov bl,[pose]
	shl bx,1
	mov dx,[marios+bx]
	cmp cx,32
	jne .sm
	mov dx,[mariob+bx]
.sm:
	xor ax,ax
	cmp byte [facing],0
	je .nf
	mov ax,1
.nf:
	CALLP DrawSprite, si, di, dx, ax, cx
.o:
	popa
	ret
; DrawHUD : SCORE COINS WORLD TIME LIVES HEALTH in the top 16-pixel strip
; -----------------------------------------------------------------------------
; Procedure : DrawHUD
; Purpose   : Draws the top 16-pixel status bar (SCORE, COINS, WORLD, TIME with hurry blink, LIVES, HEALTH).
; Inputs    : [score], [coins], [time], [lives], [hp], [ticks]
; Outputs   : HUD strip rendered in [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
DrawHUD:
	pusha
	CALLP FillRect, word 0, word 0, word SCR_W, word 16, word C_BLACK
	CALLP DrawString, word 4, word 0, word s_score, word C_YELLOW, word 1
	CALLP DrawNumber, word 4, word 8, word [score], word [score+2], word 6, word C_WHITE, word 1
	CALLP DrawString, word 64, word 0, word s_coins, word C_YELLOW, word 1
	CALLP DrawString, word 64, word 8, word s_x, word C_WHITE, word 1
	mov al,[coins]
	xor ah,ah
	CALLP DrawNumber, word 72, word 8, ax, word 0, word 2, word C_WHITE, word 1
	CALLP DrawString, word 116, word 0, word s_world, word C_YELLOW, word 1
	CALLP DrawString, word 116, word 8, word s_w11, word C_WHITE, word 1
	CALLP DrawString, word 164, word 0, word s_time, word C_YELLOW, word 1
	mov bx,C_WHITE
	cmp word [time],100
	jae .tc
	test word [ticks],8
	jz .tc
	mov bx,C_RED
.tc:
	CALLP DrawNumber, word 164, word 8, word [time], word 0, word 3, bx, word 1
	CALLP DrawString, word 208, word 0, word s_lives, word C_YELLOW, word 1
	CALLP DrawString, word 208, word 8, word s_x, word C_WHITE, word 1
	mov al,[lives]
	xor ah,ah
	CALLP DrawNumber, word 216, word 8, ax, word 0, word 2, word C_WHITE, word 1
	CALLP DrawString, word 264, word 0, word s_health, word C_YELLOW, word 1
	CALLP DrawGlyph, word 268, word 8, cs, word heartbits, word C_RED, word 1
	mov bx,C_RED
	cmp byte [hp],2
	jae .h2
	mov bx,C_DKGREY
.h2:
	CALLP DrawGlyph, word 282, word 8, cs, word heartbits, bx, word 1
	popa
	ret
; DrawBox(x, y, w, h, border, fill)  ret 12
; -----------------------------------------------------------------------------
; Procedure : DrawBox
; Purpose   : Draws a bordered rectangular dialog panel using two nested FillRect calls.
; Inputs    : Stack: x (+14), y (+12), w (+10), h (+8), border (+6), fill (+4)
; Outputs   : Bordered box drawn to [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
DrawBox:
	push bp
	mov bp,sp
	CALLP FillRect, ax, word [bp+14], word [bp+12], word [bp+10], word [bp+8], word [bp+6]
	mov ax,[bp+14]
	inc ax
	inc ax
	push ax
	mov ax,[bp+12]
	inc ax
	inc ax
	push ax
	mov ax,[bp+10]
	sub ax,4
	push ax
	mov ax,[bp+8]
	sub ax,4
	CALLP FillRect, ax, word [bp+4]
	POPS ax, bp
	ret 12
; -----------------------------------------------------------------------------
; Procedure : DrawPauseBox
; Purpose   : Draws the centered 'PAUSED / Press P to resume' overlay dialog.
; Inputs    : None
; Outputs   : Pause dialog drawn to [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
DrawPauseBox:
	CALLP DrawBox, word 80, word 80, word 160, word 40, word C_WHITE, word C_BLACK
	CALLP DrawStringC, word 86, word s_paused, word C_YELLOW, word 2
	CALLP DrawStringC, word 106, word s_resume, word C_WHITE, word 1
	ret
; ---------------------------------------------------------------------------
; -----------------------------------------------------------------------------
; Procedure : DrawTitle
; Purpose   : Renders the Title screen with brick border, title banner, menu cursor, sprites, and team credits.
; Inputs    : [menuidx]
; Outputs   : Title screen rendered in [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
DrawTitle:
	call ClearFrame
	xor si,si
.top:
	CALLP DrawSprite, si, word 0, word spr_t_brick, word 0, word 16
	CALLP DrawSprite, si, word 160, word spr_t_ground, word 0, word 16
	CALLP DrawSprite, si, word 176, word spr_t_dirt, word 0, word 16
	add si,16
	cmp si,SCR_W
	jb .top
	mov si,16
.side:
	CALLP DrawSprite, word 0, si, word spr_t_brick, word 0, word 16
	CALLP DrawSprite, word 304, si, word spr_t_brick, word 0, word 16
	add si,16
	cmp si,160
	jb .side
	CALLP DrawString, word 31, word 38, word s_super, word C_BLACK, word 3
	CALLP DrawString, word 28, word 35, word s_super, word C_RED, word 3
	CALLP DrawStringC, word 66, word s_engine, word C_WHITE, word 2
	CALLP DrawBox, word 96, word 98, word 128, word 52, word C_WHITE, word C_BLACK
	mov bx,C_WHITE
	cmp byte [menuidx],0
	jne .m0
	mov bx,C_YELLOW
.m0:
	CALLP DrawString, word 120, word 110, word s_start, bx, word 1
	mov bx,C_WHITE
	cmp byte [menuidx],1
	jne .m1
	mov bx,C_YELLOW
.m1:
	CALLP DrawString, word 120, word 130, word s_exit, bx, word 1
	mov ax,110
	cmp byte [menuidx],0
	je .mk
	mov ax,130
.mk:
	CALLP DrawString, word 106, ax, word s_arrow, word C_YELLOW, word 1
	CALLP DrawSprite, word 24, word 144, word spr_ms_stand, word 0, word 16
	CALLP DrawSprite, word 270, word 144, word spr_goomba, word 0, word 16
	CALLP DrawStringC, word 172, word s_group, word C_WHITE, word 1
	ret
; -----------------------------------------------------------------------------
; Procedure : DrawLifeLost
; Purpose   : Renders the Life-Lost intermission screen showing WORLD 1-1, Mario icon, and remaining lives.
; Inputs    : [lives]
; Outputs   : Life-lost screen rendered in [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
DrawLifeLost:
	CALLP FillRect, word 0, word 0, word SCR_W, word SCR_H, word C_BLACK
	CALLP DrawStringC, word 56, word s_worldline, word C_WHITE, word 2
	CALLP DrawSprite, word 128, word 88, word spr_ms_stand, word 0, word 16
	CALLP DrawString, word 160, word 88, word s_x, word C_WHITE, word 2
	mov al,[lives]
	xor ah,ah
	CALLP DrawNumber, word 184, word 88, ax, word 0, word 2, word C_WHITE, word 2
	CALLP DrawStringC, word 132, word s_livesleft, word C_YELLOW, word 1
	ret
; -----------------------------------------------------------------------------
; Procedure : DrawGameOver
; Purpose   : Renders the Game Over summary box with final score, coins, time, and return prompt.
; Inputs    : [score], [coins], [time]
; Outputs   : Game Over screen rendered in [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
DrawGameOver:
	CALLP FillRect, word 0, word 0, word SCR_W, word SCR_H, word C_BLACK
	CALLP DrawBox, word 24, word 24, word 272, word 152, word C_RED, word C_BLACK
	CALLP DrawStringC, word 44, word s_gameover, word C_RED, word 3
	CALLP DrawString, word 88, word 90, word s_final, word C_WHITE, word 1
	CALLP DrawNumber, word 192, word 90, word [score], word [score+2], word 6, word C_WHITE, word 1
	CALLP DrawString, word 88, word 108, word s_coinsc, word C_YELLOW, word 1
	mov al,[coins]
	xor ah,ah
	CALLP DrawNumber, word 152, word 108, ax, word 0, word 2, word C_YELLOW, word 1
	CALLP DrawString, word 184, word 108, word s_timego, word C_YELLOW, word 1
	CALLP DrawNumber, word 232, word 108, word [time], word 0, word 3, word C_YELLOW, word 1
	CALLP DrawStringC, word 138, word s_enter, word C_LTGREEN, word 1
	ret
; -----------------------------------------------------------------------------
; Procedure : DrawComplete
; Purpose   : Renders the Level Complete tally screen with pre-bonus score, coins, time x 50 bonus, and final score.
; Inputs    : [lc_pre], [coins], [time], [lc_bonus], [score]
; Outputs   : Level Complete screen rendered in [fbseg]
; Registers : None
; -----------------------------------------------------------------------------
DrawComplete:
	CALLP FillRect, word 0, word 0, word SCR_W, word SCR_H, word C_BLACK
	CALLP DrawBox, word 24, word 24, word 272, word 152, word C_GOLD, word C_NAVY
	CALLP DrawStringC, word 36, word s_complete, word C_GOLD, word 2
	CALLP DrawString, word 64, word 68, word s_scorel, word C_WHITE, word 1
	CALLP DrawNumber, word 176, word 68, word [lc_pre], word [lc_pre+2], word 6, word C_WHITE, word 1
	CALLP DrawString, word 64, word 84, word s_coinsl, word C_WHITE, word 1
	mov al,[coins]
	xor ah,ah
	CALLP DrawNumber, word 176, word 84, ax, word 0, word 2, word C_WHITE, word 1
	CALLP DrawString, word 64, word 100, word s_timel, word C_WHITE, word 1
	CALLP DrawNumber, word 152, word 100, word [time], word 0, word 3, word C_WHITE, word 1
	CALLP DrawString, word 184, word 100, word s_x50, word C_WHITE, word 1
	CALLP DrawString, word 64, word 116, word s_bonus, word C_YELLOW, word 1
	CALLP DrawNumber, word 176, word 116, word [lc_bonus], word 0, word 5, word C_YELLOW, word 1
	CALLP DrawString, word 64, word 132, word s_finall, word C_GOLD, word 1
	CALLP DrawNumber, word 176, word 132, word [score], word [score+2], word 6, word C_GOLD, word 1
	CALLP DrawStringC, word 156, word s_cont, word C_LTGREEN, word 1
	ret
psp_seg dw 0
fbseg dw 0
fontseg dw 0
fontoff dw 0
ticks dw 0
lastticks dw 0
chainacc db 0
e0flag db 0
oldint08 dd 0
oldint09 dd 0
state db 0
menuidx db 0
score dd 0
coins db 0
lives db 3
time dw 300
secacc dw 0
camx dw 0
hp db 1
invuln dw 0
chain db 0
onground db 1
facing db 0
pose db 0
animc db 0
jbuf db 0
prevfeet dw 0
hit_col dw 0
hit_row dw 0
dytimer dw 0
lltimer dw 0
winphase dw 0
wintimer dw 0
flagy dw 36
lc_pre dd 0
lc_bonus dw 0
t_ex dw 0
t_ey dw 0
t_mx dw 0
t_my dw 0
t_mh dw 0
t_x dw 0
t_y dw 0
t_off dw 0
t_tx0 dw 0
t_tx1 dw 0
t_ty1 dw 0
mario times E_SIZE db 0
keys times 128 db 0
keyp times 128 db 0
statetab dw St_Title, St_Playing, St_Paused, St_Dying, St_LifeLost
	dw St_Win, St_Complete, St_GameOver, St_Exit
stomptab dw 100,200,400,500,800,1000,2000,4000,5000,8000
marios dw spr_ms_stand, spr_ms_run, spr_ms_jump
mariob dw spr_mb_stand, spr_mb_run, spr_mb_jump
tilespr dw 0, spr_t_ground, spr_t_brick, spr_t_q, spr_t_q, spr_t_empty
	dw spr_t_pipetl, spr_t_pipetr, spr_t_pipebl, spr_t_pipebr, spr_t_stair
	dw spr_coin, spr_t_pole, spr_t_poletop, spr_t_castle, spr_t_batt
	dw spr_t_door, spr_t_doorb, spr_t_dirt
heartbits db 01100110b,11111111b,11111111b,11111111b,01111110b,00111100b,00011000b,00000000b
tilechars db ".GB?ME()[]So|Fc^Dd"
TILECHARS_LEN equ $-tilechars
charmap db '.',C_BLACK, 'R',C_RED, 'S',C_SKIN, 'N',C_DKBROWN, 'B',C_BLUE
	db 'K',C_SOLIDK, 'Y',C_YELLOW, 'W',C_WHITE, 'G',C_GRASS, 'g',C_PIPED
	db 'L',C_PIPEL, 'D',C_DIRT, 'm',C_BRICKD, 'r',C_BRICK, 'o',C_GOLD
	db 'q',C_QORANGE, 't',C_TAN, 'b',C_GBROWN, 'c',C_CREAM, 'u',C_UBROWN
	db 'P',C_PIPE, 'e',C_GREY
	db 0
palette db  0, 0, 0
	db 23,37,63
	db 63,63,63
	db 54,10, 0
	db 26,12, 0
	db 63,47,44
	db 0,22,62
	db 50,19, 3
	db 28,12, 0
	db 0,42, 0
	db 47,25, 5
	db 63,47, 0
	db 0,42, 0
	db 32,58, 4
	db 0,22, 0
	db 63,63, 0
	db 38,38,38
	db 63,38,14
	db 50,40,24
	db 40,21, 6
	db 63,57,40
	db 0, 0, 0
	db 38,25,10
	db 0, 0,16
	db 63,30, 0
	db 20,20,20
	db 0,50,50
	db 30,63,30
msg_nomem db "Not enough memory.",13,10,"$"
msg_bye db "Thanks for playing SUPER MARIO ENGINE.",13,10,"$"
s_score db "SCORE",0
s_coins db "COINS",0
s_world db "WORLD",0
s_w11 db "1-1",0
s_time db "TIME",0
s_lives db "LIVES",0
s_health db "HEALTH",0
s_x db "x",0
s_paused db "PAUSED",0
s_resume db "Press P to resume",0
s_super db "SUPER MARIO",0
s_engine db "E N G I N E",0
s_start db "START GAME",0
s_exit db "EXIT",0
s_arrow db ">",0
s_group db "Seerat 0810 | Ammar 0052 | Wahab 0093",0
s_livesleft db "LIVES LEFT",0
s_timego db "Time:",0
s_worldline db "WORLD 1-1",0
s_gameover db "GAME OVER",0
s_final db "Final Score:",0
s_coinsc db "Coins:",0
s_enter db "Press ENTER for the title",0
s_complete db "LEVEL COMPLETE!",0
s_scorel db "SCORE",0
s_coinsl db "COINS    x",0
s_timel db "TIME LEFT",0
s_x50 db "x 50",0
s_bonus db "BONUS   +",0
s_finall db "FINAL SCORE",0
s_cont db "Press ENTER to continue",0
%macro ENEMY 3
	db %1, ES_IDLE
	dw ((%2)&255)<<8, (%2)>>8
	dw ((%3)&255)<<8, (%3)>>8
	dw 0, 0, 0
%endmacro
enemies_init:
	ENEMY ET_GOOMBA, 14*16, GROUND_Y
	ENEMY ET_GOOMBA, 26*16, GROUND_Y
	ENEMY ET_GOOMBA, 34*16, GROUND_Y
	ENEMY ET_GOOMBA, 48*16, GROUND_Y
	ENEMY ET_KOOPA,  31*16, GROUND_Y
	ENEMY ET_KOOPA,  46*16, GROUND_Y
	times 4*E_SIZE db 0
