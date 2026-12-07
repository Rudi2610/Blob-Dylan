;the background: noise and the big words

back: pushad
      mov edi,VOODOO
      and dword [edi + DAD_X],0
	and dword [edi + DAD_Y], 0
      mov dword [edi + FBZMODE], 0x4301
      and dword [edi+ALPHAMODE],0
      mov dword [edi + FBZCOLORPATH],(1 shl 27) or 1 or (1 shl 4) or (3 shl 10) or (1 shl 13) or (1 shl 14)
      ; Noise
      movzx eax, byte [ebp + ad_flash -VB]  ;the adlib channel flashes the noise
      ;mov al, 0xff                         ;full flash all the time, to see the noise
      imul eax, eax, 0x010101
      mov [edi+COLOR0], eax
      mov dword [edi + TEXTUREMODE],TMNOISE
      mov dword [edi+TEXBASEADDR], NOISEB / 8
      call rand2              ;a new spot in the noise every frame, so it crawls
      shr  eax, 7
      mov [edi + STARTS], eax
      call rand2
      shr eax, 7
      mov [edi + STARTT], eax
      mov dword [edi+STARTA],NOISEA shl 12
      xor eax, eax
      mov [edi+DSD_Y], eax
       mov [edi + DTD_X],eax
      mov eax, (1 shl 17) / NPX
      mov [edi + DSD_X], eax
      mov [edi + DTD_Y], eax
      mov eax, 640
      mov edx, 480
      call fillr
      mov dword [edi + TEXTUREMODE], TMENV
      mov dword [edi + TEXBASEADDR], 0

	;
	; big words
	;

      call tbeg
      mov eax, BIGC shl 12 
      call color 
      mov dword [edi - DSD_Y + STARTA], 255 shl 12
      lea esi, [ebp + BIGS -VB]
      mov ecx, [ebp + SCENENR]
      jecxz  .bf
.skiplines:  lodsb          ;same skip as in the writer. never tried sharing it
      test al, al
      jz .bn
      lodsw
.bt:  lodsb
      test al,al
     jnz .bt
      jmp .skiplines
.bn:  loop .skiplines
.bf:  xor eax, eax
      lodsb
      mov [ebp + BST],al
      test al, al
      jz .nb
      and al,31
      mov [ebp + PX], eax
      mov [ebp+PY], eax
      xor eax, eax
      lodsb
      shl eax, 2
      mov [ebp+TX], eax
      xor eax, eax
      lodsb
      add eax,eax
      mov [ebp+TY],eax
      test byte [ebp + BST], 128  ;bit 7: the word shakes a bit
      jz .bc
      call rand2
      sar eax, 29
      add [ebp+TX],  eax
      call rand2
      sar eax, 29
      add [ebp + TY], eax
.bc:  lodsb
      test al, al
      jz .bf
      call putc
      test byte [ebp+BST], 64   ;bit 6: letters go downwards
      jz .bc
      mov eax, [ebp + PY]
      shl eax, 2
      add [ebp + TY],eax
      jmp .bc
.nb:
.nl6: call tend
      popad
      ret

lines:                        ;empty, left from an older version.
      ret                     ;taking it out made the .com 2 bytes bigger, so here it stays
                              ;don't ask. packers...
