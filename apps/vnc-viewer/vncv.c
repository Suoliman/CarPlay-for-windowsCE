/* VNCV.EXE - minimal VNC viewer for the HG head unit (WinCE 6, 800x480 RGB565).
   usage: VNCV.EXE <ip> [port]     log: \DiskA3\dev\vnc.log
   RFB 3.3/3.7/3.8, security None or VNC password (from \DiskA3\dev\vnc.pw, max 8 chars), client pixel format 32bpp (shown as RGB565), encodings Tight+JPEG/Hextile/CopyRect/Raw/DesktopSize.
   usage: VNCV.EXE <ip> [port] [jpegq 0-9, default 6]. v0.4: Tight/JPEG (tightdec.h), pipelined requests, 128 KB rcvbuf.
   Touch -> PointerEvent. Hold top-left corner (60x60) 2 s to quit. */
typedef unsigned short wchar; typedef void* H; typedef unsigned int U; typedef unsigned char B; typedef unsigned short u16;
extern void *IAT[];
enum{iCreateWindowExW,iRegisterClassW,iDefWindowProcW,iShowWindow,iSetWindowPos,iGetDC,iReleaseDC,iBeginPaint,iEndPaint,
 iCreateCompatibleDC,iCreateDIBSection,iSelectObject,iBitBlt,iPeekMessageW,iDispatchMessageW,iSleep,iCreateMutexW,iGetLastError,
 iLoadLibraryW,iGetProcAddressW,iGetTickCount,iCreateFileW,iWriteFile,iCloseHandle,iSetFilePointer,iSetForegroundWindow,iReadFile};
#define F(i,T) ((T)IAT[i])
typedef struct{int x,y;}PT; typedef struct{H hwnd;U msg;U wp;int lp;U time;PT pt;}MSG;
typedef struct{U style;void*proc;int ce,we;H inst,icon,cur,bg;const wchar*menu,*cls;}WNDCLASS;
typedef struct{H hdc;int erase;int l,t,r,b;int restore,incupd;char rgb[32];}PS;
typedef struct{U size;int w,h;u16 planes,bpp;U comp,isz;int xp,yp;U used,imp;U masks[3];}BMI;
void *memset(void*d,int c,U n){B*p=d; if(!(((U)p)&3)){ U v=(B)c; v|=v<<8; v|=v<<16; while(n>=4){*(U*)p=v;p+=4;n-=4;} } while(n--)*p++=(B)c;return d;}
void *memcpy(void*d,const void*s,U n){B*p=d;const B*q=s; if(!((((U)p)|((U)q))&3)){ while(n>=16){ U*a=(U*)p; const U*b=(const U*)q; a[0]=b[0];a[1]=b[1];a[2]=b[2];a[3]=b[3]; p+=16;q+=16;n-=16;} while(n>=4){*(U*)p=*(const U*)q;p+=4;q+=4;n-=4;} } while(n--)*p++=*q++;return d;}
void *memmove(void*d,const void*s,U n){B*p=d;const B*q=s;if(p<q){while(n--)*p++=*q++;}else{p+=n;q+=n;while(n--)*--p=*--q;}return d;}
unsigned long long __aeabi_uidivmod(U a,U b){U q=0,r=0;for(int i=31;i>=0;i--){r=(r<<1)|((a>>i)&1);if(r>=b){r-=b;q|=1u<<i;}}return ((unsigned long long)r<<32)|q;}
U __aeabi_uidiv(U a,U b){return (U)__aeabi_uidivmod(a,b);}
int __aeabi_idiv(int a,int b){int s=(a<0)^(b<0);U q=__aeabi_uidiv(a<0?-a:a,b<0?-b:b);return s?-(int)q:(int)q;}

