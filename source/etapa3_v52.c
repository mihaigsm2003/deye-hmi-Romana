/* Etapa3 v9: baza etapa3 v8 (diacritice) + indicatoare Panou:
   toate arcele pleaca din stanga pe modul valorii (Retea/Baterie
   nu mai au zero la jumate; semnul ramane in valoarea afisata),
   gradient verde->galben->rosu pe segmente, rosu la nominal.
   Setari originale neatinse.
   Etapa 1: Panou stil Solar Assistant (v16) in firmware-ul original Deye.
   Inlocuieste callback-ul panoului principal 0x08016118 (cave 5.912 octeti).
   Date reale din RAM-ul originalului; setarile originale neatinse.
   Culori emWin BGR 0x00BBGGRR. Fara float, fara div/mod de biblioteca. */
typedef unsigned char u8; typedef unsigned short u16; typedef short s16;
typedef unsigned int u32; typedef int s32;

#define FN(addr, ret, ...) ((ret (*)(__VA_ARGS__))((addr) | 1u))
#define SetBkColor(c)      FN(0x0801FDE0, void, u32)(c)
#define SetColor(c)        FN(0x0801FDE4, void, u32)(c)
#define ClearRect(a,b,c,d) FN(0x0801E378, void, int,int,int,int)(a,b,c,d)
#define FillRect(a,b,c,d)  FN(0x0801EE6C, void, int,int,int,int)(a,b,c,d)
#define FillRound(a,b,c,d,r) FN(0x0801ECB0, void, int,int,int,int,int)(a,b,c,d,r)
#define DrawLine(a,b,c,d)  FN(0x0801EB9C, void, int,int,int,int)(a,b,c,d)
#define DrawArc(x,y,r,a0,a1) FN(0x0801DB8C, void, int,int,int,int,int,int)(x,y,r,r,a0,a1)
#define SetFont(f)         FN(0x0801FDF8, void*, const void*)(f)
#define DispAt(s,x,y)      FN(0x0801E7C4, void, const char*,int,int)(s,x,y)
#define DispHC(s,x,y)      FN(0x0801E7D4, void, const char*,int,int)(s,x,y)
#define SetTextMode(m)     FN(0x0801FE10, int, int)(m)
#define SetPenSize(n)      FN(0x0801FE58, int, int)(n)
#define SetDrawMode(m)     FN(0x0801FE7C, int, int)(m)

#define F16 ((const void*)0x0806C8EC)
/* F20/F24 = fonturile clonate cu diacritice (definite mai jos in
   cave-ul panoului). Paginile (PAGES_ONLY) le refera prin adresa
   structurii din cave-ul panoului, furnizata de build in doua
   treceri pana la stabilitate (F20D_ADDR/F24D_ADDR). */
#ifndef PAGES_ONLY
#define F20 ((const void*)&font20_diac)
#define F24 ((const void*)&font24_diac)
#else
#ifndef F20D_ADDR
#define F20D_ADDR 0x08017270
#endif
#ifndef F24D_ADDR
#define F24D_ADDR 0x08017294
#endif
#define F20 ((const void*)F20D_ADDR)
#define F24 ((const void*)F24D_ADDR)
#endif

/* ===== Etapa3 v8-proba: diacritice romanesti, font clonat F20+F24 =====
   Structurile GUI_FONT (36 octeti) si GUI_FONT_PROP (12) sunt copiate
   exact din binarul original (aceleasi functii de desenare la +0..+0x0F,
   campuri zero +0x10/+0x14, YSize/YDist/XMag/YMag la +0x18..+0x1B,
   Baseline/LHeight/CHeight la +0x20..+0x22); singura diferenta este
   pProp (+0x1C), care pointeaza la lantul nostru: gama ASCII originala
   0x20..0x7E (charinfo original, nemodificat) urmata de gama extra
   0x80..0x89 cu cele 10 glife noi. GUI_CHARINFO = 8 octeti
   (XSize,XDist,BytesPerLine,pad,pData), latimi = ale literei de baza.
   Glifele sunt litera de baza + semn: breve/circumflex deasupra
   (la i/I punctul este sters), virgula dedesubt la s/t (detasata,
   cu picior spre stanga; nu sedila).
   Coduri: 0x80 a-breve, 0x81 a-circ, 0x82 i-circ, 0x83 s-virgula,
   0x84 t-virgula, 0x85 A-breve, 0x86 A-circ, 0x87 I-circ,
   0x88 S-virgula, 0x89 T-virgula.
   IMPORTANT encoding: firmware-ul activeaza UTF-8 la init
   (GUI_UC_SetEncodeUTF8 0x0802025C, apelat neconditionat la
   0x0805D698; decodorul 0x080432D8). Un octet singur 0x80..0x89 ar
   fi decodat ca cod 1 (continuare UTF-8 invalida) si nu s-ar desena
   nimic. De aceea in siruri diacritica se scrie ca secventa UTF-8 a
   codului ei: 0xC2 0x80 .. 0xC2 0x89 (2 octeti, latime neschimbata).
   In v8 final toate textele interfetei noastre folosesc fonturile
   clonate (F20/F24 de mai sus); setarile originale raman neatinse.
   Latimile glifelor = ale literei de baza, deci etichetele au
   exact aceeasi latime ca in v7 (incadrarea nu se schimba). */
#define DIA_a_breve "\xC2\x80"
#define DIA_a_circ  "\xC2\x81"
#define DIA_i_circ  "\xC2\x82"
#define DIA_s_virg  "\xC2\x83"
#define DIA_t_virg  "\xC2\x84"
#define DIA_A_breve "\xC2\x85"
#define DIA_A_circ  "\xC2\x86"
#define DIA_I_circ  "\xC2\x87"
#define DIA_S_virg  "\xC2\x88"
#define DIA_T_virg  "\xC2\x89"
#ifndef PAGES_ONLY
typedef struct { u16 first, last; const void *charinfo; const void *next; } FontProp;
typedef struct { u8 xsize, xdist, bpl, pad; const u8 *data; } CharInfo;
typedef struct { u32 fn[4]; u32 zero[2]; u8 ysize, ydist, xmag, ymag;
                 const FontProp *prop; u8 baseline, lheight, cheight, pad; } FontClone;

