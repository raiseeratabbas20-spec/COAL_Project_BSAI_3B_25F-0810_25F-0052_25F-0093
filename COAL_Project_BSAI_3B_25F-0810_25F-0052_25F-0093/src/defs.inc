; SUPER MARIO ENGINE - NASM, 16-bit real mode .COM   build: nasm -f bin mario.asm -o MARIO.COM
; Run in DOSBox 0.74-3+ (cycles=max). Left/Right move, L-Shift run, Space jump, P pause, Esc title/exit, Up/Down+Enter menu
; Debug keys: F1 time=5, F2 coins=99, F3 Super Mario
; Memory: code+data+stack in one 64KB segment; the 64000-byte frame buffer is a 2nd segment (INT 21h AH=4Ah shrink, AH=48h alloc)
; Fixed point: positions 24-bit (lo word, hi word; whole = hi<<8 | lo>>8), velocities signed 8.8
%macro PSH 1-*
%rep %0
	push %1
%rotate 1
%endrep
%endmacro
%macro CALLP 2-*
%define %%fn %1
%rotate 1
%rep %0-1
	push %1
%rotate 1
%endrep
	call %%fn
%endmacro
%macro POPS 1-*
%rep %0
	pop %1
%rotate 1
%endrep
%endmacro
	cpu 286
	bits 16
	org 100h
SCR_W equ 320
SCR_H equ 200
TILE equ 16
MAP_W equ 60
MAP_H equ 12
MAP_SIZE equ MAP_W*MAP_H
LEVEL_PX equ MAP_W*16
CAM_MAX equ LEVEL_PX-SCR_W
HALF_SCR equ 160
START_X equ 32
GROUND_Y equ 160
POLE_COL equ 55
POLE_X equ POLE_COL*16
POLE_BASE_Y equ 144
MAXX equ LEVEL_PX-16
C_BLACK equ 0
C_SKY equ 1
C_WHITE equ 2
C_RED equ 3
C_DKBROWN equ 4
C_SKIN equ 5
C_BLUE equ 6
C_BRICK equ 7
C_BRICKD equ 8
C_GRASS equ 9
C_DIRT equ 10
C_GOLD equ 11
C_PIPE equ 12
C_PIPEL equ 13
C_PIPED equ 14
C_YELLOW equ 15
C_GREY equ 16
C_QORANGE equ 17
C_TAN equ 18
C_GBROWN equ 19
C_CREAM equ 20
C_SOLIDK equ 21
C_UBROWN equ 22
C_NAVY equ 23
C_ORANGE equ 24
C_DKGREY equ 25
C_CYAN equ 26
C_LTGREEN equ 27
NUM_COLORS equ 28
T_SKY equ 0
T_GROUND equ 1
T_BRICK equ 2
T_QCOIN equ 3
T_QMUSH equ 4
T_EMPTY equ 5
T_PIPETL equ 6
T_PIPETR equ 7
T_PIPEBL equ 8
T_PIPEBR equ 9
T_STAIR equ 10
T_COIN equ 11
T_POLE equ 12
T_POLETOP equ 13
T_CASTLE equ 14
T_BATT equ 15
T_DOOR equ 16
T_DOORB equ 17
K_ESC equ 01h
K_P equ 19h
K_ENTER equ 1Ch
K_LSHIFT equ 2Ah
K_SPACE equ 39h
K_CTRL equ 1Dh
K_Z equ 2Ch
K_X equ 2Dh
K_UP equ 48h
K_LEFT equ 4Bh
K_RIGHT equ 4Dh
K_DOWN equ 50h
K_F1 equ 3Bh
K_F2 equ 3Ch
K_F3 equ 3Dh
ST_TITLE equ 0
ST_PLAYING equ 1
ST_PAUSED equ 2
ST_DYING equ 3
ST_LIFELOST equ 4
ST_WIN equ 5
ST_COMPLETE equ 6
ST_GAMEOVER equ 7
ST_EXIT equ 8
E_TYPE equ 0
E_STATE equ 1
E_XL equ 2
E_XH equ 4
E_YL equ 6
E_YH equ 8
E_VX equ 10
E_TIMER equ 12
E_VY equ 14
E_SIZE equ 16
E_COUNT equ 10
ET_NONE equ 0
ET_GOOMBA equ 1
ET_KOOPA equ 2
ET_MUSH equ 3
ES_IDLE equ 0
ES_WALK equ 1
ES_FLAT equ 2
ES_SHELL equ 3
ES_SLIDE equ 4
ACCEL equ 0030h
FRICTION equ 0020h
MAXWALK equ 0260h
MAXRUN equ 0400h
GRAVITY equ 0040h
JUMPV equ 0FA00h
CUTOFF equ 0FE00h
MAXFALL equ 0400h
BOUNCE equ 0FD00h
BOUNCE_HI equ 0FB80h
DEATHHOP equ 0FB00h
GOOMBA_V equ 0080h
KOOPA_V equ 00C0h
SHELL_V equ 0300h
MUSH_V equ 0100h
INVULN_TIME equ 60
FLAT_TIME equ 30
KICK_GRACE equ 8
LEVEL_TIME equ 300
SEC_STEP equ 100
SEC_LIMIT equ 3034
