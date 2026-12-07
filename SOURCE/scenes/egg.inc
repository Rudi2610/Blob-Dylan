; The egg: fragments, how it hatches

; ====================================================================
; --- EGG SHAPE: 9 POINTS PER FRAGMENT ---
; ====================================================================
eggmk:pushad
      mov edi,  EGGT
      xor ebx,ebx
.fragment:  xor ecx, ecx
.bj:  lea esi, [edi+SH_PT]
      xor edx,edx
.pk:  push edx
      mov eax, edx
       cdq
      push 3
      div dword [esp]               ; 3x3 points
      lea eax, [eax+ebx*2]
      mov [esp], eax
      mov eax, ebx
      and eax, 1
      add eax,  edx
      lea eax,[eax + ecx*2]
      push eax

      ; Cracks: two waves over the shell
      fild dword [esp+4]
      fmul dword [ebp+KPI10]
      fsub dword [ebp + KPI2]
      fld st0
      fadd st0, st0
      fadd st0, st0
      fild dword [esp]
      fmul dword [ebp + KEGW]
      faddp
      fsin
      fmul dword [ebp + KEGC]
      fild dword [esp]
      fmul dword [ebp+KPI10]
      faddp
      fld st0
      fadd st0, st0
      fadd st0, st1
      fild dword [esp + 4]
      fmul dword [ebp + KEGQ]
      faddp
      fsin
      fld st2
      fcos
      fmulp
      fmul dword [ebp + KEGA]
      faddp st2,st0

      ; Sphere point, longer in y
      fsincos
      fld st2
      fsincos
      fmul dword [ebp + KEGZ]
      fld st0
      fmul st0, st3
      fstp  dword [esi + VEC_Z]
      fmul st0, st3
      fmul dword [ebp + KEGY]       ; egg
      fstp dword [esi + VEC_Y]
      fmul dword [ebp+KEGZ]
      fstp dword [esi + VEC_X]
      fstp st0
      fstp st0
      fstp st0
      add esp,8
      pop edx
      add esi, VEC
      inc edx
      cmp edx, 9
      jb .pk
      push esi
      push edi
      lea esi, [edi + SH_PT + 4 * VEC]   ; middle point = center
      movsd
      movsd
      movsd
      pop edi
      pop esi

      ; Spin axis: across the center, a bit random
      fld dword [edi + SH_C + VEC_Z]
      fchs
      fstp dword [edi + SH_AX + VEC_X]
      call rand01
      fsub dword [ebp + KHALF]
      fstp dword [edi + SH_AX + VEC_Y]
      mov eax, [edi + SH_C + VEC_X]
      mov [edi + SH_AX + VEC_Z], eax
      fldz
      xor eax, eax
.ul:  fld dword [edi + SH_AX + eax]
      fmul st0, st0
      faddp
      add eax,4
      cmp al, VEC
	jb .ul
      fsqrt                         ; length
      xor eax,eax
.un:  fld dword [edi+SH_AX+eax]
     fdiv st0, st1
      fstp dword [edi+SH_AX+eax]
      add eax, 4
      cmp al,VEC
      jb .un
      fstp st0
      call rand01
      fmul dword [ebp + KEGS]
      fadd dword [ebp + KEGB]
      fstp dword [edi + SH_FLY]     ; how far
       call rand01
      fadd st0, st0
      fld1
      fsubp
      fstp dword [edi + SH_SPIN]    ; -1..1
      add edi, EGGSH
      inc ecx
      cmp ecx, EGGNS
      jb .bj
      inc ebx
      cmp ebx,EGGNB
      jb .fragment
      popad
      ret
rand01:call rand
      shr eax, 9
      push eax
      fild dword [esp]
      fmul dword [ebp + K2POWM23]   ; 0..1
      pop eax
      ret