/* F20 0x80 ă (baza a, 10x20, BPL 2) */
static const u8 glyph20_80[40] = {
  0x00,0x00,
  0x00,0x00,
  0x31,0x80,
  0x31,0x80,
  0x1F,0x00,
  0x00,0x00,
  0x1F,0x00,
  0x3F,0x80,
  0x61,0x80,
  0x07,0x80,
  0x3F,0x80,
  0x79,0x80,
  0x61,0x80,
  0x63,0x80,
  0x7F,0x80,
  0x3D,0x80,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
};
/* F20 0x81 â (baza a, 10x20, BPL 2) */
static const u8 glyph20_81[40] = {
  0x00,0x00,
  0x00,0x00,
  0x0C,0x00,
  0x1B,0x00,
  0x31,0x80,
  0x00,0x00,
  0x1F,0x00,
  0x3F,0x80,
  0x61,0x80,
  0x07,0x80,
  0x3F,0x80,
  0x79,0x80,
  0x61,0x80,
  0x63,0x80,
  0x7F,0x80,
  0x3D,0x80,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
};
/* F20 0x82 î (baza i, 4x20, BPL 1) */
static const u8 glyph20_82[20] = {
  0x00,
  0x00,
  0x60,
  0x90,
  0x90,
  0x00,
  0x60,
  0x60,
  0x60,
  0x60,
  0x60,
  0x60,
  0x60,
  0x60,
  0x60,
  0x60,
  0x00,
  0x00,
  0x00,
  0x00,
};
/* F20 0x83 ș (baza s, 9x20, BPL 2) */
static const u8 glyph20_83[40] = {
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x3E,0x00,
  0x7F,0x00,
  0x63,0x00,
  0x70,0x00,
  0x3C,0x00,
  0x0E,0x00,
  0x07,0x00,
  0x63,0x00,
  0x7F,0x00,
  0x3E,0x00,
  0x00,0x00,
  0x18,0x00,
  0x18,0x00,
  0x30,0x00,
};
/* F20 0x84 ț (baza t, 5x20, BPL 1) */
static const u8 glyph20_84[20] = {
  0x00,
  0x00,
  0x00,
  0x60,
  0x60,
  0x60,
  0xF0,
  0xF0,
  0x60,
  0x60,
  0x60,
  0x60,
  0x60,
  0x60,
  0x70,
  0x70,
  0x00,
  0x60,
  0x60,
  0xC0,
};
/* F20 0x85 Ă (baza A, 11x20, BPL 2) */
static const u8 glyph20_85[40] = {
  0x31,0x80,
  0x1F,0x00,
  0x00,0x00,
  0x0E,0x00,
  0x0E,0x00,
  0x1B,0x00,
  0x1B,0x00,
  0x1B,0x00,
  0x31,0x80,
  0x31,0x80,
  0x3F,0x80,
  0x7F,0xC0,
  0x60,0xC0,
  0x60,0xC0,
  0xC0,0x60,
  0xC0,0x60,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
};
/* F20 0x86 Â (baza A, 11x20, BPL 2) */
static const u8 glyph20_86[40] = {
  0x0C,0x00,
  0x31,0x80,
  0x00,0x00,
  0x0E,0x00,
  0x0E,0x00,
  0x1B,0x00,
  0x1B,0x00,
  0x1B,0x00,
  0x31,0x80,
  0x31,0x80,
  0x3F,0x80,
  0x7F,0xC0,
  0x60,0xC0,
  0x60,0xC0,
  0xC0,0x60,
  0xC0,0x60,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
};
/* F20 0x87 Î (baza I, 4x20, BPL 1) */
static const u8 glyph20_87[20] = {
  0x60,
  0x90,
  0x90,
  0x60,
  0x60,
  0x60,
  0x60,
  0x60,
  0x60,
  0x60,
  0x60,
  0x60,
  0x60,
  0x60,
  0x60,
  0x60,
  0x00,
  0x00,
  0x00,
  0x00,
};
/* F20 0x88 Ș (baza S, 12x20, BPL 2) */
static const u8 glyph20_88[40] = {
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x0F,0x80,
  0x3F,0xC0,
  0x70,0xE0,
  0x60,0x60,
  0x60,0x00,
  0x3C,0x00,
  0x1F,0x80,
  0x03,0xC0,
  0x00,0x60,
  0x60,0x60,
  0x70,0xE0,
  0x3F,0xC0,
  0x1F,0x80,
  0x00,0x00,
  0x06,0x00,
  0x06,0x00,
  0x0C,0x00,
};
/* F20 0x89 Ț (baza T, 12x20, BPL 2) */
static const u8 glyph20_89[40] = {
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x7F,0xE0,
  0x7F,0xE0,
  0x06,0x00,
  0x06,0x00,
  0x06,0x00,
  0x06,0x00,
  0x06,0x00,
  0x06,0x00,
  0x06,0x00,
  0x06,0x00,
  0x06,0x00,
  0x06,0x00,
  0x06,0x00,
  0x00,0x00,
  0x06,0x00,
  0x06,0x00,
  0x0C,0x00,
};
static const CharInfo charinfo20_diac[10] = {
  {10,10,2,0,glyph20_80}, /* 0x80 ă */
  {10,10,2,0,glyph20_81}, /* 0x81 â */
  {4,4,1,0,glyph20_82}, /* 0x82 î */
  {9,9,2,0,glyph20_83}, /* 0x83 ș */
  {5,5,1,0,glyph20_84}, /* 0x84 ț */
  {11,11,2,0,glyph20_85}, /* 0x85 Ă */
  {11,11,2,0,glyph20_86}, /* 0x86 Â */
  {4,4,1,0,glyph20_87}, /* 0x87 Î */
  {12,12,2,0,glyph20_88}, /* 0x88 Ș */
  {12,12,2,0,glyph20_89}, /* 0x89 Ț */
};
static const FontProp prop20_diac = {0x80,0x89,charinfo20_diac,0};
static const FontProp prop20_ascii = {0x20,0x7E,(const void*)0x0806E650,&prop20_diac};
static const FontClone font20_diac = {{0x0801DA59u,0x0801DB21u,0x0801DB61u,0x0801DB67u},{0,0},20,20,1,1,&prop20_ascii,0x10,0x0A,0x0D,0};
/* F24 0x80 ă (baza a, 12x24, BPL 2) */
static const u8 glyph24_80[48] = {
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x30,0x60,
  0x30,0x60,
  0x1F,0xC0,
  0x00,0x00,
  0x1F,0x80,
  0x3F,0xC0,
  0x60,0xE0,
  0x03,0xE0,
  0x1F,0xE0,
  0x3C,0xE0,
  0x70,0xE0,
  0x70,0xE0,
  0x71,0xE0,
  0x3F,0xE0,
  0x1E,0x70,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
};
/* F24 0x81 â (baza a, 12x24, BPL 2) */
static const u8 glyph24_81[48] = {
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x07,0x00,
  0x0D,0x80,
  0x18,0xC0,
  0x00,0x00,
  0x1F,0x80,
  0x3F,0xC0,
  0x60,0xE0,
  0x03,0xE0,
  0x1F,0xE0,
  0x3C,0xE0,
  0x70,0xE0,
  0x70,0xE0,
  0x71,0xE0,
  0x3F,0xE0,
  0x1E,0x70,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
};
/* F24 0x82 î (baza i, 5x24, BPL 1) */
static const u8 glyph24_82[24] = {
  0x00,
  0x00,
  0x00,
  0x00,
  0x70,
  0xD8,
  0x88,
  0x00,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
};
/* F24 0x83 ș (baza s, 12x24, BPL 2) */
static const u8 glyph24_83[48] = {
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x1F,0x80,
  0x3F,0xC0,
  0x70,0xE0,
  0x70,0x00,
  0x7E,0x00,
  0x3F,0xC0,
  0x07,0xE0,
  0x00,0xE0,
  0x70,0xE0,
  0x3F,0xC0,
  0x1F,0x80,
  0x00,0x00,
  0x07,0x00,
  0x07,0x00,
  0x0E,0x00,
  0x00,0x00,
};
/* F24 0x84 ț (baza t, 7x24, BPL 1) */
static const u8 glyph24_84[24] = {
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
  0x10,
  0x30,
  0x70,
  0xFC,
  0xFC,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x7C,
  0x3C,
  0x00,
  0x38,
  0x38,
  0x70,
  0x00,
};
/* F24 0x85 Ă (baza A, 15x24, BPL 2) */
static const u8 glyph24_85[48] = {
  0x18,0x30,
  0x18,0x30,
  0x0F,0xE0,
  0x00,0x00,
  0x07,0xC0,
  0x07,0xC0,
  0x07,0xC0,
  0x0E,0xE0,
  0x0E,0xE0,
  0x0E,0xE0,
  0x1C,0x70,
  0x1C,0x70,
  0x38,0x38,
  0x3F,0xF8,
  0x3F,0xF8,
  0x7F,0xFC,
  0x70,0x1C,
  0x70,0x1C,
  0xE0,0x0E,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
};
/* F24 0x86 Â (baza A, 15x24, BPL 2) */
static const u8 glyph24_86[48] = {
  0x03,0x80,
  0x06,0xC0,
  0x0C,0x60,
  0x00,0x00,
  0x07,0xC0,
  0x07,0xC0,
  0x07,0xC0,
  0x0E,0xE0,
  0x0E,0xE0,
  0x0E,0xE0,
  0x1C,0x70,
  0x1C,0x70,
  0x38,0x38,
  0x3F,0xF8,
  0x3F,0xF8,
  0x7F,0xFC,
  0x70,0x1C,
  0x70,0x1C,
  0xE0,0x0E,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
};
/* F24 0x87 Î (baza I, 5x24, BPL 1) */
static const u8 glyph24_87[24] = {
  0x70,
  0xD8,
  0x88,
  0x00,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x70,
  0x00,
  0x00,
  0x00,
  0x00,
  0x00,
};
/* F24 0x88 Ș (baza S, 14x24, BPL 2) */
static const u8 glyph24_88[48] = {
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x07,0xC0,
  0x1F,0xF0,
  0x3F,0xF0,
  0x38,0x78,
  0x38,0x38,
  0x3C,0x00,
  0x1F,0x80,
  0x0F,0xF0,
  0x03,0xF0,
  0x00,0x78,
  0x70,0x38,
  0x78,0x78,
  0x3F,0xF8,
  0x3F,0xF0,
  0x0F,0xC0,
  0x00,0x00,
  0x03,0x80,
  0x03,0x80,
  0x07,0x00,
  0x00,0x00,
};
/* F24 0x89 Ț (baza T, 13x24, BPL 2) */
static const u8 glyph24_89[48] = {
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x00,0x00,
  0x7F,0xF0,
  0x7F,0xF0,
  0x7F,0xF0,
  0x07,0x00,
  0x07,0x00,
  0x07,0x00,
  0x07,0x00,
  0x07,0x00,
  0x07,0x00,
  0x07,0x00,
  0x07,0x00,
  0x07,0x00,
  0x07,0x00,
  0x07,0x00,
  0x07,0x00,
  0x00,0x00,
  0x07,0x00,
  0x07,0x00,
  0x0E,0x00,
  0x00,0x00,
};
static const CharInfo charinfo24_diac[10] = {
  {12,12,2,0,glyph24_80}, /* 0x80 ă */
  {12,12,2,0,glyph24_81}, /* 0x81 â */
  {5,5,1,0,glyph24_82}, /* 0x82 î */
  {12,12,2,0,glyph24_83}, /* 0x83 ș */
  {7,7,1,0,glyph24_84}, /* 0x84 ț */
  {15,15,2,0,glyph24_85}, /* 0x85 Ă */
  {15,15,2,0,glyph24_86}, /* 0x86 Â */
  {5,5,1,0,glyph24_87}, /* 0x87 Î */
  {14,14,2,0,glyph24_88}, /* 0x88 Ș */
  {13,13,2,0,glyph24_89}, /* 0x89 Ț */
};
static const FontProp prop24_diac = {0x80,0x89,charinfo24_diac,0};
static const FontProp prop24_ascii = {0x20,0x7E,(const void*)0x08075430,&prop24_diac};
static const FontClone font24_diac = {{0x0801DA59u,0x0801DB21u,0x0801DB61u,0x0801DB67u},{0,0},24,24,1,1,&prop24_ascii,0x13,0x0B,0x0F,0};
#endif /* PAGES_ONLY (font clonat doar in cave-ul panoului) */

#define BG     0x1C1818u
#define CARD   0x2C2626u
#define CARD2  0x241E1Eu
#define BORDER 0x544848u
#define ORANGE 0x008CFFu
#define YELLOW 0x00C4FFu
#define GREEN  0x6EDC00u
#define CYAN   0xFFC800u
#define GRAY   0xB9AFAAu
#define DARK   0x081014u
#define TABBG  0x141010u
#define TRACK  0x463C3Cu
#define WHITE  0xFFFFFFu
#define RED    0x0000FFu

#define R16(a) (*(volatile u16*)(a))
#define RS16(a) (*(volatile s16*)(a))
#define R8(a)  (*(volatile u8*)(a))
#define CCM    ((volatile u32*)0x10000D54)

#define solar_w (*(volatile s32*)0x10000D74)
#define grid_w  (*(volatile s32*)0x10000D78)
#define load_w  (*(volatile s32*)0x10000D7C)
#define batt_w  (*(volatile s32*)0x10000D80)

