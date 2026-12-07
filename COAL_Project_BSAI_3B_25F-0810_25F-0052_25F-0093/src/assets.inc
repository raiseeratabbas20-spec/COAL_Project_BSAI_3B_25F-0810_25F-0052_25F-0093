; InitCharTab : builds the 128-entry sprite-character -> palette-index table.
; -----------------------------------------------------------------------------
; Procedure : InitCharTab
; Purpose   : Populates the 128-byte ASCII-to-palette lookup table (ctab) used by XLATB during sprite rendering.
; Inputs    : charmap table in DS
; Outputs   : ctab[ascii] = palette color index
; Registers : None
; -----------------------------------------------------------------------------
InitCharTab:
	PSH ax, bx, cx, di, si, es, cs
	pop es
	cld
	mov di,ctab
	mov cx,64
	xor ax,ax
	rep stosw
	mov si,charmap
.l:
	mov al,[si]
	test al,al
	jz .d
	xor bh,bh
	mov bl,al
	mov al,[si+1]
	mov [ctab+bx],al
	add si,2
	jmp .l
.d:
	POPS es, si, di, cx, bx, ax
	ret
; InitMap : translates levelsrc (characters) into tile codes in omap, using
; -----------------------------------------------------------------------------
; Procedure : InitMap
; Purpose   : Converts ASCII level layout (levelsrc) into numeric tile codes in omap and copies to wmap.
; Inputs    : levelsrc (60x12 ASCII map), tilechars legend
; Outputs   : Populates omap and wmap (720 bytes each)
; Registers : None
; -----------------------------------------------------------------------------
InitMap:
	PSH ax, bx, cx, di, si, es, cs
	pop es
	cld
	mov si,levelsrc
	push dx
	mov bx,omap
	mov dx,MAP_SIZE
.l:
	lodsb
	mov di,tilechars
	mov cx,TILECHARS_LEN
	repne scasb
	jne .bad
	mov ax,TILECHARS_LEN
	sub ax,cx
	dec ax
	jmp short .st
.bad:
	xor ax,ax
.st:
	mov [bx],al
	inc bx
	dec dx
	jnz .l
	POPS dx, es, si, di, cx, bx, ax
	call ResetMap
	ret
; ResetMap : working map := original map (one REP MOVSW).  Changes: none
; -----------------------------------------------------------------------------
; Procedure : ResetMap
; Purpose   : Restores working map (wmap) from original map (omap) using REP MOVSW for instant level restart.
; Inputs    : omap (720 bytes)
; Outputs   : wmap = omap
; Registers : None
; -----------------------------------------------------------------------------
ResetMap:
	PSH cx, si, di, es, cs
	pop es
	cld
	mov si,omap
	mov di,wmap
	mov cx,MAP_SIZE/2
	rep movsw
	POPS es, di, si, cx
	ret
; ===== generated sprite data: 16 chars per row, '.' = transparent =====
spr_ms_stand:
	db "....RRRRR.......","...RRRRRRRRR....","...NNNSSKS......","..NSNSSSKSSS...."
	db "..NSNNSSSKSSS...","..NNSSSSKKKK....","....SSSSSSS.....","...RRBRRR......."
	db "..RRRBRRBRRR....",".RRRRBBBBRRRR...",".SSRBYBBYBRSS...",".SSSBBBBBBBSS..."
	db ".SSBBBBBBBBBSS..","...BBB..BBB.....","..NNN....NNN....",".NNNN....NNNN..."
spr_ms_run:
	db "......RRRRR.....",".....RRRRRRRRR..",".....NNNSSKS....","....NSNSSSKSSS.."
	db "....NSNNSSSKSSS.","....NNSSSSKKKK..","......SSSSSSS...",".....RRBRRRR...."
	db "....RRRBRRBRR...","...SSRRBBBBR....","..SSSBBBBYBB....","..SSBBBBBBBBB..."
	db "...BBBBBBBBBB...","...BBB..BBBB....","..NNN.....NNN...",".NNNN.....NNNN.."
