/* WTONE.EXE  (car sound test)
   WTONE.EXE i        -> \DiskA3\dev\wtone_i.log : list wave-out devices + current volume (silent)
   WTONE.EXE t [dev]  -> \DiskA3\dev\wtone_t.log : 3 short beeps (440 Hz triangle, ~18% loudness) on WAVE_MAPPER or dev
   Does NOT change any volume. Gives up after 5 s per beep (waveOutReset). */
typedef unsigned short wchar; typedef void* H; typedef unsigned int U; typedef unsigned short W; typedef unsigned char B; typedef short S16;
extern void *IAT[];
enum{iCreateFileW,iWriteFile,iCloseHandle,iSleep,iGetTickCount,iNum,iCaps,iGetVol,iOpen,iPrep,iWrite,iUnprep,iClose,iReset};
#define F(i,T) ((T)IAT[i])
void *memset(void*d,int c,U n){B*p=d;while(n--)*p++=(B)c;return d;}
unsigned long long __aeabi_uidivmod(U a,U b){U q=0,r=0;for(int i=31;i>=0;i--){r=(r<<1)|((a>>i)&1);if(r>=b){r-=b;q|=1u<<i;}}return ((unsigned long long)r<<32)|q;}
U __aeabi_uidiv(U a,U b){return (U)__aeabi_uidivmod(a,b);}
static H out; static char ob[256]; static int on;
static void flush(void){U w; if(on)F(iWriteFile,int(*)(H,const void*,U,U*,void*))(out,ob,on,&w,0); on=0;}
static void pc(char c){ if(on>=250)flush(); ob[on++]=c; }
static void ps(const char*s){while(*s)pc(*s++);}
static void px(U v){for(int i=28;i>=0;i-=4)pc("0123456789abcdef"[(v>>i)&15]);}
static void pd(U v){char b[12];int i=11;b[i]=0;do{b[--i]='0'+(char)(v-(v/10)*10);v/=10;}while(v);ps(b+i);}
static U tick(void){return F(iGetTickCount,U(*)(void))();}
static void slp(U ms){F(iSleep,void(*)(U))(ms);}
typedef struct{W tag,ch;U rate,bps;W align,bits,cb;}WFX;
typedef struct{char*data;U len,rec,user,flags,loops;void*next;U res;}WHDR;
typedef struct{W mid,pid;U ver;wchar name[32];U formats;W ch,r1;U support;}CAPS;
extern char __bss_start[],__bss_end[];
static S16 pcm[44100*2*3/10]; /* 0.3 s, worst case 44.1k stereo */
static U mkbeep(U rate,U ch){ U n=rate*3/10, ph=0, inc=rate==22050?85704562u:42852281u, fade=256, i; /* 440*2^32/rate */
  for(i=0;i<n;i++){ U p=ph>>16; int tri=(p<32768)?(int)p-16384:49152-(int)p; /* -16384..16384 */
    int v=(tri*6000)>>14; U g=i<fade?i:(n-1-i<fade?n-1-i:fade); v=(v*(int)g)>>8;
    for(U c=0;c<ch;c++)pcm[i*ch+c]=(S16)v; ph+=inc; }
  return n*ch*2; }
__attribute__((section(".text.entry"))) int entry(H inst,H prev,wchar*cmd,int show){
  memset(__bss_start,0,__bss_end-__bss_start);
  while(*cmd==' ')cmd++; int mode=*cmd; if(mode)cmd++; while(*cmd==' ')cmd++;
  U dev=0xFFFFFFFF; if(*cmd>='0'&&*cmd<='9'){dev=0;while(*cmd>='0'&&*cmd<='9')dev=dev*10+(U)(*cmd++-'0');}
  static wchar fi[]=L"\\DiskA3\\dev\\wtone_i.log", ft[]=L"\\DiskA3\\dev\\wtone_t.log";
  out=F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(mode=='t'?ft:fi,0x40000000,1,0,2,0,0); if(out==(H)-1)return 2;
  ps("WTONE 1b mode "); pc(mode?(char)mode:'?'); ps(" tick "); pd(tick()); pc('\n');
  U n=F(iNum,U(*)(void))(); ps("wave out devices: "); pd(n); pc('\n');
  for(U d=0;d<n&&d<8;d++){ CAPS c; memset(&c,0,sizeof c); U r=F(iCaps,U(*)(U,CAPS*,U))(d,&c,sizeof c);
    ps(" dev "); pd(d); ps(" caps rc "); pd(r); ps(" name '"); for(int k=0;k<32&&c.name[k];k++)pc((char)c.name[k]);
    ps("' mid "); pd(c.mid); ps(" pid "); pd(c.pid); ps(" formats "); px(c.formats); ps(" ch "); pd(c.ch); ps(" support "); px(c.support); pc('\n'); }
  { U v=0; U r=F(iGetVol,U(*)(H,U*))((H)0,&v); ps("volume (dev 0 handle 0) rc "); pd(r); ps(" value "); px(v); pc('\n'); }
  if(mode=='t'){
    static const U rates[2][2]={{44100,2},{22050,1}}; H wo=0; U rc=1,rate=0,ch=0;
    for(int k=0;k<2&&rc;k++){ WFX f; rate=rates[k][0]; ch=rates[k][1]; f.tag=1; f.ch=(W)ch; f.rate=rate; f.bits=16; f.align=(W)(ch*2); f.bps=rate*ch*2; f.cb=0;
      rc=F(iOpen,U(*)(H*,U,WFX*,U,U,U))(&wo,dev,&f,0,0,0); ps("open "); pd(rate); ps(" Hz ch "); pd(ch); ps(" rc "); pd(rc); pc('\n'); }
    if(!rc){ U bytes=mkbeep(rate,ch);
      for(int b=0;b<3;b++){ static volatile WHDR h; memset((void*)&h,0,sizeof h); h.data=(char*)pcm; h.len=bytes;
        U r1=F(iPrep,U(*)(H,WHDR*,U))(wo,(WHDR*)&h,sizeof h); U t0=tick(); U r2=F(iWrite,U(*)(H,WHDR*,U))(wo,(WHDR*)&h,sizeof h);
        while(!(h.flags&1)&&tick()-t0<5000)slp(10);
        U ms=tick()-t0; ps(" beep "); pd(b+1); ps(" prep "); pd(r1); ps(" write "); pd(r2); ps(" done "); pd(h.flags&1); ps(" after ms "); pd(ms); pc('\n');
        if(!(h.flags&1)){ F(iReset,U(*)(H))(wo); ps(" timeout -> reset\n"); }
        U r3=F(iUnprep,U(*)(H,WHDR*,U))(wo,(WHDR*)&h,sizeof h); ps(" unprep "); pd(r3); pc('\n'); flush(); if(r3)break; slp(300); }
      U rc2=F(iClose,U(*)(H))(wo); ps("close rc "); pd(rc2); pc('\n'); if(rc2){F(iReset,U(*)(H))(wo); ps("close again rc "); pd(F(iClose,U(*)(H))(wo)); pc('\n');} }
  }
  ps("end tick "); pd(tick()); pc('\n'); flush(); F(iCloseHandle,int(*)(H))(out); return 0; }
