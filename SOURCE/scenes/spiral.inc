; The blob's path: spiral, heart morph and slide

spir: push dword [ebp+VTIME]
      fild dword [esp]
      fmul dword [ebp + KPERSCENE] ; 0..1 through the scene
      fst dword [ebp + SCENEPOS]
      fld st0
      fld1
      fsub st0, st1
      fmulp               ; u * (1 - u)
      fimul word [ebp + K14]
      fistp dword [ebp + HUMP]

      ; Heart morph: up after heartin, down before heartout
      xor eax, eax
      test byte [ebp+MECH],  64
      jz .move
      fld st0
      fsub dword [ebp + KHEARTIN]
      fmul dword [ebp+KHEARTSPD]
      push eax
      fistp dword [esp]
      fld st0
      fsubr dword [ebp + KHEARTOUT]
      fmul dword [ebp+KHEARTSPD]
      push eax
      fistp dword [esp]
      pop edx
      pop eax
      cmp eax, edx
      jl  .h0
      xchg eax, edx
.h0:  test eax,  eax
      jns .h1
      xor eax, eax
.h1:  cmp eax, 230
      jbe .move
      mov eax, 230
.move:  mov [ebp+MORPH], eax

      ; Spiral: radius (2^-x)^2, angle pi * u
      test byte [ebp+MOVF],4
      jnz .v
      fld1
      fsubrp
.v:   fld st0
      fmul dword [ebp + KSPIRAL] 
      fchs
      f2xm1
      fld1
      faddp
      fmul st0, st0
      fxch
      fldpi
      fmulp
      fsubr dword [ebp+KANGLE0]
      fsincos
	fmul st0, st2
      fimul word [ebp+KRADIUS]
      fistp dword [esp]
      mov eax, [esp]
      fmul st0, st1
      fimul word [ebp + KRADIUS]
      fistp dword [esp]
      mov edx, [esp]
      fimul word [ebp+KFOCUS]
      fistp dword [ebp + FOCUS]
      mov ecx, [ebp+FOCUS]
      sub ecx, FHEART     ; morph pulls the lens to the heart's
      imul ecx, [ebp + MORPH]
      sar ecx, 8
      sub [ebp + FOCUS],ecx
      mov ecx, eax
	imul ecx, [ebp + MORPH]
      sar ecx, 8
      sub eax,ecx
      mov ecx,edx
      imul ecx,[ebp+MORPH]
      sar ecx, 8
      sub edx,ecx
      cmp byte [ebp + SCENENR], 0 ; scene 0 runs mirrored
      jne .n
      neg eax
      add eax, (MV_TX-MV_EX)*16
      add edx, (MV_TY-MV_EY)*16
.n:   add eax, MV_EX * 16
      add edx,MV_EY * 16

      ; Slide in and out while the hump is low. odd scenes in x, even in y
      mov ecx, MV_SLIDE
      sub ecx,[ebp + HUMP]
      sar ecx, 2
      jns .p
      xor ecx, ecx
.p:   imul ecx, ecx
      imul ecx, ecx, MV_DIST
      sar ecx, 8
      test byte [ebp + MOVF], 1 ; mirror x
      jz .fx
      neg eax
      add eax, 640 * 16
.fx:  test byte [ebp + MOVF], 2
      jz .fy
      neg edx
      add edx,480 * 16
.fy:  test byte [ebp + SCENENR], 1
      jz .e
      sub eax, ecx
      xor ecx,ecx
.e:   sub  edx,ecx
      mov [ebp + CENTERX], eax
      mov [ebp + CENTERY], edx
      pop eax
      ret

