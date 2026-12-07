; Text: bios font and stroke font as Voodoo triangles, font dust

; Text on: flat color, no slopes
tbeg: mov dword [VOODOO+FBZMODE], 0x4301
      mov dword [VOODOO+FBZCOLORPATH], 0
      xor eax,eax
      mov edi,VOODOO + DRD_X
      stosd
      stosd
      stosd
      stosd
      stosd
      mov edi,VOODOO + DRD_Y
      stosd
      stosd
      stosd
      stosd
      stosd
      ret

; and back to 3d
tend: mov dword [VOODOO+FBZMODE], 0x4731
      mov dword [VOODOO+FBZCOLORPATH], (1 shl 27) or 1
      ret

color:
      mov [VOODOO+STARTR],eax
      mov [VOODOO + STARTG], eax
      mov [VOODOO + STARTB],eax
      ret

; Fill a rectangle: 2 triangles
; eax = x0:x1, edx = y0:y1
fillr:
      pushad
      movzx ecx, ax
	shr eax,16
      movzx ebx, dx
      shr edx,16
      shl eax, 4                    ; 12.4
      shl ecx,4
      shl edx, 4
      shl ebx,4
      ;mov edi, VOODOO
      ;mov [edi + VERTEXAX], eax
      ;mov [edi + VERTEXAY], edx
      mov edi, VOODOO + VERTEXAX ;size: triangle registers from vertexax, all disp8
      xor esi, esi
     mov [edi], eax
      mov  [edi+VERTEXAY-VERTEXAX],edx
      mov [edi+VERTEXBX-VERTEXAX],ecx
      mov [edi + VERTEXBY - VERTEXAX],edx
      mov  [edi + VERTEXCX - VERTEXAX],ecx
      mov [edi+VERTEXCY-VERTEXAX], ebx
      mov  [edi+TRIANGLECMD-VERTEXAX], esi   ; draw
      mov [edi + VERTEXBY - VERTEXAX], ebx
      mov [edi + VERTEXCX - VERTEXAX],eax
      mov [edi + TRIANGLECMD - VERTEXAX],esi ; and the other half
      popad
      ret

; ====================================================================
; --- STROKE FONT ---
; ====================================================================
SEG_X0 = 0    ;a bar of a letter in segments
SEG_Y0 = 1
SEG_X1 = 2
SEG_Y1 = 3
putc:                              ;the bios font as voodoo triangles.
      pushad
      cmp byte [ebp+PY], 2
      jne .bios
      cmp byte [ebp + BST], 0
      jne .bios
      movzx eax,al
      cmp al,0x82                  ; e with accent
      jne  .ne
      mov al, 'E'
.ne:  cmp al, 'a'
      jb .uc
      cmp al, 'z'
      ja .uc
      sub al, 32                   ; upper case
.uc:  sub al, 32
      cmp al, 'Z' - 32
      jbe .in
      xor eax, eax
.in:  movzx ebx, word [ebp + letters -VB + eax*2]   ; one bit per bar
      lea esi, [ebp + segments -VB]
.sg:  shr ebx, 1
      jnc .sn
      movzx eax, byte [esi + SEG_X0]
      movzx ecx, byte [esi + SEG_X1]
      imul eax, [ebp + PX]
      imul ecx, [ebp + PX]
      add eax, [ebp+TX]
      add ecx,[ebp+TX]
      shl eax, 16
      or eax, ecx
      movzx edx,byte [esi+SEG_Y0]
      movzx ecx,byte [esi + SEG_Y1]
      add edx,[ebp + TY]
      add ecx,[ebp + TY]
      shl edx, 16
      or edx, ecx

      ; Bars of a letter: 1 line, skip 1
      movzx edi, dx
      shr edx, 16
      inc edx
      and dl,0xfe                  ; even lines
.c0:  cmp edx, edi
      jae .sn
      push edx
      lea ecx, [edx + 1]
      shl edx,16
      or edx, ecx
      call fillr
      pop edx
      add edx, 2
      jmp .c0
.sn:  add esi,4
      test ebx,ebx
      jnz .sg
      imul eax, [ebp + PX], SG_ADV
      add [ebp + TX], eax           ; next letter
      popad
      ret

