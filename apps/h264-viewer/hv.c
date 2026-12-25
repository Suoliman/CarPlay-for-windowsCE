/* HV.EXE - H.264 screen viewer for the HG head unit (WinCE 6, OMAP2430 DSP decode, 800x480).
   usage: HV.EXE <ip> [videoPort 7010] [f] [vncPort 5900]
     video: raw Annex-B H.264 Baseline 800x480 over TCP (from the Honor). 'f' = each access unit is prefixed by a
            4-byte big-endian length (framed mode); otherwise AUs are found from start codes (+ idle flush).
     touch: sent as VNC PointerEvents to droidVNC-NG on vncPort (no framebuffer requests, so no picture over VNC).
   Decode: VID1: (videodev.dll) VID_DECINIT type 6 -> VID_DECODE per AU -> UYVY 4:2:2 -> RGB565 on the CPU -> BitBlt.
   Hold top-left corner (60x60) 2 s to quit. Log: \DiskA3\dev\hv.log. */
typedef unsigned short wchar; typedef void* H; typedef unsigned int U; typedef unsigned char B; typedef unsigned short u16;
extern void *IAT[];
enum{iCreateWindowExW,iRegisterClassW,iDefWindowProcW,iShowWindow,iGetDC,iReleaseDC,iBeginPaint,iEndPaint,
 iCreateCompatibleDC,iCreateDIBSection,iSelectObject,iBitBlt,iPeekMessageW,iDispatchMessageW,iSleep,iCreateMutexW,iGetLastError,
 iLoadLibraryW,iGetProcAddressW,iGetTickCount,iCreateFileW,iWriteFile,iCloseHandle,iSetFilePointer,iSetForegroundWindow,iDeviceIoControl,iGlobalMemoryStatus};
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
#define SW 800
#define SH 480
typedef struct{u16 fam,port;U addr;B z[8];}SIN; typedef struct{U n;U fd[64];}FDS; typedef struct{int s,us;}TV;
static int (*wsStartup)(u16,void*); static U (*wsSocket)(int,int,int); static int (*wsConnect)(U,SIN*,int);
static int (*wsRecv)(U,void*,int,int); static int (*wsSend)(U,const void*,int,int); static int (*wsSelect)(int,FDS*,FDS*,FDS*,TV*);
static int (*wsSetsockopt)(U,int,int,const void*,int); static int (*wsClose)(U);
static H g_wnd,g_dc,g_mem; static u16*fb; static U logf_; static int quit,downT,cornerT;
static U vsock,tsock; static int tw_,th_; static U ip; static int vport=7010,tport=5900,framed;
static const wchar LOGN[]=u"\\DiskA3\\dev\\hv.log", CLS[]=u"CEH264View";
static U tick(void){ return F(iGetTickCount,U(*)(void))(); }
static void logs(const char*s){ if(!logf_)return; U n=0; while(s[n])n++; U w; F(iWriteFile,int(*)(U,const void*,U,U*,void*))(logf_,s,n,&w,0);}
static void logn(const char*s,int v){ char b[16];int i=15;b[i]=0;int neg=v<0;U u=neg?-v:v;do{b[--i]='0'+u%10;u/=10;}while(u);if(neg)b[--i]='-'; logs(s);logs(b+i);}
static void logx(const char*s,U v){ char b[11]; b[0]='0';b[1]='x'; for(int i=0;i<8;i++)b[2+i]="0123456789ABCDEF"[(v>>(28-4*i))&15]; b[10]=0; logs(s); logs(b); }
static int sendall(U s,const void*p,int n){const B*q=p;while(n>0){int k=wsSend(s,q,n,0);if(k<=0)return 0;q+=k;n-=k;}return 1;}
static int readable(U s,int us){ FDS fs; fs.n=1; fs.fd[0]=s; TV tv={0,us}; return wsSelect(0,&fs,0,0,&tv)>0; }
/* ---- DSP ---- */
static H dev; static U bin[3],bout[3]; static U cmd[139]; static U lasthr;
static int ioc(U code,void*in,U n){ U got=0,hr=0xDEAD; int ok=F(iDeviceIoControl,int(*)(H,U,void*,U,void*,U,U*,void*))(dev,code,in,n,&hr,4,&got,0); lasthr=hr; return ok && (hr==0xDEAD||hr==0); }
static int getbuf(U size,U*b){ b[0]=0;b[1]=0;b[2]=size; return ioc(0x220800,b,12)&&b[0]; }
#define INMAX 0x4A000
static int dsp_open(void){
  static const wchar vid[]={'V','I','D','1',':',0};
  dev=F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(vid,0,0,0,3,0,0); if(dev==(H)-1){logs("no VID1:\r\n");return 0;}
  if(!getbuf(INMAX,bin)||!getbuf(SW*SH*2,bout)){logs("no DSP buffers\r\n");return 0;}
  memset(cmd,0,sizeof cmd); cmd[0]=6; cmd[2]=SW; cmd[3]=SH; cmd[5]=SW; cmd[6]=SH; cmd[7]=SW*2; cmd[0x78/4]=128; cmd[0x7c/4]=128;
  if(!ioc(0x220808,cmd,556)){ logx("DECINIT failed hr ",lasthr); logs("\r\n"); return 0; }
  logs("DSP ready\r\n"); return 1; }
