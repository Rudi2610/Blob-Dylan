;scene changes: the next scene, its noise texture and the warm sky

scene:
      mov eax, [ebp + SCENENR]
      inc eax
      ;mov al, 5                ;stay on scene 5 forever, for testing
      cmp eax, NSC
      jae quit                  ; no more scenes... bye
      mov [ebp + SCENENR], eax
     and dword [ebp + VTDONE], 0
      mov dl, [ebp + SSHT + eax]
      mov [ebp + STEPSHIFT], dl
      mov edx, [ebp+SSEEDS+eax*4]
      mov [ebp + SEED],edx
      mov byte [ebp+SEC], 0
      mov byte [ebp + GLITCH], GLEN
      mov edx, [ebp + TIME]
      mov [ebp + SECFRAME], edx
      mov dl, [ebp + eax + SMOVE]
      mov [ebp + MOVF], dl
      test dl, 8
      jz .ng
      and dword [ebp + SCENEPOS],  0
      call eggmk              ;egg scene: make the fragments once here, not every frame
.ng:  lea esi, [ebp+SCENES+eax*8]
      lodsw
      mov [ebp+MECH],ah
      and ah,15
      mov [ebp+TMODE],ah
      test byte [ebp+MECH], 64
      jz .ns
      call shape
.ns:
      movzx eax,al
      mov edx, eax
      shr edx, 4
      add dl, TEXTS
      mov [ebp + TLEN], dl
      and al, 15
      push eax
      lea edi, [ebp + SKY]
       movsd
      movsw
      movzx eax, byte [ebp + GROUND]
      shl eax, 16
      mov ah,[ebp + GROUND + RGB_G]
      mov  al, [ebp+GROUND+RGB_B]
      shr eax, 2              ;color1 = the ground, a quarter as bright
      and eax,0x3f3f3f
      mov [VOODOO + COLOR1],eax
      movzx ebx, byte [ebp+GROUND]  ;and as 1555 under the noise
      shr ebx, 5
      shl ebx,5
      movzx eax, byte [ebp + GROUND + RGB_G]
      shr eax, 5
      or ebx, eax 
      shl ebx, 5
      movzx eax, byte [ebp+GROUND+RGB_B]
      shr eax,5 
      or ebx, eax
      or bh, 0x80

	;
	; noise texture
	;

      mov dword [VOODOO+TEXBASEADDR], NOISEB / 8
      mov edi,  VOODOO + TEXMEM
.nz:  call rand
       mov edx, eax
      shr eax,32 - NBITS
      imul eax,eax,0x421    ;0x421 puts the same bits in r, g and b. grey noise
      add  eax,ebx
     shl eax, 16
      shr edx, 16
      and edx, (1 shl NBITS) - 1
      imul edx, edx, 0x421
      add edx, ebx
      or eax, edx
      stosd
      bt edi, 17
      jnc .nz
      xor eax,eax
      mov [VOODOO+TEXBASEADDR],eax
      mov eax, [ebp + SCENENR]
      mov  edx, SNUS
      bt edx, eax
      jnc .nsn
      call snustex
.nsn:
      cmp byte [ebp + SCENENR], 1
      jne .nw
      call warm
.nw:  mov dword [ebp+TEXREMAKE],VOODOO + TEXMEM
      xor eax, eax
      mov [ebp + GK],eax
      mov edi, GACC           ;forget how the old blob was moving
      mov ecx,N * N * N
      rep stosd
     mov edi, LV
      mov ecx, N * N * N
      rep stosd
      pop ecx
      jmp preset



warm: pushad                  ;scene 1: the sky goes from grey to warm over 12 seconds
      lea esi, [ebp + SCENES + SCROW + SC_SKY]
      lea edi, [ebp+SKY]
      movzx ecx, byte [ebp+SEC]
      cmp cl, 12
      jbe .s 
      mov cl,12
.s:   push 3
      pop ebx
.c:   lodsb
      movzx eax, al
      sub eax, 96
      imul eax, ecx
      imul eax, eax, 21       ;12 * 21 = 252. nært nok 256
      sar eax, 8
      add al,96
      stosb
      dec ebx
      jnz .c
      popad 
      ret