; ====================================================================
; --- BIOS FONT ---
; ====================================================================
.bios:
      mov ecx, [ebp + PY]
      push 8
      pop edx
      xor ebx, ebx
      ;mov edx, [ebp + ROWS]
      ;add edx, [ebp + ROWH]
      mov [ebp + ROWH],ecx
       mov [ebp + CUTMASK], bl
      mov [ebp + ROWS], edx
      movzx eax, al
      mov esi, [ebp+fontp -VB]
      test al, al
      jns .lo
      mov esi,[ebp + fontp2 -VB]   ; chars 128-255
      and  al,0x7f
.lo:  lea esi,[esi+eax*8]
      mov ebx,  [ebp + TY]
.fontrow:   mov al, [esi]
      mov ecx,[ebp + TX]
.s:   test al,al
      jz .nr
	jns .zero
      mov edi, ecx                 ; a run of pixels: one rectangle
.one: add ecx, [ebp+PX]
      add al,al
      js .one
      push eax
      push edx
      test byte [ebp + BST], 32
      jz .hz

      ; Turned 90 degrees
      mov eax,  [ebp + TY]
      sub eax,[ebp + TX]
      lea  edx, [eax+edi]
      shl edx, 16
      add eax,ecx
      or edx, eax
      mov eax,[ebp + TX]
      add eax,[ebp+TY]
      sub eax, ebx
      mov edi, [ebp+PY]
       lea eax, [eax + edi*8]
      sub edi, eax
      neg edi
      shl edi, 16
      or eax, edi
       jmp .f
.hz:
      mov eax,edi
      shl eax, 16
      or  eax,ecx
      mov edx, ebx
      shl edx,  16
      or edx,ebx
      add edx,[ebp + PY]         ;size: rh is always py, rn is edx = 8, cutm is always 0
      ;mov eax, ebx
      ;sub eax, [ebp + TY]
      ;test al, [ebp + CUTMASK]
      ;jnz .sm
      cmp byte [ebp + PX],5
      jne .f
      cmp  byte [ebp + SCENENR],0
      jne .f

      ; Big letters in scene 0 grow down over time, each run at its own speed
      imul edi, edi, 0x9e3779b1
      shr edi, 28
      imul edi, [ebp + VTIME]
       shr edi, 8
      add edx, edi
.f:   call fillr
      pop edx
      pop eax
      jmp .s
.zero:add ecx, [ebp + PX]
      add al, al
      jmp .s
;.nr:  add ebx, [ebp + ROWH]
.nr:  add  ebx,[ebp + PY]
      inc esi
      dec edx
      jnz .fontrow
      mov eax, [ebp+PX]
      shl eax, 3
     lea edi,[ebp+TX]
      test byte [ebp + BST], 32
      jz .ax
      scasd                        ; turned: move ty instead
.ax:
      add [edi], eax
      popad
      ret

; ====================================================================
; --- FONT DUST ---
; ====================================================================
;font dust: dark letters near the edges, mostly close to them (the squared ah).
;rand2 follows the ticks, so the dust only moves when time does
fdust:pushad
      call tbeg
      and dword [VOODOO+ALPHAMODE],0
      ;xor eax, eax
      call color           ;size: tbeg left eax 0
      mov al, FDUSTS
      mov [ebp+PX],eax
      mov [ebp+PY],eax
      push FDUSTN
      pop ecx
.l:   call rand2
      lea edi,[ebp+TX]     ;size: tx and ty through edi
      movzx edx, ah
      imul edx, edx
      shr edx,10                   ; distance from the edge
      mov esi,eax
      shr  esi, 16
      imul ebx, esi, FDW
      shr ebx, 16
      mov [edi], ebx
      imul esi, esi, FDH
       shr esi,16
      mov [edi+TY-TX], esi
      mov bx, FDW
	test al, 1                   ; left/right or top/bottom
      jz .x
      scasd
      mov bx, FDH
.x:   test al,2                    ; and which one
      jz .s
      neg edx
      add edx,ebx
.s:   mov [edi], edx
      call putc
      loop .l
      popad
       jmp tend