; ====================================================================
; --- EGG: EVERY FRAME ---
; ====================================================================
;every frame: squeeze, hatch, then each fragment turned and moved out.
;two copies of every point, the inside one with its normal turned round,
;so you see both sides of the shell
egg:or dword [ebp + EGGR], -1
      and dword [ebp + EGGT0], 0
      and dword [EGGV + EG_T], 0
      test byte [ebp + MOVF], 8
      jz .no
      pushad
      mov ebx, EGGV           ;size: the egg's variables through ebx
      mov edi, [ebp + VERTEND]
      ;mov eax, [ebp + VERTEND]
      ;mov [ebp + EGGR], eax
      mov [ebp + EGGR], edi
      mov eax, [ebp + TRIEND]
      mov [ebp + EGGT0], eax

      ; Squeeze
      fld dword [ebp + SCENEPOS]
      fld st0
      fsub dword [ebp+KEGT0]
       fmul dword [ebp+KEGT1]
      fld st0
      fabs
      faddp
      fmul dword [ebp + KHALF]
      fld1
      fsubr st0, st1
      fabs
      fsubp
      fld1
      faddp
      fmul dword [ebp + KHALF]      ; clamp 0..1
      fmul dword [ebp+KEGG]
      fld1
      fsubrp
      ;fstp dword [EGGV + EG_SCALE]
      fstp dword [ebx+EG_SCALE]

      ; Hatch
      fld st0
      fsub dword [ebp + KEG0]
      fmul dword [ebp+KEG1]
      fld st0
      fabs
      faddp
      fmul dword [ebp+KHALF]
      fld1
      fsubr st0,st1
      fabs
      fsubp
      fld1
      faddp
      fmul dword [ebp + KHALF]
      fmul st0, st0
      fmul st0, st0
      fmul st0, st0                 ; ^8: slow, then fast
      fst dword [ebx + EG_T]

      ; Blob inside scaled
      fmul dword [ebp + KBL2]
      fxch
      fdiv dword [ebp+KEGT0]
     fld1
       fsubr st0, st1
      fabs
      fsubp
      fld1
      faddp
      fmul dword [ebp + KHALF]
      fmul dword [ebp + KBL1]
      fsubrp
      fadd dword [ebp+KBL0]
      push 65536                    ; scale to 16.16 fixed point
      fimul dword [esp]
      fistp dword [esp]
      pop edx                       ; the blob's scale
       mov esi,VERTS
;.bl:  cmp esi, [ebp + EGGR]
.bl:  cmp esi, edi
      jae .bd
      xor ecx, ecx
.bk:  mov eax, [esi+V_PX+ecx]
      imul eax,edx
	sar eax, 16
      mov [esi + V_PX + ecx],  eax
      add ecx, 4
      cmp cl, VEC
      jb .bk
       add esi, REC
      jmp .bl
.bd:

      ; Every fragment: turn, fly out, two sides
      mov esi,EGGT
      push EGGNB * EGGNS
.sh:  mov eax, [esi + SH_AX + VEC_X]
      mov [ebx + EG_AX + VEC_X], eax
      mov eax, [esi + SH_AX + VEC_Y]
      mov [ebx + EG_AX + VEC_Y], eax
      mov eax, [esi + SH_AX + VEC_Z]
      mov [ebx + EG_AX + VEC_Z], eax
      fld dword [esi + SH_SPIN]
      fmul dword [ebp + KEGR]
      fmul dword [ebx+EG_T]
      fsincos
      fst dword [ebx + EG_COS]
      fld1
       fsubrp
      fstp dword [ebx + EG_1MC]     ; 1 - cos
      fstp dword [ebx + EG_SIN]
      fld dword [esi + SH_FLY]
      fmul dword [ebp + KEGD]
      fmul dword [ebx + EG_T]
     fld  dword [ebp+KEGM]
      fld st1
      fsub st0, st1
      fabs
      fsubp
      faddp
      fmul dword [ebp + KHALF]      ; min(fly, kegm)
      fld1
      faddp
      fstp dword [ebx+EG_FLY]
      push edi
      ;mov ebx, edi
      xor ecx,ecx
.pt:  lea edx,[esi+ecx+SH_PT]
      xor eax, eax
.o:   fld dword [edx+eax]
      fsub dword [esi+SH_C+eax]
      fmul dword [ebx+EG_SCALE]
      fstp dword [ebx+EG_IN+eax]
      add eax, 4
      cmp al,VEC
      jb .o
      push edx
      ;mov edx, EGGV + EG_IN
      lea edx, [ebx + EG_IN]
      call erot                     ; the point
      xor eax, eax
.p:   fld dword [esi + SH_C + eax]
      fmul  dword [ebx+EG_FLY]
      fadd dword [ebx+EG_OUT+eax]
      fimul word [ebp + K14]
      fist dword [edi + V_PX + eax]
      fistp dword [edi+9*REC+V_PX+eax]   ; inside copy
      add eax, 4
      cmp al, VEC
      jb .p
      pop edx
      call erot                     ; and its normal
      xor eax,eax
.n:   fld dword [ebx+EG_OUT+eax]
      fimul word [ebp+K14]
      fist dword [edi + V_NX + eax]
      fchs
      fistp dword [edi + 9 * REC + V_NX + eax]
       add eax,4
      cmp al, VEC
      jb .n
      add edi, REC
      add ecx,VEC
      cmp ecx, 9 * VEC
       jb .pt

      ; Triangles from EGTRI, 16 of them
      pop edx                      ;the fragment's first vertex
      push esi
      mov edi,[ebp + TRIEND]
      lea esi,[ebp + EGTRI]
      push 48
      pop ecx
.tris:xor eax,eax
      lodsb
	;movzx eax, al
      imul eax,eax,REC
      add eax, edx
      stosd
      loop .tris
      mov [ebp + TRIEND], edi
      lea edi, [edx + 18 * REC]     ; 9 points, 2 sides
      pop esi
      add esi, EGGSH
      dec dword [esp]
      jnz .sh
     pop eax
      mov [ebp + VERTEND],edi
      popad
.no:  ret
