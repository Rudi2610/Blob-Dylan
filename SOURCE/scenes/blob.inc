;The blob: textures (noise and envmap), the automaton and the mesh
;it's my take on the 3d game of life... with surface nets on top. or something

texgen:
      mov edi,  VOODOO + TEXMEM
.a:   call texpart
      test edi,edi 
      jnz .a
      ret
texpart:
.t:   mov eax, edi
      shr eax,1
      inc eax
      call tx
      push dx
      dec eax
      call  tx
     push dx
      pop eax
      stosd
	test di, 0x1fff
      jnz .t
     bt edi,17
      jnc .envtexel
      xor edi, edi
.envtexel:   ret

     ;
     ; one texel
     ;
tx:
      pushad
      mov ebx, eax
      xor bl, bh
      and ebx,1
      shl ebx, 2
      test ah, 1
      jz .d
      add ebx,2
.d:   xor ax, 0x8080
      movsx esi,al
      movsx ecx, ah
      lea edx,[esi + 49]
      imul edx, edx
      add ecx, 30
      imul ecx, ecx
      lea ecx, [ecx + edx + 64]
      mov eax, 0x10000
      cdq
      div ecx
      add ebx, eax
      mov eax, esi
      imul eax, eax
      imul eax, 41
      shr eax, 12
      sub ebx, eax
      mov al, [ebp + TMODE]
     dec al
      jnz .rings
      lea eax, [esi + 128]
      and al, 31
      cmp al, 3
      jae .m0
      add ebx, 110
      jmp .m0
.rings:  dec al
      jnz  .spiral
      test  ch, 2
      jz .m0
      add ebx, 45
.spiral:  dec al
      jnz .m4
      mov al, [esp+PA_EAX+1]
      xor al, 0x80
      movsx eax, al
      push eax
      fild dword [esp]
      imul eax, eax
      mov [esp], esi
      fild dword [esp]
      mov edx, esi
      imul edx,edx
      add eax, edx
      mov [esp], eax
      fxch
      fpatan
      fldpi
      fadd  st0,st0
      fdivp
      fld dword [ebp+KSP]
      fild dword [esp]
      fyl2x
      fsubrp
      fld st0
      frndint
      fsubp
      fabs
      fcomp dword [ebp + WSP]
      fnstsw ax
      sahf
      pop eax
      jae .m0
      add ebx, 100
      jmp  .m0
.m4:  cmp al,2
      je .machined
      cmp al, 1
      je .stone
      mov eax, [esp + PA_EAX]
      and eax, 0xfefe
      imul eax,eax,0x9e3779b1
      mov  edx, eax
      shr edx, 15
      xor eax, edx
      imul eax,eax,0x9e3779b1
      shr eax, 26
      add ebx, eax
      jmp .m0
.stone:  mov ebx, [esp + PA_EAX]
      xor bl, bh
	and ebx,1
      shl ebx, 2
      test byte [esp + PA_EAX + 1], 1
      jz .dd
      add ebx,2
.dd:  mov eax,[esp + PA_EAX]
      and eax,0xfefe
      call .hash
      xchg edx, eax
      mov eax, [esp + PA_EAX]
      and eax, 0xfcfc
      call .hash
      add eax, edx
      neg  eax
      lea esi, [eax + 24]
      jmp .m0
.hash:  imul eax,eax,0x9e3779b1
      mov  ecx, eax
      shr ecx,15
      xor eax, ecx
      imul eax, eax, 0x9e3779b1
      shr eax, 27
      ret
.machined:  lea eax, [esi + 128]
      test al, 3
      jnz .g5
      add ebx, 50
.g5:  shl esi, 3
.m0:
      ; Sky down to ground, by y
     push 48
      pop ecx
      sub ecx, esi
      jns .w1
      xor ecx,ecx
.w1:  cmp ecx, 96
      jb .w2
      mov cl, 96
.w2:  imul ecx, 683     ;683 = 65536 / 96
      lea esi,[ebp+GROUND]
      push 1
      pop edi
.skyground:  movzx eax, byte [esi + SKY - GROUND]
      movzx edx, byte [esi]
      sub eax, edx
      imul eax,ecx
      sar eax, 16
      add eax, edx
      add eax,ebx
      test ah, ah
      jz .ok
      sar eax, 31
      not eax