static void dsp_close(void){ if(dev&&dev!=(H)-1){ ioc(0x220810,cmd,556); if(bout[0])ioc(0x220804,bout,12); if(bin[0])ioc(0x220804,bin,12); F(iCloseHandle,int(*)(H))(dev);} }
/* ---- UYVY -> RGB565 (BT.601 limited range) ---- */
static int tY[256],tRV[256],tGU[256],tGV[256],tBU[256]; static u16 cR[1024],cG[1024],cB[1024];
static void mktables(void){
  for(int i=0;i<256;i++){ tY[i]=(1192*(i-16))>>10; tRV[i]=(1634*(i-128))>>10; tGU[i]=(401*(i-128))>>10; tGV[i]=(832*(i-128))>>10; tBU[i]=(2066*(i-128))>>10; }
  for(int i=0;i<1024;i++){ int v=i-384; if(v<0)v=0; if(v>255)v=255; cR[i]=(u16)((v>>3)<<11); cG[i]=(u16)((v>>2)<<5); cB[i]=(u16)(v>>3); } }
static U line[SW/2+8] __attribute__((aligned(32)));
static void rowcopy(U*d,const U*s,U nwords){ /* nwords multiple of 8: burst reads (LDM) from the DSP buffer */
  __asm__ volatile("1: ldmia %1!,{r4-r10,r12}\n stmia %0!,{r4-r10,r12}\n subs %2,%2,#8\n bne 1b" : "+r"(d),"+r"(s),"+r"(nwords) : : "r4","r5","r6","r7","r8","r9","r10","r12","memory","cc"); }
#define CV2(w) ({ U _w=(w); int u=_w&255, y0=(_w>>8)&255, v=(_w>>16)&255, y1=_w>>24; \
    int rv=tRV[v], g=tGU[u]+tGV[v], bu=tBU[u]; int a=tY[y0]+384, b=tY[y1]+384; \
    (U)(cR[a+rv]|cG[a-g]|cB[a+bu]) | ((U)(cR[b+rv]|cG[b-g]|cB[b+bu])<<16); })
static void convert_old(void){ const U*s=(const U*)bout[0]; U*d=(U*)fb; U n=SW*SH/2; while(n--){ *d++=CV2(*s); s++; } }
static void convert(void){ const U*s=(const U*)bout[0]; U*d=(U*)fb;
  for(int r=0;r<SH;r++){ rowcopy(line,s,SW/2); s+=SW/2; const U*q=line; for(int i=0;i<SW/2;i++) *d++=CV2(q[i]); } }
