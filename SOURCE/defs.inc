;3dfx voodoo 1 registers, sizes, timing, colours and where everything lives in memory

VOODOO   equ 0xD0000000  ;where dosbox-x puts it. start.inc moves it here on a real pc
VIDEODIM equ 0x20c       ;then fbiinit0, 1 and 2 right after it
FBIINIT0 equ 0x210
VSYNC    equ 0x224       ;vidtab's last one. hsync stays 0 on purpose: dosbox-x keeps 640x480, 86box runs 60 hz
TEXMEM   equ 0x800000    ;tmu0, lod 0. 512 bytes a texel row

VERTEXAX      equ 0x08
VERTEXAY      equ 0x0c
VERTEXBX      equ 0x10
VERTEXBY      equ 0x14
VERTEXCX      equ 0x18
VERTEXCY      equ 0x1c
STARTR        equ 0x20
STARTG        equ 0x24
STARTB        equ 0x28
STARTZ        equ 0x2c
STARTA        equ 0x30
STARTS        equ 0x34
STARTT        equ 0x38
STARTW        equ 0x3c
DRD_X         equ 0x40
DBD_X         equ 0x48
DZD_X         equ 0x4c
DAD_X         equ 0x50
DSD_X         equ 0x54
DTD_X         equ 0x58
DWD_X         equ 0x5c
DRD_Y         equ 0x60
DBD_Y         equ 0x68
DZD_Y         equ 0x6c 
DAD_Y         equ 0x70
DSD_Y         equ 0x74
DTD_Y         equ 0x78
DWD_Y         equ 0x7c
TRIANGLECMD   equ 0x80
FBZCOLORPATH  equ 0x104
ALPHAMODE     equ 0x10c
FBZMODE       equ 0x110
FASTFILLCMD   equ 0x124
SWAPBUFFERCMD equ 0x128
CHROMAKEY     equ 0x134
COLOR0        equ 0x144
COLOR1        equ 0x148
TEXTUREMODE   equ 0x300
TEXBASEADDR   equ 0x30c

;the pc around it

PIC_CMD     = 0x20
PIC_MASK    = 0x21
PIT_CH0     = 0x40
PIT_CMD     = 0x43
KBD_DATA    = 0x60
KBD_STAT    = 0x64
CMOS_ADDR   = 0x70
OPL_ADDR    = 0x388
PCI_ADDR    = 0xcf8
PCI_DATA    = 0xcfc
BIOS_CURSOR = 0x450
TEXTVRAM    = 0xb8000

;pushad leaves the registers on the stack like this

PA_EDI = 0
PA_ESI = 4
PA_EBP = 8
PA_EBX = 16
PA_EDX = 20
PA_ECX = 24
PA_EAX = 28

;sizes, timing, colours and where everything lives in memory

N       = 40
RWIN    = 14
TICKS   = 60
SCENET  = 16
TEXTS   = 8
TPAGE   = 5
GLEN    = 5
VFIND   = FX_VFIND
HSC     = 1 shl 2
RAYR    = 255
RAYG    = 218
RAYB    = 226
RAYA0   = 26
RAYTF   = 1500
CROSS   = 1 shl 4
SNUS    = 1 shl 6
SNS     = 16
SNTEX   = 0x80000
SNBG    = 0xCA0E
SNCX    = 13421
SNSX    = 9397
SNAMB   = 0
SNA0    = 761
SNG0    = (bsf SNUS) * SCENET * TICKS + SNA0
CRCOL   = 0xB8CCF0
SPBLEND = 0x5110
SPMAX   = 40
SPTH    = 13421773
SPQ     = 11
SPSEL   = 0x00300000
SPKL    = 14
SPKLG   = 6
SPA     = 7
SPR     = 215
SPG     = 230
SPB     = 255
NOISEB  = 0x40000
TMENV   = 7 or 0xc0 or (11 shl 8) or (1 shl 12) or (1 shl 18) or (1 shl 21) ;fix: bit 21 = tmu0 alone.
TMNOISE = 1 or (11 shl 8) or (1 shl 12) or (1 shl 18) or (1 shl 21)             ;else a voodoo 2 takes tmu1's empty memory
NOISEA  = FX_NOISEA
FDUST   = 1
FDUSTN  = FX_FDUSTN
FDUSTC  = 0
FDUSTS  = 3
FDW     = 640 - 8 * FDUSTS
FDH     = 480 - 8 * FDUSTS
STATE   equ 0x208000
ALIVE   equ 0x228000
CNT     equ 0x248000
TA      equ 0x268000
TB      equ 0x288000
SGN     equ 0x2a8000
MSK     equ 0x2c8000
FLD     equ 0x300000
GACC    equ 0x340000
PEN     equ 0x380000
LV      equ 0x3c0000
DV      equ 0xf10000
VP      equ 0x400000
HRT     equ 0x480000
IDXL    equ 0x500000
VERTS   equ 0x600000
TRIL    equ 0xa00000
REC     equ 48

;a vertex, REC bytes. first its normal, where it is and the field's slope,
;then vert turns the normal into what the voodoo wants

V_NX  = 0     ;the normal. after vert: screen x, y (12.4) and z
V_NY  = 4
V_NZ  = 8
V_X   = 0
V_Y   = 4
V_Z   = 8
V_A   = 12    ;the light. mkv counts the crossings in it first
V_S   = 16
V_T   = 20
V_PX  = 24    ;where it is
V_PY  = 28
V_PZ  = 32
V_GX  = 36    ;the field's slope
V_GY  = 40
V_GZ  = 44
V_OFF = 44    ;after vert: not 0 = off the screen

TRI = 12    ;a triangle: three vertices
T_A = 0
T_B = 4
T_C = 8

VEC   = 12 ;x, y, z
VEC_X = 0
VEC_Y = 4
VEC_Z = 8

COS  = 0     ;ROT: cos and sin of the turn round y, then of the turn round x
SIN  = 4
TURN = 8

SCROW  = 8    ;a scene: rule and text, flags, sky, ground
SC_SKY = 2
RGB_G  = 1
RGB_B  = 2

TEXROW    = 512
DESC_BASE = 2
IRQ0      = 8
PE        = 1   ;cr0's pe bit
F16       = 680 * 16
FHEART    = F16 * 86 / 100
HMID      = SCENET * TICKS * 21 / 40
SGSTRIPE  = 1
SG_W      = 9
SG_H      = 13
SG_T      = 1
SG_ADV    = SG_W + 2
CW_LT     = SG_ADV
RADQ      = 20480
CELLQ     = 16804