.ok:  shr al, 3
      movzx eax, al
      shl edi, 5
      or edi, eax
      inc esi
	test di, di
      jns .skyground
      mov [esp + PA_EDX], edi
      popad
      ret

;The automaton: noise, rule steps, blur and the smooth field

rand:
      imul eax, [ebp + SEED], 1103515245 ;good old c library rand
      add eax, 12345
      mov [ebp + SEED], eax
      ret
rand2:                        ;a hash of the frame and a counter. same frame, same numbers
      mov eax, [ebp + GTICKS]
      shl eax, 6
      add eax, [ebp+RAND2N]
      inc dword [ebp + RAND2N]
      imul eax, eax, 0x9e3779b1
      ror eax, 15
      imul eax,eax,0x85ebca6b
      ret



vtnow:pushad 
      mov eax,[ebp+MUSICACC]
      imul eax, eax, TICKS
      xor edx, edx
      mov ecx, UPS
      div ecx
.s:   movzx ecx, byte [ebp + SEC]
      imul ecx, ecx, TICKS
      add eax,ecx
      mov [ebp+VTIME], eax
      popad
      ret

preset:
      mov [ebp+PRESETNR], ecx
      imul ecx, ecx, 20
      lea esi, [ebp+PRESETS+ecx]
      lea edi,[ebp+SURVIVE]
      push 5
     pop ecx
      rep movsd

noise:
       and dword [ebp+AGE], 0
      xor ecx,ecx
      mov edx, [ebp + SEED]
.n:   imul edx,edx,1103515245
      add edx, 12345
      mov eax, edx
      shr eax, 24
      cmp al, [ebp + DENSITY]
      setb al
      mov [STATE + ecx], al
      mov [ALIVE + ecx], al
      inc ecx
      cmp ecx, N * N * N
      jb .n
      mov [ebp + SEED], edx
      call count

target:
      call glide
      mov esi, CNT
      mov edi,TA
      push 1
      pop ebx
      call boxp
      mov esi, TA
      mov edi, TB
      mov ebx, N
      call boxp
      mov esi, TB
      call wrap
      mov esi, IDXL
.l:   lodsd
      xchg eax, ebx
      movzx eax, byte [ebx + TB - N * N]
      movzx edx, byte [ebx + TB]
      add eax, edx
      movzx edx, byte [ebx + TB + N * N]
      add eax, edx
      shl eax, 6
      sub eax, [LV + ebx*4]
      mov cl, [ebp + STEPSHIFT]
      sar eax, cl
      mov [DV + ebx*4], eax
      cmp esi, [ebp + INSIDEEND]
      jb .l
      ret

castep:                     ;one step of the automaton. crowded cells live, lonely ones die
      xor ecx, ecx
      xor edi, edi
      mov ebx, [ebp + SURVIVE]
      mov esi, [ebp + BORN]
.cell:   movzx edx, byte [CNT + ecx]
      movzx eax, byte [ALIVE + ecx]
      sub edx, eax
      mov al, [STATE+ecx]
      cmp al, 1
      ja .dying
      jb .dead
      bt ebx, edx
      jc .st
.dying:  inc eax
      cmp eax, [ebp + NSTATES]
      jb .st
      xor eax, eax
      jmp .st
.dead:bt esi, edx
      adc al, 0
.st:  mov [STATE + ecx], al
      cmp al, 1
      sete al
      cmp al,[ALIVE+ecx]
      mov [ALIVE + ecx],  al
      setne al
      add edi, eax
      inc ecx
      cmp ecx, N * N * N
      jb .cell
      mov [ebp + CHANGES], edi

; Count neighbours: a 3x3x3 box sum, x then y then z
count:
      mov esi, ALIVE
      mov edi, CNT

      push edi
      mov edi, TA
      push 1
      pop ebx
      call boxp
      mov esi, TA
      mov edi, TB
      mov ebx, N
      call boxp
      mov esi, TB
      pop edi
      mov ebx,N * N

boxp:
      call wrap
      lea edx,[ebx + 4]
      neg edx
      mov ecx, N*N*N / 4