#include "vncdes.h"
#define SW 800
#define SH 480
/* winsock, loaded at run time */
typedef struct{u16 fam,port;U addr;B z[8];}SIN; typedef struct{U n;U fd[64];}FDS; typedef struct{int s,us;}TV;
static int (*wsStartup)(u16,void*); static U (*wsSocket)(int,int,int); static int (*wsConnect)(U,SIN*,int);
static int (*wsRecv)(U,void*,int,int); static int (*wsSend)(U,const void*,int,int); static int (*wsSelect)(int,FDS*,FDS*,FDS*,TV*);
static int (*wsSetsockopt)(U,int,int,const void*,int); static int (*wsClose)(U);
static U sock; static H g_wnd,g_dc,g_mem; static u16*fb; static int fbw,fbh,offx,offy; static U logf_;
static U st_bytes,st_upd,st_t0,st_rects; static int quit,downT,cornerT;
static const wchar LOGN[]=u"\\DiskA3\\dev\\vnc.log", CLS[]=u"CEVncView";
static void logs(const char*s){ if(!logf_)return; U n=0; while(s[n])n++; U w; F(iWriteFile,int(*)(U,const void*,U,U*,void*))(logf_,s,n,&w,0);}
static void logn(const char*s,int v){ char b[16];int i=15;b[i]=0;int neg=v<0;U u=neg?-v:v;do{b[--i]='0'+u%10;u/=10;}while(u);if(neg)b[--i]='-'; logs(s);logs(b+i);}
static int sendall(const void*p,int n){const B*q=p;while(n>0){int k=wsSend(sock,q,n,0);if(k<=0)return 0;q+=k;n-=k;}return 1;}
static B rb[16384]; static int rbp,rbn;
static int rd(void*p,int n){B*o=p; while(n>0){ if(rbp==rbn){ rbn=wsRecv(sock,rb,sizeof rb,0); rbp=0; if(rbn<=0){rbn=0;return 0;} st_bytes+=rbn; }
  int k=rbn-rbp; if(k>n)k=n; memcpy(o,rb+rbp,k); rbp+=k; o+=k; n-=k;} return 1;}
static int r8(void){B b; if(!rd(&b,1)){quit=1;return 0;} return b;}
static int r16(void){B b[2]; if(!rd(b,2)){quit=1;return 0;} return (b[0]<<8)|b[1];}
static U r32(void){B b[4]; if(!rd(b,4)){quit=1;return 0;} return ((U)b[0]<<24)|(b[1]<<16)|(b[2]<<8)|b[3];}
static void skip(U n){B t[256]; while(n&&!quit){U k=n>256?256:n; if(!rd(t,k))quit=1; n-=k;}}
static u16 rpx(void){B b[4]; if(!rd(b,4)){quit=1;return 0;} return (u16)(((b[2]&0xF8)<<8)|((b[1]&0xFC)<<3)|(b[0]>>3));} /* 32bpp LE BGRX -> RGB565 */
static void fill(int x,int y,int w,int h,u16 c){ x+=offx;y+=offy; if(x<0){w+=x;x=0;} if(y<0){h+=y;y=0;} if(x+w>SW)w=SW-x; if(y+h>SH)h=SH-y;
  if(w<=0||h<=0)return; for(int j=0;j<h;j++){u16*p=fb+(y+j)*SW+x; for(int i=0;i<w;i++)p[i]=c;} }
static u16 row[4096];
static void putrow(int x,int y,int w){ x+=offx;y+=offy; if(y<0||y>=SH)return; int s=0; if(x<0){s=-x;w+=x;x=0;} if(x+w>SW)w=SW-x; if(w>0) memcpy(fb+y*SW+x,row+s,w*2); }
static B rrow[4096*4];
static void readrow(int w){ if(w>4096){ skip(w*4); return;} rd(rrow,w*4); for(int i=0;i<w;i++){ B*b=rrow+i*4; row[i]=(u16)(((b[2]&0xF8)<<8)|((b[1]&0xFC)<<3)|(b[0]>>3)); } }
static void blit(int x,int y,int w,int h){ x+=offx;y+=offy; if(x<0){w+=x;x=0;} if(y<0){h+=y;y=0;} if(x+w>SW)w=SW-x; if(y+h>SH)h=SH-y; if(w<=0||h<=0)return;
  F(iBitBlt,int(*)(H,int,int,int,int,H,int,int,U))(g_dc,x,y,w,h,g_mem,x,y,0x00CC0020); }
static void request(int inc){ B m[10]={3,(B)inc,0,0,0,0,(B)(fbw>>8),(B)fbw,(B)(fbh>>8),(B)fbh}; sendall(m,10); }
static void setsize(int w,int h){ fbw=w;fbh=h; offx=(SW-w)/2; offy=(SH-h)/2; if(offx<0)offx=0; if(offy<0)offy=0; fill(-offx,-offy,SW,SH,0); blit(-offx,-offy,SW,SH);
  logn("fb ",w); logn("x",h); logs("\r\n"); }
