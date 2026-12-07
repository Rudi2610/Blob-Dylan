;the snus can and its label texture
;a snus can in a voodoo intro. don't ask
;(norsk kulturarv, den må med)

SNP     = 2     ;snus: a point of the can's side, radius and height
SP_R    = 0
SP_Y    = 1
SN_LEFT = 0     ;on the stack: points left,
SN_DR   = -4    ;how the radius and height change to the next point,
SN_DY   = -8
SN_COS  = -12 ;and where round the can
SN_SIN  = -16
snus: pushad
      mov dword [ebp + ROT + TURN + COS], SNCX ;tip the can a bit towards us
      mov dword [ebp+ROT+TURN+SIN], SNSX
      movzx eax, word [ebp + MCLOCK -VB]   ;the sway follows the music clock, 64 ticks round
      sub eax,33
      and al,63
      movzx eax,al
      add eax, [ebp+GTICKS]
      sub eax,SNG0
      neg eax
      lea eax, [eax+eax*2]
      sar eax,2
      push eax
      fild dword [esp]
      pop eax
      fidiv word [ebp+TDIV]
      fsincos
      fimul word [ebp + K14]
      fistp dword [ebp + ROT + COS]
      fimul word [ebp + K14]
      fistp dword [ebp + ROT + SIN]
      mov edi, VERTS
      mov edx, TRIL
      lea esi, [ebp + snp -VB]
      fild word [ebp + K14]
       fld dword [ebp + ksna -VB]
      push ebp                ;ebp is borrowed for the locals here. nothing in the loop may need it
      push (snpe - snp) / 2 - 1
       mov ebp, esp
      sub  esp, 16
.sg:  movsx eax,byte [esi + SNP + SP_R]
      movsx ebx, byte [esi+SP_R]
       sub eax, ebx
      mov [ebp+SN_DR],eax
      movsx eax, byte [esi+SNP+SP_Y]
      movsx ebx,byte [esi+SP_Y]
       sub eax,ebx
      mov [ebp+SN_DY], eax
      xor ecx,ecx

      ; Every column round the can: 2 triangles, 4 corners
.side:  mov [edx+T_A],edi
	mov [edx+TRI+T_A], edi
      lea eax,  [edi+REC]
      mov [edx+T_C],eax
      add eax, REC
      mov [edx+T_B],eax
      mov [edx + TRI + T_C],eax
      add eax,REC
	mov [edx+TRI+T_B],eax
      add edx,2 * TRI
      xor ebx,ebx
.co:  push ebx
      push ecx
      mov eax,ebx
      shr ebx,  1
      xor eax,ebx             ;corner 0..3 -> column +0 +1 +1 +0. gray code, saves a table
      and eax,1
      add eax, ecx
      push eax
      fild dword [esp]
      fmul st0,st1
      fsincos
      fmul st0, st3
      fistp dword [ebp+SN_COS]
      fmul st0, st2
      fistp dword [ebp+SN_SIN]
      pop eax
      shl eax,22
      mov [edi + V_S],  eax
      movsx eax, byte [esi + ebx*2 + SP_Y]
      push eax
      add eax,20
      imul eax,eax,3 shl 15
      mov [edi + V_T], eax
      movsx ecx, byte [esi+ebx*2+SP_R]
      mov eax, ecx
      imul eax, [ebp + SN_COS]
      cmp dword [ebp+SN_DR], 0  ;side wall: the label wraps round.
      je .point                 ;lid and rim: the label lies flat on it
      push eax
      neg eax
      add eax,64 shl 14
      shl eax, 3
      mov [edi + V_S], eax
      mov eax, ecx
      imul eax, [ebp + SN_SIN]
      add eax,128 shl 14
      shl eax, 2
      mov [edi + V_T],eax
      pop eax
.point:  lea eax,  [eax+eax*2]
       sar eax,8
      mov [edi+V_PX], eax
      pop eax
      imul eax, eax, 3 shl 6
      mov [edi+V_PY],eax
      imul ecx,[ebp+SN_SIN]
      lea ecx, [ecx + ecx*2]
      sar ecx, 8
      mov [edi+V_PZ], ecx
      mov eax, [ebp+SN_DY]
      imul eax, [ebp + SN_COS]
      mov [edi + V_NX], eax
      mov eax, [ebp + SN_DR]
      neg eax
      shl eax, 14
      mov [edi+V_NY], eax
      mov eax, [ebp + SN_DY]
      imul eax, [ebp + SN_SIN]
      mov [edi+V_NZ], eax
      add edi, REC
      pop ecx
      pop ebx
      inc ebx
      cmp bl, 4
      jb .co
      inc ecx
      cmp cl, SNS
      jb .side
      inc esi
      inc esi
      dec dword [ebp + SN_LEFT]
      jnz .sg
      mov esp, ebp
      pop eax
      pop ebp
      fninit                  ;the fpu stack is a mess by now. just reset it
                              ;rydder opp etter meg selv. sånn passe
      mov [ebp + VERTEND], edi
      mov [ebp+TRIEND], edx
      popad
      ret


	;
	; the label
	;

snustex:                      ;the label: bios font letters right into texture memory
      pushad
       mov dword [VOODOO + TEXBASEADDR], SNTEX / 8
      mov edi,VOODOO + TEXMEM
      mov eax,SNBG * 0x10001
      mov  ecx, 96 * 128
      rep stosd
	lea esi, [ebp + sntxt -VB]
.line:  lodsb
      movzx ebx, al
      test al, al
      jz  .x
      lodsb
      movzx edx,al
.ch:  lodsb
      test al,al
      jz .line
      push esi
      push ebx
      movzx eax, al
      mov esi,[ebp+fontp -VB]
      lea esi,[esi+eax*8]
      imul edi, ebx, TEXROW
      lea  edi, [edi+edx*2+VOODOO+TEXMEM]
      push 8
      pop ecx
.fontrow:  lodsb
      push edi
      mov bl, 4
.fb:  push edx                 ;2 font bits = 2 texels = one dword
      add al, al
      sbb dx, dx
      ror edx, 16
      add al, al
      sbb dx, dx
      ror edx,16
      or edx, SNBG * 0x10001
      mov [edi], edx
      pop edx
      add edi, 4
      dec bl
      jnz .fb
      pop edi
      add edi, TEXROW
      loop .fontrow
      pop ebx
      pop esi
      add edx,8
      jmp .ch
.x:   and dword [VOODOO + TEXBASEADDR], 0
      popad
      ret
;the can's outline, radius and height: from the middle of the bottom, over the rim and up to the lid
snp:    db 0, -18,  58, -18
        db 60, -20,  64, -20
        db 64,-12,62,-12
        db 62, 20,  0, 20
snpe:
ksna:   dd 0.39269908
sntxt:  db 7, 8, 'ADLIB EXTRA STRONG', 0          ;row, column, text. the 7 below is the bios dot
        db 16, 8, '4 CHANNELS ', 7, ' 16 PATTERNS', 0
        db 55, 32, 'DARKLITE', 0
        db 65, 28, 'FRESH S3M', 0
        db 0