.l:   lodsd
      add eax, [esi+edx]
	add eax, [esi + ebx - 4]
      stosd
      loop .l
      ret
macro fmax2
{ 
      fld st1
      fsub st0, st1
      fabs
      faddp
      faddp
      fmul dword [ebp+KHALF]
}
shape:
      pushad
      mov esi,IDXL
.hl:  lodsd
      mov edi, eax
      push 3
      pop ecx
.hk:  push N
      pop ebx
      cdq
      div ebx
      lea edx, [edx*2 - (N - 1)]
      push edx
      loop .hk
      test byte [ebp + MECH], 32
      jnz .gear
      fild dword [esp]
      fmul dword [ebp + KHZ]
      fmul st0,st0
      fild dword [esp + 4]
      fmul dword [ebp + KHN]
      fild dword [esp + 8]
      fmul dword [ebp + KH]
      fld st0
      fmul st0, st0
      faddp st3, st0
      fabs
      fsqrt
      fmul st0, st1
      fxch
      fmul st0, st0
      faddp st2, st0
      fsubp st1, st0
      fld1
      fsubp st1, st0
      jmp .k
.gear:fild dword [esp + 8]
      fmul dword [ebp+KG]
      fild dword [esp + 4]
      fmul dword [ebp + KG]
      fld st1
	fmul st0, st0
      fld st1
      fmul st0, st0
      faddp
      fsqrt
      fxch st2
      fpatan
      fmul dword [ebp + KNT]
      fcos
      fld st0
      fmul st0, st0
      fadd dword [ebp+KSQ]
      fsqrt
      fdivp st1, st0
      fmul dword [ebp + KT]
      fadd dword [ebp + KR0G]
      fsubr st0, st1
      fxch
      fsubr dword [ebp + KRH]
      fmax2
      fild dword [esp]
      fmul dword [ebp + KG]
      fabs
      fsub dword [ebp+KHT]
      fmax2
      fmul dword [ebp + K333]
.k:   push 1458
      fimul  dword [esp]
      fistp dword [esp]
      pop eax
      add esp, 12
      cmp eax, 1458
      jle .hc
      mov eax,1458
.hc:  add eax, [PEN + edi*4]
      mov [HRT+edi*4], eax
      cmp esi,[ebp + INSIDEEND]
      jb .hl
      popad
       ret

wrap:
      pushad
      lea edi, [esi - N * N]
      add esi, N * N * N - N * N
      mov ecx, N * N
      rep movsb
      xchg esi, edi
      mov ecx, N * N
      rep movsb
      popad
      ret

rstep:call castep
      ;jmp noise                ;new noise every step. just flicker
      mov eax, [ebp + CHANGES]
      cmp eax, 8
      jb .newnoise
      xchg eax, [ebp + LASTCHANGES]
      cmp eax, [ebp + LASTCHANGES]
      jne .age
      add dword [ebp + AGE], 31

.age: inc dword [ebp + AGE]
      cmp dword [ebp + AGE], 1024
      jb .x
.newnoise: jmp noise
.x:   ret

glide:                        ;the smooth field slides after the automaton, gk steps at a time
      cmp dword [ebp + GK], 0
      je .x
      mov esi, IDXL
.l:   lodsd
      xchg eax, ebx
      mov ecx, [LV + ebx*4]
      mov edx, [GACC + ebx*4]
      mov edi, [ebp + GK]
.k:   add ecx, [DV+ebx*4]
      mov eax,ecx
      sar eax, 6
      add eax, edx
      sar edx,2
       sub eax,edx
      xchg eax, edx
      dec edi
      jnz .k
       mov [LV + ebx*4],ecx
      mov [GACC + ebx*4], edx
      cmp esi,[ebp + INSIDEEND]
      jb .l
      and dword [ebp + GK], 0
.x:   ret

field:
      mov esi, IDXL
      mov edi, [ebp+MORPH]
.l:   lodsd
      xchg eax,ebx
      mov ecx, [PEN + ebx*4]
      sub ecx,[GACC + ebx*4]
      add ecx,[ebp+ISOLEVEL]
      test edi, edi
      jz  .s
      mov eax, [HRT + ebx*4]
      sub eax,ecx
      imul eax,edi
      sar eax, 8
      add ecx, eax