static u32 udiv(u32 n, u32 d) {
    u32 q = 0; int i;
    if (!d) return 0;
    for (i = 31; i >= 0; i--) {
        u32 t = d << i;
        if (t && (t >> i) == d && n >= t) { n -= t; q |= 1u << i; }
    }
    return q;
}
static char *app_str(char *p, const char *s) { while (*s) *p++ = *s++; return p; }
static char *app_int(char *p, s32 v) {
    char tmp[12]; int n = 0; u32 u;
    if (v < 0) { *p++ = '-'; u = (u32)(-v); } else u = (u32)v;
    if (!u) tmp[n++] = '0';
    while (u) { u32 q = udiv(u, 10); tmp[n++] = (char)('0' + (u - q * 10)); u = q; }
    while (n) *p++ = tmp[--n];
    return p;
}
/* valoare x10 -> "12.4" */
static char *app_x10(char *p, s32 v) {
    if (v < 0) { *p++ = '-'; v = -v; }
    p = app_int(p, (s32)udiv((u32)v, 10));
    *p++ = '.';
    *p++ = (char)('0' + (v - (s32)udiv((u32)v, 10) * 10));
    return p;
}
/* valoare x100 -> "52.34" */
static char *app_x100(char *p, s32 v) {
    s32 a;
    if (v < 0) { *p++ = '-'; v = -v; }
    a = (s32)udiv((u32)v, 100);
    p = app_int(p, a);
    *p++ = '.';
    v -= a * 100;
    *p++ = (char)('0' + (s32)udiv((u32)v, 10));
    *p++ = (char)('0' + (v - (s32)udiv((u32)v, 10) * 10));
    return p;
}
static void text_c(const char *s, int x, int y, u32 col, const void *font) {
    SetFont(font); SetColor(col); DispHC(s, x, y);
}
static void fill(int x0, int y0, int x1, int y1, u32 col) {
    SetColor(col); FillRect(x0, y0, x1, y1);
}

static void calc_powers(void) {
    s32 sign = RS16(0x200001A8);
    solar_w = R16(0x20000376) + R16(0x20000378) + R16(0x2000037A)
            + (s32)R16(0x2000037C) * sign;
    grid_w = (R16(0x200002E4) == 2 ? RS16(0x2000035A) : RS16(0x20000354)) * sign;
    load_w = RS16(0x20000366) * sign;
    batt_w = RS16(0x2000037E);
    CCM[2] = (u32)solar_w; CCM[3] = (u32)grid_w;
    CCM[4] = (u32)load_w;  CCM[5] = (u32)batt_w;
    *(volatile u8*)0x10000D54 = 10;
}

/* Putere nominala originala: 0x200003AC uint32 in 0,1 W
   (tabela model 50000/60000/80000 = 5/6/8 kW; comparatii
   140000..180000 in detalii; panoul original imparte la 10
   pentru full-scale W si la 10000 pentru eticheta kW).
   Pe banc fara invertor ramane 0 -> scalele fixe originale. */
static s32 rated_w(void) {
    u32 raw = *(volatile u32*)0x200003AC;
    if (raw < 10000u || raw > 500000u) return 0;
    return (s32)udiv(raw, 10);
}
/* Full-scale original per nod (gauge 0x0801AE2C, valoare cu semn,
   segmente dupa modul): Solar nominal, peste nominal 1,5x;
   Baterie nominal, peste 1,2x; Retea/Consum nominal, peste 2x
   (Consum 50 kW la nominal brut 150/160/180 kW, ca originalul).
   Fara nominal: Solar 12000, Baterie 8000, Retea/Consum 8000
   sau 12000 peste 8000 W. Ordine indicatoare: Consum, Solar,
   Retea, Baterie. */
static s32 full_scale(int i, s32 v) {
    u32 raw = *(volatile u32*)0x200003AC;
    s32 rated = rated_w();
    s32 av = v < 0 ? -v : v;
    if (!rated) {
        if (i == 1) return 12000;
        if (i == 3) return 8000;
        return av > 8000 ? 12000 : 8000;
    }
    if (i == 0 && (raw == 150000u || raw == 160000u || raw == 180000u))
        return 50000;
    if (av <= rated) return rated;
    if (i == 1) return rated + (rated >> 1);
    if (i == 3) return rated + (s32)udiv((u32)rated, 5);
    return rated << 1;
}

static const char *const tabs[5] = {"Panou","Grafice","Totaluri","Putere","Set" DIA_a_breve "ri"};
static const short tab_x[5] = {0,84,180,288,384};
static const short tab_w[5] = {84,96,108,96,96};
static const char *const card_t[4] = {"Invertor","Solar PV","Re" DIA_t_virg "ea","Baterie"};
static const u32 card_c[4] = {WHITE, YELLOW, ORANGE, GREEN};
static const char *const gauge_t[4] = {"Consum","Solar","Re" DIA_t_virg "ea","Baterie"};
static const u32 gauge_c[4] = {CYAN, YELLOW, ORANGE, GREEN};
static const signed char needle[33][2] = {
 {-34,0},{-34,3},{-33,7},{-33,10},{-31,13},{-30,16},{-28,19},{-26,22},
 {-24,24},{-22,26},{-19,28},{-16,30},{-13,31},{-10,33},{-7,33},{-3,34},
 {0,34},{3,34},{7,33},{10,33},{13,31},{16,30},{19,28},{22,26},{24,24},
 {26,22},{28,19},{30,16},{31,13},{33,10},{33,7},{34,3},{34,0}};

/* Stare pagina impachetata intr-un octet de padding RAM
   0x2000057D (intre istoricul PC6 si contorul u16; fara xref):
   nibble jos = pagina curenta, nibble sus = ultima desenata
   (0xF = invalid). NU CCM 0x10000D55..D57: aceia sunt octetii
   de stare ai masinilor de dialog (0..3); scrierea paginii 4
   acolo bloca panoul definitiv (Flux), celelalte valori
   produceau flicker/tab intermitent. FRAME = prescaler ISR
   existent, doar citit. */
#define PAGESTATE (*(volatile u8*)0x2000057D)
#define FRAME (*(volatile u8*)0x20000694)
#define BLUE   0xFF8C46u
#define REDC   0x3C46FFu

/* Doar bara de taburi (y 0..37), fara stergerea ecranului.
   Etapa2 v4: se redeseneaza la FIECARE apel al callback-ului.
   Cauza dovedita a tab-ului galben intermitent: exec-ul original
   0x0801F578 cheama callback-ul direct (full, apoi valori), apoi
   inca o data prin memdev pe benzi orizontale (0x0801F44C), si la
   final sterge neconditionat flagul de paint dialog+0x10
   (0x0801F626). Atingerea unui tab in ISR in timpul fazei memdev,
   dupa ce banda cu taburile a fost deja copiata pe ecran, seteaza
   PAGESTATE=0xF|pagina si paint=1; benzile urmatoare deseneaza
   continutul paginii noi si actualizeaza "ultima desenata", iar
   stergerea paint-ului la final consuma invalidarea. La exec-ul
   urmator pagina==ultima si full=0, deci doar valorile se
   redeseneaza si galbenul ramane pe tabul vechi pana la o noua
   apasare. Redesenarea barei la fiecare callback inchide gaura:
   galbenul nu poate ramane vechi mai mult de un callback. */
static void draw_tabbar(int active) {
    int i;
    SetBkColor(BG); SetColor(WHITE);
    fill(0, 0, 479, 35, TABBG);
    fill(0, 36, 479, 37, ORANGE);
    if (active < 5)
        fill(tab_x[active], 0, tab_x[active] + tab_w[active] - 1, 35, ORANGE);
    for (i = 0; i < 5; i++)
        text_c(tabs[i], tab_x[i] + (tab_w[i] >> 1), 8,
               i == active ? DARK : GRAY, F20);
}
static void draw_tabs(int active) {
    SetBkColor(BG); SetColor(WHITE);
    /* Etapa3 v7: fundal explicit pana la marginea de jos
       (y319), ca la Flux/detalii. ClearRect(0,0,480,320) lasa
       jos o fasie din pagina anterioara (butonul Flux galben
       pe Grafice, poza banc): staticul paginilor Grafice/
       Totaluri/Putere/Panou nu acopera banda y313..319. */
    fill(0, 38, 479, 319, BG);
    draw_tabbar(active);
}

#ifndef PAGES_ONLY
static void draw_static(void) {
    int i;
    draw_tabs(0);
    for (i = 0; i < 4; i++) {
        int x = 4 + i * 120;
        SetColor(BORDER); FillRound(x, 42, x + 113, 117, 8);
        SetColor(CARD);   FillRound(x + 1, 43, x + 112, 116, 7);
        fill(x + 8, 42, x + 105, 44, card_c[i]);
        text_c(card_t[i], x + 57, 47, card_c[i], F20);
    }
    for (i = 0; i < 4; i++) {
        int cx = 64 + i * 120;
        SetPenSize(7); SetColor(TRACK);
        DrawArc(cx, 196, 48, 0, 180);
        text_c(gauge_t[i], cx, 236, GRAY, F20);
    }
    SetPenSize(1);
    SetColor(BORDER); FillRound(4, 272, 333, 313, 8);
    SetColor(CARD2);  FillRound(5, 273, 332, 312, 7);
    /* Buton Flux Energie: FillRound deseneaza doar conturul rotunjit
       (frame w=1, nu umplere), deci interiorul se umple explicit cu
       FillRect, altfel textul inchis ramane invizibil pe fundalul BG.
       Doua dreptunghiuri incrucisate lasa colturile rotunjite libere. */
    fill(350, 272, 467, 313, ORANGE);
    fill(342, 280, 475, 305, ORANGE);
    SetColor(ORANGE); FillRound(342, 272, 475, 313, 8);
    SetBkColor(ORANGE);
    text_c("Flux Energie", 409, 283, DARK, F20);
    SetBkColor(BG); SetColor(WHITE);
}

static void card_line(int i, int row, const char *s, u32 col) {
    text_c(s, 4 + i * 120 + 57, row ? 92 : 70, col, F20);
}