/* ---- stats ---- */
static U st_t0,st_bytes,st_dec,st_decms,st_show,st_cvms,st_fail,st_maxdec,st_blms; static int benched;
/* ---- window ---- */
static U st_taps,st_tsent; static int downT_prev; static void pointer(int mask,int x,int y){ if(mask&&!downT_prev){st_taps++;} downT_prev=mask; if(!tsock)return; st_tsent++; if(x<0)x=0; if(y<0)y=0; if(tw_&&x>=tw_)x=tw_-1; if(th_&&y>=th_)y=th_-1;
  B m[6]={5,(B)mask,(B)(x>>8),(B)x,(B)(y>>8),(B)y}; if(!sendall(tsock,m,6)){ wsClose(tsock); tsock=0; logs("touch link lost\r\n"); } }
static int WndProc(H h,U m,U wp,int lp){
  int x=(short)(lp&0xFFFF), y=(short)((U)lp>>16);
  if(m==15){PS ps; H dc=F(iBeginPaint,H(*)(H,PS*))(h,&ps); F(iBitBlt,int(*)(H,int,int,int,int,H,int,int,U))(dc,0,0,SW,SH,g_mem,0,0,0x00CC0020); F(iEndPaint,int(*)(H,PS*))(h,&ps); return 0;}
  if(m==0x201){ downT=1; cornerT=(x<60&&y<60)?tick():0; pointer(1,x,y); return 0;}
  if(m==0x200){ if(downT)pointer(1,x,y); if(!(x<60&&y<60))cornerT=0; return 0;}
  if(m==0x202){ downT=0; cornerT=0; pointer(0,x,y); return 0;}
  return F(iDefWindowProcW,int(*)(H,U,U,int))(h,m,wp,lp); }
static void pump(void){ MSG msg; while(F(iPeekMessageW,int(*)(MSG*,H,U,U,U))(&msg,0,0,0,1)) F(iDispatchMessageW,int(*)(MSG*))(&msg);
  if(cornerT && tick()-cornerT>2000){ logs("corner hold: quit\r\n"); quit=1; } }
static U tcp(int port){ U s=wsSocket(2,1,6); SIN a; memset(&a,0,sizeof a); a.fam=2; a.port=(u16)(((port&255)<<8)|((port>>8)&255)); a.addr=ip;
  int rb_=262144; wsSetsockopt(s,0xFFFF,0x1002,&rb_,4);
  if(wsConnect(s,&a,sizeof a)!=0){ wsClose(s); return 0; } int one=1; wsSetsockopt(s,6,1,&one,4); return s; }
/* blocking read of exactly n bytes from the touch socket (handshake only) */
static int trd(void*p,int n){ B*o=p; U t0=tick(); while(n>0){ if(!readable(tsock,200000)){ if(tick()-t0>4000)return 0; pump(); continue; } int k=wsRecv(tsock,o,n,0); if(k<=0)return 0; o+=k; n-=k; } return 1; }
static void touch_connect(void){
  tsock=tcp(tport); if(!tsock){ logs("touch: connect failed\r\n"); return; }
  B v[12]; if(!trd(v,12)) goto bad; sendall(tsock,"RFB 003.008\n",12);
  { B n; if(!trd(&n,1)||!n) goto bad; B t[32]; if(n>32||!trd(t,n)) goto bad; int ok=0; for(int i=0;i<n;i++) if(t[i]==1) ok=1; if(!ok){ logs("touch: server wants a password\r\n"); goto bad; }
    B one=1; sendall(tsock,&one,1); B r[4]; if(!trd(r,4)||r[3]) goto bad; }
  { B ci=1; sendall(tsock,&ci,1); B si[24]; if(!trd(si,24)) goto bad; tw_=(si[0]<<8)|si[1]; th_=(si[2]<<8)|si[3]; U nl=((U)si[20]<<24)|(si[21]<<16)|(si[22]<<8)|si[23];
    B nm[64]; while(nl){ U k=nl>64?64:nl; if(!trd(nm,k)) goto bad; nl-=k; } }
  logn("touch ready, fb ",tw_); logn("x",th_); logs("\r\n"); return;
bad: logs("touch: handshake failed\r\n"); wsClose(tsock); tsock=0; }
static void touch_drain(void){ if(!tsock)return; B t[256]; while(readable(tsock,0)){ int k=wsRecv(tsock,t,sizeof t,0); if(k<=0){ wsClose(tsock); tsock=0; logs("touch link closed\r\n"); return; } } }
/* ---- stream ---- */
#define SBMAX (256*1024)
static B sb[SBMAX]; static U sbn;          /* received, not yet consumed */
static B cfg[512]; static U cfgn;          /* SPS/PPS waiting to be glued to the next frame (framed mode) */
static int synced;
static int nal_type_at(const B*p,U n,U*hdr){ /* p at a start code; returns type, *hdr = offset of the NAL header byte */
  U k = (n>3&&p[2]==1)?3:4; *hdr=k; return k<n? (p[k]&31) : -1; }
