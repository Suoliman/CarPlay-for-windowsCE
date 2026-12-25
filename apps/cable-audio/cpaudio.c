/* CPAUDIO.EXE 0.5 (0.5 = adaptive resampling: the car plays ~6% slower than 44.1 kHz, so 0.4 cut 20 ms pieces (skips). 0.5 stretches the sound with linear interpolation, ratio steered by queue level (target 350 ms); 0.4 = wave buffers 16-byte aligned: in 0.2/0.3 pcm[] sat at an ODD address so waveOutPrepareHeader failed rc 11 on every buffer = silence; 0.3 = logs peak level of received PCM and of queued buffers): plays CarPlay sound that the phone app serves on its port 7015,
   reached through USBLINK 0.15 at car 127.0.0.1:7015. Protocol: README.md (packets 'AUD1', rate, ch, bits, len, PCM s16le).
   Plays with waveOut 44100 Hz stereo 16-bit. Log \DiskA3\dev\cpaudio.log. Stop: create \DiskA3\dev\castop.txt.
   Only one copy runs (mutex). Never changes any volume. */
typedef unsigned short wchar; typedef void* H; typedef unsigned int U; typedef unsigned short W; typedef unsigned char B;
extern void *IAT[];
enum{iCreateFileW,iWriteFile,iCloseHandle,iSleep,iGetTickCount,iLoadLibraryW,iGetProcAddressW,iCreateMutexW,iGetLastError,
 iGetFileAttributesW,iOpen,iPrep,iWrite,iUnprep,iClose,iReset};
#define F(i,T) ((T)IAT[i])
void *memset(void*d,int c,U n){B*p=d;while(n--)*p++=(B)c;return d;}
void *memcpy(void*d,const void*s,U n){B*p=d;const B*q=s;while(n--)*p++=*q++;return d;}
unsigned long long __aeabi_uidivmod(U a,U b){U q=0,r=0;for(int i=31;i>=0;i--){r=(r<<1)|((a>>i)&1);if(r>=b){r-=b;q|=1u<<i;}}return ((unsigned long long)r<<32)|q;}
U __aeabi_uidiv(U a,U b){return (U)__aeabi_uidivmod(a,b);}
extern char __bss_start[],__bss_end[];
static U tick(void){return F(iGetTickCount,U(*)(void))();}
static void slp(U ms){F(iSleep,void(*)(U))(ms);}
/* ---- log ---- */
static H lf=(H)-1; static U logged;
static char lb[256]; static int ln;
static void lflush(void){U w; if(ln&&lf!=(H)-1&&logged<300000){F(iWriteFile,int(*)(H,const void*,U,U*,void*))(lf,lb,ln,&w,0); logged+=ln;} ln=0;}
static void pc(char c){ if(ln>=250)lflush(); lb[ln++]=c; }
static void ps(const char*s){while(*s)pc(*s++);}
static void pd(U v){char b[12];int i=11;b[i]=0;do{b[--i]='0'+(char)(v-(v/10)*10);v/=10;}while(v);ps(b+i);}
static void L(const char*s){ pd(tick()); pc(' '); ps(s); }
static void E(void){ pc('\r'); pc('\n'); lflush(); }
/* ---- winsock (loaded at run time) ---- */
typedef struct{W fam,port;U addr;B z[8];}SIN;
typedef struct{U n; int a[64];}FDS; typedef struct{int s,us;}TV;
static int (*wsStartup)(W,void*); static int (*wsSocket)(int,int,int); static int (*wsConnect)(int,SIN*,int);
static int (*wsRecv)(int,void*,int,int); static int (*wsClosesock)(int); static int (*wsSelect)(int,FDS*,FDS*,FDS*,TV*);
static int (*wsSetsockopt)(int,int,int,const void*,int);
static void* gp(H m,const wchar*n){ return F(iGetProcAddressW,void*(*)(H,const wchar*))(m,n); }
static int ws_init(void){ H m=F(iLoadLibraryW,H(*)(const wchar*))(L"ws2.dll"); if(!m) m=F(iLoadLibraryW,H(*)(const wchar*))(L"winsock.dll"); if(!m) return 0;
  wsStartup=gp(m,L"WSAStartup"); wsSocket=gp(m,L"socket"); wsConnect=gp(m,L"connect"); wsRecv=gp(m,L"recv");
  wsClosesock=gp(m,L"closesocket"); wsSelect=gp(m,L"select"); wsSetsockopt=gp(m,L"setsockopt");
  if(!wsStartup||!wsSocket||!wsConnect||!wsRecv||!wsClosesock||!wsSelect) return 0;
  static B wd[512]; return wsStartup(0x0202,wd)==0; }
