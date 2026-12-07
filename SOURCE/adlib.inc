;Very simple Adlib player. 4 opl2 channels on irq 0, the song from adlibsng.bin

AdlibSongFile    equ 'adlibsng.bin'
AdlibSongDataSel equ ds16
FLASH2           = FX_FLASH2
FLASHSND2        = 0x0130
AdlibFlash2      = FLASH2
AdlibFlashSnd2   = FLASHSND2

;the song file, read once. everything below loads from ad_song:
virtual at 0
ad_song:: file AdlibSongFile
ad_size = $ - 8          ;the last 8 bytes are a trailer: song length and 'SLEN'
end virtual

AD_PATCH = 11   ;an opl patch: 20h 40h 60h 80h e0h for both operators, then c0h
AD_MTL   = 2    ;the modulator's level
AD_CTL   = 3    ;the carrier's level
AD_CON   = 10   ;c0h. bit 0: both operators sound
AD_EV    = 1     ;a track: its step, then a byte a step
ad_fv2   = AdlibFlash2
ad_s1    = 0
ad_s2    = 0

load ad_fnb byte from ad_song:3
load ad_fP byte from ad_song:4 + AD_PATCH * (ad_fnb and 0Fh)

repeat ad_fP
  load ad_fk word from ad_song:4 + AD_PATCH * (ad_fnb and 0Fh) + 1 + AD_PATCH * (% - 1)
  if defined AdlibFlashSnd1
    if  ad_fk = (AdlibFlashSnd1 and 0FFFFh) & ad_s1 = 0
      ad_s1 = %
    end if
  end if
  if defined AdlibFlashSnd2
    if ad_fk = (AdlibFlashSnd2 and 0FFFFh) & ad_s2 = 0
      ad_s2 = %
    end if
  end if
end repeat

macro ad_hw
{
        mov  ax,0120h
        call ad_w
        mov si,ad_patch
        xor bx, bx
    .pch:
        call ad_ld
        inc bx
        cmp bl,ad_n
        jb .pch
}

macro adlibsong_init
{
    load ad_dlo  byte from ad_song:0
    load ad_dhi  byte from ad_song:1
    load ad_Lb   byte from ad_song:2
    load ad_nb   byte from ad_song:3

    ad_n = ad_nb and 0Fh
    ad_at = (ad_nb shr 6) and 1
    ad_lanes  = ad_n * (1 + ad_at)
    ad_D = ad_dlo + 256 * ad_dhi
    ad_L = ad_Lb and 7Fh
    ad_bar = 128
    ad_patch_at = 4
    ad_plist_at = ad_patch_at + AD_PATCH * ad_n

    load ad_P byte from ad_song:ad_plist_at
    ad_k_at = ad_plist_at + 1 + AD_PATCH * ad_P
    load ad_K byte from ad_song:ad_k_at

    ad_order_at = ad_k_at + 1
    ad_ptab_at = ad_order_at + ad_L
    ad_tracks_at = ad_ptab_at + ad_K * ad_lanes * 2
        mov al, 36h
        out PIT_CMD, al
        mov ax, ad_D
        out PIT_CH0, al
        mov al, ah
	out PIT_CH0, al
}