static void hextile(int rx,int ry,int rw,int rh){ u16 bg=0,fg=0;
  for(int ty=ry;ty<ry+rh&&!quit;ty+=16) for(int tx=rx;tx<rx+rw&&!quit;tx+=16){
    int tw=rx+rw-tx; if(tw>16)tw=16; int th=ry+rh-ty; if(th>16)th=16; int se=r8();
    if(se&1){ for(int j=0;j<th;j++){ readrow(tw); putrow(tx,ty+j,tw);} continue; }
    if(se&2) bg=rpx(); fill(tx,ty,tw,th,bg); if(se&4) fg=rpx();
    if(se&8){ int n=r8(); for(int k=0;k<n&&!quit;k++){ u16 c=fg; if(se&16)c=rpx(); int xy=r8(),wh=r8(); fill(tx+(xy>>4),ty+(xy&15),(wh>>4)+1,(wh&15)+1,c);} } } }
static void copyrect(int x,int y,int w,int h){ int sx=r16(),sy=r16(); x+=offx;y+=offy;sx+=offx;sy+=offy;
  if(x<0||y<0||sx<0||sy<0||x+w>SW||y+h>SH||sx+w>SW||sy+h>SH)return;
  if(sy<y){for(int j=h-1;j>=0;j--)memmove(fb+(y+j)*SW+x,fb+(sy+j)*SW+sx,w*2);} else {for(int j=0;j<h;j++)memmove(fb+(y+j)*SW+x,fb+(sy+j)*SW+sx,w*2);} }
#include "tightdec.h"
static void update(void){ r8(); int n=r16(); request(1); /* pipeline: ask for the next frame before decoding this one */
  for(int i=0;i<n&&!quit;i++){ int x=r16(),y=r16(),w=r16(),h=r16(); int e=(int)r32(); st_rects++;
    if(e==0){ for(int j=0;j<h&&!quit;j++){ readrow(w); putrow(x,y+j,w);} }
    else if(e==1) copyrect(x,y,w,h);
    else if(e==5) hextile(x,y,w,h);
    else if(e==7) tight(x,y,w,h);
    else if(e==-223){ setsize(w,h); continue; }
    else { logn("unknown encoding ",e); logs("\r\n"); quit=1; return; }
    blit(x,y,w,h); }
  st_upd++; }
static void pointer(int mask,int x,int y){ x-=offx;y-=offy; if(x<0)x=0; if(y<0)y=0; if(x>=fbw)x=fbw-1; if(y>=fbh)y=fbh-1;
  B m[6]={5,(B)mask,(B)(x>>8),(B)x,(B)(y>>8),(B)y}; sendall(m,6); }
static int WndProc(H h,U m,U wp,int lp){
  int x=(short)(lp&0xFFFF), y=(short)((U)lp>>16);
  if(m==15){PS ps; H dc=F(iBeginPaint,H(*)(H,PS*))(h,&ps); F(iBitBlt,int(*)(H,int,int,int,int,H,int,int,U))(dc,0,0,SW,SH,g_mem,0,0,0x00CC0020); F(iEndPaint,int(*)(H,PS*))(h,&ps); return 0;}
  if(m==0x201){ downT=1; cornerT=(x<60&&y<60)?F(iGetTickCount,U(*)(void))():0; if(sock)pointer(1,x,y); return 0;}
  if(m==0x200){ if(downT&&sock)pointer(1,x,y); if(!(x<60&&y<60))cornerT=0; return 0;}
  if(m==0x202){ downT=0; cornerT=0; if(sock)pointer(0,x,y); return 0;}
  return F(iDefWindowProcW,int(*)(H,U,U,int))(h,m,wp,lp); }
static void pump(void){ MSG msg; while(F(iPeekMessageW,int(*)(MSG*,H,U,U,U))(&msg,0,0,0,1)) F(iDispatchMessageW,int(*)(MSG*))(&msg);
  if(cornerT && F(iGetTickCount,U(*)(void))()-cornerT>2000){ logs("corner hold: quit\r\n"); quit=1; } }
