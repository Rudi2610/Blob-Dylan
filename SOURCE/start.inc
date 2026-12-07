;Real mode: bios font, gdt, pmode. then the unpacker

org 0x100
use16
dtdsc:jmp short setup         ;the jmp is also the flat data descriptor's limit
      db 0, 0, 0, 10010010b, 0xcf, 0
cddsc:dq ((10011010b shl 40) or (0xf shl 48) or (0xc shl 52))
cd16: dq ((10011010b shl 40) or 0xffff)
ds16: dq ((10010010b shl 40) or 0xffff)

;The bios font first. doesn't work in pmode
setup:                        
      mov bh, 3
      call .font
      mov [fontp], eax
      mov bh, 4
      call .font
      mov [fontp2], eax
      mov dx, 0x121a          ;fix: ask the pci bios for a voodoo 2, then a voodoo 1.
      mov cl, 2               ;86box had it at e6000000h with the init registers locked. ch is 0 from 1130h

;Where is the voodoo located?
.find:mov ax, 0xb102          ;pci bios: find device cx from vendor dx (3dfx).
      xor si,si              ;the first one
      int  0x1a                ;found: carry clear and bx = its bus and slot
      jnc .got
      loop .find           ;cx 2 = voodoo 2, cx 1 = voodoo 1
     jmp .none ;no voodoo: just the music
.got: mov si,pcicfg
.cfg: lodsw
      movzx di, al
      mov cl,ah
      mov ax,0xb10b          ;pci bios: byte cl to config register di on card bx
      int 0x1a
      cmp di,0xc0 ;c0h is the last one
      jne .cfg
.none:
      xor eax,eax
      mov ax, cs
      mov [rseg], ax
      shl ax,4
      mov [cddsc+DESC_BASE],ax
      mov [cd16+DESC_BASE], ax
      mov [ds16 + DESC_BASE], ax
      push 0                  ;gdt = the .com itself, base and limit cs*16
      push ax
      push ax
      mov bx,sp
      cli
      lgdt [bx]
      inc ax                     ;eax = cs*16 + PE
      mov cr0,eax
      push dtdsc
      pop ds
      push ds
      pop es
      jmp cddsc:pmode_entry

.font:mov ax, 0x1130
      int 0x10
      xor eax, eax
      mov ax,es
      shl eax, 4
      movzx ebp, bp
      add eax, ebp
      ret
;The config writes: register, value
pcicfg: db 0x13, VOODOO shr 24  ;bar0 to d0000000h
        db 0x40, 3              ;initenable: fbiinit writes and the pci fifo. bit 2 would let us read the dac (pll later)
        db 0xc0, 0              ;video clock on
pmode_entry:
use32
; ====================================================================
; --- UNPACKER ---
; ====================================================================
      ;The unpacker. guesses the same as the packer
      push eax
      lea esi, [eax + cm_data - PE]
      lea edi,[eax + DEST - 8 - PE]
      xor eax, eax
      stosd
      stosd
      push edi
      mov edi,CM_TBASE
      mov ecx, (CM_M shl CM_TB) / 2
      rep stosd
      pop edi
      mov ebp, cm_vars + 127  ;+127 so all the variables are 1-byte offsets
      lodsd
      bswap eax
      mov [ebp + CM_COD], eax
      mov cl, CM_M
.weights:
      mov dword [ebp + ecx*4 + CM_W - 4], CM_W0
      loop .weights
.byte:
      push 1
      pop ebx
.bit:
      push esi
      mov esi, 3072
      mov cl, CM_M
.model:
      xor  eax,eax
      mov dl, [ebp+ecx+CM_MSK-1]
      push edi
.j:   dec edi
      shr dl,1
      jnc .n
      xor al, [edi]
      imul eax,eax,CM_HK
.n:   test dl, dl
      jnz .j
      pop edi
      add eax, ebx
      imul eax,eax,CM_HK
      shrd eax, ecx, 32 - CM_TB
      lea eax, [CM_TBASE - 2 shl CM_TB + eax*2]
      mov [ebp + ecx*4 + CM_A - 4],eax
      movsx eax, word [eax]
	imul dword [ebp + ecx*4 + CM_W - 4]
      shrd eax, edx, 16
      sub esi, eax
      loop .model
      xchg eax, esi
      pop esi
      cmp eax,5887
      jbe .c
      sar eax, 31
      not eax
      and eax, 5887
.c:   mov cl, ah
      mov ah, 1
      shl eax,cl
      add eax, 1 shl 20
      xchg eax,ecx
      xor eax, eax
      cdq
      inc edx
      div ecx
      mov ecx,[ebp+CM_RNG]
      mov edx,  ecx
      shr edx, 12
      imul edx,eax        ;bound=range/4096*p
      sub ecx,edx
     sub [ebp + CM_COD],edx ;code below bound?
      jnc .z                   ;nope: a 0
      add [ebp + CM_COD],edx ;yes: a 1,
      mov ecx, edx ;range=bound
.z:   sbb edx,edx            ;same guess, same split, same bit.
      rcl ebx,1
      xor edx,-1024
      mov [ebp+CM_TGT], edx
      lea edx,[edx*2+2048]
      sub edx,  eax
      mov [ebp+CM_ERR], edx
;Keep the range above 2^24. each time it drops below,
;shift it up and take one more packed byte in
.normalize:
      cmp ecx, 1 shl 24
      jae  .ok
      shl ecx, 8
      shl dword [ebp + CM_COD], 8
      lodsb
      mov [ebp + CM_COD],  al
      jmp .normalize
.ok:  mov [ebp+CM_RNG], ecx
      push CM_M
      pop ecx
.learn:
      mov edx,[ebp+ecx*4+CM_A-4]
       movsx eax,word [edx]
      imul eax, [ebp+CM_ERR]
      sar eax, CM_LR
      add [ebp+ecx*4+CM_W-4], eax
      mov eax,[ebp + CM_TGT]
      sub ax,  [edx]
       sar ax,1
	cmp word [edx], 0
      je .f
      sar ax, CM_RATE - 1
.f:   add  [edx],ax
      loop .learn
      test bh, bh
      jz .bit
      xchg eax,ebx
      stosb
      dec dword [ebp + CM_CNT]
      jnz .byte
      pop eax
      jmp DEST