macro adlibsong_player
{
    use16
    adlib_isr:
         push ds
        push AdlibSongDataSel
        pop ds
        push ax
        push dx
        push cx
        mov al, 20h
        out PIC_CMD,al
        cmp byte [ad_up], 0
        jne .run
        pusha
        cld
        ad_hw
        popa
        inc byte [ad_up]
    .run:
	mov cx, [ad_t]
        test cl, 6
        jnz .next
        pusha
        mov al, ch
        aam ad_L
        mov bx, ad_order
        xlatb
        mov ah, 2 * ad_lanes
        mul ah
        add ax, ad_ptab
        xchg bp, ax
        mov al, cl
        shr al, 3
        cbw
        xchg di, ax
        ror cl, 3
        or cl, 0DFh
        mov ch,cl
        mov cl, 0
        xor bx,bx
        cmp ch, 0DFh
        jne .nd
        shr byte [ad_flash], 2
    .nd:
    .v:
        cmp ch,0DFh
        jne .na
        mov  si, [ds:bp+2*ad_n]
        mov ax, di
        div byte [si]
        test ah, ah
        jnz .na
        add si,ax
        mov al,[si+AD_EV]
        test al, al
        jz .na
        call ad_attr
    .na:
        mov si, [ds:bp]
        mov ax, di
        div byte [si]
        test ah,ah
        jnz .skip
        add si, ax
        mov al,[si+AD_EV]
        test al,al
        jz .skip
        js .off
        mov bl, cl
        mov ah, [bx+ad_cs]
        cmp ah, ad_s2
        jne .s2
         mov byte [ad_flash], ad_fv2
    .s2:
        aam 16
        mov bl, ah
        shl bl,2
        cbw
        add ax, ax
        xchg si, ax
        mov ax, [si+ad_ftab-2]
        or ah, bl
        or ah,20h
        and ah, ch
        push ax
        mov ah, 0A0h
        add ah,cl
        call ad_w
        pop ax
        mov al, ah
        mov ah,0B0h
        add ah,cl
        mov bl,cl
        mov [bx+ad_kb], al
        call ad_w
        jmp .nextv
    .off:
        mov bl,cl
        mov al, [bx+ad_kb]
        and al,0DFh
        mov ah, 0B0h
        add ah, cl
        call ad_w
    .skip:
    .nextv:
        inc cl
        inc bp
        inc bp
        cmp cl, ad_n 
        jb .v
        popa
    .next:
        inc cx
        mov [ad_t], cx
        pop cx
        pop dx
        pop ax
        pop ds
        iret
    ad_w:
        pusha                ;fix: a real opl2 drops writes that come too fast.
        mov dx,OPL_ADDR        ;6 status reads after the register, 35 after the data,
        xchg al, ah             ;like every adlib player. emulators didn't care
        out dx, al
        mov cx, 6
    .wr:
        in al, dx
        loop .wr
        mov  al,  ah
        inc dx
        out dx, al
        dec dx
        mov cl, 35
    .wd:in al,dx
        loop .wd
        popa
        ret
    ;ad_ld: a patch from si into channel bl. aam 3 then aad 8
    ;turns the channel into its operator offset, (bl / 3) * 8 + bl mod 3
    ad_ld:
        mov al,bl
        aam 3
       aad 8
        mov ah, 20h
        add ah, al
        mov cl, 4
    .pg:
        lodsb
        call ad_w
        add ah, 3
        lodsb
        call ad_w
        add ah, 1Dh
         dec cl
        jnz .pg
        add ah,  40h
        lodsb
        call ad_w
        add ah,3
        lodsb
        call ad_w
        mov  ah,0C0h
        add ah, bl
        lodsb
        call  ad_w
        ret

    ad_attr:
        mov ah,al
        and ah, 0Fh 
        mov bl,cl 
        mov [bx+ad_cs], ah
        push cx 
        push ax
        cld
        and al, 0Fh
        mov ah,AD_PATCH
        mul ah
	add ax,ad_plist - AD_PATCH
        xchg si, ax
        mov bl, cl
        push si
        call ad_ld
        pop si
        pop  ax
       shr  al,4
        jz .x
        add al, al
        mov ch,al
       mov al,bl
        aam 3
        aad 8
        add al,43h
        mov cl,al
        mov al,[si+AD_CTL]
        call .tl
        test byte [si+AD_CON], 1
        jz  .x
        sub cl, 3
        mov al, [si+AD_MTL]
        call .tl
	.x:
        pop cx
        ret
    .tl:
        mov ah, al
        and ah,0C0h
        and al,3Fh
        add al, ch
        cmp al, 3Fh
        jbe .t1
        mov al, 3Fh
    .t1:
        or al, ah
        mov ah, cl
        jmp ad_w

    ad_ftab:  dw 345, 365, 387, 410, 435, 460, 488, 517, 547, 580, 615, 651
    ad_t:     dw 0
    ad_up:    db 0
    ad_flash: db 0

    ad_cs:
    repeat ad_n
      ad_cv = % - 1
      ad_ci = 0

      load ad_cw word from ad_song:4 + AD_PATCH * ad_cv

      repeat ad_fP
        load ad_fk word from ad_song:4 + AD_PATCH * ad_n + 1 + AD_PATCH * (% - 1)
        if ad_fk = ad_cw & ad_ci = 0
          ad_ci = %
        end if
      end repeat

        db ad_ci
    end repeat

    ad_kb:
        db ad_n dup 0
    ad_patch: file AdlibSongFile:ad_patch_at, AD_PATCH * ad_n
    ad_plist: file AdlibSongFile:ad_plist_at + 1, AD_PATCH * ad_P
    ad_order: file AdlibSongFile:ad_order_at, ad_L
    ad_ptab:
        repeat ad_K * ad_lanes
            load ad_x word from ad_song:ad_ptab_at + 2 * (% - 1)
            dw ad_tracks + ad_x
        end repeat

    ad_tracks:
        file AdlibSongFile:ad_tracks_at, ad_size-ad_tracks_at
    use32
}