static void*WS(H d,const wchar*n){ return F(iGetProcAddressW,void*(*)(H,const wchar*))(d,n); }
__attribute__((section(".text.entry"))) int entry(H inst,H prev,wchar*cmd,int show){
  { extern char __bss_start[],__bss_end[]; memset(__bss_start,0,(U)(__bss_end-__bss_start)); } /* loader leaves junk at the start of .bss */
  F(iCreateMutexW,H(*)(void*,int,const wchar*))(0,0,CLS); if(F(iGetLastError,U(*)(void))()==183) return 9;
  logf_=(U)F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(LOGN,0x40000000,1,0,4,0,0); if(logf_==(U)-1)logf_=0; else F(iSetFilePointer,U(*)(U,int,int*,U))(logf_,0,0,2);
  logs("--- VNCV 0.4b start\r\n"); tight_ticks=(U(*)(void))IAT[iGetTickCount];
  /* parse "a.b.c.d [port]" */
  U ip=0; int port=5900; int jq_=6; { wchar*p=cmd; U part=0; int k=0; while(p&&*p==' ')p++;
    while(p&&*p&&*p!=' '){ if(*p=='.'){ip|=part<<(8*k);k++;part=0;} else part=part*10+(*p-'0'); p++; } ip|=part<<(8*k);
    while(p&&*p==' ')p++; if(p&&*p){ port=0; while(*p>='0'&&*p<='9'){port=port*10+(*p-'0');p++;} }
    while(p&&*p==' ')p++; if(p&&*p>='0'&&*p<='9') jq_=*p-'0'; }
  H ws=F(iLoadLibraryW,H(*)(const wchar*))(u"ws2.dll"); if(!ws) ws=F(iLoadLibraryW,H(*)(const wchar*))(u"winsock.dll"); if(!ws){logs("no winsock\r\n");return 2;}
  wsStartup=WS(ws,u"WSAStartup"); wsSocket=WS(ws,u"socket"); wsConnect=WS(ws,u"connect"); wsRecv=WS(ws,u"recv"); wsSend=WS(ws,u"send");
  wsSelect=WS(ws,u"select"); wsSetsockopt=WS(ws,u"setsockopt"); wsClose=WS(ws,u"closesocket");
  if(!wsStartup||!wsSocket||!wsConnect||!wsRecv||!wsSend||!wsSelect||!wsClose){logs("winsock missing fn\r\n");return 3;}
  B wsd[512]; wsStartup(0x0202,wsd);
  /* window + framebuffer */
  BMI bi; memset(&bi,0,sizeof bi); bi.size=40; bi.w=SW; bi.h=-SH; bi.planes=1; bi.bpp=16; bi.comp=3; bi.masks[0]=0xF800; bi.masks[1]=0x07E0; bi.masks[2]=0x001F;
  H sdc=F(iGetDC,H(*)(H))(0); H bmp=F(iCreateDIBSection,H(*)(H,BMI*,U,void**,H,U))(sdc,&bi,0,(void**)&fb,0,0);
  g_mem=F(iCreateCompatibleDC,H(*)(H))(sdc); F(iReleaseDC,int(*)(H,H))(0,sdc); if(!bmp||!fb){logs("no DIB (memory?)\r\n");return 4;}
  F(iSelectObject,H(*)(H,H))(g_mem,bmp); memset(fb,0,SW*SH*2);
  WNDCLASS wc; memset(&wc,0,sizeof wc); wc.proc=(void*)WndProc; wc.inst=inst; wc.cls=CLS; F(iRegisterClassW,int(*)(WNDCLASS*))(&wc);
  g_wnd=F(iCreateWindowExW,H(*)(U,const wchar*,const wchar*,U,int,int,int,int,H,H,H,void*))(0x00000008,CLS,CLS,0x90000000,0,0,SW,SH,0,0,inst,0);
  if(!g_wnd){logs("no window\r\n");return 5;}
  F(iSetForegroundWindow,int(*)(H))(g_wnd); g_dc=F(iGetDC,H(*)(H))(g_wnd); pump();
  /* connect */
  sock=wsSocket(2,1,6); SIN a; memset(&a,0,sizeof a); a.fam=2; a.port=(u16)(((port&255)<<8)|((port>>8)&255)); a.addr=ip;
  { int rb_=131072; if(wsSetsockopt) wsSetsockopt(sock,0xFFFF,0x1002,&rb_,4); }
  logn("connect port ",port); logn(" jpegq ",jq_); logs("\r\n");
  if(wsConnect(sock,&a,sizeof a)!=0){logs("connect failed\r\n"); sock=0; goto out;}
  { int one=1; if(wsSetsockopt) wsSetsockopt(sock,6,1,&one,4); }
  { B v[12]; if(!rd(v,12)){logs("no version\r\n");goto out;} v[11]=0; logs("server "); logs((char*)v); logs("\n");
    int minor=(v[8]-'0')*100+(v[9]-'0')*10+(v[10]-'0');
    static char pw[9]; { static const wchar PWN[]=u"\\DiskA3\\dev\\vnc.pw"; H pf=F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(PWN,0x80000000,1,0,3,0,0);
      if(pf!=(H)-1){ U got=0; F(iReadFile,int(*)(H,void*,U,U*,void*))(pf,pw,8,&got,0); F(iCloseHandle,int(*)(H))(pf); pw[got>8?8:got]=0;
        for(int i=0;i<8;i++) if(pw[i]=='\r'||pw[i]=='\n'){pw[i]=0;break;} } }
    int auth=0;
    if(minor>=7){ sendall("RFB 003.008\n",12); int n=r8(); int hasN=0,hasV=0; for(int i=0;i<n;i++){ int t=r8(); if(t==1)hasN=1; if(t==2)hasV=1; }
      if(hasV&&pw[0]) auth=2; else if(hasN) auth=1; else if(hasV){logs("server needs a password: put it in \\DiskA3\\dev\\vnc.pw\r\n");goto out;}
      else {logs("no supported security type\r\n");goto out;}
      B a8=(B)auth; sendall(&a8,1); }
    else { sendall("RFB 003.003\n",12); U t=r32(); if(t==1)auth=1; else if(t==2){ if(!pw[0]){logs("server needs a password: put it in \\DiskA3\\dev\\vnc.pw\r\n");goto out;} auth=2; }
      else {logs("security type not supported\r\n");goto out;} }
    if(auth==2){ B ch[16]; if(!rd(ch,16)){logs("no challenge\r\n");goto out;} vnc_auth(pw,ch); sendall(ch,16); logs("password sent\r\n"); }
    if(minor>=8||auth==2){ if(r32()!=0){logs("security failed (wrong password?)\r\n");goto out;} } }
  { B ci=1; sendall(&ci,1); int w=r16(),h=r16(); skip(16); U nl=r32(); skip(nl); if(quit)goto out; setsize(w,h);
    B pf[20]={0,0,0,0, 32,24,0,1, 0,255,0,255,0,255, 16,8,0, 0,0,0}; sendall(pf,20);
    int jqe=-32+jq_; B se[4+7*4]={2,0,0,7, 0,0,0,7, 0,0,0,5, 0,0,0,1, 0,0,0,0, 0xFF,0xFF,0xFF,0x21, 0xFF,0xFF,0xFF,(B)jqe, 0xFF,0xFF,0xFF,(B)(-256+6)}; sendall(se,sizeof se);
    request(0); }
  st_t0=F(iGetTickCount,U(*)(void))();
  while(!quit){
    pump(); FDS fs; fs.n=1; fs.fd[0]=sock; TV tv={0,15000};
    if(rbp<rbn || wsSelect(0,&fs,0,0,&tv)>0){
      int t=r8(); if(quit)break;
      if(t==0){ update(); }
      else if(t==1){ r8(); r16(); int n=r16(); skip(n*6); }
      else if(t==2){ }
      else if(t==3){ skip(3); skip(r32()); }
      else { logn("unknown msg ",t); logs("\r\n"); break; } }
    U now=F(iGetTickCount,U(*)(void))(); if(now-st_t0>=5000){ U ms=now-st_t0;
      logn("upd/5s ",st_upd); logn(" rects ",st_rects); logn(" kB/s ",st_bytes/ms); logn(" jpg ",st_jpg); logn(" jms ",st_jms); if(st_jerr){ logn(" jerr ",st_jerr); } logs("\r\n"); st_upd=st_rects=st_bytes=0; st_jpg=st_jms=st_jerr=0; st_t0=now; } }
out:
  logs("--- VNCV end\r\n"); if(sock)wsClose(sock); if(logf_)F(iCloseHandle,int(*)(U))(logf_);
  F(iShowWindow,int(*)(H,int))(g_wnd,0); return 0; }
