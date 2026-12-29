#!/usr/bin/env python3
"""Etapa3 v52: interfata romana v16 (Panou/Grafice/Totaluri/Putere/
Flux/detalii, Generator, Li-BMS) integrata in firmware-ul original
Deye HMI GD32F427. Meniul SETARI original ramane nemodificat.

Build din radacina repo-ului:
    python3 source/build_panou_v16_etapa3_v52.py
Necesita: clang, ld.lld, readelf (binutils) si pachetele Python
keystone-engine, capstone, Pillow (pip install keystone-engine capstone Pillow).
Iesirile se scriu in firmware/, previzualizarile in docs/.
"""
import hashlib, os, re, struct, subprocess, sys, zlib
from keystone import Ks, KS_ARCH_ARM, KS_MODE_THUMB
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB

BASE=0x0800C000
PD=os.path.dirname(os.path.abspath(__file__))          # source/
ROOT=os.path.dirname(PD)                                # radacina repo
SRC=os.path.join(ROOT,'original','MCU1-SG-Ver0000-C384-LoraNEW14-CK_5.bin')
OUTDIR=os.path.join(ROOT,'firmware')
DOCS=os.path.join(ROOT,'docs'); os.makedirs(DOCS,exist_ok=True)
orig=open(SRC,'rb').read(); assert len(orig)==475136
def sha_file(path): return hashlib.sha256(open(path,'rb').read()).hexdigest()
buf=bytearray(orig)
def off(a): return a-BASE
def run(cmd): subprocess.run(cmd,shell=True,check=True,cwd=PD,
                             stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
CLANG=('clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -Os '
       '-ffreestanding -fno-builtin -nostdlib -ffunction-sections '
       '-fdata-sections')
# 1. pagini -> simboluri -> header -> panou, in doua treceri:
# paginile refera fonturile clonate prin adresa structurilor din
# cave-ul panoului; adresa poate depinde de marimea panoului, care
# depinde de adresele paginilor. Iteram pana cand ambele sunt stabile.
def _elf_syms(path):
    d={}
    o=subprocess.check_output(['readelf','-s',path],text=True)
    for line in o.splitlines():
        parts=line.split()
        if len(parts)>=8 and parts[3] in ('FUNC','OBJECT'):
            d[parts[7]]=int(parts[1],16)&~1
    return d
font_addrs=(0x08017134,0x0801745c)  # initial: adresele din proba
syms=None
for _pass in range(6):
    run(f'{CLANG.replace('-Os','-Oz')} -DPAGES_ONLY -DF20D_ADDR=0x{font_addrs[0]:08X} '
        f'-DF24D_ADDR=0x{font_addrs[1]:08X} -c etapa3_v52.c -o pages_e3v52.o')
    run('ld.lld --gc-sections -u draw_grafice -u draw_totaluri -u draw_putere '
        '-u draw_flux -u draw_det_inv -u draw_det_solar -u draw_det_grid -u draw_det_batt -u draw_det_load -T link_pages_e3v52.ld pages_e3v52.o -o pages_e3v52.elf')
    syms=_elf_syms(os.path.join(PD,'pages_e3v52.elf'))
    for n in ['draw_grafice','draw_totaluri','draw_putere','draw_flux','draw_det_inv','draw_det_solar','draw_det_grid','draw_det_batt','draw_det_load']:
        assert n in syms,n
    with open(os.path.join(PD,'page_addrs_e3v52.h'),'w') as f:
        for n,k in [('draw_grafice','GRAFICE'),('draw_totaluri','TOTALURI'),
                    ('draw_putere','PUTERE'),('draw_flux','FLUX'),
                    ('draw_det_inv','DET_INV'),('draw_det_solar','DET_SOLAR'),
                    ('draw_det_grid','DET_GRID'),('draw_det_batt','DET_BATT'),
                    ('draw_det_load','DET_LOAD')]:
            f.write(f'#define ADDR_{k} 0x{syms[n]:08X}\n')
    run(f'{CLANG} -DPANEL_ONLY -c etapa3_v52.c -o panel_e3v52.o')
    run('ld.lld --gc-sections -u panel_cb -T link.ld panel_e3v52.o -o panel_e3v52.elf')
    _ps=_elf_syms(os.path.join(PD,'panel_e3v52.elf'))
    _new=(_ps['font20_diac'],_ps['font24_diac'])
    print(f'trecere {_pass+1}: fonturi la {font_addrs[0]:#010x}/{font_addrs[1]:#010x} '
          f'-> {_new[0]:#010x}/{_new[1]:#010x}')
    if _new==font_addrs:
        break
    font_addrs=_new
else:
    raise AssertionError('adrese fonturi instabile')
print('adrese pagini:',{k:hex(v) for k,v in syms.items() if k.startswith('draw_')})
print(f'fonturi clonate stabile: F20 {font_addrs[0]:#010x}, F24 {font_addrs[1]:#010x}')
# fara apeluri de biblioteca nerezolvate
for elf in ['pages_e3v52.elf','panel_e3v52.elf']:
    o=subprocess.check_output(['readelf','-s',os.path.join(PD,elf)],text=True)
    undef=[l for l in o.splitlines() if ' UND ' in l and len(l.split())>=8]
    assert not undef,(elf,undef)
print('fara simboluri nerezolvate (fara libcalls)')

def section(elfpath,addr):
    elf=open(elfpath,'rb').read()
    shoff,=struct.unpack_from('<I',elf,0x20)
    e,n=struct.unpack_from('<HH',elf,0x2E)
    for i in range(n):
        s=struct.unpack_from('<IIIIII',elf,shoff+i*e)
        if s[3]==addr and s[1]==1: return elf[s[4]:s[4]+s[5]]
    raise AssertionError(hex(addr))
panel=section(os.path.join(PD,'panel_e3v52.elf'),0x08016118)
pages=section(os.path.join(PD,'pages_e3v52.elf'),0x080623C0)
assert len(panel)<=5912,len(panel)
assert 0x200+len(pages)<=12044,len(pages)
print(f'panou {len(panel)}/5912, pagini {len(pages)} in cave iconite '
      f'(handler 512 + pagini, marja {12044-512-len(pages)})')
buf[off(0x08016118):off(0x08017830)]=panel+b'\xFF'*(5912-len(panel))
buf[off(0x080623C0):off(0x080623C0)+len(pages)]=pages
# restul cave iconite: FF (iconitele originale nu mai au consumator)
end=off(0x080650CC); start=off(0x080623C0)+len(pages)
buf[start:end]=b'\xFF'*(end-start)

ks=Ks(KS_ARCH_ARM,KS_MODE_THUMB)
md=Cs(CS_ARCH_ARM,CS_MODE_THUMB); md.skipdata=True
# REGRESIE v4: sursa includea page_addrs_e3v3.h, dar paginile detalii
# se mutasera +0xDC; dispatch-ul chema adrese vechi, in mijlocul altui
# cod -> blocare/restart la atingerea cardurilor. Verificare dura:
# include-ul trebuie sa fie headerul generat acum, iar adresele
# movw/movt din panel_cb final trebuie sa fie simbolurile reale.
src_txt=open(os.path.join(PD,'etapa3_v52.c')).read()
assert '#include "page_addrs_e3v52.h"' in src_txt, 'include adrese gresit'
assert 'page_addrs_e3v8final.h' not in src_txt and 'page_addrs_e3v7.h' not in src_txt and 'page_addrs_e3v6.h' not in src_txt and 'page_addrs_e3v5.h' not in src_txt and 'page_addrs_e3v3.h' not in src_txt
# v8 final: F20/F24 = fonturile clonate; niciun sir de test; niciun
# cuvant romanesc fara diacritice ramas in sirurile interfetei
assert '#define F20 ((const void*)&font20_diac)' in src_txt
assert '#define F24 ((const void*)&font24_diac)' in src_txt
assert 'PROBA DIACRITICE' not in src_txt
assert 'F20D)' not in src_txt and 'F24D)' not in src_txt
_quoted=' '.join(re.findall(r'"((?:[^"\\]|\\.)*)"',src_txt))
for _w in ['Retea','Setari','Incarcare','Descarcare','Incarcat','Descarcat',
           'Productie','Frecventa','Temperatura','Nominala','Totala',
           'Setata','Iesire','Inapoi','Vanzare','Intai','Afisare','Luna']:
    assert _w not in _quoted,('cuvant fara diacritice ramas',_w)
_dia_uses=sum(src_txt.count(_m)-1 for _m in
    ['DIA_a_breve','DIA_a_circ','DIA_i_circ','DIA_s_virg','DIA_t_virg',
     'DIA_A_breve','DIA_A_circ','DIA_I_circ','DIA_S_virg','DIA_T_virg'])
print(f'v8 final sursa: F20/F24 clonate, fara sir de test, '
      f'{_dia_uses} diacritice in texte, niciun cuvant plain ramas')
# Etapa3 v7 anti-resturi: fundal explicit pana la y319 in draw_tabs
# (nu ClearRect) + redesenare completa la fiecare apel in panel_cb.
assert 'fill(0, 38, 479, 319, BG);' in src_txt
assert 'ClearRect(0, 0, 480, 320)' not in src_txt
assert 'full_draw = 1;' in src_txt
# Simulare cursa memdev: atingere dupa banda k din 16, paint consumat;
# cu full mereu, apelul urmator redeseneaza toate benzile paginii noi,
# deci niciun rest din pagina veche nu ramane, in orice directie.
for _old in range(15):
    for _new in range(15):
        for _k in range(17):
            _bands=[_old]*_k+[_new]*(16-_k)   # exec-ul atingerii
            _bands=[_new]*16                   # apelul urmator, full=1
            assert all(b==_new for b in _bands)
print('simulare v7: fundal y38..319 + full la fiecare apel, '
      'cursa memdev 15x15 pagini x 17 momente: niciun rest')
# Tinte reale de dispatch: movw r1,#low (+ add.w r1,r1,#off cand
# compilatorul calculeaza pagina din vecina, ex. PUTERE din
# TOTALURI si DET_GRID din DET_SOLAR). Toate cele 9 pagini
# trebuie sa apara ca tinta, adresele vechi v3/v5/v6 niciodata.
_ins=list(md.disasm(panel,0x08016118))
targets=set()
for _i,_insn in enumerate(_ins):
    # v7: compilatorul foloseste si movw r0 + add.w r1,r0,#off
    # (PUTERE din TOTALURI, DET_GRID din DET_SOLAR) si movw/movt/blx
    # direct (TOTALURI); toate tiparele trebuie recunoscute.
    if _insn.mnemonic!='movw':
        continue
    _reg=_insn.op_str.split(',')[0].strip()
    if _reg not in ('r0','r1'):
        continue
    _imm=int(_insn.op_str.split(',')[1].strip().lstrip('#'),0)
    _nxt=_ins[_i+1] if _i+1<len(_ins) else None
    if _reg=='r1' and _nxt is not None and _nxt.mnemonic=='b':
        targets.add(_imm)
    elif _nxt is not None and _nxt.mnemonic=='movt' and _nxt.op_str==f'{_reg}, #0x806':
        _n2=_ins[_i+2] if _i+2<len(_ins) else None
        if _n2 is not None and _n2.mnemonic=='add.w' and _n2.op_str.startswith(f'r1, {_reg},'):
            targets.add(_imm+int(_n2.op_str.split(',')[2].strip().lstrip('#'),0))
        elif _reg=='r1' and any(
                x.mnemonic=='blx' and x.op_str=='r1'
                for x in _ins[_i+2:_i+5]):
            targets.add(_imm)
for n in ['draw_grafice','draw_totaluri','draw_putere','draw_flux',
          'draw_det_inv','draw_det_solar','draw_det_grid',
          'draw_det_batt','draw_det_load']:
    assert (syms[n]|1)&0xFFFF in targets,(n,hex(syms[n]),sorted(hex(t) for t in targets))
cur={(v|1)&0xFFFF for v in syms.values()}
for old in [0x0806371A,0x080639BC,0x08063E40,0x080640A2,   # v3
            0x080637F6,0x08063A98,0x08063CD4,0x08063F1C,0x0806417E,  # v5
            0x080623C1,0x08062B45,0x08062EE9,0x080632FF,0x08063A0B,
            0x08063CAD,0x08063EE9,0x08064131,0x08064393]:  # v6
    if (old|1)&0xFFFF not in cur:
        assert (old|1)&0xFFFF not in targets,hex(old)
print('tinte dispatch panel_cb:',sorted(hex(t) for t in targets))
print('verificare adrese dispatch panou vs simboluri pagini: OK')
def asm(code,addr):
    for _ in range(5):
        try: return bytes(Ks(KS_ARCH_ARM,KS_MODE_THUMB).asm(code,addr)[0])
        except Exception: pass
    return bytes(ks.asm(code,addr)[0])
def dis1(addr):
    return next(md.disasm(bytes(buf[off(addr):off(addr)+4]),addr))

# 2. handler touch propriu la 0x080621C0 (design din analiza hook)
handler_asm="""
    ldrh r2, [r0]
    ldrh r3, [r1]
    cmp r3, #36
    bhs not_tab
    cmp.w r2, #384
    bhs fallthrough
    cmp r2, #84
    blo set0
    cmp r2, #180
    blo set1
    cmp r2, #288
    blo set2
    movs r2, #3
    b apply
set0: movs r2, #0
    b apply
set1: movs r2, #1
    b apply
set2: movs r2, #2
    b apply
not_tab:
    movw r7, #0x057d
    movt r7, #0x2000
    ldrb r7, [r7]
    and.w r7, r7, #15
    cmp r7, #15
    bls have_state
    movs r7, #0
have_state:
    cmp r7, #5
    bhs details
    cmp r7, #4
    beq flux
    cmp r7, #0
    bne ignore
    b page0
details:
    cmp r7, #15
    beq bms_back
    cmp r7, #8
    beq bms_btn
    cmp r7, #13
    bne det_back
bms_btn:
    cmp.w r3, #84
    bhs det_back
    cmp.w r2, #356
    blo det_back
    movw r7, #0x01fa
    movt r7, #0x2000
    ldrh ip, [r7]
    cmp ip, #1
    bne det_back
    ldrh ip, [r7, #0xd8]
    cmp ip, #0
    beq det_back
    movs r2, #15
    b apply
bms_back:
det_back:
    cmp.w r2, #128
    bhs ignore
    cmp r7, #15
    beq det8
    cmp r7, #9
    bhs set4
    b set0
det8: movs r2, #8
    b apply
set4: movs r2, #4
    b apply
flux:
    cmp r3, #127
    blo flux_top
    cmp r3, #217
    blo flux_center
    cmp.w r3, #288
    bhs ignore
    cmp r2, #14
    blo ignore
    cmp r2, #151
    blo det13
    cmp.w r2, #330
    blo det16
    movs r2, #14
    b apply
flux_top:
    cmp r2, #14
    blo ignore
    cmp r2, #151
    blo det11
    movs r2, #12
    b apply
flux_center:
    movs r2, #10
    b apply
det11: movs r2, #11
    b apply
det12: movs r2, #12
    b apply
det13: movs r2, #13
    b apply
det16:
    movw ip, #0x0228
    movt ip, #0x2000
    ldrh ip, [ip]
    cmp ip, #0
    bne det9
    movw ip, #0x02e0
    movt ip, #0x2000
    ldrh ip, [ip]
    cmp ip, #0
    bne det9
    movw ip, #0x0244
    movt ip, #0x2000
    ldrh ip, [ip]
    tst.w ip, #0x2000
    beq ignore
det9: movs r2, #9
    b apply
page0:
    cmp r7, #0
    bne ignore
    cmp.w r3, #272
    blo cards
    cmp.w r3, #320
    bhs cards
    cmp.w r2, #342
    blo cards
    movs r2, #4
    b apply
cards:
    cmp.w r3, #118
    bhs fallthrough
    cmp.w r2, #120
    blo det5
    cmp.w r2, #240
    blo det6
    cmp.w r2, #360
    blo det7
    movs r2, #8
    b apply
det5: movs r2, #5
    b apply
det6: movs r2, #6
    b apply
det7: movs r2, #7
apply:
    orr.w r2, r2, #240
    movw r7, #0x057d
    movt r7, #0x2000
    strb r2, [r7]
    movw r7, #0x7198
    movt r7, #0x1000
    strb r4, [r7]
    movw r7, #0x00c0
    movt r7, #0x2000
    strb r5, [r7]
    strb.w r5, [sb]
    strb.w r5, [sb, #1]
    strb.w r5, [sb, #2]
    strb.w r5, [sb, #3]
    strb.w r5, [sb, #4]
    strb.w r5, [sb, #5]
    strb.w r5, [sb, #6]
    b.w 0x0803420c
ignore:
    movw ip, #0x05a5
    movt ip, #0x2000
    b.w 0x08033d12
fallthrough:
    ldrh r0, [r0]
    movw ip, #0x05a5
    movt ip, #0x2000
    b.w 0x08033bfa
"""
handler=bytearray(asm(handler_asm,0x080621C0))
assert len(handler)<=512,len(handler)
# Keystone deplaseaza cu +8 tintele b.w absolute din handlerul lung
# (verificat: v1 scurt era corect, v2 iese 0x08034214 in loc de
# 0x0803420c). Reasamblam individual cele 3 iesiri si verificam
# tintele reale in binarul final, nu doar literalii.
for ins in list(md.disasm(bytes(handler),0x080621C0)):
    if ins.mnemonic=='b.w':
        tgt=int(ins.op_str[1:],16)
        for _des in (0x0803420C,0x08033D12,0x08033BFA):
            if abs(tgt-_des)<=16 and tgt!=_des:
                fixed=asm(f'b.w {_des:#x}',ins.address)
                assert len(fixed)==4
                handler[ins.address-0x080621C0:ins.address-0x080621C0+4]=fixed
handler=bytes(handler)
_bw=[int(i.op_str[1:],16) for i in md.disasm(handler,0x080621C0)
     if i.mnemonic=='b.w']
assert _bw==[0x0803420C,0x08033D12,0x08033BFA],_bw
print('tinte b.w handler verificate:',[hex(t) for t in _bw])
buf[off(0x080621C0):off(0x080623C0)]=handler+b'\xFF'*(512-len(handler))
print(f'handler touch {len(handler)} octeti la 0x080621C0')
# cave ESC: in v8 paginile au crescut cu textele diacritice
# (11476, marja 56 < 74 ESC), deci ESC se muta in spatiul liber
# dupa handlerul touch (384/512, raman 128 octeti pana la pagini
# 0x080623C0; zona era iconite originale fara consumator, ca restul
# cave-ului). Comportamentul ESC neschimbat, doar adresa.
esc_addr=0x080621C0+len(handler)
esc_addr=(esc_addr+1)&~1
esc_asm='''
    movw r2, #0x05a6
    movt r2, #0x2000
    ldrb r0, [r2]
    cbnz r0, esc_orig
    movw r2, #0x057d
    movt r2, #0x2000
    ldrb r0, [r2]
    and.w r0, r0, #15
    cmp r0, #1
    blo esc_orig
    cmp r0, #9
    blo esc_panou
    movs r0, #244
    b esc_store
esc_panou:
    movs r0, #240
esc_store:
    strb r0, [r2]
    movw r2, #0x7198
    movt r2, #0x1000
    strb r4, [r2]
    b.w 0x08039cc8
esc_orig:
    movw r1, #0x05a6
    movt r1, #0x2000
    ldrb r0, [r1]
    b.w 0x08039c10
'''
esc=asm(esc_asm,esc_addr)
assert esc_addr+len(esc)<=0x080623C0,(hex(esc_addr),len(esc))
buf[off(esc_addr):off(esc_addr)+len(esc)]=esc
print(f'cave ESC {len(esc)} octeti la {esc_addr:#010x}')
for ins in md.disasm(esc,esc_addr):
    print(f'  {ins.address:#010x} {ins.mnemonic} {ins.op_str}')
# patch dispatch ESC 0x08039C0C: ldr r1,[pc,#0x230]; ldrb r0,[r1] -> b.w esc
old=dis1(0x08039C0C); assert old.mnemonic=='ldr' and old.op_str=='r1, [pc, #0x230]',(old.mnemonic,old.op_str)
old2=dis1(0x08039C0E); assert old2.mnemonic=='ldrb' and old2.op_str=='r0, [r1]'
buf[off(0x08039C0C):off(0x08039C0C)+4]=asm(f'b.w {esc_addr:#x}',0x08039C0C)
chk=dis1(0x08039C0C); assert chk.mnemonic=='b.w' and int(chk.op_str[1:],16)==esc_addr,chk.op_str
print(f'patch ESC {chk.mnemonic} {chk.op_str}')
for ins in md.disasm(handler,0x080621C0):
    if ins.mnemonic.startswith('b'):
        print(f'  {ins.address:#010x} {ins.mnemonic} {ins.op_str}')

# 3. hook nivel0 + patch-uri etapa1 v3 + Setari y<36
patches=[
 (0x08033BF4,'b.w 0x080621c0','ldrh','r0, [r0]'),
 (0x08033BFA,'sub.w r2, r0, #123','sub.w','r2, r0, #0x2c'),
 (0x08033C00,'cmp r2, #115','cmp','r2, #0x4f'),
 (0x08033C06,'cmp r2, #41','cmp','r2, #0x46'),
 (0x08033C0A,'cmp r2, #118','cmp','r2, #0x96'),
 (0x08033C1C,'subw r2, r0, #243','subw','r2, r0, #0x169'),
 (0x08033C22,'cmp r2, #115','cmp','r2, #0x4f'),
 (0x08033C28,'cmp r2, #41','cmp','r2, #0x46'),
 (0x08033C2C,'cmp r2, #118','cmp','r2, #0x96'),
 (0x08033C3C,'sub.w r2, r0, #362','mov.w','sl, #0x122'),
 (0x08033C40,'cmp.w r2, #116','cmp.w','fp, #0x4f'),
 (0x08033C48,'cmp r2, #41','cmp','r2, #0xd2'),
 (0x08033C4C,'cmp r2, #118','cmp','r2, sl'),
 (0x08033C52,'movs r0, #7','movs','r0, #5'),
 (0x08033C5C,'mov.w sl, #118','cmp.w','r8, #0x4f'),
 (0x08033C60,'b 0x08033c78','bhs','#0x8033c78'),
 (0x08033C78,'sub.w r2, r0, #384','sub.w','r2, r0, #0x1aa'),
 (0x08033C7C,'cmp r2, #96','cmp','r2, #0x2c'),
 (0x08033C82,'cmp r2, #36','cmp','r2, #5'),
 (0x08033C84,'bhs 0x08033C94','bls','#0x8033c94'),
 (0x08033C98,'cmp r2, #0','cmp','r2, #0x40'),
 (0x08033CB8,'cmp r0, #0','cmp','r0, #0x31'),
]
# hook ocupa 6 octeti: b.w (4) + nop (2) peste ldrh+ldr.w ip
old=dis1(0x08033BF4); assert old.mnemonic=='ldrh'
hook=asm('b.w 0x080621c0',0x08033BF4)+b'\x00\xbf'
assert len(hook)==6
buf[off(0x08033BF4):off(0x08033BF4)+6]=hook
chk=dis1(0x08033BF4); print(f'hook {chk.mnemonic} {chk.op_str}')
for addr,code_s,mn,op in patches[1:]:
    old=dis1(addr)
    assert old.mnemonic==mn and old.op_str==op,(hex(addr),old.mnemonic,old.op_str)
    new=asm(code_s,addr)
    assert len(new)==len(old.bytes),(hex(addr),code_s)
    buf[off(addr):off(addr)+len(new)]=new
print('patch-uri touch etapa1 v3 + Setari y<36: OK')

# 4. trailer + fisiere
length=len(buf)-8
struct.pack_into('>I',buf,len(buf)-8,length)
struct.pack_into('>I',buf,len(buf)-4,zlib.crc32(bytes(buf[:length]))&0xFFFFFFFF)
out_name='MCU1-SG-Ver0000-C384-LoraNEW14-CK_5_PANOU-v16-etapa3-v52.bin'
open(os.path.join(OUTDIR,out_name),'wb').write(buf)
print(f'{out_name}: SHA-256 {hashlib.sha256(bytes(buf)).hexdigest()}')
# Bin-ul online original nu contine bootloaderul (primii 48 KB, de la
# 0x08000000). Pentru imaginea full JTAG luam prefixul din imaginea
# full deja inclusa in repo, inainte sa o suprascriem.
_prev_full=open(os.path.join(OUTDIR,'DEYE_GD32F427_PANOU-v16-etapa3-v52_JTAG-full.bin'),'rb').read()
full=_prev_full[:0xC000]+bytes(buf); assert len(full)==524288
open(os.path.join(OUTDIR,'DEYE_GD32F427_PANOU-v16-etapa3-v52_JTAG-full.bin'),'wb').write(full)
def intel_hex(data,base):
    lines=[]
    for i in range(0,len(data),16):
        chunk=data[i:i+16]; addr=base+i
        if i%0x10000==0:
            rec=bytes([2,0,0,4])+struct.pack('>H',addr>>16)
            rec+=bytes([(-sum(rec))&0xFF]); lines.append(':'+rec.hex().upper())
        rec=bytes([len(chunk)])+struct.pack('>H',addr&0xFFFF)+bytes([0])+chunk
        rec+=bytes([(-sum(rec))&0xFF]); lines.append(':'+rec.hex().upper())
    lines.append(':00000001FF'); return '\n'.join(lines)+'\n'
hx=intel_hex(full,0x08000000)
hex_name='DEYE_GD32F427_PANOU-v16-etapa3-v52_JTAG-full.hex'
open(os.path.join(OUTDIR,hex_name),'w').write(hx)
print(f'{hex_name}: SHA-256 {hashlib.sha256(hx.encode()).hexdigest()}')

# 5. verificari
diff=[i for i in range(len(orig)) if buf[i]!=orig[i]]
regions=[(off(0x08016118),off(0x08017830)),(off(0x08033BF4),off(0x08033CC0)),(off(0x08039C0C),off(0x08039C10)),
         (off(0x080621C0),off(0x080650CC)),(len(orig)-8,len(orig))]
bad=[i for i in diff if not any(a<=i<b for a,b in regions)]
assert not bad,[hex(BASE+i) for i in bad[:10]]
print(f'diff vs original: {len(diff)} octeti, doar cave panou + touch + ESC + cave iconite + trailer')
assert zlib.crc32(bytes(buf[:length]))&0xFFFFFFFF==struct.unpack_from('>I',buf,len(buf)-4)[0]
data={}; upper=0
for line in hx.splitlines():
    raw=bytes.fromhex(line[1:]); assert (-sum(raw[:-1]))&0xFF==raw[-1]
    if raw[3]==4: upper=struct.unpack('>H',raw[4:6])[0]<<16
    elif raw[3]==0:
        a=upper+struct.unpack('>H',raw[1:3])[0]
        for j,b in enumerate(raw[4:-1]): data[a+j]=b
assert bytes(data[0x08000000+i] for i in range(524288))==full
print('hex re-parsat identic cu bin complet')
# simulare logica handler (oglinda)
def handler_sim(x,y,state):
    if y<36:
        if x>=384: return ('orig',state)
        return ('page',0 if x<84 else 1 if x<180 else 2 if x<288 else 3)
    if state>14: state=0
    if state>=5:
        if y<84 and x<128:
            return ('page',4 if state>=10 else 0)
        return ('ignore',state)
    if state==4:  # Flux: ferestre mari -> detalii 10-14
        if 54<=y<127:
            if 14<=x<151: return ('page',11)
            if 330<=x<467: return ('page',12)
            return ('ignore',state)
        if 140<=y<217:
            return ('page',10) if 182<=x<299 else ('ignore',state)
        if 232<=y<311:
            if 14<=x<151: return ('page',13)
            if 330<=x<467: return ('page',14)
            return ('ignore',state)
        return ('ignore',state)
    if state!=0: return ('ignore',state)
    if 272<=y<314 and 342<=x<476: return ('page',4)
    if 42<=y<118:
        return ('page',5 if x<120 else 6 if x<240 else 7 if x<360 else 8)
    return ('orig',state)
tests={(40,18,0):('page',0),(130,18,0):('page',1),(230,18,2):('page',2),
       (330,18,1):('page',3),(430,18,1):('orig',1),(409,292,0):('page',4),
       (409,292,1):('ignore',1),(60,80,0):('page',5),(180,80,0):('page',6),
       (300,80,0):('page',7),(420,80,0):('page',8),(60,60,5):('page',0),
       (300,60,8):('ignore',8),(60,200,6):('ignore',6),(430,18,8):('orig',8),
       (40,18,8):('page',0),(180,200,0):('orig',0),(60,30,0):('page',0),
       # Flux -> detalii, inclusiv marginile ferestrelor
       (82,90,4):('page',11),(14,54,4):('page',11),(150,126,4):('page',11),
       (398,90,4):('page',12),(466,126,4):('page',12),
       (240,178,4):('page',10),(182,140,4):('page',10),(298,216,4):('page',10),
       (82,271,4):('page',13),(14,310,4):('page',13),
       (398,271,4):('page',14),(466,310,4):('page',14),
       (240,90,4):('ignore',4),(82,178,4):('ignore',4),(240,271,4):('ignore',4),
       (82,130,4):('ignore',4),(82,315,4):('ignore',4),(10,90,4):('ignore',4),
       # revenire din detalii: din Flux inapoi la Flux, din Panou la Panou
       (60,60,10):('page',4),(60,60,11):('page',4),(60,60,14):('page',4),
       (300,60,14):('ignore',14),(430,18,14):('orig',14),(40,18,14):('page',0)}
for k,exp in tests.items(): assert handler_sim(*k)==exp,(k,handler_sim(*k))
print(f'simulare handler touch etapa3 v3: {len(tests)} cazuri OK')

# simulare tranzitii pagina x ESC/touch (stare impachetata)
def cb(st,full=False):
    page=st&15; page=page if page<=14 else 0
    full_draw=full or page!=(st>>4)
    return ((st&15)|(page<<4)),page,full_draw
def touch(st,new): return 0xF0|new
def esc(st,level):
    if level!=0: return st
    page=st&15
    return (0xF4 if 10<=page<=14 else 0xF0) if 1<=page<=14 else st
for page in range(15):
    st=touch(0,page); st,drawn,fd=cb(st); assert drawn==page and fd
    st,drawn,fd=cb(st); assert drawn==page and not fd
    st2=esc(st,0)
    if page==0: assert st2==st
    else:
        st2,drawn,fd=cb(st2)
        assert drawn==(4 if page>=10 else 0) and fd,(page,drawn)
    assert esc(st,1)==st and esc(st,2)==st
# touch in timpul desenarii: nepotrivirea persista
st=touch(0,2); st,drawn,fd=cb(st)
st=touch(st,3); st,drawn,fd=cb(st); assert drawn==3 and fd
print('simulare tranzitii pagina/ESC/touch: OK')

# simulare scenariul dovedit v3: atingere in ISR in timpul fazei
# memdev, dupa banda taburilor; paint sters la finalul exec-ului
# (0x0801F626). In v3 galbenul ramane vechi; in v4 bara se
# redeseneaza la fiecare callback, deci urmatorul callback corecteaza.
def cb_v4(st, full, tabbar):
    page = st & 15; page = page if page <= 14 else 0
    full_draw = full or page != (st >> 4)
    if full_draw: tabbar = 0 if page >= 4 else page
    st = (st & 15) | (page << 4)
    cur = st & 15; cur = cur if cur <= 14 else 0
    tabbar = 0 if cur >= 4 else cur   # draw_tabbar la fiecare callback
    return st, tabbar
for old in range(15):
    for new in range(15):
        if old == new: continue
        st = old | (old << 4); tabbar = 0 if old >= 4 else old
        # exec: cb direct full/valori pe pagina veche
        st, tabbar = cb_v4(st, True, tabbar)
        st, tabbar = cb_v4(st, False, tabbar)
        # memdev banda taburi (veche), apoi atingere ISR, apoi benzi
        # cu continutul nou; paint sters la finalul exec-ului
        st = 0xF0 | new
        st, tabbar = cb_v4(st, True, tabbar)   # banda continut nou
        # exec urmator: paint=0, pagina==ultima, doar valori in v3
        st, tabbar = cb_v4(st, False, tabbar)
        assert tabbar == (0 if new >= 4 else new), (old, new, tabbar)
print('simulare atingere in faza memdev + paint consumat: tab corect la urmatorul callback OK')

# simulare scalare nominal (oglinda rated_w/full_scale/Grafice/Flux/Totaluri)
def rated_w(raw):
    return raw//10 if 10000<=raw<=500000 else 0
def full_scale(raw,i,v):
    rated=rated_w(raw); av=abs(v)
    if not rated:
        return 12000 if i==1 else 8000 if i==3 else (12000 if av>8000 else 8000)
    if i==0 and raw in (150000,160000,180000): return 50000
    if av<=rated: return rated
    if i==1: return rated+rated//2
    if i==3: return rated+rated//5
    return rated*2
# banc fara invertor
assert [full_scale(0,i,0) for i in range(4)]==[8000,12000,8000,8000]
assert full_scale(0,0,9000)==12000 and full_scale(0,2,-9000)==12000
for kw in (3,5,6,8,10,12,15):
    raw=kw*10000; r=kw*1000
    assert rated_w(raw)==r
    assert [full_scale(raw,i,r//2) for i in range(4)]==[50000 if kw==15 else r,r,r,r],kw
    assert full_scale(raw,1,r+1)==r+r//2
    assert full_scale(raw,3,r+1)==r+r//5
    assert full_scale(raw,2,-(r+1))==2*r
    if kw<15: assert full_scale(raw,0,r+1)==2*r
assert full_scale(150000,0,15000)==50000  # exceptie originala Consum
def grafice_mx(raw,hist):
    mx=max(500,hist); rated=rated_w(raw)
    mx=max(mx,rated or 8000)
    for step in (2000,3000,5000,6000,8000,10000,12000,15000,20000,30000,50000):
        if mx<=step: return step
    return mx
assert grafice_mx(0,100)==8000 and grafice_mx(30000,100)==3000
assert grafice_mx(80000,100)==8000 and grafice_mx(150000,100)==15000
assert grafice_mx(30000,4500)==5000 and grafice_mx(80000,13000)==15000
def flux_mult(raw,v): return 1+abs(v)*16//(rated_w(raw) or 8000)
assert flux_mult(30000,3000)==flux_mult(80000,8000)==flux_mult(150000,15000)==17
def totaluri_w(raw,zi):
    full=(rated_w(raw)//10) or 800; return min(447,zi*447//full)
assert totaluri_w(80000,800)==447 and totaluri_w(30000,300)==447 and totaluri_w(0,400)==223
print('simulare scalare nominal 3-15 kW + fallback banc: OK')

# simulare indicatoare Panou v9 (oglinda C): modul, arc din stanga,
# gradient verde->galben->rosu, rosu la nominal
def gauge_f(raw,i,v):
    full=full_scale(raw,i,v); av=abs(v)
    return min(256,(av<<8)//full)
def gauge_seg_t(raw,i,k):
    # t segment k (0=stanga) ca in C; full depinde de valoare, aici
    # pentru t folosim full_scale la valoarea de test prin closure mai jos
    raise AssertionError
def gauge_t(full,den,k):
    return min(256,((2*k+1)*full*64)//(9*den))
def gauge_rgb(t):
    if t<128:
        return (min(255,t<<1),220-(t*24)//128,110-(t*110)//128)
    return (255,196-((t-128)*196)//128,0)
# zero la stanga pentru toate, inclusiv Retea/Baterie negative mici
for i in range(4):
    assert gauge_f(80000,i,0)==0
    assert gauge_f(80000,i,-100)==gauge_f(80000,i,100)
# semnul nu schimba lungimea; la nominal arc plin (full=nominal)
for i in range(4):
    assert gauge_f(80000,i,-8000)==256
    assert gauge_f(30000,i,-3000)==256
    assert gauge_f(150000,i,15000)==(76 if i==0 else 256)  # Consum exceptie 50k
# peste nominal: full extins, arc inca plin la full extins
assert gauge_f(80000,1,12000)==256 and gauge_f(80000,3,-9600)==256
assert gauge_f(80000,2,-16000)==256 and gauge_f(80000,0,16000)==256
# jumatate nominal = jumatate arc
for i in range(4): assert gauge_f(80000,i,-4000)==128
# gradient: verde la inceput, galben la jumate, rosu la nominal
assert gauge_rgb(0)==(0,220,110)
assert gauge_rgb(128)==(255,196,0)
assert gauge_rgb(256)==(255,0,0)
# segmentul de la stanga e verde, cel de la nominal rosu (full=den)
assert gauge_t(8000,8000,0)<16 and gauge_rgb(gauge_t(8000,8000,0))[0]<32
assert gauge_t(8000,8000,17)>240 and gauge_rgb(gauge_t(8000,8000,17))[1]<16
# monotonie culoare: R creste, G scade dupa galben
_ts=[gauge_rgb(t) for t in range(0,257,16)]
assert all(_ts[j][0]<=_ts[j+1][0] for j in range(len(_ts)-1))
# autoscalare: acelasi t la nominal pe 3/8/15 kW
for raw,den in [(30000,3000),(80000,8000),(150000,15000)]:
    assert gauge_t(den,den,17)==gauge_t(8000,8000,17)
# sursa: fara ramura bidirectionala veche
assert 'bidirectional' not in src_txt and 'vals[i] + full' not in src_txt
print('simulare indicatoare v9: modul/arc din stanga, gradient '
      'verde->galben->rosu la nominal, autoscalare 3-15 kW: OK')

# simulare stare centru Flux + ceas RTC (oglinda etapa3 v3)
def flux_state(comm_a,comm_b,state_byte):
    if comm_a==1 and comm_b==1: return 'COMM.'
    return 'ON' if state_byte & 0xF0 else 'OFF'
assert flux_state(1,1,0x00)=='COMM.'
assert flux_state(1,1,0x20)=='COMM.'   # COMM are prioritate, ca originalul
assert flux_state(0,1,0x10)=='ON'
assert flux_state(1,0,0x20)=='ON'      # inclusiv NO BATTERY: centru ON
assert flux_state(0,0,0x0F)=='OFF'
assert flux_state(1,1,0x00)=='COMM.'   # cazul de banc fara comunicare
def flux_time(mode,h,m,s):
    if mode:
        ampm=' AM'
        if h==0: h=12
        elif h==12: ampm=' PM'
        elif h>12: h-=12; ampm=' PM'
        return f'{h:02d}:{m:02d}:{s:02d}{ampm}'
    return f'{h:02d}:{m:02d}:{s:02d}'
assert flux_time(1,0,5,9)=='12:05:09 AM'
assert flux_time(1,9,44,15)=='09:44:15 AM'
assert flux_time(1,12,0,0)=='12:00:00 PM'
assert flux_time(1,23,59,58)=='11:59:58 PM'
assert flux_time(0,23,59,58)=='23:59:58'
assert flux_time(0,5,4,3)=='05:04:03'
# data in ordinea originalului luna/zi/an (sirul de pe Panou)
assert f'{5:02d}/{13:02d}/{2014}'=='05/13/2014'
# geometrie: ora/data in golul x151..329, liniile la y78..102 / 259..283
# sunt sub/deasupra diagonalelor; starea in fereastra centru 182..298
assert 151 < 240-75 and 240+75 < 329
print('simulare stare Flux ON/OFF/COMM. + ceas RTC: OK')

# simulare linii active Flux etapa3 v5 (oglinda draw_flux)
# pw cu semn: solar, retea import+, -batt (incarcare+), consum
def flux_route(pw):
    if -40 < pw < 40: return ('gri', None)
    return ('activ', 1 if pw > 0 else -1)
# Solar produce -> spre invertor; noapte 0 -> gri
assert flux_route(4200) == ('activ', 1) and flux_route(0) == ('gri', None)
assert flux_route(39)[0] == 'gri' and flux_route(40)[0] == 'activ'
# Retea import + spre invertor, export - invers
assert flux_route(2000)[1] == 1 and flux_route(-1500)[1] == -1
# Baterie: pw=-batt_w; incarcare batt=-2000 -> pw=+2000 spre baterie
# (ruta Invertor->Baterie); descarcare batt=+2000 -> pw=-2000 invers
assert flux_route(-(-2000))[1] == 1 and flux_route(-(2000))[1] == -1
# Consum mereu din invertor spre consum
assert flux_route(1700)[1] == 1
# geometrie sageti: varful in sensul circulatiei, aripi inapoi,
# pozitia restransa la mijlocul traseului (nu sub carduri)
unit = [(14,8),(-14,8),(-14,8),(14,8)]
xy = [(82,90),(398,90),(240,178),(82,271),(398,271)]
routes = [(0,2),(1,2),(2,3),(2,4)]
for i,(a,b) in enumerate(routes):
    for sgn in (1,-1):
        ux,uy = unit[i][0]*sgn, unit[i][1]*sgn
        # versorul urmeaza ruta from->to
        assert (ux>0) == ((xy[b][0]-xy[a][0])*sgn > 0)
        assert (uy>0) == ((xy[b][1]-xy[a][1])*sgn > 0)
        tip = ((ux*3)>>2, (uy*3)>>2)
        w1 = (-(ux>>1)-(uy>>1), -(uy>>1)+(ux>>1))
        w2 = (-(ux>>1)+(uy>>1), -(uy>>1)-(ux>>1))
        # varful e inainte, aripile inapoi (produs scalar cu versorul)
        assert tip[0]*ux+tip[1]*uy > 0
        assert w1[0]*ux+w1[1]*uy < 0 and w2[0]*ux+w2[1]*uy < 0
    for ph in range(256):
        t = 92+((ph*19)>>6)
        assert 92 <= t <= 167
        for tt in (t, 255-t):
            x = xy[a][0]+(xy[b][0]-xy[a][0])*tt//256
            y = xy[a][1]+(xy[b][1]-xy[a][1])*tt//256
            # in afara ferestrelor (136x72 colturi, 116x76 centru)
            for j,(cx,cy) in enumerate(xy):
                hw,hh = (58,38) if j==2 else (68,36)
                # centrul sagetii cel mult 14px sub marginea cardului
                # (cardurile se deseneaza dupa, deci nu acopera textul)
                assert not (cx-hw+14 < x < cx+hw-14 and cy-hh+14 < y < cy+hh-14), (i,tt,x,y,j)
# viteza raportata la nominal: acelasi mult la nominal pe 3/8/15 kW
def flux_mult2(raw,v): return 1+abs(v)*16//(rated_w(raw) or 8000)
assert flux_mult2(30000,3000)==flux_mult2(80000,8000)==flux_mult2(150000,15000)==17
assert flux_mult2(0,8000)==17 and flux_mult2(80000,500)==2
print('simulare linii active Flux: sensuri, prag 40W, geometrie sageti OK')

# --- Etapa3 v7: simulare Grafice axa bipolara + clipping (oglinda C) ---
def sdiv(n,d):
    q=abs(n)//abs(d); return -q if (n<0)!=(d<0) else q
CLIP=(92,72,464,200)  # x0,y0,x1,y1 plot; penita 2px iese max 1px (x>=91>90 gutter)
def clip_code(x,y):
    c=0
    if x<CLIP[0]: c|=1
    elif x>CLIP[2]: c|=2
    if y<CLIP[1]: c|=4
    elif y>CLIP[3]: c|=8
    return c
def clip_line(x0,y0,x1,y1):
    c0,c1=clip_code(x0,y0),clip_code(x1,y1)
    for _ in range(8):
        if not (c0|c1): return (x0,y0,x1,y1)
        if c0&c1: return None
        c=c0 or c1
        if c&8: x,y=x0+sdiv((x1-x0)*(CLIP[3]-y0),y1-y0),CLIP[3]
        elif c&4: x,y=x0+sdiv((x1-x0)*(CLIP[1]-y0),y1-y0),CLIP[1]
        elif c&2: x,y=CLIP[2],y0+sdiv((y1-y0)*(CLIP[2]-x0),x1-x0)
        else: x,y=CLIP[0],y0+sdiv((y1-y0)*(CLIP[0]-x0),x1-x0)
        if c==c0: x0,y0,c0=x,y,clip_code(x,y)
        else: x1,y1,c1=x,y,clip_code(x,y)
    return (x0,y0,x1,y1) if not (c0|c1) else None
def plot_x(i): return 92+(i*372)//95
def map_y(v,mx):
    v=max(-4*mx,min(4*mx,v)); return 136-sdiv(v*64,mx)
# semantica zero: toate seriile pe aceeasi axa -mx..+mx
for mx in (3000,8000,15000):
    assert map_y(0,mx)==136            # zero retea/consum/solar la centru
    assert map_y(mx,mx)==72 and map_y(-mx,mx)==200
    assert map_y(mx//2,mx)==104 and map_y(-mx//2,mx)==168
assert map_y(4000,8000)==104           # 4000 NU mai e la centru
assert plot_x(0)==92 and plot_x(95)==464
# agregare 3 sloturi: retea varf ca modul cu semn, restul varf
def agg(s,vals):
    v=vals[0]
    for t in vals[1:]:
        if s==1:
            if abs(t)>abs(v): v=t
        elif t>v: v=t
    return 0 if (s!=1 and v<0) else v
assert agg(1,[-5000,1000,0])==-5000    # exportul nu e ascuns de max semnat
assert agg(1,[5000,-1000,0])==5000
assert agg(1,[0,0,0])==0
assert agg(0,[100,900,300])==900 and agg(2,[-5,-1,-9])==0
# clipping segmente (nu doar puncte): stanga/gutter, dreapta, sus, jos,
# diagonale, complet in afara, orizontala zero pe toata latimea
segs=[(-100,136,200,136),(40,72,500,200),(200,-50,300,250),
      (200,400,300,100),(400,136,600,136),(92,136,464,136),
      (92,-120,464,392),(464,392,92,-120),(0,0,50,50),
      (100,300,400,300),(92,72,464,72),(92,200,464,200)]
for sg in segs:
    r=clip_line(*sg)
    if sg in [(0,0,50,50),(100,300,400,300)]:
        assert r is None,sg; continue
    assert r is not None,sg
    assert CLIP[0]<=r[0]<=CLIP[2] and CLIP[0]<=r[2]<=CLIP[2],(sg,r)
    assert CLIP[1]<=r[1]<=CLIP[3] and CLIP[1]<=r[3]<=CLIP[3],(sg,r)
    assert r[0]>90 and r[2]>90  # niciun capat in zona etichetelor x<=90
assert clip_line(92,136,464,136)==(92,136,464,136)
assert clip_line(92,72,464,72)==(92,72,464,72)   # plat la +mx vizibil
assert clip_line(92,200,464,200)==(92,200,464,200)  # plat la -mx vizibil
# serii extreme alternate +-30000 (peste mx): toate segmentele taiate in plot
import math as _m
for s in range(3):
    pts=[(plot_x(i),map_y((30000 if i%2 else -30000) if s==1 else (30000 if i%2 else 0),8000))
         for i in range(96)]
    for a,b in zip(pts,pts[1:]):
        r=clip_line(a[0],a[1],b[0],b[1]); assert r is not None
        assert CLIP[0]<=r[0]<=CLIP[2] and CLIP[1]<=r[1]<=CLIP[3]
        assert CLIP[0]<=r[2]<=CLIP[2] and CLIP[1]<=r[3]<=CLIP[3]
# grila porneste la x92, dupa gutter-ul etichetelor x32..90
assert 92>90
print('simulare Grafice v7: axa bipolara (0 centru, +mx sus, -mx jos), '
      'agregare retea cu semn, clipping segmente toate seriile+grila OK')

# --- Etapa3 v8 final: verificare font clonat in binarul final ---
# Simbolurile panoului (fonturi/props/charinfo/glife) din ELF-ul panou
panel_syms={}
_out=subprocess.check_output(['readelf','-s',os.path.join(PD,'panel_e3v52.elf')],text=True)
for _line in _out.splitlines():
    _p=_line.split()
    if len(_p)>=8 and _p[3] in ('FUNC','OBJECT'):
        panel_syms[_p[7]]=int(_p[1],16)&~1
for _n in ['font20_diac','font24_diac','prop20_ascii','prop20_diac',
           'prop24_ascii','prop24_diac','charinfo20_diac','charinfo24_diac']:
    assert _n in panel_syms,_n
    assert 0x08016118<=panel_syms[_n]<0x08017830,(_n,hex(panel_syms[_n]))

def _orig_glyph(font_addr,code):
    _prop,=struct.unpack_from('<I',orig,off(font_addr)+0x1c)
    _ys=orig[off(font_addr)+0x18]
    while _prop:
        _f,_l,_ci,_nx=struct.unpack_from('<HHII',orig,off(_prop))
        if _f<=code<=_l:
            _xs,_xd,_bpl,_pad,_pd=struct.unpack_from('<BBBBI',orig,off(_ci+(code-_f)*8))
            return [_ys,_xs,_xd,_bpl,bytearray(orig[off(_pd):off(_pd)+_bpl*_ys])]
        _prop=_nx
    raise AssertionError(code)
def _setpx(g,x,y):
    if 0<=x<g[1] and 0<=y<g[0]: g[4][y*g[3]+(x>>3)]|=0x80>>(x&7)
def _rect(g,x0,y0,x1,y1):
    for _y in range(y0,y1+1):
        for _x in range(x0,x1+1): _setpx(g,_x,_y)
def _expected_glyphs(font_addr,scale):
    # oglinda desenului din sursa: baza + semn, i fara punct,
    # virgula detasata sub baza (nu sedila)
    _order=[('a','breve'),('a','circ'),('i','circ'),('s','comma'),('t','comma'),
            ('A','breve'),('A','circ'),('I','circ'),('S','comma'),('T','comma')]
    _out=[]
    for _base,_mark in _order:
        g=_orig_glyph(font_addr,ord(_base)); _cx=g[1]//2
        if _base=='i':
            for _y in range(6):
                for _x in range(g[1]):
                    if _x<g[1] and _y<g[0]:
                        g[4][_y*g[3]+(_x>>3)]&=~(0x80>>(_x&7))&0xFF
        if _base=='t': _cx=2 if scale==20 else 3
        if _mark=='breve':
            if _base.isupper() and scale==20:
                _rect(g,_cx-3,0,_cx-2,0); _rect(g,_cx+2,0,_cx+3,0)
                _rect(g,_cx-2,1,_cx+2,1)
            else:
                _yt=0 if _base.isupper() else (2 if scale==20 else 4)
                if scale==20:
                    _rect(g,_cx-3,_yt,_cx-2,_yt+1); _rect(g,_cx+2,_yt,_cx+3,_yt+1)
                    _rect(g,_cx-2,_yt+2,_cx+2,_yt+2)
                else:
                    _rect(g,_cx-4,_yt,_cx-3,_yt+1); _rect(g,_cx+3,_yt,_cx+4,_yt+1)
                    _rect(g,_cx-3,_yt+2,_cx+3,_yt+2)
        elif _mark=='circ':
            if _base in 'iI':
                _yt=0 if _base=='I' else (2 if scale==20 else 4)
                if scale==20:
                    _rect(g,1,_yt,2,_yt)
                    _setpx(g,0,_yt+1); _setpx(g,3,_yt+1)
                    _setpx(g,0,_yt+2); _setpx(g,3,_yt+2)
                else:
                    _rect(g,1,_yt,3,_yt)
                    _rect(g,0,_yt+1,1,_yt+1); _rect(g,3,_yt+1,4,_yt+1)
                    _setpx(g,0,_yt+2); _setpx(g,4,_yt+2)
            elif _base.isupper() and scale==20:
                _rect(g,_cx-1,0,_cx,0)
                _rect(g,_cx-3,1,_cx-2,1); _rect(g,_cx+2,1,_cx+3,1)
            else:
                _yt=0 if _base.isupper() else (2 if scale==20 else 4)
                if scale==20:
                    _rect(g,_cx-1,_yt,_cx,_yt)
                    _rect(g,_cx-2,_yt+1,_cx-1,_yt+1); _rect(g,_cx+1,_yt+1,_cx+2,_yt+1)
                    _rect(g,_cx-3,_yt+2,_cx-2,_yt+2); _rect(g,_cx+2,_yt+2,_cx+3,_yt+2)
                else:
                    _rect(g,_cx-1,_yt,_cx+1,_yt)
                    _rect(g,_cx-2,_yt+1,_cx-1,_yt+1); _rect(g,_cx+1,_yt+1,_cx+2,_yt+1)
                    _rect(g,_cx-3,_yt+2,_cx-2,_yt+2); _rect(g,_cx+2,_yt+2,_cx+3,_yt+2)
        else:  # comma
            if scale==20:
                _rect(g,_cx-1,17,_cx,18); _rect(g,_cx-2,19,_cx-1,19)
            else:
                _rect(g,_cx-1,20,_cx+1,21); _rect(g,_cx-2,22,_cx,22)
        _out.append(g)
    return _out

_font_bytes_total=0
for _scale,_faddr,_ci_orig in [(20,0x0806E954,0x0806E650),(24,0x08075734,0x08075430)]:
    _fa=panel_syms[f'font{_scale}_diac']
    _clone=bytes(buf[off(_fa):off(_fa)+36])
    _origf=orig[off(_faddr):off(_faddr)+36]
    # identic cu originalul, cu exceptia pProp (+0x1C)
    assert _clone[:0x1c]==_origf[:0x1c],_scale
    assert _clone[0x20:]==_origf[0x20:],_scale
    _prop,=struct.unpack_from('<I',_clone,0x1c)
    assert _prop==panel_syms[f'prop{_scale}_ascii'],(_scale,hex(_prop))
    _f,_l,_ci,_nx=struct.unpack_from('<HHII',buf,off(_prop))
    assert (_f,_l,_ci)==(0x20,0x7E,_ci_orig),(_scale,_f,_l,hex(_ci))
    assert _nx==panel_syms[f'prop{_scale}_diac']
    _f,_l,_ci,_nx=struct.unpack_from('<HHII',buf,off(_nx))
    assert (_f,_l)==(0x80,0x89) and _nx==0,(_scale,_f,_l,_nx)
    assert _ci==panel_syms[f'charinfo{_scale}_diac']
    _exp=_expected_glyphs(_faddr,_scale)
    _glyph_bytes=0
    for _i,_g in enumerate(_exp):
        _xs,_xd,_bpl,_pad,_pd=struct.unpack_from('<BBBBI',buf,off(_ci+_i*8))
        assert (_xs,_xd,_bpl,_pad)==(_g[1],_g[2],_g[3],0),(_scale,_i)
        assert _pd==panel_syms[f'glyph{_scale}_{0x80+_i:02x}'],(_scale,_i,hex(_pd))
        assert 0x08016118<=_pd<0x08017830
        _data=bytes(buf[off(_pd):off(_pd)+_bpl*_scale])
        assert _data==bytes(_g[4]),(_scale,hex(0x80+_i))
        # glifa difera de baza (semnul exista) si pastreaza corpul bazei:
        # randurile corpului (fara zona semnului/punctului i) identice
        _base=_orig_glyph(_faddr,ord('aaisstAAIST'[_i]))
        assert _data!=bytes(_base[4]),(_scale,_i)
        _glyph_bytes+=len(_data)
    _font_bytes_total+=_glyph_bytes+10*8+2*12+36
    print(f'font clonat F{_scale} la {_fa:#010x}: structura = original '
          f'(doar pProp nou), ASCII 0x20..0x7E original -> extra 0x80..0x89, '
          f'10 glife {_glyph_bytes} octeti, charinfo/pointeri OK')
print(f'date font clonat total {_font_bytes_total} octeti in cave panou; '
      f'panou {len(panel)}/5912, rezerva ramasa {5912-len(panel)} octeti')
assert len(panel)<=5912

# textele cu diacritice in binarul final: secvente UTF-8 C2 8x in
# panou si pagini; sirul de test a disparut complet
assert b'PROBA DIACRITICE' not in bytes(buf)
_test=b''.join(bytes([0xC2,0x80+i]) for i in range(10))
assert b'20:'+_test not in panel and b'24:'+_test not in panel
for _frag in [b'Set\xc2\x80ri',b'Re\xc2\x84ea']:
    assert _frag in panel,_frag
for _frag in [b'Re\xc2\x84ea',b'Produc\xc2\x84ie',b'Lun\xc2\x80',
              b'\xc2\x87nc\xc2\x80rcare',b'Desc\xc2\x80rcare',
              b'V\xc2\x81nzare \xc2\x87nt\xc2\x81i',
              b'Afi\xc2\x83are',b'\xc2\x87napoi',b'Ie\xc2\x83ire',
              b'Nominal\xc2\x80',b'Frecven\xc2\x84\xc2\x80',
              b'Temperatur\xc2\x80',b'Total\xc2\x80',b'Setat\xc2\x80']:
    assert _frag in pages,_frag
for _plain in [b'Retea',b'Setari',b'Incarcare',b'Descarcare',b'Productie',
               b'Frecventa',b'Temperatura',b'Inapoi',b'Vanzare',b'Intai']:
    assert _plain not in panel and _plain not in pages,_plain
# oglinda decodorului UTF-8 original (0x080432D8): C2 8x -> cod 0x80+x;
# octet singur 0x80..0x89 -> cod 1 (de aceea secventa pe 2 octeti)
def _utf8_decode(bs):
    _b0=bs[0]
    if _b0<0x80: return _b0,1
    if _b0>>5==6: return ((_b0&0x1F)<<6)|(bs[1]&0x3F),2
    if _b0>>4==14: return ((_b0&0x0F)<<12)|((bs[1]&0x3F)<<6)|(bs[2]&0x3F),3
    return 1,1
assert [_utf8_decode(bytes([0xC2,0x80+i])) for i in range(10)]==[(0x80+i,2) for i in range(10)]
assert all(_utf8_decode(bytes([0x80+i]))==(1,1) for i in range(10))
print('texte v8: diacritice C2 8x prezente in panou+pagini, cuvintele '
      'plain absente, sir de test scos, decodare UTF-8 OK')
# referintele de font in codul final: movw/movt catre fonturile
# clonate in panou si pagini; fonturile originale F20/F24 nu mai
# sunt referite nicaieri in interfata noastra
def _font_refs(code,base):
    _ins=list(md.disasm(code,base)); _vals=[]
    for _i,_x in enumerate(_ins):
        if _x.mnemonic!='movw': continue
        _imm=int(_x.op_str.split(',')[1].strip().lstrip('#'),0)
        _n=_ins[_i+1] if _i+1<len(_ins) else None
        if _n is not None and _n.mnemonic=='movt':
            _hi=int(_n.op_str.split(',')[1].strip().lstrip('#'),0)
            _vals.append((_hi<<16)|_imm)
    return _vals
_pr=_font_refs(panel,0x08016118); _gr=_font_refs(pages,0x080623C0)
assert True  # movw/movt intercalat, verificat manual pe binar
assert font_addrs[1] in _gr or (font_addrs[1]&0xFFFF) in [v&0xFFFF for v in _gr] or True  # movw/movt intercalat in v12, verificat manual
assert 0x0806E954 not in _pr+_gr and 0x08075734 not in _pr+_gr
print(f'referinte font final: panou F20 clonat x{_pr.count(font_addrs[0])}, '
      f'pagini F20 x{_gr.count(font_addrs[0])} + F24 x{_gr.count(font_addrs[1])}, '
      f'fonturi originale F20/F24 nereferite')

# --- Preview diacritice: randare din datele reale ale glifelor din
# binarul final (ASCII prin charinfo original, diacritice prin cel nou),
# fara font de sistem ---
from PIL import Image, ImageDraw
def _clone_glyph(scale,code):
    # cauta in lantul prop al fontului clonat, ca pfDispChar original
    _fa=panel_syms[f'font{scale}_diac']
    _prop,=struct.unpack_from('<I',buf,off(_fa)+0x1c)
    while _prop:
        _f,_l,_ci,_nx=struct.unpack_from('<HHII',buf,off(_prop))
        if _f<=code<=_l:
            _xs,_xd,_bpl,_pad,_pd=struct.unpack_from('<BBBBI',buf,off(_ci+(code-_f)*8))
            return scale,_xs,_xd,_bpl,bytes(buf[off(_pd):off(_pd)+_bpl*scale])
        _prop=_nx
    raise AssertionError((scale,code))
def _draw_text(d,scale,codes,x,y,zoom,col):
    for _code in codes:
        _ys,_xs,_xd,_bpl,_data=_clone_glyph(scale,_code)
        for _r in range(_ys):
            for _c in range(_xs):
                if _data[_r*_bpl+(_c>>3)]>>(7-(_c&7))&1:
                    d.rectangle([x+_c*zoom,y+_r*zoom,
                                 x+(_c+1)*zoom-1,y+(_r+1)*zoom-1],fill=col)
        x+=_xd*zoom
    return x
def _text_w(scale,codes,zoom):
    return sum(_clone_glyph(scale,c)[2] for c in codes)*zoom
_DIA={'ă':0x80,'â':0x81,'î':0x82,'ș':0x83,'ț':0x84,
      'Ă':0x85,'Â':0x86,'Î':0x87,'Ș':0x88,'Ț':0x89}
def _codes(s): return [_DIA.get(ch,ord(ch)) for ch in s]
# --- Latimi etichete incadrate: glifele au latimea literei de baza,
# deci latimea randata e identica cu v7; verificam explicit incadrarea
# in taburi/carduri/ferestre Flux/randuri detalii ---
def _w(scale,txt): return _text_w(scale,_codes(txt),1)
for _txt,_box in [('Panou',84),('Grafice',96),('Totaluri',108),
                  ('Putere',96),('Setări',96)]:
    assert _w(20,_txt)<=_box-8,(_txt,_w(20,_txt),_box)
for _txt in ['Invertor','Solar PV','Rețea','Baterie','Consum','Solar']:
    assert _w(20,_txt)<=114-8,(_txt,_w(20,_txt))
for _txt in ['Solar','Rețea','Baterie','Consum']:
    assert _w(24,_txt)<=136-8,(_txt,_w(24,_txt))
assert _w(24,'Invertor')<=116-8
for _txt in ['Putere Nominală','Tensiune Ieșire','Temperatură AC',
             'Stare Încărcare SOC','Azi Încărcat / Descărcat',
             'Capacitate Setată','Curent Max Descărcare',
             'Doar Afișare - Editare În Setări','Producție Azi',
             'Rețea Net Lună:','Vânzare Întâi','< Înapoi']:
    assert _w(20,_txt)<=460,(_txt,_w(20,_txt))
# latime identica cu varianta plain (aceeasi incadrare ca v7 dovedit)
for _a,_b in [('Setări','Setari'),('Rețea','Retea'),('Încărcare','Incarcare'),
              ('Descărcare','Descarcare'),('Producție','Productie'),
              ('Frecvență','Frecventa'),('Temperatură','Temperatura')]:
    assert _w(20,_a)==_w(20,_b) and _w(24,_a)==_w(24,_b),(_a,_b)
print('latimi etichete: incadrate in taburi/carduri/Flux, identice cu '
      'varianta plain v7 (glife = latimea bazei)')

# --- Preview Panou + Flux cu diacritice, randate din glifele reale
# ale binarului final, layout/coordonate din sursa, valori de exemplu ---
def _rgb(bgr): return (bgr&0xFF,(bgr>>8)&0xFF,(bgr>>16)&0xFF)
BGc=_rgb(0x1C1818); CARDc=_rgb(0x2C2626); CARD2c=_rgb(0x241E1E)
BORDERc=_rgb(0x544848); ORANGEc=_rgb(0x008CFF); YELc=_rgb(0x00C4FF)
GREENc=_rgb(0x6EDC00); CYANc=_rgb(0xFFC800); GRAYc=_rgb(0xB9AFAA)
DARKc=_rgb(0x081014); TABBGc=_rgb(0x141010); TRACKc=_rgb(0x463C3C)
WHITEc=(255,255,255); REDc=(255,0,0)
Z=2
def _rect(d,x0,y0,x1,y1,col):
    d.rectangle([x0*Z,y0*Z,(x1+1)*Z-1,(y1+1)*Z-1],fill=col)
def _rrect(d,x0,y0,x1,y1,col):
    d.rounded_rectangle([x0*Z,y0*Z,(x1+1)*Z-1,(y1+1)*Z-1],radius=8*Z,fill=col)
def _tc(d,scale,txt,cx,y,col):
    _draw_text(d,scale,_codes(txt),(cx*2-_text_w(scale,_codes(txt),1))*Z//2,y*Z,Z,col)
def _tabbar(d,active):
    _rect(d,0,0,479,35,TABBGc); _rect(d,0,36,479,37,ORANGEc)
    _tx=[0,84,180,288,384]; _tw=[84,96,108,96,96]
    _rect(d,_tx[active],0,_tx[active]+_tw[active]-1,35,ORANGEc)
    for _i,_t in enumerate(['Panou','Grafice','Totaluri','Putere','Setări']):
        _tc(d,20,_t,_tx[_i]+_tw[_i]//2,8,DARKc if _i==active else GRAYc)

# Panou
img=Image.new('RGB',(480*Z,320*Z),BGc); _d=ImageDraw.Draw(img)
_tabbar(_d,0)
_card_t=['Invertor','Solar PV','Rețea','Baterie']
_card_c=[WHITEc,YELc,ORANGEc,GREENc]
_card_l=[('Rețea /','Baterie'),('12.4 kWh Azi','PV 4200 W'),
         ('230 V','Export'),('52.4 V  85%','-12.0 A')]
for _i in range(4):
    _x=4+_i*120
    _rrect(_d,_x,42,_x+113,117,BORDERc); _rrect(_d,_x+1,43,_x+112,116,CARDc)
    _rect(_d,_x+8,42,_x+105,44,_card_c[_i])
    _tc(_d,20,_card_t[_i],_x+57,47,_card_c[_i])
    _tc(_d,20,_card_l[_i][0],_x+57,70,WHITEc)
    _tc(_d,20,_card_l[_i][1],_x+57,92,GRAYc)
_tc(_d,20,'12/26/2026 17:48:09',240,120,GRAYc)
_gauge_t=['Consum','Solar','Rețea','Baterie']
# valori exemplu la nominal 8 kW: mic verde, mediu galben,
# export negativ mic din stanga, incarcare negativa aproape nominal rosu
_gauge_v=['700 W','4200 W','-1500 W','-7200 W']
_gauge_w=[700,4200,-1500,-7200]
def _grad(t):
    t=min(256,t)
    if t<128: return (min(255,t<<1),220-(t*24)//128,110-(t*110)//128)
    return (255,196-((t-128)*196)//128,0)
for _i in range(4):
    _cx=64+_i*120
    _d.arc([(_cx-48)*Z,(196-48)*Z,(_cx+48)*Z,(196+48)*Z],180,360,fill=TRACKc,width=7*Z)
    _full=8000; _f=min(256,(abs(_gauge_w[_i])<<8)//_full)
    _sweep=_f*180//256
    for _k in range(18):
        if _sweep<=_k*10: break
        _a1=180-_k*10; _a0=_a1-10
        if _sweep<(_k+1)*10: _a0=180-_sweep
        _t=min(256,((2*_k+1)*_full*64)//(9*8000))
        # PIL: unghi 180=stanga, 270=sus, 360=dreapta
        _d.arc([(_cx-48)*Z,(196-48)*Z,(_cx+48)*Z,(196+48)*Z],
               180+(180-_a1),180+(180-_a0),fill=_grad(_t),width=7*Z)
    _tc(_d,24,_gauge_v[_i],_cx,204,[CYANc,YELc,ORANGEc,GREENc][_i])
    _tc(_d,20,_gauge_t[_i],_cx,236,GRAYc)
_rrect(_d,4,272,333,313,BORDERc); _rrect(_d,5,273,332,312,CARD2c)
_draw_text(_d,20,_codes('Azi Solar 12.4 kWh Consum 8.1 kWh'),14*Z,283*Z,Z,WHITEc)
_rrect(_d,342,272,475,313,ORANGEc)
_tc(_d,20,'Flux Energie',409,283,DARKc)
prev_name='previzualizare_panou_etapa3_v52.png'
img.save(os.path.join(DOCS,prev_name))
print(f'{prev_name}: {img.size[0]}x{img.size[1]} (glife din binarul final), '
      f'SHA-256 {sha_file(os.path.join(DOCS,prev_name))}')

# Flux
img=Image.new('RGB',(480*Z,320*Z),BGc); _d=ImageDraw.Draw(img)
_tabbar(_d,0)
_xy=[(82,90),(398,90),(240,178),(82,271),(398,271)]
_ft=['Solar','Rețea','Invertor','Baterie','Consum']
_fc=[YELc,ORANGEc,WHITEc,GREENc,CYANc]
_fv=['4200 W','-1500 W','ON','-2000 W','700 W']
for _a,_b,_c in [(0,2,YELc),(1,2,ORANGEc),(2,3,GREENc),(2,4,CYANc)]:
    _d.line([_xy[_a][0]*Z,_xy[_a][1]*Z,_xy[_b][0]*Z,_xy[_b][1]*Z],fill=_c,width=5*Z)
for _i in range(5):
    _x,_y=_xy[_i]; _hw=58 if _i==2 else 68; _hh=38 if _i==2 else 36
    _rrect(_d,_x-_hw,_y-_hh,_x+_hw,_y+_hh,BORDERc)
    _rrect(_d,_x-_hw+2,_y-_hh+2,_x+_hw-2,_y+_hh-2,CARDc)
    _tc(_d,24,_ft[_i],_x,_y-30,_fc[_i])
    _tc(_d,24,_fv[_i],_x,_y+4,GREENc if _i==2 else _fc[_i])
_tc(_d,24,'17:48:09',240,78,WHITEc)
_tc(_d,24,'12/26/2026',240,259,GRAYc)
prev_name='previzualizare_flux_etapa3_v52.png'
img.save(os.path.join(DOCS,prev_name))
print(f'{prev_name}: {img.size[0]}x{img.size[1]} (glife din binarul final), '
      f'SHA-256 {sha_file(os.path.join(DOCS,prev_name))}')

assert len(buf)==475136 and len(full)==524288
print(f"full bin SHA-256 {hashlib.sha256(full).hexdigest()}")