spr_ms_jump:
	db ".........SS.....","....RRRRRSSS....","...RRRRRRRRRS...","...NNNSSKS.SS..."
	db "..NSNSSSKSSS....","..NSNNSSSKSSS...","..NNSSSSKKKK....","...RSSSSSSS....."
	db "..RRRBRRBR.NN...",".RRRRRBBBBNNN...","SSRRBBYBBBBNN...","SSSBBBBBBBBBB..."
	db ".SSBBBBBBBBBB...","..BBBB..BBBB....",".NNNN....NNN....","NNNNN....NNNN..."
spr_mb_stand:
	db "....RRRRR......."
	times 2 db "...RRRRRRRRR...."
	db "...NNNSSKS......","..NSNSSSKSSS....","..NSNNSSSKSSS...","..NNSSSSKKKK...."
	db "....SSSSSSS.....","...SSSSSSSSS....","..RRRBRRRBRR....",".RRRRBRRRBRRR..."
	db "RRRRRBBBBBRRRR..","SSRRBYBBYBRRSS..","SSSBBBBBBBBSSS..","SSBBBBBBBBBBSS.."
	times 2 db "..BBBBBBBBBB...."
	times 2 db ".BBBBBBBBBBBB..."
	times 2 db ".BBBB....BBBB..."
	times 3 db ".BBB......BBB..."
	db ".NNN......NNN..."
	times 4 db "NNNNN....NNNNN.."
	times 3 db "................"
spr_mb_run:
	db "......RRRRR....."
	times 2 db ".....RRRRRRRRR.."
	db ".....NNNSSKS....","....NSNSSSKSSS..","....NSNNSSSKSSS.","....NNSSSSKKKK.."
	db "......SSSSSSS...",".....SSSSSSSS...","....RRRBRRBRR...","...RRRRBRRBRRR.."
	db "..SSRRRBBBBRR...",".SSSRBYBBYBB....",".SSSBBBBBBBB....","..SSBBBBBBBBB..."
	times 2 db "....BBBBBBBBB..."
	times 2 db "...BBBBBBBBBB..."
	db "...BBBB..BBBB...","...BBB....BBB...","..BBB......BBB..","..BBB......NNN.."
	db ".NNN.....NNNNN..","NNNNN....NNNNN..","NNNNN....NNNN...","NNNN............"
	times 5 db "................"
spr_mb_jump:
	db ".........SS.....","....RRRRRSSS....","...RRRRRRRRRS...","...RRRRRRRRRSS.."
	db "...NNNSSKS..S...","..NSNSSSKSSS....","..NSNNSSSKSSS...","..NNSSSSKKKK...."
	db "...RSSSSSSS.....","..RRRBRRBRR.....",".RRRRRBBBBRNN...","SSRRBBYBBYBNNN.."
	db "SSSBBBBBBBBNN...","SSSBBBBBBBBB....",".SBBBBBBBBBB....","..BBBBBBBBBB...."
	db "..BBBBBBBBBBB...",".BBBBBBBBBBBB...",".BBBBB..BBBBB...",".BBBB....BBBB..."
	db "BBBB......BBB..."
	times 2 db "BBB.......BBB..."
	db "NNN.......NNNN.."
	times 2 db "NNNN.....NNNNN.."
	db "NNN.......NNNN.."
	times 5 db "................"
spr_goomba:
	db "................","......bbbb......","....bbbbbbbb....","...bbbbbbbbbb..."
	db "..bbKbbbbbbKbb..","..bbbKKbbKKbbb..",".bbWWWKbbKWWWbb.",".bbWKWKbbKWKWbb."
	db ".bbWWWbbbbWWWbb.",".bbbbbbbbbbbbbb.","..bbbbbbbbbbbb..","....cccccccc...."
	db "...ccccccccccc..","..KKKKccccKKKK..","..KKKKK..KKKKK..","...KKK....KKK..."
spr_goomba_flat:
	times 8 db "................"
	db "....bbbbbbbb....","..bbbbbbbbbbbb..",".bbWKbbbbbbKWbb.",".bbbbbbbbbbbbbb."
	db "..cccccccccccc..","..KKKKcccKKKK...","..KKKKK..KKKKK..","................"
spr_koopa:
	db "......YYY.......",".....YYYYY......","....YYKYYYY.....","....YYYYYYY....."
	db ".....YYYYY......","....gggggg......","...gGGggGGg.....","..gGGGGGGGGg...."
	db "..gGGggGGggGg...","..gGGGGGGGGGg...","..gGGggGGggGg...","...gGGGGGGGg...."
	db "....cccccc......","...YYY..YYY.....","..YYYY..YYYY....","..YYY....YYY...."
