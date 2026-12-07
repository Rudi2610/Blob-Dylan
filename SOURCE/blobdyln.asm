; Blob Dylan 8k intro for MSDOS, 3dfx Voodoo 1 and AdLib
; Released at Inercia 2026

; Features a 3D cellular automaton blob meshed with surface nets,
; a hatching egg, heart and gear shapes, envmaps and procedural textures,
; text as Voodoo triangles, a 4 channel AdLib player and a context mixing packer.

; Coded by Rudi, music by Response
; FASM (Flat Assembler): fasm blobdyln.asm blobdyln.com  (needs scenes.inc, texts.inc, seeds.inc and adlibsng.bin)

;fixed after the party for 86box and real cards: pci, video timing, triangles, swap wait, opl delays.
;86box: voodoo recompiler off and 2 render threads, else the iterated alpha goes black (their bug)

; Packer configuration
SBARS    = 8
CM_MASKS = 0x0905048802030100
CM_M     = 8
CM_TB    = 17
CM_TBASE = 0x200000
CM_RATE  = 2                  ; 1 og 3 ga mye større fil
CM_LR    = 12                 ; 11 og 13 ga større fil
CM_W0    = 0x2000             ; (prøvd 0x1800 og 0x2800)
CM_HK    = 0x9E3779B1
DEST     = 0x2400
IDT      equ 0x7f000

include 'adlib.inc'
include 'defs.inc'
include 'start.inc'
virtual at DEST
cm_code::
      mov si,dtdsc
      movzx esp, sp
      add esp, eax
      mov ss, si
      lea ebp, [eax + VB - PE]
      fninit
; ====================================================================
; --- INIT: MUSIC, VOODOO, THE FIELD ---
; ====================================================================
      pushad                  ;the music boss: irq 0 through our own idt, all else masked
      mov dword [IDT + IRQ0 * 8], (cd16 shl 16) or isr_stub
      mov dword [IDT + IRQ0 * 8 + 4], 0x8600
      lidt [ebp + IDTR]
      in al, PIC_MASK
      mov [ebp + PICMASK], al
      mov al, 0xfe
      out PIC_MASK, al
      adlibsong_init
      popad
      mov edi, VOODOO + VIDEODIM ;fix: 640x480 the way glide sets it up. dosbox-x didn't care,
      lea esi, [ebp + vidtab -VB] ;86box and real cards do
      movsd
      movsd
      movsd
      movsd
      scasd                   ;past fbiinit3 and hsync to vsync
      scasd
      movsd
      mov eax,0x20ffffff     ;edi is on clutdata now. a straight gamma ramp, 32 down to 1:
.ramp:mov [edi], eax          ;86box starts with an all black one
      sub eax, 0x01080808
      jns .ramp

      mov edi, VOODOO + FBZCOLORPATH ;the pipeline: texture colour, z-buffer, dither, 640x480 clip
      mov eax, (1 shl 27) or 1
      stosd
      xor eax, eax
      stosd
      stosd
      mov ax, 0x4731
      stosd
      scasd
      mov ax, 640
      stosd
      mov ax, 480
      stosd
      scasd
      scasd
      scasd
      scasd
      mov ax, 0xffff
      stosd
      xor eax, eax
      mov [edi + COLOR1 - CHROMAKEY], eax
      mov edi,VOODOO + TEXTUREMODE
      mov eax, TMENV
      stosd
      xor eax, eax
      stosd
      stosd
      stosd
      mov edi,  VOODOO
      mov dword [edi + STARTW], 0x20000000
      xor eax, eax
      mov [edi + DWD_X], eax
      mov [edi + DWD_Y], eax
      mov [edi + DZD_X], eax
      mov [edi + DZD_Y], eax
      mov [edi + DAD_X], eax
      mov [edi + DAD_Y], eax
      mov edi, CM_TBASE
      mov ecx, (VP - CM_TBASE) / 4
      rep stosd

       xor edi, edi
.window:  mov eax, edi
      xor esi, esi
      push 3
      pop ecx
.k:   push N
      pop ebx
      xor edx, edx
      div ebx
      lea edx, [edx*2 - (N - 1)]
      imul edx, edx
      add esi, edx
      loop .k
       sub esi,4 * RWIN * RWIN
      jns .po
      xor esi, esi
.po:  shl esi, 2
      mov [FLD+edi*4], esi
      cmp  esi,2916 + 1150
      jb .pw
      neg esi
.pw:  mov [PEN + edi*4],esi
      inc edi
      cmp edi, N * N * N
      jb .window
      mov edi, IDXL
      xor  eax,eax
.inside:  cmp dword [PEN + eax*4], 0
      jl .in
      stosd
.in:  inc eax
      cmp eax, N * N * N
      jb .inside
      mov [ebp + INSIDEEND], edi

      and dword [ebp + TIME], 0
      and dword [ebp + GK], 0
      and dword [ebp + TEXREMAKE], 0
      push 32
      pop dword [ebp + FPS]
      or dword [ebp + SCENENR], -1
      and dword [ebp + GTICKS], 0
      call scene
      xor eax, eax
      mov [ebp + LASTMCLOCK], eax
      mov [ebp + MUSICACC], eax
      sti

