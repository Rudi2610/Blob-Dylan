;The writer: text cards fading in and out

writer:
      pushad
      movzx ebx,byte [ebp+SEC]
      cmp bl,[ebp + TLEN]
      ja .x 
      call tbeg
      mov dword [VOODOO+ALPHAMODE], 0x5110
      movzx eax,byte [ebp + SEC]   ;how far into this second we are, as a fade 0..255
      imul eax,  eax, TICKS
      mov edx, [ebp+VTIME]
      sub edx,eax
      shl edx, 3
      cmp  edx,255
	jbe .a
      mov edx,255
.a:   push 255
      pop edi
      cmp  bl,[ebp+TLEN]
      inc ebx                 ;inc leaves the carry alone, so jb still sees the cmp
                              ;(ser feil ut, men virker. ikke rør!)
      jb .in                  ;falls through in the last second: then all of it fades out
      not dl
      mov edi, edx 
      mov bl,255
.in:  lea esi, [ebp+CARDS -VB]
      mov ecx,[ebp + SCENENR]
      jecxz .f
.skipcard:  lodsb            ;find this scene's card. no index, just skip the ones before it
      test al,al
      jz .sn
      lodsw
.st:  lodsb
      test al,al
      jnz .st
      jmp .skipcard
.sn:  loop .skipcard
.f:   mov dword [VOODOO+FBZCOLORPATH], (1 shl 4) or (1 shl 10) or (1 shl 13) 
      push 2                  ;glitch on: 2 extra passes with their own tint, pushed left and right.
      pop eax                 ;pass 2 is the real one
      cmp dword [ebp+GLITCHX], 0
      je .p                     ;nop this out to see all 3 tints every frame
      xor eax, eax
	;
	; the passes
	;
.p:   mov [ebp + PASS],eax
.pass:push esi
      push ebx
      mov eax, [ebp + PASS]
      mov ecx, [ebp + TINT + eax*4]
      mov  [VOODOO + COLOR0], ecx
      lea ecx, [eax*2 - 1]
      imul ecx, [ebp + GLITCHX]
      sar ecx, 4
      cmp al, 2
      jb .xo
      xor ecx,ecx
.xo:  mov [ebp + XOFF], ecx
.line:  lodsb
      movzx ecx, al
      test ecx, ecx
      jz .end
      dec ebx
      js .end
      mov eax,edi
      jnz .leaves
      mov eax, edx
.leaves:  test cl, cl       ;bit 7: this line goes away at tpage
      jns .k
      cmp byte [ebp + SEC], TPAGE
      jb .k
      ja .gone
      mov eax, edx
      not al
.k:   shl eax, 12
      mov [VOODOO + STARTA], eax
      mov eax, 0xa8000
      test cl, 64             ;bit 6: bright
      jz .dim
      mov eax, 0xff000
.dim: call color
      xor  eax, eax
      lodsb
      shl eax, 2
      add eax, [ebp + XOFF]
      mov [ebp + TX], eax
      xor eax, eax
      lodsb
      add eax, eax
      mov [ebp + TY], eax
      mov eax, ecx            ;bits 0-2 and 3-5: how big a font pixel is
      and eax, 7
      mov [ebp + PX],eax
      shr ecx, 3
      and ecx, 7
      mov [ebp + PY], ecx
.ch:  lodsb
      test al, al
      jz .line
      call putc
      jmp .ch
.gone:lodsw
.gl:  lodsb
      test al,al
      jnz .gl
      jmp .line
.end: pop ebx
      pop esi
      inc dword [ebp + PASS]
      cmp byte [ebp + PASS],3
      jb .pass
     mov dword [VOODOO + ALPHAMODE], 0
      call tend
.x:   popad
      ret