.s:
      mov [FLD + ebx*4], ecx
      shr ecx, 31
      mov [SGN + ebx], cl
      cmp esi, [ebp + INSIDEEND]
      jb .l
      ret

	;
	; the mesh
	;

;Surface nets: a vertex per cell, normals and triangles, a quad per cut edge. no tables

march:
      push 1
      pop edx
      mov esi, SGN
.mp:  mov ebx, [ebp+OFS+edx*4]
      add ebx, esi
	mov ecx, edx
      xor edi, edi
.ml:  mov eax,  [ebx+edi]
      shl eax, cl
      add eax, [esi + edi]
      mov [MSK+edi], eax
      add edi,4
      cmp edi, N * N * N
      jb .ml
      mov esi,MSK
      add  edx, edx
      cmp dl,8
      jb .mp
      mov edi,TRIL
      mov dword [ebp+VERTEND], VERTS
      xor ecx, ecx
.scan:test cl,3
      jnz .one
      mov eax, [MSK + ecx]
      inc eax
      cmp eax, 1
      ja .one
      add ecx,4
     jmp .end
.one: mov al, [MSK+ecx]
      inc eax
      cmp al, 1
      ja cell
.next:inc ecx
.end: cmp ecx, N * N * N
      jb .scan
      mov [ebp + TRIEND], edi
      ret

cell: dec eax
      movzx ebx, al
      mov [ebp + CELLNR], ecx
      call mkv
      lea esi, [ebp+AXS]
      push 1
      pop ecx
.q:   mov eax, ebx
      shr eax,cl
      xor eax,ebx
      shr eax, 1
      jnc .nq
      mov eax,[esi + 4]
      mov edx, [esi+8]
      test bl, 1
      jnz .w
      xchg eax, edx
.w:   push esi
      push ecx
      mov esi, [ebp+CELLNR]
      lea esi, [VP + esi*4]
      neg eax
      neg edx
      mov ecx, [esi]
      mov [edi + T_A], ecx
      mov [edi+TRI+T_A], ecx
      mov ecx,[esi+eax]
      mov [edi+T_B],ecx
      add eax, edx
      mov ecx,[esi + eax]
      mov [edi + T_C], ecx
      mov [edi + TRI + T_B],ecx
      mov ecx, [esi + edx]
      mov [edi + TRI + T_C], ecx
      add edi, 2 * TRI
      call qn
      pop ecx
      pop esi
.nq:  add esi, 4
      add ecx, ecx
      cmp cl,8
      jb .q
      mov ecx, [ebp+CELLNR]
      jmp march.next

mkv:
      pushad
      mov eax,[ebp + CELLNR]
      mov edi, [ebp + VERTEND]
      mov [VP + eax*4], edi
      add dword [ebp + VERTEND], REC
      lea esi, [FLD + eax*4]
      and dword [edi + V_A], 0
      lea ebx, [edi+V_PX]
      push 0x0f3355
      push 1
      pop ecx
.ax:  and dword [ebx], 0
      mov edx, [esp + 4 + PA_EBX]
      mov eax, edx
      shr eax,cl
      xor edx, eax
      and dl, [esp]
      shr dword [esp], 8
.eb:  bsf eax, edx
      jz .axn
      btr edx, eax
      push edx
      push eax
      mov edx, [ebp + OFS + eax*4]
      mov  eax, [esi + edx*4]
      add edx, [ebp + OFS + ecx*4]
      mov edx, [esi+edx*4]
      neg edx
      add edx, eax
      push edx
      shl eax, 14
      cdq
      idiv dword [esp]
      pop edx
      add [ebx], eax
      pop eax
      imul eax, eax, 0x4081
      and eax, 0x10101
      add eax,1 shl 24
      add  [edi+V_A], eax
      pop edx
	jmp .eb
.axn: add ebx, 4
      add ecx, ecx
      cmp cl, 8
      jb .ax
      pop eax
      mov eax, [ebp+CELLNR]
      xor ecx,ecx