; ====================================================================
; --- MAIN LOOP ---
; ====================================================================
frame:                        ;every frame. the music's clock says where we are
      mov edi, VOODOO         ;status bits 30:28 = swaps waiting. a dword read: 86box gives ffh for a byte
;.sw: test dword [edi], 0x70000000
.sw:  bt dword [edi], 28     ;fix: wait till the last swap is done, like glide. else the light
      jc .sw                     ;scenes flood the fifo and 86box stalls the whole pc. one at a time, so bit 28 is the count
      mov dword [edi+FBZMODE], 0x4531
      mov [edi+FASTFILLCMD], eax

      inc dword [ebp+TIME]
      and dword [ebp + RAND2N], 0
;the music's clock drives it all. ups ticks of it make one of our seconds,
;so the scenes change on the bar even on a slow pc
      movzx eax,word [ebp+MCLOCK -VB]
      mov edx, eax
      sub ax, [ebp + LASTMCLOCK]
      mov [ebp+LASTMCLOCK], dx
      add eax, [ebp+MUSICACC]
      cmp eax, UPS
      jb .nt
      sub eax,UPS
	mov [ebp+MUSICACC], eax
      inc byte [ebp + SEC]
      cmp byte [ebp + SCENENR], 1
      jne .wu
      test byte [ebp + SEC], 3      ;scene 1: warm the sky every 4th second
      jnz .wu
      call warm
      mov dword [ebp + TEXREMAKE], VOODOO + TEXMEM ;and make the texture again, a slice each frame
.wu:  mov eax, [ebp + TIME]
      mov edx, eax
      sub edx, [ebp + SECFRAME]
      mov [ebp + FPS], edx
      mov [ebp + SECFRAME], eax
      mov eax, [ebp+SCENENR]
      shl eax,  8
      or al,[ebp+SEC]
      imul eax, eax, 0x9e3779b1
      shr eax,30              ;about one second in 4 gets a glitch
      jnz .ns
      mov byte [ebp+GLITCH], GLEN
      jmp .ns
.nt:  mov [ebp + MUSICACC], eax
.ns:  call vtnow
      call spir
      mov edi, [ebp + TEXREMAKE]
      test edi, edi
      jz .tq
      call texpart
      mov [ebp + TEXREMAKE], edi
.tq:
      fild dword [ebp + GTICKS]
      fidiv word [ebp + TDIV]
      test byte [ebp + MECH], 64
      jz .rt
      fstp st0
      push 256
      pop eax
      sub eax, [ebp + MORPH]
      mov edx, [ebp+VTDONE]
      sub edx, HMID
      imul edx, eax
      movzx eax,word [ebp + MCLOCK -VB]
      sub eax, 33             ;same sway as the can
      and eax,63
      sub eax, 63
      imul eax,eax,192
      add eax,edx
      push eax
      fild dword [esp]
      fidiv word [ebp+TDIV]
      mov dword [esp], 256
      fidiv dword [esp]
      pop eax
.rt:
      fld st0
      fsincos
      fimul word [ebp + K14]
      fistp dword [ebp + ROT]
      fimul word [ebp + K14] 
      fistp dword [ebp+ROT+SIN]
      fmul dword [ebp + AMP]
      fsincos
      fimul word [ebp+K14]
      fistp dword [ebp + ROT + TURN + COS]
      fimul word [ebp + K14]
      fistp dword [ebp + ROT + TURN + SIN]
      test byte [ebp+MECH], 64
      jz .up
      mov dword [ebp + ROT + TURN + COS], 1 shl 14
      and dword [ebp + ROT + TURN + SIN], 0
.up:
      mov eax, [ebp + VTIME]
      sub eax, [ebp + VTDONE]
      jle .rulestep
      cmp eax,  4             ;slow pc: no more than 4 ticks to catch up in one frame
      jbe .tl
      push 4 
      pop eax
.tl:  push eax
.tk:  inc dword [ebp+VTDONE]
      inc dword [ebp+GTICKS]
      mov cl, [ebp + STEPSHIFT]
      push 1
      pop edx
      shl edx, cl
      dec edx
      mov eax, [ebp + VTDONE]
      and eax, edx
      jnz .h2
      cmp byte [ebp + SEC], SCENET
      jb .sm
      call scene
      pop eax
      jmp .rulestep
.sm:  call target
      jmp .glide
.h2:  inc edx
      shr edx, 1
      cmp eax, edx
      jne .glide
      call rstep
.glide:  inc dword [ebp + GK]
      dec dword [esp] 
      jnz .tk
      pop eax
      call glide