static void draw_values(void) {
    char buf[48]; char *p; int i;
    for (i = 0; i < 4; i++)
        fill(6 + i * 120, 66, 115 + i * 120, 115, CARD);
    /* Invertor: mod dedus din PV, ca in v16 */
    card_line(0, 0, solar_w > 200 ? "Solar /" : "Re" DIA_t_virg "ea /", WHITE);
    card_line(0, 1, "Baterie", WHITE);
    /* Solar PV: azi real + putere instantanee (fara Varf inventat) */
    p = app_x10(buf, R16(0x200002B8)); p = app_str(p, " kWh Azi"); *p = 0;
    card_line(1, 0, buf, WHITE);
    p = app_str(buf, "PV "); p = app_int(p, solar_w); p = app_str(p, " W"); *p = 0;
    card_line(1, 1, buf, GRAY);
    /* Retea: tensiune reala + Import/Export (praguri originale +-10 W) */
    {
        s32 v = R16(0x20000338);
        v = v > 50 ? (s32)udiv((u32)v, 10) : 0;
        p = app_int(buf, v); p = app_str(p, " V"); *p = 0;
        card_line(2, 0, buf, WHITE);
    }
    if (grid_w > 10)       card_line(2, 1, "Import", ORANGE);
    else if (grid_w < -10) card_line(2, 1, "Export", GREEN);
    else                   card_line(2, 1, "Standby", GRAY);
    /* Baterie: tensiune + SOC reale, curent real in loc de %/Ora */
    p = app_x10(buf, (s32)udiv(R16(0x20000370), 10));
    p = app_str(p, " V  "); p = app_int(p, R16(0x20000372));
    *p++ = '%'; *p = 0;
    card_line(3, 0, buf, WHITE);
    {
        s32 ma = (s32)RS16(0x20000380); /* 0.01 A -> x10 A */
        s32 a10 = ma >= 0 ? (s32)udiv((u32)ma, 10) : -(s32)udiv((u32)(-ma), 10);
        p = app_x10(buf, a10); p = app_str(p, " A"); *p = 0;
        card_line(3, 1, buf, GRAY);
    }
    /* Indicatoare */
    {
        s32 vals[4]; vals[0] = load_w; vals[1] = solar_w;
        vals[2] = grid_w; vals[3] = batt_w;
        for (i = 0; i < 4; i++) {
            int cx = 64 + i * 120; s32 f;
            fill(cx - 58, 140, cx + 57, 203, BG);
            SetPenSize(7); SetColor(TRACK); DrawArc(cx, 196, 48, 0, 180);
            {
                /* Etapa3 v9: toate indicatoarele unidirectionale pe
                   modul, arc din stanga (180) spre dreapta, inclusiv
                   Retea (export negativ) si Baterie (incarcare
                   negativa); semnul ramane in valoarea afisata.
                   Lungimea: |v|/full_scale original per nod
                   (autoscalare dupa nominal). Culoarea segmentelor:
                   gradient verde->galben->rosu dupa puterea
                   absoluta a segmentului raportata la NOMINAL
                   (rosu la nominal, peste ramane rosu; pe banc
                   fara nominal: Solar 12000, restul 8000). */
                s32 full = full_scale(i, vals[i]);
                s32 av = vals[i] < 0 ? -vals[i] : vals[i];
                s32 den = rated_w();
                int k;
                if (!den) den = (i == 1) ? 12000 : 8000;
                f = (s32)udiv((u32)av << 8, (u32)full);
                if (f > 256) f = 256;
                {
                    int sweep = (int)udiv((u32)f * 180, 256);
                for (k = 0; k < 18; k++) {
                    int a0 = 180 - k * 10;
                    int a1;
                    s32 t; u32 r, g, b;
                    if (sweep <= k * 10) break;
                    a1 = a0 - 10;
                    if (sweep < (k + 1) * 10) a1 = 180 - sweep;
                    /* t = putere segment / nominal, 0..256+ */
                    t = (s32)udiv((u32)(2 * k + 1) * (u32)full * 64u,
                                  (u32)(9 * den));
                    if (t > 256) t = 256;
                    if (t < 128) {      /* verde -> galben */
                        r = (u32)t << 1; if (r > 255) r = 255;
                        g = 220u - (((u32)t * 3u) >> 4);
                        b = 110u - (((u32)t * 110u) >> 7);
                    } else {            /* galben -> rosu */
                        r = 255u; b = 0;
                        g = 196u - (((u32)(t - 128) * 196u) >> 7);
                    }
                    SetColor(r | (g << 8) | (b << 16));
                    DrawArc(cx, 196, 48, a1, a0);
                }
                }
            }
            {
                int t = (int)(f >> 3); if (t > 32) t = 32;
                SetPenSize(3); SetColor(WHITE);
                DrawLine(cx, 196, cx + needle[t][0], 196 - needle[t][1]);
                SetPenSize(9); DrawLine(cx, 196, cx, 196);
            }
            SetPenSize(1);
            fill(cx - 58, 202, cx + 57, 230, BG);
            p = app_int(buf, vals[i]); p = app_str(p, " W"); *p = 0;
            text_c(buf, cx, 204, gauge_c[i], F24);
        }
    }
    /* Banda azi: totaluri reale, actualizate la fiecare apel */
    fill(8, 280, 330, 305, CARD2);
    p = app_str(buf, "Azi Solar ");
    p = app_x10(p, R16(0x200002B8));
    p = app_str(p, " kWh Consum ");
    p = app_x10(p, R16(0x200001B6));
    p = app_str(p, " kWh"); *p = 0;
    SetFont(F20); SetColor(WHITE); DispAt(buf, 14, 283);
    /* Data/ora + avertismente in banda libera y=120..139 */
    fill(0, 120, 479, 139, BG);
    if (R8(0x2000000E) == 1 && R8(0x200000D8) == 1)
        text_c("COMM.", 240, 120, RED, F20);
    else if (R16(0x200001BC) & 0x0006)
        text_c("Grid Phase Wrong", 240, 120, RED, F20);
    else if (((R8(0x20000388) >> 4) & 0x0F) == 2)
        text_c("NO BATTERY", 240, 120, ORANGE, F20);
    else if (R8(0x20000183) != 0)
        text_c("Language init...", 240, 120, GRAY, F20);
    else if (R8(0x20000012) != 0) {
        p = app_str(buf, "A"); p = app_int(p, R16(0x20000034)); *p = 0;
        text_c(buf, 240, 120, RED, F20);
    } else if (R8(0x20000003) != 0 || R16(0x20000158) == 1)
        text_c("B", 240, 120, GREEN, F20);
    else if (R16(0x2000029A) > 2)
        text_c("Meter RS485", 240, 120, ORANGE, F20);
    else {
        SetFont(F20); SetColor(GRAY);
        DispHC((const char*)0x200046A2, 240, 120);
    }
}

#endif /* PAGES_ONLY */
/* ================= Etapa 2: pagini noi (cave iconite) ================= */
#ifndef PANEL_ONLY
#define PG __attribute__((section(".pages"), used, noinline))
#define R32(a) (*(volatile u32*)(a))
#define RS32(a) (*(volatile s32*)(a))
#ifndef PAGESTATE
#define PAGESTATE (*(volatile u8*)0x2000057D)
#endif

static void box(int x0,int y0,int x1,int y1,u32 col){
    SetColor(BORDER); FillRound(x0,y0,x1,y1,8);
    fill(x0+2,y0+2,x1-2,y1-2,col);
}
static char *app_kwh(char *p, s32 x10){ /* 0.1kWh, mare: intreg */
    if (x10 >= 10000 || x10 <= -10000)
        return app_int(p, x10>=0 ? (s32)udiv((u32)x10,10)
                                 : -(s32)udiv((u32)(-x10),10));
    return app_x10(p, x10);
}

/* --- Grafice: istoric zi real din bufferele CCM ale originalului
   (288 sloturi x 5 min, putere medie W, i32): consum/retea/solar.
   Retea e NET cu semn (presupus acelasi semn ca grid_w:
   pozitiv = import, negativ = export), Consum/Solar >= 0.
   Etapa3 v6: axa Y UNICA bipolara -mx..+mx pentru toate seriile:
   +mx sus (y72), 0 la centru (y136), -mx jos (y200). Inainte
   Retea era bipolara (0 la centru) dar Consum/Solar erau 0 jos
   si etichetele spuneau 0..mx, deci linia rosie la 0 statea
   peste eticheta mx/2 (4000 pe banc) si acelasi pixel insemna
   doua valori. Acum etichetele spun adevarul: +mx/+mx/2/0/
   -mx/2/-mx, cu Import (sus) / Export (jos) in zona etichetelor.
   Zona etichetelor e rezervata in afara plotului (x32..90,
   plot x92..464): grila porneste de la x92, segmentele tuturor
   seriilor sunt taiate la dreptunghiul plotului (nu doar
   punctele), iar etichetele se deseneaza ULTIMELE peste fundal
   opac, deci niciun pixel de linie/grila nu trece peste ele. */
static const u32 hist_base[3] = {0x100044BC, 0x1000403C, 0x10003BBC};
static const u32 hist_col[3] = {BLUE, REDC, GREEN};
static const char *const hist_name[3] = {"Consum","Re" DIA_t_virg "ea","Solar"};

static s32 sdiv(s32 n, s32 d){
    if (n<0) return -(s32)udiv((u32)(-n),(u32)d);
    return (s32)udiv((u32)n,(u32)d);
}
/* Taiere segment (Cohen-Sutherland) la dreptunghiul plotului
   x92..464, y72..200. Penita de 2px poate iesi cel mult 1px
   in afara (x>=91), iar zona etichetelor se termina la x90,
   deci etichetele nu sunt atinse; o linie plata exact la
   +mx/-mx ramane vizibila pe margine. Intoarce 0 daca
   segmentul e complet in afara. */
#define CLIP_X0 92
#define CLIP_X1 464
#define CLIP_Y0 72
#define CLIP_Y1 200
static int clip_code(int x,int y){
    int c=0;
    if (x<CLIP_X0) c|=1; else if (x>CLIP_X1) c|=2;
    if (y<CLIP_Y0) c|=4; else if (y>CLIP_Y1) c|=8;
    return c;
}
static int clip_line(int *x0,int *y0,int *x1,int *y1){
    int c0=clip_code(*x0,*y0), c1=clip_code(*x1,*y1), k;
    for (k=0;k<8;k++){
        int c,x,y;
        if (!(c0|c1)) return 1;
        if (c0&c1) return 0;
        c=c0?c0:c1;
        if (c&8){ x=*x0+(int)sdiv((s32)(*x1-*x0)*(CLIP_Y1-*y0),
                                  (s32)(*y1-*y0)); y=CLIP_Y1; }
        else if (c&4){ x=*x0+(int)sdiv((s32)(*x1-*x0)*(CLIP_Y0-*y0),
                                       (s32)(*y1-*y0)); y=CLIP_Y0; }
        else if (c&2){ y=*y0+(int)sdiv((s32)(*y1-*y0)*(CLIP_X1-*x0),
                                       (s32)(*x1-*x0)); x=CLIP_X1; }
        else { y=*y0+(int)sdiv((s32)(*y1-*y0)*(CLIP_X0-*x0),
                               (s32)(*x1-*x0)); x=CLIP_X0; }
        if (c==c0){ *x0=x; *y0=y; c0=clip_code(x,y); }
        else { *x1=x; *y1=y; c1=clip_code(x,y); }
    }
    return !(c0|c1);
}