/* ---- audio ring ---- */
#define RING 131072u /* ~0.74 s at 176400 B/s */
#define RMASK (RING-1)
static B ring[RING] __attribute__((aligned(16))); static U rd,wr; /* byte counters, used = wr-rd */
#define BPS 176400u
#define START (BPS*7/20)   /* 350 ms before playback starts (= TARGET) */
#define HIGH  (BPS*13/20)  /* safety only: over 650 ms queued (ring holds ~720), drop 20 ms per loop */
#define TARGET (BPS*7/20)  /* 350 ms: total queue (ring + wave buffers) the rate controller aims for */
#define NB 8
#define CH 4096u           /* ~23 ms per waveOut buffer */
typedef struct{char*data;U len,rec,user,flags,loops;void*next;U res;}WHDR;
typedef struct{W tag,ch;U rate,bps;W align,bits,cb;}WFX;
static volatile WHDR hd[NB]; static B pcm[NB][CH] __attribute__((aligned(16))); static int queued[NB];
static H wo; static int playing, starving;
static U frac; static int errf, resync=1; static int integ=0; /* start at 1:1 (logs 23:55+: car plays ~176 KB/s = the input rate) */ static int ratio=65536; static int rmin=1<<30, rmax; /* input frames per output frame, Q16 */
static U st_peak_in, st_peak_out, st_nz, st_pfail, st_wfail, st_lastrc;
static U st_in, st_pk, st_under, st_drop, st_bad, st_play, st_ka;
static void ring_put(const B*p,U n){ for(U i=0;i<n;i++) ring[(wr+i)&RMASK]=p[i]; wr+=n; if(wr-rd>RING-CH){ U over=((wr-rd)-(RING-CH)+3u)&~3u; rd+=over; st_drop+=over; } }
static int nq(void){ int k=0; for(int i=0;i<NB;i++) if(queued[i]&&!(hd[i].flags&1)) k++; return k; }
static void wo_close(const char*why){ if(!wo) return; F(iReset,U(*)(H))(wo); for(int i=0;i<NB;i++){ if(queued[i]||hd[i].flags){ F(iUnprep,U(*)(H,WHDR*,U))(wo,(WHDR*)&hd[i],sizeof(WHDR)); } queued[i]=0; }
  rd=wr&~3u; if(rd>wr) rd=wr;
  U r=F(iClose,U(*)(H))(wo); if(r){ F(iReset,U(*)(H))(wo); r=F(iClose,U(*)(H))(wo); } wo=0; playing=0; L("sound output closed ("); ps(why); ps("), close rc "); pd(r); E(); }
static U nextopen;
static void wo_open(void){ WFX f; f.tag=1; f.ch=2; f.rate=44100; f.bits=16; f.align=4; f.bps=BPS; f.cb=0; H h=0;
  U r=F(iOpen,U(*)(H*,U,WFX*,U,U,U))(&h,0xFFFFFFFF,&f,0,0,0);
  if(r){ static U nfail; if(nfail<10||nfail%30==0){ L("waveOutOpen failed rc "); pd(r); ps(", retry in 2 s, failures "); pd(nfail+1); E(); } nfail++; nextopen=tick()+2000; return; }
  wo=h; memset((void*)hd,0,sizeof hd); memset(queued,0,sizeof queued); playing=1; starving=0; resync=1; L("sound output open 44100 Hz stereo"); E(); }