.rulestep:                    ;cross scenes, can scenes, and the rest is the blob
      movzx eax, byte [ebp + SCENENR]
      mov edx, CROSS
      bt edx, eax
      setc byte [ebp + CRZ]
      jc .cx
      mov edx, SNUS
      bt edx, eax
      jnc .cb
      mov byte [ebp + CRZ], 2
      call snus
      jmp .cm
.cx:
      call cross
      jmp .cm
.cb:
      call field
      call hsph
      call march
.cm:
      call egg
      cmp byte [ebp + CRZ], 0
      je .cg
      mov dword [ebp + EGGR], VERTS   ;cross and can: all of it is lit and coloured like the egg
      mov dword [ebp+EGGT0],TRIL
.cg:
      call back

      mov edi,VOODOO
      mov esi, VERTS
.v:   cmp esi, [ebp+VERTEND]
      jae .vd
      call vert
      add  esi, REC 
      jmp  .v
.vd:
      cmp byte [ebp+TMODE],4
      jne .cp
      mov dword [edi + FBZCOLORPATH], (1 shl 27) or 1 or (3 shl 10) or (1 shl 13)
.cp:
	call drawt
      cmp dword [ebp+EGGT0],  0
      je .cz
      and dword [edi+DZD_X],0
      and dword [edi + DZD_Y], 0
      mov dword [edi + TEXTUREMODE], TMENV
      and dword [edi + TEXBASEADDR], 0
.cz:
      call lines              ;does nothing. see back.inc
      and dword [ebp + GLITCHX], 0
      cmp byte [ebp+GLITCH], 0
      je .d
      dec byte [ebp+GLITCH]
      call rand2
      shr eax, 29
      add eax, 3              ;3..10 pixels to the side
      shl eax,4
      mov [ebp + GLITCHX], eax
.d:
      call writer
      call fdust
      push 1
      pop eax
      mov [edi + SWAPBUFFERCMD], eax

.key: in al, KBD_STAT         ;esc is scancode 1, hence the dec
      test al, 1
      jz frame
      in al,  KBD_DATA
      dec al
      jnz .key

; ====================================================================
; --- EXIT TO DOS ---
; ====================================================================
quit:                         ;pit, pic, ivt, opl, voodoo: all back as we found them
      cli
      mov al, 0x36
      out PIT_CMD, al
      xor eax, eax
      out PIT_CH0, al
      out PIT_CH0,al
      mov ah, 0xb0
.ko:  mov dx, OPL_ADDR
      mov al, ah
.kw:  out dx, al              ;fix: opl2 write delays here too, or real cards keep notes hanging.
      push 35                 ;the register, then a 0 to 389h
      pop ecx
.kd:  in al, dx
      loop .kd
      xor al, al
      inc dx
      test dl, 1
      jnz .kw
      inc ah
      cmp ah, 0xb9
      jb .ko
      mov al, [ebp + PICMASK]
      out PIC_MASK,al
      lidt [ebp+IDTRM]
byeb:
      mov word [BIOS_CURSOR],23 shl 8
      mov edi, TEXTVRAM
      mov ax,0x0720
      mov ecx, 80 * 25
      rep stosw
      lea esi, [ebp+byet -VB]
       mov edi, TEXTVRAM + (BYR * 80 + 36) * 2
      push byete - byet
      pop ecx
.bt:  lodsb
      stosw
      loop .bt
byee:
      xor eax, eax
      out CMOS_ADDR, al
      mov [VOODOO+FBIINIT0], eax
      jmp cd16:.r16           ;fix: leave pmode from a 16-bit cs, or dos runs as 32-bit code.
use16                         ;dosbox-x forgave it, real pentiums reboot
.r16: mov cr0, eax
      mov ax,[ebp + RSEG]
      push ax
      push .rm
      retf
.rm:  mov ss, ax
      mov esp, 0xfffe
      mov ax, 0x4c00
      int 0x21
use32
BYR = 8
byet:   db 'Darklite', (80 - 44 + 80 + 35) dup ' ', 'WE ARE PIG'
        db (80 - 45 + 34) dup ' ', 'YOU ARE NOT...'
byete:
;no pll/dac setup yet. the dac chip differs from board to board (att, ti or ics),
;so a real card needs a glide program run first. the clocks stay set after it
vidtab: dd (480 shl 16) or (640 - 1) ;videodimensions
        dd 0x411                 ;fbiinit0: vga pass on
        dd 0x0021e0a2           ;fbiinit1: 10 tiles, out of reset, not blanked, outputs on
        dd 0x8044b040         ;fbiinit2: buffers 150 pages apart, dram refresh on
        dd (523 shl 16) or 2       ;vsync: 525 lines
include 'scenes\blob.inc'
include 'scenes\egg.inc'
include 'scenes\cross.inc'
include 'scenes\snus.inc'
include 'scenes\eggrot.inc'
include 'scenes\text.inc'
include 'scenes\change.inc'
include 'scenes\spiral.inc'
include 'scenes\back.inc'
include 'scenes\heart.inc'
include 'scenes\writer.inc'
include 'data.inc'
end virtual
include 'packer.inc'
