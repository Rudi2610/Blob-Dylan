; The cross

cross:
      pushad
      mov dword [ebp+ROT+TURN+COS], 1 shl 14 ; no turn
      and dword [ebp + ROT + TURN + SIN],0
      mov edi, VERTS
      mov edx,TRIL
      lea esi,[ebp + CROSSBOX]
      push CRBN               ; 3 boxes

      ; Box: 6 sides, 4 corners each
.corner:  xor  ecx, ecx
.cn:  movzx ebx, byte [ebp+CROSSCORN+ecx]
      xor eax,eax
      mov [edi + V_NX], eax
      mov [edi + V_NY], eax
      mov [edi + V_NZ], eax
      push ecx
	shr ecx,2               ; side
      mov eax, ecx
      shr eax, 1              ; its axis
      test cl,1
      mov ecx,1 shl 14
      jnz .np
      neg ecx                 ; and which way
.np:  mov [edi+V_NX+eax*4],ecx
      xor ecx,ecx
.ax:  mov eax,ecx
      bt ebx, ecx             ; low or high on this axis
      jnc .mn
     add eax,3
.mn:  movsx eax, byte [esi + eax]
      shl eax, 8
      mov [edi+V_PX+ecx*4],  eax
      inc ecx
      cmp cl,3
      jb .ax
      pop ecx

      ; 2 triangles on every 4th corner
      test cl,3
      jnz .nt
      mov [edx + T_A],edi
      lea eax, [edi + REC]
      mov [edx + T_B], eax
      add eax, REC
      mov [edx + T_C], eax
      mov [edx + TRI + T_A],  edi
      mov [edx + TRI + T_B], eax
      add eax, REC
      mov [edx + TRI + T_C],eax
      add edx, 2 * TRI
.nt:  add edi, REC
      inc ecx
       cmp cl, 24
      jb .cn
      add esi, 6              ; next box
      dec dword [esp]
	jnz .corner
      pop eax
      mov [ebp+VERTEND], edi
     mov [ebp+TRIEND],edx
      popad
      ret