static void feed(void){
  if(!wo) return;
  for(int i=0;i<NB;i++){
    if(queued[i]&&!(hd[i].flags&1)) continue;           /* still playing */
    if(queued[i]){ F(iUnprep,U(*)(H,WHDR*,U))(wo,(WHDR*)&hd[i],sizeof(WHDR)); queued[i]=0; }
    if(starving){ if(wr-rd<START) continue; starving=0; resync=1; }
    { U needb=(((76000u*(CH/4u))>>16)+3u)*4u;           /* input bytes this buffer may use at the highest ratio */
      if(wr-rd<needb){ if(nq()==0){ starving=1; st_under++; } continue; } }
    /* rate controller: runs only when a buffer is really filled */
    { int err=(int)(wr-rd)+nq()*(int)CH-(int)TARGET;   /* bytes above target queue (ring + queued wave buffers) */
      if(resync){ errf=err; resync=0; }
      errf+=(err-errf)>>4;                                /* smooth out packet-size jumps */
      integ+=errf>>12; if(integ>9000)integ=9000; if(integ<-9000)integ=-9000;   /* slow: learns the car's clock */
      int p=errf>>3; if(p>1500)p=1500; if(p<-1500)p=-1500;                     /* fast: holds the queue (max +-2.3%) */
      ratio=65536+integ+p; if(ratio<56000)ratio=56000; if(ratio>76000)ratio=76000;
      if(ratio<rmin)rmin=ratio; if(ratio>rmax)rmax=ratio; }
    { short*o=(short*)pcm[i]; U used0=rd;
      for(U k=0;k<CH/4u;k++){
        U a=rd&RMASK, b=(rd+4u)&RMASK;
        for(int c=0;c<2;c++){
          int s0=(short)(ring[a+2*c]|ring[a+2*c+1]<<8), s1=(short)(ring[b+2*c]|ring[b+2*c+1]<<8);
          o[2*k+c]=(short)(s0+(((s1-s0)*(int)(frac>>1))>>15)); }
        frac+=(U)ratio; rd+=(frac>>16)*4u; frac&=0xFFFFu; }
      st_play+=rd-used0; }
    for(U k=0;k+1<CH;k+=2){ int v=(short)(pcm[i][k]|pcm[i][k+1]<<8); if(v<0)v=-v; if((U)v>st_peak_out)st_peak_out=(U)v; }
    memset((void*)&hd[i],0,sizeof(WHDR)); hd[i].data=(char*)pcm[i]; hd[i].len=CH;
    { U rc=F(iPrep,U(*)(H,WHDR*,U))(wo,(WHDR*)&hd[i],sizeof(WHDR)); if(rc){ st_pfail++; st_lastrc=rc; continue; } }
    { U rc=F(iWrite,U(*)(H,WHDR*,U))(wo,(WHDR*)&hd[i],sizeof(WHDR)); if(rc){ st_wfail++; st_lastrc=rc; } if(rc){ F(iUnprep,U(*)(H,WHDR*,U))(wo,(WHDR*)&hd[i],sizeof(WHDR)); continue; } }
    queued[i]=1; }
}
/* ---- stream parser ---- */
static B hdr[16]; static U hn, need, skip;
static int parse(const B*p,U n){ /* returns 0 on protocol error */
  while(n){
    if(need==0&&skip==0){ U k=16-hn; if(k>n)k=n; memcpy(hdr+hn,p,k); hn+=k; p+=k; n-=k; if(hn<16) break; hn=0;
      if(hdr[0]!='A'||hdr[1]!='U'||hdr[2]!='D'||hdr[3]!='1') return 0;
      U rate=hdr[4]|hdr[5]<<8|hdr[6]<<16|(U)hdr[7]<<24, ch=hdr[8]|hdr[9]<<8, bits=hdr[10]|hdr[11]<<8, len=hdr[12]|hdr[13]<<8|hdr[14]<<16|(U)hdr[15]<<24;
      if(len>65536) return 0; st_pk++; if(len==0){ st_ka++; continue; }
      if(rate!=44100||ch!=2||bits!=16||(len&3)){ if(st_bad++<5){ L("unsupported format, rate "); pd(rate); ps(" ch "); pd(ch); ps(" bits "); pd(bits); ps(" len "); pd(len); E(); } skip=len; }
      else need=len; continue; }
    if(skip){ U k=skip<n?skip:n; skip-=k; p+=k; n-=k; continue; }
    U k=need<n?need:n; { for(U j=(need&1u);j+1<k;j+=2){ int v=(short)(p[j]|p[j+1]<<8); if(v<0)v=-v; if((U)v>st_peak_in)st_peak_in=(U)v; if(v)st_nz++; } } ring_put(p,k); need-=k; p+=k; n-=k; st_in+=k; }
  return 1; }