PG static void draw_grafice(int full){
    char buf[48]; char *p; int i, s, oi;
    s32 mx = 500;
    s32 rated = rated_w();
    /* Solar, Consum, Retea ultima: la 0 liniile coincid si
       rosul (zero retea) ramane vizibil pe banc. */
    static const signed char order[3] = {2,0,1};
    if (full) {
        draw_tabs(1);
        for (s=0;s<3;s++){
            int x=16+s*110;
            fill(x,48,x+24,51,hist_col[s]);
            SetFont(F20); SetColor(WHITE); DispAt(hist_name[s],x+30,40);
        }
        fill(346,48,370,51,YELLOW);
        SetFont(F20); SetColor(WHITE); DispAt("Gen",376,40);
        SetFont(F20); SetColor(GRAY); DispAt("Azi",425,40);
        box(30,62,470,212,CARD2);
        text_c("Produc" DIA_t_virg "ie Azi",90,220,WHITE,F20);
        box(30,244,470,312,CARD2);
    }
    for (s=0;s<3;s++) for (i=0;i<288;i++){
        s32 v=RS32(hist_base[s]+(u32)i*4);
        if (v>200000) v=200000; if (v<-200000) v=-200000;
        if (v<0) v=-v; if (v>mx) mx=v;
    }
    /* Scala calibrata: cel putin nominalul (8000 pe banc fara
       invertor), rotunjita la trepte ca graficele originale
       (2000/3000/5000/6000/8000/10000/12000/15000/20000...),
       peste nominal daca istoricul depaseste. */
    if (mx < (rated ? rated : 8000)) mx = rated ? rated : 8000;
    {
        static const short steps[12]={2000,3000,5000,6000,8000,10000,
                                      12000,15000,20000,30000,50000,0};
        int k=0; while (steps[k] && mx>steps[k]) k++;
        if (steps[k]) mx=steps[k];
    }
    if (mx>100000) mx=100000; /* sanity anti-gunoi in buffer */
    fill(32,64,468,210,CARD2);
    /* Grila DOAR in plot (x92..464), niciodata peste etichete;
       linia de zero distincta (gri deschis), axa verticala x92. */
    for (i=0;i<5;i++){
        int y=72+i*32;
        fill(92,y,464,y,i==2?0xA89F9Au:TRACK);
    }
    fill(92,72,92,200,TRACK);
    for (oi=0;oi<3;oi++){
        int px=0,py=0;
        s=order[oi];
        SetPenSize(2); SetColor(hist_col[s]);
        for (i=0;i<96;i++){
            s32 v=0; int j;
            /* 3 sloturi de 5 min -> 1 punct: varf pentru
               Consum/Solar, varf ca modul cu semn pastrat
               pentru Retea (max semnat ar ascunde exportul) */
            for (j=0;j<3;j++){ s32 t=RS32(hist_base[s]+(u32)(i*3+j)*4);
                if (t>200000) t=200000; if (t<-200000) t=-200000;
                if (j==0) v=t;
                else if (s==1){ s32 at=t<0?-t:t, av=v<0?-v:v;
                                 if (at>av) v=t; }
                else if (t>v) v=t; }
            if (s!=1 && v<0) v=0;
            if (v>4*mx) v=4*mx; if (v<-4*mx) v=-4*mx;
            {
                int x=92+(int)udiv((u32)i*372,95);
                /* axa bipolara unica: 0->136, +mx->72, -mx->200;
                   peste mx segmentul e taiat la margine, nu
                   aplatizat pe punct */
                int y=136-(int)sdiv(v*64,mx);
                if (i>0){
                    int ax=px, ay=py, bx=x, by=y;
                    if (clip_line(&ax,&ay,&bx,&by))
                        DrawLine(ax,ay,bx,by);
                }
                px=x; py=y;
            }
        }
    }
    /* Serie Generator: istoric propriu 96 esantioane s16 la
       0x10004D00, esantionat la fiecare redesenare Grafice. */
    {
        volatile short *gh=(volatile short*)0x10004D00;
        int px=0,py=0;
        SetPenSize(2); SetColor(YELLOW);
        for (i=0;i<96;i++){
            int x=92+(int)udiv((u32)i*372,95);
            int y=136-(int)sdiv((s32)gh[i]*64,mx);
            if (i>0){ int ax=px,ay=py,bx=x,by=y;
                if (clip_line(&ax,&ay,&bx,&by)) DrawLine(ax,ay,bx,by); }
            px=x; py=y;
        }
    }
    SetPenSize(1);
    /* Etichetele ULTIMELE, pe fundal opac in zona rezervata
       x32..90 (in afara plotului): lizibile intotdeauna. */
    fill(32,64,90,210,CARD2);
    for (i=0;i<5;i++){
        int y=72+i*32;
        s32 val=(i==0)?mx:(i==1)?mx/2:(i==2)?0:(i==3)?-mx/2:-mx;
        p=buf; if (val>0) *p++='+';
        p=app_int(p,val); *p=0;
        text_c(buf,61,y-8,i==2?WHITE:GRAY,F16);
    }
    text_c("Import",61,111,REDC,F16);
    text_c("Export",61,145,REDC,F16);
    /* productie azi: bare din istoricul solar + contor real azi;
       aceeasi axa X ca plotul de sus (centrele aliniate) */
    fill(32,246,468,310,CARD2);
    for (i=0;i<96;i++){
        s32 v=0; int j;
        for (j=0;j<3;j++){ s32 t=RS32(0x10003BBC+(u32)(i*3+j)*4);
                           if(t>v) v=t; }
        if (v>mx) v=mx;
        if (v>0){
            int h=(int)udiv((u32)v*58,(u32)mx); if(h>58)h=58; if(h<1)h=1;
            { int x=92+(int)udiv((u32)i*372,95);
              fill(x-1,308-h,x+1,308,0x0A4690u); }
        }
    }
    p=app_str(buf,"Azi "); p=app_x10(p,R16(0x200002B8));
    p=app_str(p," kWh  Acum "); p=app_int(p,solar_w);
    p=app_str(p," W"); *p=0;
    fill(175,218,470,242,BG);
    SetFont(F20); SetColor(GRAY); DispAt(buf,185,220);
}

/* --- Totaluri: contoare reale 0.1 kWh. Luna: baze HMI fara azi +
   contorul azi. Baterie azi/total: identificare probabila (export).
   Import/export luna separat nu exista (doar net) -> "-". --- */
PG static void draw_totaluri(int full){
    static const char *const lbl[6]={"Solar","Consum","Import Re" DIA_t_virg "ea",
        "Export Re" DIA_t_virg "ea","Baterie " DIA_I_circ "nc" DIA_a_breve "rcat","Baterie Desc" DIA_a_breve "rcat"};
    static const u32 col[6]={YELLOW,CYAN,ORANGE,GREEN,GREEN,YELLOW};
    s32 zi[6], luna[6], tot[6]; int i;
    char buf[24]; char *p;
    zi[0]=R16(0x200002B8); zi[1]=R16(0x200001B6);
    zi[2]=R16(0x200001B0); zi[3]=R16(0x200001B2);
    zi[4]=R16(0x200001AC); zi[5]=R16(0x200001AE);
    luna[0]=(s32)R16(0x20000558)+zi[0];
    luna[1]=(s32)R16(0x20000560)+zi[1];
    luna[2]=-1; luna[3]=-1; luna[4]=-1; luna[5]=-1;
    tot[0]=(s32)R32(0x200003C0); tot[1]=RS32(0x200003A4);
    tot[2]=RS32(0x2000039C);     tot[3]=RS32(0x200003A0);
    tot[4]=(s32)R32(0x20000394); tot[5]=(s32)R32(0x20000398);
    if (full){
        draw_tabs(2);
        SetFont(F20); SetColor(WHITE); DispAt("Energie kWh",16,44);
        text_c("Zi",225,44,YELLOW,F20);
        text_c("Lun" DIA_a_breve,315,44,GRAY,F20);
        text_c("Total",415,44,GRAY,F20);
    }
    for (i=0;i<6;i++){
        int y=68+i*38;
        fill(8,y-2,472,y+34,BG);
        SetFont(F20); SetColor(col[i]); DispAt(lbl[i],16,y);
        p=app_kwh(buf,zi[i]); *p=0; text_c(buf,225,y,WHITE,F20);
        if (luna[i]>=0){ p=app_kwh(buf,luna[i]); *p=0;
                         text_c(buf,315,y,GRAY,F20); }
        else text_c("-",315,y,GRAY,F20);
        p=app_kwh(buf,tot[i]); *p=0; text_c(buf,415,y,GRAY,F20);
        fill(16,y+20,463,y+27,TRACK);
        {
            /* bara zi plina la nominal(kW) x 10 h; zi e 0,1 kWh,
               deci full = rated_w/10; pe banc fallback 8000 W */
            s32 rated=rated_w(); s32 full=rated?rated/10:800;
            s32 w=zi[i]>0?(s32)udiv((u32)zi[i]*447,(u32)full):0;
            if(w>447)w=447;
            if(w>0) fill(16,y+20,16+w,y+27,col[i]);
        }
    }
    fill(8,298,472,319,BG);
    SetFont(F20); SetColor(GRAY); DispAt("Re" DIA_t_virg "ea Net Lun" DIA_a_breve ":",16,298);
    p=app_kwh(buf,(s32)(s16)R16(0x20000562)+(s32)RS16(0x200001AA));
    p=app_str(p," kWh"); *p=0;
    SetFont(F20); SetColor(GRAY); DispAt(buf,300,298);
}

/* --- Putere: setari reale curente, DOAR AFISARE. Editarea ramane
   in meniul original Setari (scrierea in invertor nu se ghiceste). --- */
