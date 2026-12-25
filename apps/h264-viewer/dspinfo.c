/* DSPINFO.EXE <logfile> [a]   read-only DSP check on the HG head unit.
   Opens VID1: (videodev.dll), asks the DSP for its version (IOCTL 0x220854, 24 bytes),
   with 'a' also borrows a 64 KB shared physical buffer (0x220800), touches it, frees it (0x220804). */
typedef unsigned short wchar; typedef void* H; typedef unsigned int U;
extern void *IAT[];
enum{iCreateFileW,iWriteFile,iCloseHandle,iDeviceIoControl,iGetLastError};
#define F(i,T) ((T)IAT[i])
void *memset(void*d,int c,U n){char*p=d;while(n--)*p++=c;return d;}
void *memcpy(void*d,const void*s,U n){char*p=d;const char*q=s;while(n--)*p++=*q++;return d;}
unsigned long long __aeabi_uidivmod(U a,U b){U q=0,r=0;for(int i=31;i>=0;i--){r=(r<<1)|((a>>i)&1);if(r>=b){r-=b;q|=1u<<i;}}return ((unsigned long long)r<<32)|q;}
U __aeabi_uidiv(U a,U b){return (U)__aeabi_uidivmod(a,b);}
static H out; static char ob[512]; static int on;
static void flush(void){U w; if(on)F(iWriteFile,int(*)(H,const void*,U,U*,void*))(out,ob,on,&w,0); on=0;}
static void pc(char c){ if(on>=500)flush(); ob[on++]=c; if(c=='\n')flush(); }
static void ps(const char*s){while(*s)pc(*s++);}
static void pn(U v){char b[12];int i=11;b[i]=0;do{b[--i]='0'+v%10;v/=10;}while(v);ps(b+i);}
static void px(U v){ps("0x");for(int i=28;i>=0;i-=4)pc("0123456789ABCDEF"[(v>>i)&15]);}
static int ioc(H h,U code,void*in,U n,U*hr){ U got=0; *hr=0xDEAD; int ok=F(iDeviceIoControl,int(*)(H,U,void*,U,void*,U,U*,void*))(h,code,in,n,hr,4,&got,0);
  ps("ioctl "); px(code); ps(" ok="); pn(ok); ps(" hr="); px(*hr); if(!ok){ps(" err=");pn(F(iGetLastError,U(*)(void))());} pc('\n'); return ok; }
__attribute__((section(".text.entry"))) int entry(H inst,H prev,wchar*cmd,int show){
  static wchar a1[260]; int i=0; while(*cmd==' ')cmd++;
  while(*cmd&&*cmd!=' ')a1[i++]=*cmd++; a1[i]=0; while(*cmd==' ')cmd++;
  int alloc=(*cmd=='a');
  out=F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(a1,0x40000000,0,0,2,0,0); if(out==(H)-1)return 2;
  static const wchar dev[]={'V','I','D','1',':',0};
  ps("DSPINFO 1\n");
  H h=F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(dev,0,0,0,3,0,0);
  ps("open VID1: "); px((U)h); if(h==(H)-1){ps(" err=");pn(F(iGetLastError,U(*)(void))());} pc('\n');
  if(h!=(H)-1){
    U v[8]; U hr; memset(v,0,sizeof v);
    if(ioc(h,0x220854,v,24,&hr)){
      ps("version "); pn(v[0]&0xffff); pc('.'); pn((v[0]>>16)&0xff); pc('.'); pn(v[0]>>24);
      ps(" VE="); px(v[1]); ps(" VD="); px(v[2]); ps(" AE="); px(v[3]); ps(" AD="); px(v[4]); ps(" w5="); px(v[5]); pc('\n'); }
    if(alloc){
      U b[3]={0,0,65536};
      if(ioc(h,0x220800,b,12,&hr)){
        ps("buffer va="); px(b[0]); ps(" pa="); px(b[1]); ps(" size="); pn(b[2]); pc('\n');
        if(b[0]){ volatile U*p=(volatile U*)b[0]; ps("touch..."); p[0]=0x12345678; p[100]=0xCAFEBABE; ps(" read "); px(p[0]); pc(' '); px(p[100]); pc('\n');
          U f[3]={b[0],b[1],65536}; ioc(h,0x220804,f,12,&hr); }
      }
    }
    F(iCloseHandle,int(*)(H))(h); ps("closed\n");
  }
  ps("done\n"); flush(); F(iCloseHandle,int(*)(H))(out); return 0; }