static U find_sc(const B*p,U from,U n){ for(U i=from;i+3<n;i++){ if(p[i]==0&&p[i+1]==0&&(p[i+2]==1||(p[i+2]==0&&p[i+3]==1))) return i; } return n; }
static int decode_au(const B*p,U n,int show){
  if(n+cfgn>INMAX){ logn("AU too big ",n); logs("\r\n"); cfgn=0; return 0; }
  B*in=(B*)bin[0]; if(cfgn) memcpy(in,cfg,cfgn); memcpy(in+cfgn,p,n); U len=n+cfgn; cfgn=0; memset(in+len,0,64);
  cmd[0x20/4]=bin[0]; cmd[0x28/4]=len; cmd[0x2c/4]=bout[0];
  U t0=tick(); int ok=ioc(0x22080c,cmd,556); U d=tick()-t0; st_dec++; st_decms+=d; if(d>st_maxdec)st_maxdec=d;
  if(!ok){ st_fail++; if(st_fail<5){ logx("decode fail hr ",lasthr); logn(" len ",len); logs("\r\n"); } return 0; }
  if(show){ if(!benched){ benched=1; U a=tick(); convert_old(); U b=tick(); convert(); U c=tick(); logn("bench old cv ",b-a); logn(" new cv ",c-b); logs("\r\n"); }
    U t1=tick(); convert(); U t2=tick(); F(iBitBlt,int(*)(H,int,int,int,int,H,int,int,U))(g_dc,0,0,SW,SH,g_mem,0,0,0x00CC0020); st_cvms+=t2-t1; st_blms+=tick()-t2; st_show++; }
  return 1; }
/* framed mode: [u32 BE len][AU] ... */
static void process_framed(void){ U off=0;
  for(;;){ if(sbn-off<4)break; U L=((U)sb[off]<<24)|((U)sb[off+1]<<16)|((U)sb[off+2]<<8)|sb[off+3]; if(L>INMAX){ logn("bad frame len ",L); logs("\r\n"); quit=1; return; }
    if(sbn-off-4<L)break; const B*p=sb+off+4;
    /* what does it contain? */
    int hasSlice=0,hasSps=0; U i=find_sc(p,0,L); while(i<L){ U h; int t=nal_type_at(p+i,L-i,&h); if(t==1||t==5)hasSlice=1; if(t==7)hasSps=1; i=find_sc(p,i+3,L); }
    if(hasSps) synced=1;
    if(!hasSlice){ if(cfgn+L<=sizeof cfg){ memcpy(cfg+cfgn,p,L); cfgn+=L; } }
    else if(synced){ /* show only if no further complete frame is already waiting */
      U nx=off+4+L; int more=0; if(sbn-nx>=4){ U L2=((U)sb[nx]<<24)|((U)sb[nx+1]<<16)|((U)sb[nx+2]<<8)|sb[nx+3]; if(sbn-nx-4>=L2) more=1; }
      decode_au(p,L,!more); }
    off+=4+L; }
  if(off){ memmove(sb,sb+off,sbn-off); sbn-=off; } }
/* raw mode: an AU ends where the next one starts (SPS/PPS/AUD/SEI or a slice with first_mb_in_slice==0), or after an idle gap */
static U scanpos, austart; static int au_has_slice;
static void emit(U end,int show){ if(synced&&au_has_slice) decode_au(sb+austart,end-austart,show); austart=end; au_has_slice=0; }
static void process_raw(int idle){
  for(;;){ U i=find_sc(sb,scanpos,sbn); if(i>=sbn){ scanpos = sbn>4? sbn-4 : 0; if(scanpos<austart)scanpos=austart; break; }
    U h; int t=nal_type_at(sb+i,sbn-i,&h); if(t<0||i+h+1>=sbn){ scanpos=i; break; }
    int first = (t==1||t==5) && (sb[i+h+1]&0x80);
    if(au_has_slice && (first||t==6||t==7||t==8||t==9)){ /* is another complete AU already behind this one? then don't draw this one */
      emit(i, sbn-i<3000); }
    if(!synced && t==7){ synced=1; austart=i; }
    if(!synced) austart=i;
    if(t==1||t==5) au_has_slice=1;
    scanpos=i+h+1; }
  if(idle && au_has_slice && sbn>austart){ emit(sbn,1); scanpos=sbn; }
  if(austart>65536 || austart==sbn){ U k=austart; memmove(sb,sb+k,sbn-k); sbn-=k; scanpos-= (scanpos>=k)?k:scanpos; austart=0; } }
static void*WS(H d,const wchar*n){ return F(iGetProcAddressW,void*(*)(H,const wchar*))(d,n); }
__attribute__((section(".text.entry"))) int entry(H inst,H prev,wchar*cmdl,int show){
  { extern char __bss_start[],__bss_end[]; memset(__bss_start,0,(U)(__bss_end-__bss_start)); }
  F(iCreateMutexW,H(*)(void*,int,const wchar*))(0,0,CLS); if(F(iGetLastError,U(*)(void))()==183) return 9;
  logf_=(U)F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(LOGN,0x40000000,1,0,4,0,0); if(logf_==(U)-1)logf_=0; else F(iSetFilePointer,U(*)(U,int,int*,U))(logf_,0,0,2);
  logs("--- HV 0.2 start\r\n"); { U ms[8]; ms[0]=32; F(iGlobalMemoryStatus,void(*)(U*))(ms); logn("freeKB at start ",ms[3]>>10); logs("\r\n"); }
  { wchar*p=cmdl; U part=0; int k=0; while(*p==' ')p++;
    while(*p&&*p!=' '){ if(*p=='.'){ip|=part<<(8*k);k++;part=0;} else part=part*10+(*p-'0'); p++; } ip|=part<<(8*k);
    while(*p==' ')p++; if(*p>='0'&&*p<='9'){ vport=0; while(*p>='0'&&*p<='9'){vport=vport*10+(*p-'0');p++;} }
    while(*p==' ')p++; if(*p=='f'){ framed=1; p++; }
    while(*p==' ')p++; if(*p>='0'&&*p<='9'){ tport=0; while(*p>='0'&&*p<='9'){tport=tport*10+(*p-'0');p++;} } }
  logn("video port ",vport); logs(framed?" framed":" raw"); logn(" touch port ",tport); logs("\r\n");
  H ws=F(iLoadLibraryW,H(*)(const wchar*))(u"ws2.dll"); if(!ws) ws=F(iLoadLibraryW,H(*)(const wchar*))(u"winsock.dll"); if(!ws){logs("no winsock\r\n");return 2;}
  wsStartup=WS(ws,u"WSAStartup"); wsSocket=WS(ws,u"socket"); wsConnect=WS(ws,u"connect"); wsRecv=WS(ws,u"recv"); wsSend=WS(ws,u"send");
  wsSelect=WS(ws,u"select"); wsSetsockopt=WS(ws,u"setsockopt"); wsClose=WS(ws,u"closesocket");
  if(!wsStartup||!wsSocket||!wsConnect||!wsRecv||!wsSend||!wsSelect||!wsClose||!wsSetsockopt){logs("winsock missing fn\r\n");return 3;}
  B wsd[512]; wsStartup(0x0202,wsd);
  mktables(); if(!dsp_open()){ dsp_close(); goto end; }
  BMI bi; memset(&bi,0,sizeof bi); bi.size=40; bi.w=SW; bi.h=-SH; bi.planes=1; bi.bpp=16; bi.comp=3; bi.masks[0]=0xF800; bi.masks[1]=0x07E0; bi.masks[2]=0x001F;
  H sdc=F(iGetDC,H(*)(H))(0); H bmp=F(iCreateDIBSection,H(*)(H,BMI*,U,void**,H,U))(sdc,&bi,0,(void**)&fb,0,0);
  g_mem=F(iCreateCompatibleDC,H(*)(H))(sdc); F(iReleaseDC,int(*)(H,H))(0,sdc); if(!bmp||!fb){logs("no DIB\r\n");goto out;}
  F(iSelectObject,H(*)(H,H))(g_mem,bmp); memset(fb,0,SW*SH*2);
  WNDCLASS wc; memset(&wc,0,sizeof wc); wc.proc=(void*)WndProc; wc.inst=inst; wc.cls=CLS; F(iRegisterClassW,int(*)(WNDCLASS*))(&wc);
  g_wnd=F(iCreateWindowExW,H(*)(U,const wchar*,const wchar*,U,int,int,int,int,H,H,H,void*))(0x00000008,CLS,CLS,0x90000000,0,0,SW,SH,0,0,inst,0);
  if(!g_wnd){logs("no window\r\n");goto out;}
  F(iSetForegroundWindow,int(*)(H))(g_wnd); g_dc=F(iGetDC,H(*)(H))(g_wnd); pump();
  touch_connect();
  st_t0=tick(); U lastrx=tick(), lastTry=0;
  while(!quit){
    pump(); if(quit)break;
    if(!vsock){ if(tick()-lastTry>2000){ lastTry=tick(); vsock=tcp(vport); if(vsock){ logs("video connected\r\n"); sbn=0; scanpos=austart=0; au_has_slice=0; synced=0; cfgn=0; } else logs("video connect failed\r\n"); }
      if(!vsock){ F(iSleep,void(*)(U))(50); continue; } }
    if(!tsock && (tick()&0x3FFF)<60) touch_connect();
    touch_drain();
    int got=0;
    if(readable(vsock,10000)){
      if(sbn>=SBMAX){ logs("buffer full, resync\r\n"); sbn=0; scanpos=austart=0; au_has_slice=0; synced=0; cfgn=0; }
      int k=wsRecv(vsock,sb+sbn,SBMAX-sbn,0);
      if(k<=0){ logs("video closed\r\n"); wsClose(vsock); vsock=0; continue; }
      sbn+=k; st_bytes+=k; got=1; lastrx=tick(); }
    if(framed) process_framed(); else process_raw(!got && tick()-lastrx>=30);
    U now=tick(); if(now-st_t0>=5000){ U ms=now-st_t0;
      logn("5s: kB/s ",st_bytes/ms); logn(" dec ",st_dec); logn(" decms ",st_dec?st_decms/st_dec:0); logn(" max ",st_maxdec); logn(" shown ",st_show); logn(" cvms ",st_show?st_cvms/st_show:0); logn(" blms ",st_show?st_blms/st_show:0); logn(" taps ",st_taps); logn(" sent ",st_tsent); { U ms[8]; ms[0]=32; F(iGlobalMemoryStatus,void(*)(U*))(ms); logn(" freeKB ",ms[3]>>10); }
      if(st_fail){ logn(" fail ",st_fail); } logs(tsock?" touch ok\r\n":" no touch\r\n");
      st_bytes=st_dec=st_decms=st_show=st_cvms=st_fail=st_maxdec=st_blms=st_taps=st_tsent=0; st_t0=now; } }
out:
  dsp_close();
end:
  logs("--- HV end\r\n"); if(vsock)wsClose(vsock); if(tsock)wsClose(tsock); if(logf_)F(iCloseHandle,int(*)(U))(logf_);
  if(g_wnd)F(iShowWindow,int(*)(H,int))(g_wnd,0); return 0; }