PG static void draw_putere(int full){
    static const char *const wm[3]={"V" DIA_a_circ "nzare " DIA_I_circ "nt" DIA_a_circ "i","Zero Export Consum",
                                    "Zero Export CT"};
    char buf[40]; char *p; int i;
    const char *lbl[6]; char val[6][40];
    lbl[0]="Mod Lucru"; lbl[1]="Prioritate Energie";
    lbl[2]="Curent Max " DIA_I_circ "nc" DIA_a_breve "rcare"; lbl[3]="Curent Max Desc" DIA_a_breve "rcare";
    lbl[4]="SOC Oprire Baterie"; lbl[5]="Export Solar";
    {
        u32 m=R16(0x200002E4); if(m>2)m=0;
        p=app_str(val[0],wm[m]); *p=0;
    }
    p=app_str(val[1],R16(0x200002E2)?"Consum " DIA_I_circ "nt" DIA_a_circ "i":"Baterie " DIA_I_circ "nt" DIA_a_circ "i"); *p=0;
    p=app_int(val[2],RS16(0x200001F6)); p=app_str(p," A"); *p=0;
    p=app_int(val[3],RS16(0x200001F8)); p=app_str(p," A"); *p=0;
    if (R16(0x200001FA)!=0){ p=app_int(val[4],R16(0x20000202));
                             p=app_str(p," %"); }
    else { p=app_x10(val[4],(s32)udiv(R16(0x20000202),10));
           p=app_str(p," V"); }
    *p=0;
    p=app_str(val[5],R16(0x200002E6)?"Pornit":"Oprit");
    p=app_str(p,"  Max "); p=app_int(p,R16(0x2000022A));
    p=app_str(p," W"); *p=0;
    if (full) draw_tabs(3);
    for (i=0;i<6;i++){
        int y=48+i*42;
        box(8,y,472,y+36,CARD);
        SetFont(F20); SetColor(WHITE); DispAt(lbl[i],20,y+8);
        text_c(val[i],372,y+8,YELLOW,F20);
    }
    fill(8,302,472,319,BG);
    text_c("Doar Afi" DIA_s_virg "are - Editare " DIA_I_circ "n Set" DIA_a_breve "ri",240,298,GRAY,F20);
    (void)buf;
}

/* --- Flux Energie: noduri + puncte animate pe valori reale --- */
/* Etapa3 v2: ferestre mai mari (136x72 colturile, 116x76 centrul),
   scris F24. Centrele sunt si capetele traseelor. */
static const short flux_xy[5][2]={{82,90},{398,90},{240,178},{82,271},{398,271}};
static const char *const flux_t[5]={"Solar","Re" DIA_t_virg "ea","Invertor","Baterie","Consum"};
static const u32 flux_c[5]={YELLOW,ORANGE,WHITE,GREEN,CYAN};
/* rute: de la nod A la B (index in flux_xy), putere cu semn:
   solar->inv, retea->inv (import +), inv->baterie (incarcare -batt),
   inv->consum */
PG static void flux_dot(int x,int y,u32 col,int r){
    SetPenSize(r*2+1); SetColor(col); DrawLine(x,y,x,y); SetPenSize(1);
}
/* Etapa3 v3: ora/data din structura RTC originala 0x20004B0C,
   aceeasi sursa ca sirul de pe Panou formatat la 0x08032DFC:
   +0 ora, +4 minut, +8 secunda, +0x14 luna, +0x18 zi, +0x1C an.
   Formatul original al datei este luna/zi/an; modul 12/24h este
   halfword-ul 0x20000520, cu aceeasi logica AM/PM ca originalul. */
PG static char *app_2d(char *p, u32 v){
    if (v<10) *p++='0';
    return app_int(p,(s32)v);
}
PG static void draw_flux_clock(void){
    char buf[24]; char *p; u32 h=R32(0x20004B0C);
    if (R16(0x20000520)!=0){
        const char *ampm=" AM";
        if (h==0) h=12;
        else if (h==12) ampm=" PM";
        else if (h>12){ h-=12; ampm=" PM"; }
        p=app_2d(buf,h); *p++=':';
        p=app_2d(p,R32(0x20004B10)); *p++=':';
        p=app_2d(p,R32(0x20004B14)); p=app_str(p,ampm); *p=0;
    } else {
        p=app_2d(buf,h); *p++=':';
        p=app_2d(p,R32(0x20004B10)); *p++=':';
        p=app_2d(p,R32(0x20004B14)); *p=0;
    }
    text_c(buf,240,78,WHITE,F24);
    p=app_2d(buf,R32(0x20004B20)); *p++='/';
    p=app_2d(p,R32(0x20004B24)); *p++='/';
    p=app_int(p,(s32)R32(0x20004B28)); *p=0;
    text_c(buf,240,259,GRAY,F24);
}
PG static void draw_flux(int full){
    char buf[32]; char *p; int i;
    /* etapa3 v11: faza proprie 0x2000057E (padding langa
       PAGESTATE); FRAME original se opreste dupa Setari,
       sagetile inghetau pana la reset (banc 2026-12-27) */
    (*(volatile u8*)0x2000057E)++;
    s32 pw[4]; int from[4], to[4];
    pw[0]=solar_w; pw[1]=grid_w; pw[2]=-batt_w; pw[3]=load_w;
    from[0]=0; to[0]=2; from[1]=1; to[1]=2;
    from[2]=2; to[2]=3; from[3]=2; to[3]=4;
    if (full) draw_tabs(0);
    /* Fundal complet pana la marginea de jos la FIECARE desenare:
       altfel jos raman conturul benzii azi si o fasie galbena din
       butonul Flux Energie al paginii anterioare (poza banc). */
    fill(0,38,479,319,BG);
    /* Etapa3 v4: linii active ca in softul original. Traseul activ
       se coloreaza in culoarea nodului (atenuata), iar sensul
       circulatiei se vede din sageti mari animate pe traseu:
       Solar->Invertor, Retea import->Invertor / export invers,
       Invertor->Baterie la incarcare (batt negativ, pw[2]=-batt)
       / Baterie->Invertor la descarcare, Invertor->Consum.
       Sub pragul de 40 W traseul ramane gri, fara marcaje.
       Traseele si sagetile intai; cardurile se redeseneaza DUPA
       ele la fiecare apel, altfel liniile trec peste text. */
    {
        /* culori atenuate pe nod, in ordinea rutelor:
           Solar galben, Retea portocaliu, Baterie verde,
           Consum cyan (BGR, cam jumatate din flux_c) */
        static const u32 dim_c[4]={0x00627Fu,0x00467Fu,
                                   0x376E00u,0x7F6400u};
        /* versor x16 pe ruta (from->to), lungime traseu ~182 px */
        static const signed char unit[4][2]={{14,8},{-14,8},
                                             {-14,8},{14,8}};
        s32 rated=rated_w(); if(!rated) rated=8000;
        for (i=0;i<4;i++){
            s32 v=pw[i]; int d;
            int act=(v>=40||v<=-40);
            SetPenSize(act?7:5); SetColor(act?dim_c[i]:TRACK);
            DrawLine(flux_xy[from[i]][0],flux_xy[from[i]][1],
                     flux_xy[to[i]][0],flux_xy[to[i]][1]);
            if (!act) continue;
            /* etapa3 v10: viteza CONSTANTA, independenta de
               putere (cerere banc 2026-12-27); mult variabil
               producea salturi/anomalie la puteri mari */
            {
            int mult=4; (void)rated;
            int sgn=(v>0)?1:-1;
            int ux=unit[i][0]*sgn, uy=unit[i][1]*sgn;
            u32 col=flux_c[to[i]==2?from[i]:to[i]];
            for (d=0;d<2;d++){
                /* pozitia pe traseu, restransa la segmentul vizibil
                   dintre carduri (92..167 din 256; capetele intra
                   putin sub marginea cardurilor, desenate dupa, deci
                   sagetile apar/dispar la margine, nu peste text) */
                int ph=(int)(((*(volatile u8*)0x2000057E)*mult+d*128)&255);
                int t=92+((ph*19)>>6);
                int x,y,tx,ty;
                if (v<0) t=255-t;
                x=flux_xy[from[i]][0]+
                  (flux_xy[to[i]][0]-flux_xy[from[i]][0])*t/256;
                y=flux_xy[from[i]][1]+
                  (flux_xy[to[i]][1]-flux_xy[from[i]][1])*t/256;
                /* sageata: varf in sensul circulatiei, aripi inapoi */
                tx=x+(ux>>1); ty=y+(uy>>1);
                SetPenSize(3); SetColor(col);
                DrawLine(tx,ty,x-(ux>>2)-(uy>>2),y-(uy>>2)+(ux>>2));
                DrawLine(tx,ty,x-(ux>>2)+(uy>>2),y-(uy>>2)-(ux>>2));
                flux_dot(x,y,col,2);
                flux_dot(x,y,WHITE,1);
            }
            }
        }
        SetPenSize(1);
    }
    /* carduri + titluri + valori peste linii */
    {
        s32 nv[5]; nv[0]=solar_w; nv[1]=grid_w; nv[2]=0;
        nv[3]=batt_w; nv[4]=load_w;
        for (i=0;i<5;i++){
            int x=flux_xy[i][0], y=flux_xy[i][1];
            int hw=(i==2?58:68), hh=(i==2?38:36);
            box(x-hw,y-hh,x+hw,y+hh,CARD);
            text_c(flux_t[i],x,y-30,flux_c[i],F24);
            if (i==2){
                /* Stare ca in panoul original: COMM. are prioritate
                   (0x2000000E==1 si 0x200000D8==1, 0x0801673A);
                   altfel ON/OFF dupa nibble-ul superior al octetului
                   de stare 0x20000388 (0x0801693E: tst #0xF0). */
                if (R16(0x200001BC) & 0x0006)
                    /* etapa3 v12: fault Grid Phase Wrong = W03
                       in loc de ON/OFF (cerere banc 2026-12-27) */
                    text_c("W03",x,y+4,RED,F24);
                else if (R8(0x2000000E)==1 && R8(0x200000D8)==1)
                    text_c("COMM.",x,y+4,RED,F24);
                else if ((R8(0x20000388)&0xF0)!=0)
                    text_c("ON",x,y+4,GREEN,F24);
                else
                    text_c("OFF",x,y+4,GRAY,F24);
            }
            else {
                p=app_int(buf,nv[i]); p=app_str(p," W"); *p=0;
                text_c(buf,x,y+4,flux_c[i],F24);
            }
        }
    }
    /* Ora sus intre Solar/Retea, data jos intre Baterie/Consum;
       dupa carduri, in golul dintre ferestre, fara linii peste ele. */
    draw_flux_clock();
    /* etapa3 v18: port Generator activ (reg242 RAM 0x20000228
       !=0, confirmat banc: scriere 2 + reg326 8192) -> indicator
       jos-centru in Flux, peste data, ca iconita originala */
    if (R16(0x200002E0)!=0 || R16(0x20000228)!=0 || (R16(0x20000244)&0x2000)){
        /* sageata animata Generator -> Invertor, oprita in fault */
        {
            int d; SetPenSize(((R16(0x200001BC)&6)||R16(0x2000037C)<40)?5:7); SetColor(((R16(0x200001BC)&6)||R16(0x2000037C)<40)?TRACK:0x00467Fu);
            DrawLine(240,216,240,238);
            if ((R16(0x200001BC)&6) || R16(0x2000037C)<40) d=2; else
            for (d=0;d<2;d++){
                int ph=(int)(((*(volatile u8*)0x2000057E)*4+d*128)&255);
                int y=238-((ph*22)>>8);
                SetPenSize(3); SetColor(ORANGE);
                DrawLine(240,y-10,236,y);
                DrawLine(240,y-10,244,y);
                flux_dot(240,y,ORANGE,2);
            }
            SetPenSize(1);
        }
        box(182,238,298,312,CARD);
        text_c("Generator",240,248,ORANGE,F20);
        p=app_int(buf,R16(0x2000037C)); p=app_str(p," W"); *p=0;
        text_c(buf,240,276,WHITE,F20);
    }
}


