# Build a WinCE ARM PE *DLL* (relocatable, with exports) from one C file.
# usage: mkdll.py OUT.DLL src.c --exports A,B,C  IMPORT1 IMPORT2 ...   (imports from COREDLL.dll by name, call as IAT[i])
# Entry point = DllMain (C function named DllMain). Image base 0x10000000, full base relocations (from ld --emit-relocs).
# Padding is filled with junk bytes (safer base64 copy), so DllMain must clear .bss itself (__bss_start/__bss_end).
import sys, struct, subprocess
out, src = sys.argv[1], sys.argv[2]
assert sys.argv[3]=='--exports'
exps=sorted(sys.argv[4].split(',')); imps=sys.argv[5:]
BASE=0x10000000; TEXT=0x1000; IMPSZ=0x400
CF=['clang','--target=armv5te-none-eabi','-marm','-mfloat-abi=soft','-Os','-ffreestanding','-fno-builtin',
    '-fshort-wchar','-fno-exceptions','-fno-unwind-tables','-fno-asynchronous-unwind-tables','-fno-common','-c',src,'-o','d.o']
subprocess.check_call(CF)
iat=BASE+TEXT
open('d.ld','w').write(f"""ENTRY(DllMain)
SECTIONS {{ . = {BASE+TEXT+IMPSZ:#x}; .text : {{ *(.text.entry) *(.text*) *(.rodata*) *(.data*) }} .bss : {{ __bss_start = .; *(.bss*) *(COMMON) __bss_end = .; }}
/DISCARD/ : {{ *(.ARM.exidx*) *(.ARM.attributes) *(.comment) }} }}""")
subprocess.check_call(['ld.lld','-T','d.ld','--emit-relocs','--defsym=IAT=%#x'%iat,'d.o','-o','d.elf','-static','-nostdlib'])
subprocess.check_call(['llvm-objcopy','-O','binary','-j','.text','d.elf','d.bin'])
code=open('d.bin','rb').read()
# section info
sh=subprocess.check_output(['llvm-readelf','-S','d.elf']).decode()
def sec(name):
    for l in sh.splitlines():
        f=l.replace('[ ','[').split()
        if name in f:
            i=f.index(name); return int(f[i+2],16),int(f[i+4],16)
    return None
tva,tsz=sec('.text'); assert tva==BASE+TEXT+IMPSZ, hex(tva)
b=sec('.bss'); bssend=(b[0]+b[1]-BASE) if b else 0
# symbols
syms={}
for l in subprocess.check_output(['llvm-nm','d.elf']).decode().splitlines():
    p=l.split()
    if len(p)==3: syms[p[2]]=int(p[0],16)
# relocations
rl=subprocess.check_output(['llvm-readelf','-r','d.elf']).decode()
relocs=[]; bad=set()
for l in rl.splitlines():
    p=l.split()
    if len(p)>=3 and all(c in '0123456789abcdef' for c in p[0]) and len(p[0])==8:
        t=p[2]
        if t in ('R_ARM_ABS32','R_ARM_TARGET1'): relocs.append(int(p[0],16)-BASE)
        elif t in ('R_ARM_CALL','R_ARM_JUMP24','R_ARM_PC24','R_ARM_REL32','R_ARM_PREL31','R_ARM_V4BX'): pass
        else: bad.add(t)
assert not bad, bad
# imports (same layout as mkpe.py)
n=len(imps); iat_rva=TEXT; ilt_rva=iat_rva+4*(n+1); desc_rva=ilt_rva+4*(n+1)
names_rva=desc_rva+40; hint=b''; offs=[]
for s in imps:
    offs.append(names_rva+len(hint)); e=b'\0\0'+s.encode()+b'\0'
    if len(e)&1: e+=b'\0'
    hint+=e
