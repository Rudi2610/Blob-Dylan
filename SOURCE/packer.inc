;The packer. fasm macros pack the code
;Context mixing: 8 models guess every bit, a mixer weighs them, a range coder writes it.
;The unpacker in start.inc makes the same guesses, so it gets the same bits back
CM_N = cm_code_end - DEST

; Each model's guesses, 2^17 words each
virtual at 0
cm_tab:: rw CM_M shl CM_TB
end virtual

; The models' hashes, then their weights
virtual at 0
cm_hw:: rd 2 * CM_M
end virtual

; The packed bytes
virtual at 0
cm_out:: rb 65536
end virtual

;the range coder's carry. a byte of ffh can still change,
;so they wait in cm_csize till we know


macro cm_shift_low
{
  if cm_low < 0xFF000000 | cm_low > 0xFFFFFFFF
    cm_carry = cm_low shr 32 
    cm_temp = cm_cache
    cm_go = 1
    while cm_go <> 0
      store byte (cm_temp + cm_carry) and 0xFF at cm_out:cm_nout
      cm_nout = cm_nout + 1
      cm_temp = 0xFF
      cm_csize = cm_csize - 1
      cm_go = cm_csize
    end while
    cm_cache = (cm_low shr 24) and 0xFF
  end if
  cm_csize = cm_csize + 1
  cm_low = (cm_low shl 8) and 0xFFFFFFFF
}

cm_low   = 0
cm_rng   = 0xFFFFFFFF
cm_cache = 0
cm_csize = 1
cm_nout  = 0

repeat CM_M
  store dword CM_W0 at cm_hw:(CM_M + % - 1) * 4
end repeat

cm_pos = 0
while cm_pos < CM_N
  load cm_b byte from cm_code:DEST + cm_pos
  ;a model's context: the bytes before this one that its mask picks,
  ;hashed. mask bit 0 = the byte right before, bit 7 = 8 back
  repeat CM_M
    cm_i = % - 1
    cm_m = (CM_MASKS shr (8 * cm_i)) and 0xFF
    cm_h = 0

    repeat 8
      if (cm_m shr (% - 1)) and 1
        cm_c = 0
        if cm_pos >= %
          load cm_c byte from cm_code:DEST + cm_pos - %
        end if
        cm_h = ((cm_h xor cm_c) * CM_HK) and 0xFFFFFFFF
      end if
    end repeat

   store dword cm_h at cm_hw:cm_i * 4
  end repeat

  cm_node  = 1                ;the bits so far in this byte, with a 1 in front

  repeat 8
    cm_bit = (cm_b shr (8 - %)) and 1
    cm_u = 3072

    repeat CM_M
      load cm_h dword from cm_hw:(% - 1) * 4
      cm_x = ((% - 1) shl CM_TB) or ((((cm_h + cm_node) * CM_HK) and 0xFFFFFFFF) shr (32 - CM_TB))
      load cm_t word from cm_tab:cm_x * 2
      cm_t = cm_t - ((cm_t shr 15) shl 16)
      load cm_w dword from cm_hw:(CM_M + % - 1) * 4
      cm_w = cm_w-((cm_w shr 31) shl 32)
      cm_u = cm_u - ((cm_w * cm_t) shr 16)
      cm_u = ((cm_u + 0x80000000) and 0xFFFFFFFF) - 0x80000000
    end repeat

    ;the mix, kept in 0..5887, then into a chance for a 1 out of 4096.
    ;the shl does 2^x cheap, so the unpacker needs no fpu
    if cm_u < 0
      cm_u = 0
    else if cm_u > 5887
      cm_u = 5887
    end if
    cm_p = (1 shl 32) / ((1 shl 20) + ((256 + (cm_u and 255)) shl (cm_u shr 8)))
    cm_bound = (cm_rng shr 12) * cm_p
    if cm_bit
      cm_rng = cm_bound
    else
      cm_low = cm_low + cm_bound
      cm_rng = cm_rng-cm_bound
    end if
    while cm_rng < 1 shl 24
      cm_rng = (cm_rng shl 8) and 0xFFFFFFFF
      cm_shift_low
    end while
    ;learn: every weight moves by how wrong the mix was. a table entry goes
    ;halfway to the right answer the first time, then 1/2^rate of the way
    if cm_bit
      cm_l = 1023
    else
      cm_l = -1024
    end if
    cm_err = 2 * cm_l + 2048 - cm_p

    repeat CM_M
      load cm_h dword from cm_hw:(% - 1) * 4
      cm_x = ((% - 1) shl CM_TB) or ((((cm_h + cm_node) * CM_HK) and 0xFFFFFFFF) shr (32 - CM_TB))
      load cm_t word from cm_tab:cm_x * 2
      cm_t = cm_t - ((cm_t shr 15) shl 16)
      load cm_w dword from cm_hw:(CM_M + % - 1) * 4 
      cm_w = cm_w - ((cm_w shr 31) shl 32)
      cm_w = cm_w + ((cm_t * cm_err) shr CM_LR)
      cm_w = ((cm_w + 0x80000000) and 0xFFFFFFFF) - 0x80000000
      store dword cm_w at cm_hw:(CM_M + % - 1) * 4
      cm_d = (cm_l - cm_t) shr 1
      if cm_t <> 0
        cm_d = cm_d shr (CM_RATE - 1)
      end if
      store word cm_t + cm_d at cm_tab:cm_x * 2
    end repeat

    cm_node = cm_node * 2 + cm_bit
  end repeat
  cm_pos = cm_pos + 1
end while

;the end: the shortest number that is still inside the range.
;the zero bytes after it are left out. whatever the unpacker reads there, it's still inside
cm_found = 0
repeat 4
  if cm_found = 0
    cm_k = 4 - %
    cm_v = ((cm_low + (1 shl (8 * cm_k)) - 1) shr (8 * cm_k)) shl (8 * cm_k)
    if cm_v + (1 shl (8 * cm_k)) <= cm_low + cm_rng
      cm_found = 1
    end if
  end if
end repeat

cm_low = cm_v
repeat 5
   cm_shift_low
end repeat

CM_LEN = cm_nout - 1 - cm_k

cm_data:
repeat CM_LEN
  load cm_c byte from cm_out:%   ;from 1: byte 0 is only the coder's start byte
  db cm_c
end repeat

;ebp points 127 bytes in, so every var is a short [ebp + x]
macro cmvar name, def
{
  name = $ - cm_vars - 127
  def
}

cm_vars:
cmvar CM_MSK
repeat CM_M
  db (CM_MASKS shr (8 * (% - 1))) and 0xFF
end repeat
cmvar CM_RNG,dd -1
cmvar CM_CNT, dd CM_N
cmvar CM_COD, rd 1
cmvar CM_TGT, rd 1
cmvar CM_ERR, rd 1
cmvar CM_A,   rd CM_M
cmvar CM_W,   rd CM_M