/* --- Etapa 3: pagini detalii noi (5 Invertor, 6 Solar, 7 Retea,
   8 Baterie). Valori dovedite din callback-ul original de detalii
   0x08017830..0x08019418. Continutul se redeseneaza integral la
   fiecare apel (wake/memdev), tab bar-ul la full + la fiecare
   callback din panel_cb. Revenire: buton Inapoi x<128,
   36<=y<84, ESC scurt sau tabul Panou. Setari din detalii:
   y<36 x>=384 cade in zona originala id0 (System Setup neatins). */
PG static void det_head(int full, const char *title, u32 col){
    if (full) draw_tabs(0);
    fill(0,38,479,319,BG);
    box(8,44,120,80,CARD);
    text_c("< " DIA_I_circ "napoi",64,54,WHITE,F20);
    text_c(title,300,50,col,F24);
}
PG static void det_row(int i, const char *lbl, const char *val,
                       s32 frac, u32 col){
    int y=86+i*28;
    box(8,y,472,y+25,CARD2);
    if (frac>=0){
        /* bara ca fundal proportional al randului, in spatele
           textului (o bara separata ar trece peste litere) */
        s32 w;
        if (frac>1000) frac=1000;
        w=(s32)udiv((u32)frac*460,1000);
        if (w>0) fill(10,y+2,10+w,y+23,(col>>1)&0x7F7F7Fu);
    }
    SetFont(F20); SetColor(GRAY); DispAt(lbl,18,y+4);
    text_c(val,378,y+4,WHITE,F20);
}
PG static s32 frac_of(s32 v, s32 full){
    if (full<=0) return -1;
    if (v<0) v=-v;
    return (s32)udiv((u32)v*1000,(u32)full);
}
PG static char *fmt_w(char *buf, s32 v){
    char *p=app_int(buf,v); p=app_str(p," W"); *p=0; return buf;
}

PG static void draw_det_inv(int full){
    char buf[40]; char *p; s32 rated=rated_w();
    s32 out=RS16(0x20000360);
    det_head(full,"Detalii Invertor",WHITE);
    /* Mod compus: nu exista variabila unica Normal Mode */
    det_row(0,"Mod",solar_w>200?"Solar / Baterie":"Re" DIA_t_virg "ea / Baterie",-1,WHITE);
    det_row(0,"Putere Ie" DIA_s_virg "ire",fmt_w(buf,out),
            frac_of(out,rated?rated:8000),CYAN);
    p=app_x10(buf,(s32)udiv(*(volatile u32*)0x200003AC,1000));
    p=app_str(p," kW"); *p=0;
    det_row(2,"Putere Nominal" DIA_a_breve,buf,-1,WHITE);
    {
        s32 v=R16(0x20000340); if (v<=50) v=0;
        p=app_x10(buf,v); p=app_str(p," V"); *p=0;
        det_row(3,"Tensiune Ie" DIA_s_virg "ire",buf,frac_of(v,2600),ORANGE);
    }
    p=app_x100(buf,R16(0x20000384)); p=app_str(p," Hz"); *p=0;
    det_row(4,"Frecven" DIA_t_virg DIA_a_breve,buf,-1,WHITE);
    if (R8(0x20000543)!=0){
        p=app_x10(buf,(s32)R16(0x200001BA)-1000);
        p=app_str(p," C"); *p=0;
        det_row(5,"Temperatur" DIA_a_breve " AC",buf,
                frac_of((s32)R16(0x200001BA)-1000,900),REDC);
        p=app_x10(buf,(s32)R16(0x200001B8)-1000);
        p=app_str(p," C"); *p=0;
        det_row(6,"Temperatur" DIA_a_breve " DC",buf,
                frac_of((s32)R16(0x200001B8)-1000,900),REDC);
    } else {
        det_row(5,"Temperatur" DIA_a_breve " AC","-",-1,GRAY);
        det_row(6,"Temperatur" DIA_a_breve " DC","-",-1,GRAY);
    }
    {
        int nib=(R8(0x20000388)>>4)&0x0F;
        det_row(7,"Stare",nib==2?"NO BATTERY":(nib?"ON":"OFF"),-1,
                nib==2?ORANGE:GREEN);
    }
}

PG static void draw_det_solar(int full){
    char buf[48]; char *p; int i;
    s32 rated=rated_w(); if(!rated) rated=8000;
    int mppt=(R16(0x2000019E)>>8)&0xFF;
    static const char *const pv_t[3]={"PV1","PV2","PV3"};
    det_head(full,"Detalii Solar PV",YELLOW);
    for (i=0;i<3;i++){
        if (i>0 && mppt<i+1){
            det_row(i,pv_t[i],"-",-1,GRAY);
            continue;
        }
        p=app_int(buf,(s32)udiv(R16(0x200001D0+i*4),10));
        p=app_str(p,"V ");
        p=app_x10(p,R16(0x200001D2+i*4)); p=app_str(p,"A ");
        p=app_int(p,R16(0x20000376+i*2)); p=app_str(p," W"); *p=0;
        det_row(i,pv_t[i],buf,frac_of(R16(0x20000376+i*2),rated),YELLOW);
    }
    det_row(3,"Putere Total" DIA_a_breve,fmt_w(buf,solar_w),
            frac_of(solar_w,rated),YELLOW);
    p=app_x10(buf,R16(0x200002B8)); p=app_str(p," kWh"); *p=0;
    det_row(4,"Energie Azi",buf,frac_of(R16(0x200002B8),rated/10),GREEN);
    p=app_kwh(buf,(s32)R32(0x200003C0)); p=app_str(p," kWh"); *p=0;
    det_row(5,"Energie Total",buf,-1,WHITE);
    det_row(6,"Grid Tie",fmt_w(buf,(s32)R16(0x2000037C)*RS16(0x200001A8)),
            frac_of(R16(0x2000037C),rated),ORANGE);
}

PG static void draw_det_grid(int full){
    char buf[40]; char *p; s32 rated=rated_w(); if(!rated) rated=8000;
    det_head(full,"Detalii Re" DIA_t_virg "ea",ORANGE);
    det_row(0,grid_w>10?"Import":(grid_w<-10?"Export":"Standby"),
            fmt_w(buf,grid_w),frac_of(grid_w,rated),ORANGE);
    {
        s32 v=R16(0x20000338); if (v<=50) v=0;
        p=app_x10(buf,v); p=app_str(p," V"); *p=0;
        det_row(0,"Tensiune",buf,frac_of(v,2600),ORANGE);
    }
    p=app_x100(buf,R16(0x200002A0)); p=app_str(p," Hz"); *p=0;
    det_row(2,"Frecven" DIA_t_virg DIA_a_breve,buf,-1,WHITE);
    {
        s32 a=RS16(0x20000346); if(a<0)a=-a;
        p=app_x100(buf,a); p=app_str(p," A"); *p=0;
        det_row(2,"Curent",buf,frac_of(a,5000),CYAN);
    }
    p=app_str(buf,R16(0x200002D8)?"On":"Off");
    p=app_str(p," / "); p=app_str(p,(R16(0x200002E0)&1)?"On":"Off"); *p=0;
    det_row(3,"Charge / Semnal",buf,-1,GREEN);
    p=app_x10(buf,R16(0x200001B0)); p=app_str(p," kWh"); *p=0;
    det_row(4,"Import Azi",buf,frac_of(R16(0x200001B0),rated/10),ORANGE);
    p=app_x10(buf,R16(0x200001B2)); p=app_str(p," kWh"); *p=0;
    det_row(5,"Export Azi",buf,frac_of(R16(0x200001B2),rated/10),GREEN);
    p=app_kwh(buf,RS32(0x2000039C)); p=app_str(p," kWh"); *p=0;
    det_row(6,"Import Total",buf,-1,WHITE);
    p=app_kwh(buf,RS32(0x200003A0)); p=app_str(p," kWh"); *p=0;
    det_row(7,"Export Total",buf,-1,WHITE);
}

