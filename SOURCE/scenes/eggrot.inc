;the egg fragments' turn round their axis
; Rodrigues: v cos + (a x v) sin + a (a . v) (1 - cos)
;three times nearly the same thing. a macro? nah

erot: fld dword [edx + VEC_X]       ;ebx = EGGV
      fmul dword [ebx + EG_AX + VEC_X]
      fld dword [edx+VEC_Y]
	fmul dword [ebx + EG_AX + VEC_Y]
      faddp
      fld dword [edx+VEC_Z]
      fmul dword [ebx + EG_AX + VEC_Z]
      faddp
      fmul dword [ebx + EG_1MC]
      fld dword [ebx+EG_AX+VEC_Y]
      fmul dword [edx+VEC_Z]
      fld dword [ebx+EG_AX+VEC_Z]
      fmul dword [edx+VEC_Y]
      fsubp
      fmul dword [ebx+EG_SIN]
      fld dword [edx+VEC_X]
      fmul dword [ebx + EG_COS]
      faddp
      fld dword [ebx+EG_AX+VEC_X]
      fmul st0, st2
      faddp
      fstp dword [ebx+EG_OUT+VEC_X]
      fld dword [ebx + EG_AX + VEC_Z]
      fmul dword [edx + VEC_X]
      fld dword [ebx+EG_AX+VEC_X]
      fmul dword [edx+VEC_Z]
      fsubp
      fmul dword [ebx + EG_SIN]
      fld dword [edx + VEC_Y]
      fmul dword [ebx + EG_COS]
      faddp
      fld dword [ebx + EG_AX + VEC_Y]
      fmul st0, st2
      faddp
      fstp dword [ebx + EG_OUT + VEC_Y]
      fld dword [ebx + EG_AX + VEC_X]
      fmul dword [edx+VEC_Y]
      fld  dword [ebx + EG_AX + VEC_Y]
      fmul dword [edx + VEC_X]
      fsubp
      fmul dword [ebx+EG_SIN]
      fld dword [edx + VEC_Z]
      fmul dword [ebx + EG_COS]
         faddp
      fld dword [ebx + EG_AX + VEC_Z]
      fmul st0, st2
         faddp
      fstp dword [ebx+EG_OUT+VEC_Z]
      fstp st0
      ret

EGGVF = FX_EGGVF