spr_shell:
	times 3 db "................"
	db "......gggg......","....ggGGGGgg....","...gGGGggGGGg...","..gGGggGGggGGg.."
	db "..gGGGGGGGGGGg..","..gGggGGGGggGg..","..gGGGGGGGGGGg..","...ggGGGGGGgg..."
	db "..cccggggggccc..",".ccKcccccccKccc.",".cccccccccccccc.","..cccccccccccc.."
	db "................"
spr_mush:
	db "................","......RRRR......","....RRWWWRRR....","...RWWWWWWWRR..."
	db "..RRWWWRRWWWRR..","..RWWWWRRWWWWR..",".RRWWWWRRWWWWRR.",".RRRWWRRRRWWRRR."
	db ".RRRRRRRRRRRRRR.","..cccKccccKccc..","....ccKccKcc....","....cccccccc...."
	db "....ccKccKcc....","....cccccccc....",".....cccccc.....","................"
spr_coin:
	db "................","......oooo......",".....oYYYYo.....","....oYYooYYo...."
	times 7 db "....oYoYYoYo...."
	db "....oYYooYYo....",".....oYYYYo.....","......oooo......"
	times 2 db "................"
spr_t_ground:
	db "LLLLLLLLLLLLLLLL"
	times 2 db "GGGGGGGGGGGGGGGG"
	db "gggggggggggggggg"
	times 2 db "DDDDDDDDDDDDDDDD"
	db "DDDDDDDDDDmmDDDD","DDDmmDDDDDDDDDDD"
	times 2 db "DDDDDDDDDDDDDDDD"
	db "DDDDDDDDDDDDDmDD","DDDDDDDmmDDDDDDD","DDDDDDDDDDDDDDDD","DDmmDDDDDDDDDDDD"
	db "DDDDDDDDDDDDmDDD","DDDDDDDDDDDDDDDD"
spr_t_dirt:
	db "DDDDDDDDDDDDDDDD","DDDDDDDDDDmmDDDD","DDDmmDDDDDDDDDDD"
	times 2 db "DDDDDDDDDDDDDDDD"
	db "DDDDDDDDDDDDDmDD","DDDDDDDmmDDDDDDD"
	times 2 db "DDDDDDDDDDDDDDDD"
	db "DDmmDDDDDDDDDDDD","DDDDDDDDDDDDmDDD"
	times 2 db "DDDDDDDDDDDDDDDD"
	db "DDDDDDmmDDDDDDmD"
	times 2 db "DDDDDDDDDDDDDDDD"
spr_t_brick:
	db "qqqqqqqKqqqqqqqq"
	times 2 db "rrrrrrrKrrrrrrrr"
	db "KKKKKKKKKKKKKKKK"
	times 3 db "rrrKrrrrrrrKrrrr"
	db "KKKKKKKKKKKKKKKK"
	times 3 db "rrrrrrrKrrrrrrrr"
	db "KKKKKKKKKKKKKKKK"
	times 3 db "rrrKrrrrrrrKrrrr"
	db "KKKKKKKKKKKKKKKK"
spr_t_q:
	db ".NNNNNNNNNNNNNN.","NqqqqqqqqqqqqqqN","NqNqqqqqqqqqqNqN","NqqqqqWWWWqqqqqN"
	db "NqqqqWWWWWWqqqqN","NqqqqWWqqWWqqqqN","NqqqqqqqqWWqqqqN","NqqqqqqqWWWqqqqN"
	db "NqqqqqqWWWqqqqqN","NqqqqqqWWqqqqqqN","NqqqqqqqqqqqqqqN"
	times 2 db "NqqqqqqWWqqqqqqN"
	db "NqNqqqqqqqqqqNqN","NqqqqqqqqqqqqqqN",".NNNNNNNNNNNNNN."
spr_t_empty:
	db ".NNNNNNNNNNNNNN.","NuuuuuuuuuuuuuuN","NuNuuuuuuuuuuNuN"
	times 10 db "NuuuuuuuuuuuuuuN"
	db "NuNuuuuuuuuuuNuN","NuuuuuuuuuuuuuuN",".NNNNNNNNNNNNNN."