dll_rva=names_rva+len(hint); hint+=b'COREDLL.dll\0'
thunks=b''.join(struct.pack('<I',o) for o in offs)+b'\0'*4
idata=thunks+thunks+struct.pack('<IIIII',ilt_rva,0,0,dll_rva,iat_rva)+b'\0'*20+hint
assert len(idata)<=IMPSZ
body=idata+bytes(((i*29+7)&255)|1 for i in range(IMPSZ-len(idata)))+code
vsz=(max(len(body),bssend-TEXT)+0xFFF)&~0xFFF
traw=(len(body)+0x1FF)&~0x1FF
body+=bytes(((i*53+3)&255)|1 for i in range(traw-len(body)))
# .edata
ERVA=TEXT+vsz
dllname=out.split('/')[-1].encode()+b'\0'
nexp=len(exps)
eat_rva=ERVA+40; ent_rva=eat_rva+4*nexp; ord_rva=ent_rva+4*nexp; str_rva=ord_rva+2*nexp
strs=dllname; noffs=[]
for e in exps: noffs.append(str_rva+len(strs)); strs+=e.encode()+b'\0'
edir=struct.pack('<IIHHIIIIIII',0,0,0,0,str_rva,1,nexp,nexp,eat_rva,ent_rva,ord_rva)
edata=edir+b''.join(struct.pack('<I',syms[e]-BASE) for e in exps)+b''.join(struct.pack('<I',o) for o in noffs)+b''.join(struct.pack('<H',i) for i in range(nexp))+strs
esz=len(edata); evsz=(esz+0xFFF)&~0xFFF; eraw=(esz+0x1FF)&~0x1FF
edata+=bytes(((i*41+5)&255)|1 for i in range(eraw-esz))
# .reloc
RRVA=ERVA+evsz
pages={}
for r in sorted(relocs): pages.setdefault(r&~0xFFF,[]).append(r&0xFFF)
rel=b''
for pg,lst in sorted(pages.items()):
    ent=[(3<<12)|o for o in lst]
    if len(ent)&1: ent.append(0)
    rel+=struct.pack('<II',pg,8+2*len(ent))+b''.join(struct.pack('<H',x) for x in ent)
rsz=len(rel); rvsz=(rsz+0xFFF)&~0xFFF; rraw=(rsz+0x1FF)&~0x1FF
rel+=bytes(((i*43+9)&255)|1 for i in range(rraw-rsz))
img=RRVA+rvsz
entry=syms['DllMain']-BASE
hdr=bytearray(((i*37+11)&255)|1 for i in range(0x200))
hdr[0:2]=b'MZ'; hdr[2:0x3c]=bytes(range(65,65+58)); struct.pack_into('<I',hdr,0x3c,0x80)
coff=struct.pack('<4sHHIIIHH',b'PE\0\0',0x1C0,3,0,0,0,0xE0,0x210E)
opt=struct.pack('<HBBIIIIIIIIIHHHHHHIIIIHHIIIIII',0x10B,2,0,traw,eraw+rraw,0,entry,TEXT,TEXT,BASE,0x1000,0x200,4,0,0,0,3,0,0,img,0x200,0,9,0,0x10000,0x1000,0x100000,0x1000,0,16)
dirs=[(0,0)]*16; dirs[0]=(ERVA,esz); dirs[1]=(desc_rva,40); dirs[5]=(RRVA,rsz); dirs[12]=(iat_rva,4*(n+1))
opt+=b''.join(struct.pack('<II',*d) for d in dirs)
s1=struct.pack('<8sIIIIIIHHI',b'.text',vsz,TEXT,traw,0x200,0,0,0,0,0xE00000E0)
s2=struct.pack('<8sIIIIIIHHI',b'.edata',evsz,ERVA,eraw,0x200+traw,0,0,0,0,0x40000040)
s3=struct.pack('<8sIIIIIIHHI',b'.reloc',rvsz,RRVA,rraw,0x200+traw+eraw,0,0,0,0,0x42000040)
h=coff+opt+s1+s2+s3; assert 0x80+len(h)<=0x200; hdr[0x80:0x80+len(h)]=h
open(out,'wb').write(bytes(hdr)+body+edata+rel)
print(out,0x200+traw+eraw+rraw,'bytes; relocs',len(relocs),'exports',{e:hex(syms[e]-BASE) for e in exps})