.k:   push N
      pop ebx
      cdq
      div ebx
      push eax
      imul edx,edx,CELLQ
      sar edx, 4
      sub edx, RADQ
      push edx
      movzx  eax, byte [edi+ecx+V_A]
      shl eax,14
      add eax,  [edi + ecx*4 + V_PX]
      movzx  ebx, byte [edi + V_A + 3]
      cdq
      div ebx
      imul eax, eax, CELLQ
      shr eax, 18
      pop edx
      add eax, edx
      mov [edi+ecx*4+V_PX], eax
      pop eax
      inc ecx
      cmp cl, 3
      jb .k
      xor ebx, ebx
      push 3
      pop ecx
.x:   mov edx,[ebp+OFS+ecx*8]
      mov eax, [esi + edx*4 + 4]
      mov edx,[esi+edx*4]
      add ebx, eax
      sub ebx, edx
      add eax, edx
      push eax
      dec ecx
      jns .x
      pop eax
      pop edx
      pop ecx
      pop esi
      mov [edi + V_GX], ebx
      mov ebx, edx
      sub ebx,eax
      add eax, edx
      mov edx, esi
      sub edx, ecx
      add ebx, edx
      mov [edi + V_GY], ebx
      add ecx, esi
      sub ecx, eax 
      mov [edi + V_GZ], ecx
      xor eax, eax
      stosd
      stosd
      stosd
      popad
      ret

qn:   pushad
      mov esi, [edi-2*TRI+T_A]
      mov ebx,  [edi - 2 * TRI + T_B]
      mov ecx, [edi - 2 * TRI + T_C]
      mov edx, [edi - TRI + T_C]
      push 8
      pop edi
.c:   mov eax, [esi + edi + V_GX]
      add eax, [ebx + edi + V_GX]
      add eax, [ecx+edi+V_GX]
      add eax, [edx + edi + V_GX]
      add [esi + edi + V_NX], eax
      add [ebx+edi+V_NX], eax
      add [ecx + edi + V_NX], eax
      add [edx + edi + V_NX], eax
      sub edi, 4
      jns .c
      popad
       ret

;Vert: the normal to length 1, then the colour: egg light, a lit texture (tmode 4)
;or an envmap straight from the normal. then turned and into screen space
vert:
      push esi
      push edi
      fldz
      push  8
      pop ebx
.n:   fild dword [esi+ebx+V_NX]
      fmul st0, st0
      faddp
      sub ebx, 4
      jns .n
      fsqrt
      fidivr word [ebp + K14]  ;normal to length 1 shl 14
      push 8
      pop ebx
.h:   fild dword [esi+ebx+V_NX]
      fmul st0, st1
      fistp dword [esi+ebx+V_NX]
      sub ebx, 4
      jns .h
      fstp st0
      call ixf
      cmp esi, [ebp+EGGR]
      jb .ne
      imul eax, eax, -60       ;egg light: just a dot with (-60, -70, -60)
      imul ebx, ebx, -70
      add eax, ebx
      imul ecx,ecx,-60
      add eax, ecx 
      jns .light
      xor eax,eax
.light:
     shr eax, 1
      add eax,30 shl 12
      mov [esi + V_A], eax
      jmp .project
.ne:  cmp byte [ebp + TMODE], 4
      jne .env
      imul eax,  eax, -60
      imul ebx, ebx, -70
      add eax,ebx
	imul ecx, ecx, -60
      add eax,ecx
      jns .l1
      xor eax,eax
.l1:  shr eax, 1
      add eax, 32 shl 12
      mov [esi + V_A], eax
      mov eax,[esi + V_PZ]
      sar eax, 1
      push eax
      add eax, [esi + V_PX]
      add eax, 1 shl 15
      shl eax, 9
      mov [esi + V_S],eax
      pop eax
      add eax, [esi + V_PY]
      add eax, 1 shl 15
      shl eax, 9
      mov [esi+V_T],eax
      jmp .project
.env:
      and dword [esi+V_A], 0
      shl ebx, 10
      add ebx, 1 shl 24
      mov [esi + V_S], ebx
      shl eax, 10
      add eax, 1 shl 24
      mov [esi + V_T], eax
.project:  add esi, V_PX
      call ixf
      add ecx,4 shl 14
      cmp byte [ebp + SCENENR], 5  ;scene 5: y >= 0 gets pulled out more and more as it goes
      jne .sk
      test ebx, ebx
      js .sk
      mov edx, ebx
      imul edx, ebx
      sar edx, 14
      imul edx,[ebp + VTIME]
      sar edx, 9
      add ebx, edx
.sk:
      and dword [esi + V_OFF - V_PX], 0
      cmp ecx, 1 shl 14
      jge .zok
      mov ecx, 1 shl 14
      inc dword [esi+V_OFF-V_PX]
.zok:
      imul edx,ecx,1250
      mov [esi + V_Z - V_PX],  edx
      imul eax,[ebp + FOCUS]
      cdq
      idiv ecx
      add eax, [ebp + CENTERX]
      call .clip
      mov [esi + V_X - V_PX], ax
      mov eax, ebx
      imul eax, [ebp + FOCUS]
      cdq
      idiv ecx
      add eax, [ebp+CENTERY]
      call .clip
      mov [esi + V_Y - V_PX],  eax  ;fix: all of y, tri sorts on it
      pop edi
      pop esi
      ret
.clip:cmp eax, 2000 * 16
      jg .bad
      cmp eax, -2000 * 16
      jge .cok
.bad: inc dword [esi + V_OFF - V_PX]
.cok: ret

ixf:
      mov ebx, [esi + VEC_X]
      mov ecx, [esi + VEC_Z]
      lea edi, [ebp + ROT]
      call irot
      push ebx
      mov ebx, [esi + VEC_Y]
      scasd
      scasd
      call irot
      pop eax
      ret

irot:
      mov eax,  ebx
      imul eax, [edi + COS]
      mov edx, ecx
      imul edx, [edi + SIN]
      sub eax, edx
      sar eax, 14
      imul ebx, [edi + SIN]
      imul ecx, [edi+COS]
      add ecx, ebx
      sar ecx, 14
      xchg eax,  ebx
      ret

;Tri: esi, edx, ebx = the corners, edi = the voodoo. off screen or turned away: dropped
TR_DX1 = 0    ;tri: the two edges from the first corner, on the stack
TR_DY1 = 4
TR_DX2 = 8
TR_DY2 = 12
tri:
      mov eax, [esi + V_OFF]
      or eax, [edx+V_OFF]
      or eax,[ebx + V_OFF]
      jz .go
      ret

.go:  push esi
      xchg eax, ecx
      mov eax, [esi + V_Z]      ;the blob has no z slope: the first corner's z, as before the sort
      mov [edi + STARTZ], eax          ;fix: 86box and real cards draw from a down to c and want the
.srt: mov eax, [edx+V_Y]     ;sign right. dosbox-x sorted them itself. each swap turns it
      cmp eax, [esi + V_Y]     ;round, ecx 0/-1 keeps count for the culling
      jge .sb
      xchg esi,edx
      not ecx
.sb:  mov eax, [ebx+V_Y]
      cmp eax, [edx+V_Y]
       jge .sd
      xchg edx, ebx
      not ecx
      jmp .srt
.sd:  push ecx
      sub esp,16
      mov ax,[edx+V_X]
       sub ax, [esi + V_X]
      cwde
      mov [esp + TR_DX1], eax
      mov ax, [edx+V_Y]
      sub ax, [esi+V_Y]
     cwde
      mov [esp + TR_DY1], eax
      mov ax,[ebx + V_X]
      sub ax, [esi + V_X]
      cwde
      mov [esp + TR_DX2],  eax
      mov ax, [ebx + V_Y]
      sub ax, [esi+V_Y]
      cwde
      mov [esp+TR_DY2], eax
      imul eax, [esp+TR_DX1]
      mov ecx,[esp+TR_DY1]
      imul ecx, [esp+TR_DX2]
      sub eax, ecx
      mov ecx, eax
      xor ecx,[esp + 16]
      jns .drop
      fild dword [esp + TR_DX1]
      fild dword [esp + TR_DY1]
      fild dword [esp+TR_DX2]
      fild dword [esp + TR_DY2]
      mov [esp], eax
      fild dword [esp]
       fidivr word [ebp + SIXTEEN]
      fstp dword [ebp+AREAINV]

      push esi
      push edi
      scasd
      scasd
      movsd
      movsd
      mov esi,  edx
      movsd
      movsd
      mov esi,ebx
      movsd
      movsd
      pop edi
      pop esi

      fnclex                  ;a slope that blows up sets invalid, and .ad skips that triangle
      push 4
      pop ecx
.attr:
      fild dword [edx + ecx*4 + V_Z - 4]
      fisub dword [esi + ecx*4 + V_Z - 4]
      fild dword [ebx + ecx*4 + V_Z - 4]
      fisub dword [esi + ecx*4 + V_Z - 4]
      fld st1
      fmul st0, st3
      fld st1
      fmul st0, st6
      fsubp
      fmul dword [ebp + AREAINV]
      fistp dword [edi + ecx*4 + DZD_X - 4]
      fmul st0, st5
      fxch
      fmul st0, st3
      fsubp
      fmul dword [ebp+AREAINV]
      fistp dword [edi + ecx*4 + DZD_Y - 4]
      mov eax, esi
      test byte [ebp + MOVF], 128
      jz .fa
      mov eax, [esp + 20]     ;flat: all from the first corner, as before the sort
      and dword [edi + ecx*4 + DZD_X - 4], 0
      and dword [edi + ecx*4 + DZD_Y - 4], 0
.fa:  mov eax, [eax + ecx*4 + V_Z - 4]
      mov [edi + ecx*4 + STARTZ - 4], eax
      dec ecx
     cmp cl, 2
      jne .an
      cmp esi, [ebp + EGGR]
      jae .an
      cmp byte [ebp + TMODE], 4
      jne .ad
.an:
      cmp cl,1
      ja .attr
      jb .ad
      cmp dword [ebp + EGGT0], 0
      jne .attr
.ad:  fnstsw ax
      test al, 1
      jnz .out
      mov eax,[esp]          ;the area's sign in bit 31
      mov [edi + TRIANGLECMD],eax
.out: fninit                  ;and the triangle is gone... nobody will notice. ok?
.drop:add esp,24
      ret


     ;
     ; draw all triangles
     ;

drawt:
      mov ecx,TRIL
.t:
       cmp ecx,[ebp + EGGT0]
      jne .c
      mov dword [edi + COLOR1], EGGC
      cmp byte [ebp + CRZ], 0
      je .ce
      mov dword [edi + COLOR1], CRCOL
.ce:
      mov dword [edi+FBZCOLORPATH], 2 or (3 shl 10) or (1 shl 13)
      cmp byte [ebp + CRZ], 2
      jne .cs
      mov dword [edi + FBZCOLORPATH], (1 shl 27) or 1 or (1 shl 4) or (3 shl 10) or (1 shl 13) or (1 shl 14)
      mov dword [edi + COLOR0], SNAMB * 0x010101
      mov dword [edi + TEXTUREMODE], TMNOISE
      mov dword [edi+TEXBASEADDR], SNTEX / 8
.cs:
.c:
      cmp ecx, [ebp + TRIEND]
      jae .x
      mov esi, [ecx + T_A]
      mov edx, [ecx + T_B]
      mov ebx, [ecx + T_C]
      add ecx, TRI
      push ecx
      call tri
      pop ecx
      jmp .t
.x:   ret
EGGNB    = 5
EGGNS    = 10
EGGSH    = SH_PT + 9 * VEC
EGGT     equ 0xf60000
EGGV     equ 0xf5ff00
EGGC     = 0xe0946a
SH_C     = 0    ;a fragment of the egg, EGGSH bytes at EGGT: its middle,
SH_AX    = 12   ;the axis it turns round,
SH_FLY   = 24   ;how far it flies,
SH_SPIN  = 28   ;how fast it turns
SH_PT    = 32   ;and its 9 points
EG_COS   = 0    ;the egg's variables at EGGV
EG_SIN   = 4
EG_1MC   = 8         ;1 - cos
EG_FLY   = 12
EG_SCALE = 16
EG_OUT   = 20   ;erot's x, y, z
EG_T     = 32   ;how far it has hatched
EG_AX    = 40
EG_IN    = 52