static wchar STOPF[]=L"\\DiskA3\\dev\\castop.txt";
static B rx[16384] __attribute__((aligned(16)));
__attribute__((section(".text.entry"))) int entry(H inst,H prev,wchar*cmd,int show){
  memset(__bss_start,0,__bss_end-__bss_start);
  F(iCreateMutexW,H(*)(void*,int,const wchar*))(0,0,L"HG_CPAUDIO"); if(F(iGetLastError,U(*)(void))()==183) return 1;
  lf=F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(L"\\DiskA3\\dev\\cpaudio.log",0x40000000,1,0,2,0,0);
  L("CPAUDIO 0.5 start (127.0.0.1:7015, 44100 Hz stereo)"); E();
  if(!ws_init()){ L("winsock not available, exit"); E(); return 2; }
  int s=-1; U lastrx=0, nexttry=0, backoff=2000, lastdata=tick(), laststat=tick(), lastchk=0, conn_t=0;
  for(;;){
    U now=tick();
    if(now-lastchk>1000){ lastchk=now; if(F(iGetFileAttributesW,U(*)(const wchar*))(STOPF)!=0xFFFFFFFF){ L("stop file found, exit"); E(); break; } }
    if(s<0&&(int)(now-nexttry)>=0){
      s=wsSocket(2,1,6); SIN a; memset(&a,0,sizeof a); a.fam=2; a.port=(W)((7015>>8)|((7015&255)<<8)); a.addr=0x0100007F;
      if(s>=0&&wsConnect(s,&a,sizeof a)==0){ conn_t=now; lastrx=now; hn=need=skip=0; L("connected to 127.0.0.1:7015"); E(); }
      else { if(s>=0) wsClosesock(s); s=-1; nexttry=now+backoff; backoff*=2; if(backoff>30000) backoff=30000; } }
    if(s>=0){ FDS f; f.n=1; f.a[0]=s; TV tv; tv.s=0; tv.us=playing?5000:50000;
      int r=wsSelect(0,&f,0,0,&tv);
      if(r>0){ int k=wsRecv(s,rx,sizeof rx,0);
        if(k<=0){ L(k==0?"stream closed by the other side":"stream recv error"); ps(", was open ms "); pd(tick()-conn_t); E();
          wsClosesock(s); s=-1; U up=tick()-conn_t; if(up>10000) backoff=2000; nexttry=tick()+backoff; backoff*=2; if(backoff>30000) backoff=30000; wr&=~3u; }
        else { U before=st_in; lastrx=tick(); if(!parse(rx,(U)k)){ L("bad packet header, reconnect"); E(); wsClosesock(s); s=-1; nexttry=tick()+2000; wr&=~3u; } else if(st_in!=before) lastdata=tick(); } }
      else if(r<0){ L("select error, reconnect"); E(); wsClosesock(s); s=-1; nexttry=tick()+2000; wr&=~3u; }
      else if(tick()-lastrx>5000){ L("nothing received for 5 s, reconnect"); E(); wsClosesock(s); s=-1; nexttry=tick()+2000; wr&=~3u; } }
    else slp(50);
    now=tick();
    if(wr-rd>HIGH){ U cut=BPS/50; cut&=~3u; rd+=cut; st_drop+=cut; } /* 20 ms steps */
    if(!wo&&wr-rd>=START&&(int)(now-nextopen)>=0) wo_open();
    if(!wo&&wr-rd>=START&&(int)(now-nextopen)<0){ rd=wr&~3u; }
    feed();
    if(wo&&now-lastdata>2000&&nq()==0) wo_close("no sound for 2 s");
    if(now-laststat>=10000){ laststat=now; L("stats 10s: in "); pd(st_in); ps(" B, played "); pd(st_play); ps(" B, packets "); pd(st_pk); ps(" (keepalive "); pd(st_ka);
      ps("), underruns "); pd(st_under); ps(", dropped "); pd(st_drop); ps(" B, queued ms "); pd((wr-rd)/176); ps(", link "); ps(s>=0?"up":"down"); ps(wo?", playing":", idle"); ps(", peak in "); pd(st_peak_in); ps(" nonzero samples "); pd(st_nz); ps(" peak out "); pd(st_peak_out); ps(", prep fail "); pd(st_pfail); ps(" write fail "); pd(st_wfail); ps(" last rc "); pd(st_lastrc); ps(", rate x1000 now "); pd(((U)ratio*1000u)>>16); if(rmax){ ps(" min "); pd(((U)rmin*1000u)>>16); ps(" max "); pd(((U)rmax*1000u)>>16); } E(); rmin=1<<30; rmax=0; st_peak_in=st_peak_out=st_nz=st_pfail=st_wfail=0;
      st_in=st_play=st_pk=st_ka=st_under=st_drop=0; }
  }
  wo_close("exit"); if(s>=0) wsClosesock(s); lflush(); if(lf!=(H)-1) F(iCloseHandle,int(*)(H))(lf); return 0; }