PG static void draw_det_batt(int full){
    char buf[40]; char *p; s32 rated=rated_w(); if(!rated) rated=8000;
    s32 raw=RS16(0x20000380);
    /* etapa3 v13: mod Litiu (reg213 RAM 0x200001FA==1) arata
       buton Li-BMS + pagina BMS (15); mod Voltage fara SOC si
       fara buton, ca originalul (poze banc 2026-12-27).
       Temp: Li fara comunicare BMS = -100.0, cu comunicare
       temp reala CCM, Voltage = senzor reg182. */
    int li=(R16(0x200001FA)==1 && R16(0x200002D2)!=0);
    int bms=((PAGESTATE&0x0F)==15);
    if ((PAGESTATE&0x0F)==9){
        det_head(full,"Detalii Generator",ORANGE);
        p=app_int(buf,R16(0x2000037C)); p=app_str(p," W"); *p=0;
        det_row(0,"Putere",buf,frac_of(R16(0x2000037C),rated),ORANGE);
        p=app_x10(buf,R16(0x2000033A)); p=app_str(p," V"); *p=0;
        det_row(1,"Tensiune",buf,frac_of(R16(0x2000033A),2600),ORANGE);
        p=app_x100(buf,R16(0x200002A0)); p=app_str(p," Hz"); *p=0;
        det_row(2,"Frecven" DIA_t_virg DIA_a_breve,buf,-1,WHITE);
        p=app_x100(buf,RS16(0x20000348)); p=app_str(p," A"); *p=0;
        det_row(3,"Curent",buf,frac_of(RS16(0x20000348),5000),CYAN);
        det_row(4,"Semnal",(R16(0x200002E0)&2)?"On":"Off",-1,GREEN);
        det_row(5,"Charge",R16(0x200002D6)?"On":"Off",-1,GREEN);
        return;
    }
    if (bms){
        det_head(full,"Li-BMS",GREEN);
        p=app_x100(buf,R16(0x20000370)); p=app_str(p," V"); *p=0;
        det_row(0,"Tensiune Medie",buf,-1,GREEN);
        p=app_x100(buf,raw); p=app_str(p," A"); *p=0;
        det_row(1,"Curent Total",buf,-1,CYAN);
        if (R16(0x200002D2)) p=app_x10(buf,(s32)R16(0x10003A32)-1000);
        else p=app_str(buf,"-100.0");
        p=app_str(p," C"); *p=0;
        det_row(2,"Temp. Medie",buf,-1,R16(0x200002D2)?GREEN:REDC);
        p=app_int(buf,R16(0x200002D2)?R16(0x20000372):0); *p++='%'; *p=0;
        det_row(3,"SOC Total",buf,-1,GREEN);
        det_row(4,"Comunicare",R16(0x10003A32)?"OK":"LIPSA",-1,
                R16(0x10003A32)?GREEN:REDC);
        return;
    }
    /* etapa3 v16: titlu mutat stanga, buton Li-BMS sus-dreapta
       ca butonul Inapoi, fara suprapunere (poza banc) */
    if (full) draw_tabs(0);
    fill(0,38,479,319,BG);
    box(8,44,120,80,CARD);
    text_c("< " DIA_I_circ "napoi",64,54,WHITE,F20);
    text_c("Detalii Baterie",235,50,GREEN,F24);
    if (li){
        box(356,44,472,80,CARD);
        text_c("Li-BMS",414,54,GREEN,F20);
    }
    if (li){
        p=app_int(buf,R16(0x20000372)); *p++='%'; *p=0;
        det_row(0,"Stare " DIA_I_circ "nc" DIA_a_breve "rcare SOC",buf,
                frac_of(R16(0x20000372),100),GREEN);
    } else det_row(0,"Mod","Voltage",-1,ORANGE);
    p=app_x100(buf,R16(0x20000370)); p=app_str(p," V"); *p=0;
    det_row(1,"Tensiune",buf,frac_of(R16(0x20000370),6000),GREEN);
    {
        /* curent /100 A; exceptie originala /10 pe unele modele */
        s32 a100=raw;
        if (R8(0x2000038C)>=39 && R16(0x20000296)==10) a100=raw*10;
        p=app_x100(buf,a100); p=app_str(p," A"); *p=0;
        det_row(2,"Curent",buf,frac_of(a100,20000),CYAN);
    }
    det_row(3,"Putere",fmt_w(buf,batt_w),frac_of(batt_w,rated),GREEN);
    det_row(4,"Stare",raw>10?"Desc" DIA_a_breve "rcare":(raw<-10?DIA_I_circ "nc" DIA_a_breve "rcare":"Repaus"),
            -1,raw>10?ORANGE:GREEN);
    if (li && R16(0x200002D2)==0){
        p=app_str(buf,"-100.0");
    } else if (R16(0x200002D2)!=0){
        p=app_x10(buf,(s32)R16(0x10003A32)-1000);
    } else if (RS16(0x2000036E)>-1500){
        p=app_x10(buf,RS16(0x2000036E));
    } else p=app_str(buf,"-");
    if (buf[0]!='-'||buf[1]) p=app_str(p," C");
    *p=0;
    det_row(5,"Temperatur" DIA_a_breve,buf,-1,REDC);
    p=app_int(buf,R16(0x200001EA)); p=app_str(p," Ah"); *p=0;
    det_row(6,"Capacitate Setat" DIA_a_breve,buf,-1,WHITE);
    p=app_x10(buf,R16(0x200001AC)); p=app_str(p," / ");
    p=app_x10(p,R16(0x200001AE)); p=app_str(p," kWh"); *p=0;
    det_row(7,"Azi " DIA_I_circ "nc" DIA_a_breve "rcat / Desc" DIA_a_breve "rcat",buf,-1,GRAY);
}


/* --- Etapa3 v2: detalii Consum (pagina 14, doar din Flux).
   Putere/azi/luna/total din aceleasi contoare dovedite in
   Totaluri; tensiune/frecventa iesire ca la detalii Invertor.
   Curent de sarcina separat nu e dovedit in RAM -> omis. --- */
PG static void draw_det_load(int full){
    char buf[40]; char *p; s32 rated=rated_w(); if(!rated) rated=8000;
    det_head(full,"Detalii Consum",CYAN);
    det_row(0,"Putere Consum",fmt_w(buf,load_w),
            frac_of(load_w,rated),CYAN);
    {
        s32 pct=(s32)udiv((u32)(load_w<0?-load_w:load_w)*100,(u32)rated);
        p=app_int(buf,pct); *p++='%'; *p=0;
        det_row(1,"Procent Nominal",buf,frac_of(load_w,rated),CYAN);
    }
    {
        s32 v=R16(0x20000340); if (v<=50) v=0;
        p=app_x10(buf,v); p=app_str(p," V"); *p=0;
        det_row(2,"Tensiune Ie" DIA_s_virg "ire",buf,frac_of(v,2600),ORANGE);
    }
    p=app_x100(buf,R16(0x20000384)); p=app_str(p," Hz"); *p=0;
    det_row(3,"Frecven" DIA_t_virg DIA_a_breve,buf,-1,WHITE);
    p=app_x10(buf,R16(0x200001B6)); p=app_str(p," kWh"); *p=0;
    det_row(4,"Energie Azi",buf,frac_of(R16(0x200001B6),rated/10),GREEN);
    p=app_kwh(buf,(s32)R16(0x20000560)+R16(0x200001B6));
    p=app_str(p," kWh"); *p=0;
    det_row(5,"Energie Lun" DIA_a_breve,buf,-1,WHITE);
    p=app_kwh(buf,RS32(0x200003A4)); p=app_str(p," kWh"); *p=0;
    det_row(6,"Energie Total",buf,-1,WHITE);
    p=app_x10(buf,(s32)udiv(*(volatile u32*)0x200003AC,1000));
    p=app_str(p," kW"); *p=0;
    det_row(7,"Putere Nominal" DIA_a_breve,buf,-1,WHITE);
}

#endif /* PANEL_ONLY */
#ifndef PAGES_ONLY
#include "page_addrs_e3v52.h"
__attribute__((section(".text.panel"), used))
void panel_cb(u8 *full) {
    int page; int full_draw;
    calc_powers();
    {
        volatile short *gh=(volatile short*)0x10004D00;
        volatile u16 *gc=(volatile u16*)0x10004DC0;
        if (++*gc>=900){ int i; *gc=0;
            for (i=0;i<95;i++) gh[i]=gh[i+1];
            gh[95]=(short)R16(0x2000037C); }
    }
    SetDrawMode(2); SetTextMode(2); SetPenSize(1);
    {
        u8 st = PAGESTATE;
        page = st & 0x0F;
        if (page > 15) page = 0;
        /* Etapa3 v7: redesenare completa (fundal pana jos +
           static) la FIECARE apel, pe toate paginile, ca la
           Flux/detalii si ca bara de taburi din etapa2 v4.
           Atingerea in ISR in timpul fazei memdev lasa benzile
           deja copiate cu staticul paginii vechi (fasia galbena
           jos pe Grafice), iar stergerea neconditionata a
           paint-ului consuma invalidarea: cu full doar la
           schimbare, restul ramanea permanent. Cu full mereu,
           niciun rest nu supravietuieste mai mult de un apel,
           in orice directie de comutare. */
        full_draw = 1;
        (void)full; (void)st;
    }
    switch (page) {
    case 1: FN(ADDR_GRAFICE,void,int)(full_draw); break;
    case 2: FN(ADDR_TOTALURI,void,int)(full_draw); break;
    case 3: FN(ADDR_PUTERE,void,int)(full_draw); break;
    case 4: FN(ADDR_FLUX,void,int)(full_draw); break;
    /* 5-8 detalii din Panou, 10-14 aceleasi detalii din Flux
       (revenirea difera: Panou, respectiv Flux), 14 = Consum */
    case 5: case 10: FN(ADDR_DET_INV,void,int)(full_draw); break;
    case 6: case 11: FN(ADDR_DET_SOLAR,void,int)(full_draw); break;
    case 7: case 12: FN(ADDR_DET_GRID,void,int)(full_draw); break;
    case 8: case 13: case 15: case 9: FN(ADDR_DET_BATT,void,int)(full_draw); break;
    case 14: FN(ADDR_DET_LOAD,void,int)(full_draw); break;
    default:
        if (full_draw) draw_static();
        draw_values();
        break;
    }
    PAGESTATE = (u8)((PAGESTATE & 0x0F) | (page << 4));
    /* Bara de taburi la fiecare callback, cu pagina citita proaspat
       (atingerea din ISR in timpul desenarii se vede imediat la
       urmatorul callback, chiar daca paint-ul a fost consumat de
       faza memdev). In benzile memdev desenarea e taiata la banda
       curenta, deci nu strica nimic. Flux (4) -> tabul Panou. */
    {
        int cur = PAGESTATE & 0x0F;
        if (cur > 15) cur = 0;
        draw_tabbar(cur >= 4 ? 0 : cur);
    }
    SetPenSize(1); SetFont(F16); SetColor(WHITE); SetBkColor(BG);
}

#endif /* PAGES_ONLY */