spr_t_stair:
	db "cccccccccccccccN"
	times 2 db "cttttttttttttttN"
	db "cttNttttttttNttN"
	times 8 db "cttttttttttttttN"
	db "cttNttttttttNttN"
	times 2 db "cttttttttttttttN"
	db "NNNNNNNNNNNNNNNN"
spr_t_pipetl:
	db "KKKKKKKKKKKKKKKK"
	times 14 db "KLLLLPPPPPPPPPPP"
	db "KKKKKKKKKKKKKKKK"
spr_t_pipetr:
	db "KKKKKKKKKKKKKKKK"
	times 14 db "PPPPPPPPPPPPPggK"
	db "KKKKKKKKKKKKKKKK"
spr_t_pipebl:
	times 16 db ".KLLLPPPPPPPPPPP"
spr_t_pipebr:
	times 16 db "PPPPPPPPPPPPggK."
spr_t_pole:
	times 16 db ".......LG......."
spr_t_poletop:
	db ".......LG.......","......GGGG......",".....GLLGGG.....","....GLLLGGGg...."
	db "....GLLGGGGg....","....GGGGGGGg....","....GGGGGGgg....",".....GGGGgg....."
	db "......gggg......"
	times 7 db ".......LG......."
spr_t_castle:
	db "qqqqqqqKqqqqqqqq"
	times 2 db "rrrrrrrKrrrrrrrr"
	db "KKKKKKKKKKKKKKKK"
	times 3 db "rrrKrrrrrrrKrrrr"
	db "KKKKKKKKKKKKKKKK"
	times 3 db "rrrrrrrKrrrrrrrr"
	db "KKKKKKKKKKKKKKKK"
	times 3 db "rrrKrrrrrrrKrrrr"
	db "KKKKKKKKKKKKKKKK"
spr_t_batt:
	db "qqqq....qqqq...."
	times 2 db "rrrr....rrrr...."
	db "KKKK....KKKK...."
	times 3 db "rrrK....rrrK...."
	db "KKKK....KKKK...."
	times 3 db "rrrrrrrKrrrrrrrr"
	db "KKKKKKKKKKKKKKKK"
	times 3 db "rrrKrrrrrrrKrrrr"
	db "KKKKKKKKKKKKKKKK"
spr_t_door:
	db "qqqqqqqKqqqqqqqq","rrrrrrrKKrrrrrrr","rrrrrrKKKKrrrrrr","KKKKKKKKKKKKKKKK"
	times 3 db "rrrKKKKKKKKKrrrr"
	db "KKKKKKKKKKKKKKKK"
	times 3 db "rrrrKKKKKKKKrrrr"
	db "KKKKKKKKKKKKKKKK"
	times 3 db "rrrKKKKKKKKKrrrr"
	db "KKKKKKKKKKKKKKKK"
spr_t_doorb:
	db "qqqqKKKKKKKKqqqq"
	times 2 db "rrrrKKKKKKKKrrrr"
	db "KKKKKKKKKKKKKKKK"
	times 3 db "rrrKKKKKKKKKrrrr"
	db "KKKKKKKKKKKKKKKK"
	times 3 db "rrrrKKKKKKKKrrrr"
	db "KKKKKKKKKKKKKKKK"
	times 3 db "rrrKKKKKKKKKrrrr"
	db "KKKKKKKKKKKKKKKK"
; ===== level map (60 x 12), one string per row. Legend in tilechars =====
levelsrc:
	times 2 db "............................................................"
	db ".......................................................F...."
	db "................ooo....................................|...."
	db "................BBB....................................|...."
	db "...............................................ooo.....|...."
	db "..........................................ooo........S.|.^^^"
	db "......?..M.....B?B?B.oooo.......BMB?B.()............SS.|.ccc"
	db "...ooo.....................().........[]...........SSS.|.cDc"
	db "...........................[].........[]..........SSSS.S.cdc"
	times 2 db "GGGGGGGGGGGGGGGGGGGGGG..GGGGGGGGGGGGGGGGGG...GGGGGGGGGGGGGGG"
; ---- BSS : uninitialised tables placed right after the image (not stored in MARIO.COM) ----
bss_start:
absolute bss_start
ctab resb 128
omap resb MAP_SIZE
wmap resb MAP_SIZE
enemies resb E_COUNT*E_SIZE
fx resb 32
bss_end: