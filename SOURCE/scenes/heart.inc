;The heart spheres in the field

HS_ROW   = 4   ;a sphere in HSPH: its orbit, radius, speed and tilt
HS_ORBIT = 0
HS_RAD   = 1
HS_SPEED = 2
HS_TILT  = 3
HL_MID   = 0   ;on the stack: its middle (1/16 cells),
HL_RAD   = 12  ;radius,
HL_STEP  = 16   ;the cell we are at round it (-4 .. 4)
HL_RAD2  = 28  ;and radius^2
hsph: pushad
      ;movzx eax, byte [ebp + SCENENR]
      ;mov edx, HSC
      ;bt edx, eax
      ;jnc .q
      cmp byte [ebp + SCENENR], bsf HSC ;size: hsc is one scene
      jne .q
      push 7
      pop ecx
.s:   lea esi, [ebp + HSPH - HS_ROW + ecx * 4]
      movsx eax, byte [esi + HS_SPEED]
      imul eax, [ebp+GTICKS]
      push eax
      fild dword [esp]
      fmul dword [ebp + HSKF]
      mov [esp], ecx
      fiadd dword [esp]
      fsincos
      movzx eax, byte [esi + HS_ORBIT]
      shl eax,4
      mov [esp], eax
      fild dword [esp]
      fmul st1, st0
      fmulp st2, st0
      fistp dword [esp]
      pop ebx
      movsx eax, byte [esi + HS_TILT]
      push eax
      fild dword [esp]
      fmul dword [ebp+HSKF2]
      fsincos
      fmul st0, st2
      fistp dword [esp]
      pop edx
      fmulp
	push  eax
	fistp dword [esp]
      pop eax
      test cl, 1              ;every other one swaps x and z, so they don't all go round the same way
      jz .ns
      xchg eax, ebx
.ns:  add ebx,N * 8     ;round the middle of the field
      add edx, N * 8
      add eax,N*8
      sub esp, 32
      mov [esp + HL_MID + VEC_X], ebx
      mov [esp + HL_MID + VEC_Y],edx
      mov [esp + HL_MID + VEC_Z],eax
      movzx eax,byte [esi + HS_RAD]
      mov [esp + HL_RAD], eax
       imul eax, eax
      mov [esp+HL_RAD2],eax
      mov dword [esp + HL_STEP + VEC_X], -4
      mov  dword [esp + HL_STEP + VEC_Y],-4
      mov dword [esp + HL_STEP + VEC_Z], -4 
.c:   xor edi,edi             ;every cell in a 9x9x9 box round it
      xor ebx, ebx
      push 2
      pop edx
.a:   mov eax,  [esp+HL_MID+edx*4]
      sar eax,4
      add eax,[esp + HL_STEP + edx * 4]
	;cmp eax, 1
	;jl .nx
	;cmp eax, N - 2
	;jg .nx
      dec eax                 ;size: 1 .. n-2 in one unsigned test
      cmp eax,N - 3
      ja .nx
      inc eax
      imul  edi, edi, N
      add edi,eax
      shl eax,4
      sub eax,[esp + HL_MID + edx * 4]
      imul eax,eax
      add ebx, eax
      dec edx
       jns .a
      cmp dword [PEN + edi * 4], 0
      jl .nx
      sub ebx,[esp+HL_RAD2]
      sar ebx, 2
      cmp ebx, [FLD+edi*4]    ;keep the smaller one: sphere and blob just join
      jge .nx
      mov [FLD+edi*4],  ebx
      shr ebx,31
      mov [SGN+edi],bl
.nx:  xor edx,edx
.o:   inc dword [esp + HL_STEP + edx * 4]
      cmp dword [esp + HL_STEP + edx * 4], 4
     jle .c
     mov dword [esp+HL_STEP+edx*4],-4
      inc edx
      cmp edx,3
      jb .o
      add esp,32
      dec ecx
      jnz  .s
.q:   popad
      ret
