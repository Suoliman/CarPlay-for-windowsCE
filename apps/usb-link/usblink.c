/* USBLINK.DLL 0.16 - USB cable link between a Windows CE 6 head unit and an Android phone.

   A USB *client driver* loaded by the CE USB stack (registry key Drivers\USB\LoadClients\<vendor id>\Default\Default\USBLINK,
   written by REGLINK.EXE). It speaks ADB, so the car behaves like a computer running "adb forward" and the phone needs no
   extra app, only USB debugging switched on.

   1. Phone attaches -> find its ADB interface (class FF/42/01) -> log in with our own RSA key (adbkey.h, make yours with
      tools/make_adbkey.py). First time only: tap "Always allow" on the phone.
   2. Every TCP connection a car program makes to 127.0.0.1:<port> becomes an ADB stream "tcp:<port>" on the phone:
        7011 -> 7011   video (H.264)          7013 -> 7013   touch
        8081 -> 18080  internet forwarder     7015 -> 7015   sound (PCM)
   Log: \DiskA3\dev\usblink.log
   Exports: USBDeviceAttach, USBInstallDriver, USBUnInstallDriver (CE USB stack), LinkSelfTest (user-mode test, ULTEST.EXE).
   "Honor" in names and log lines = the Android phone (an Honor Play, Android 9, on the reference car).
   Numbers like "0.14:" in comments are the version where that lesson was learned. */
typedef unsigned short wchar; typedef void* H; typedef unsigned int U; typedef unsigned char B; typedef unsigned short u16;
extern void *IAT[];
enum{iCreateThread,iSleep,iCreateFileW,iWriteFile,iCloseHandle,iSetFilePointer,iGetTickCount,iLoadLibraryW,iGetProcAddressW,
 iInitializeCriticalSection,iEnterCriticalSection,iLeaveCriticalSection,iCreateDirectoryW,iRemoveDirectoryW,iReadFile,iGetLastError,iDeleteFileW,iMoveFileW};
#define F(i,T) ((T)IAT[i])
void *memset(void*d,int c,U n){B*p=d;while(n--)*p++=(B)c;return d;}
void *memcpy(void*d,const void*s,U n){B*p=d;const B*q=s;while(n--)*p++=*q++;return d;}
void *memmove(void*d,const void*s,U n){B*p=d;const B*q=s;if(p<q){while(n--)*p++=*q++;}else{p+=n;q+=n;while(n--)*--p=*--q;}return d;}
unsigned long long __aeabi_uidivmod(U a,U b){U q=0,r=0;for(int i=31;i>=0;i--){r=(r<<1)|((a>>i)&1);if(r>=b){r-=b;q|=1u<<i;}}return ((unsigned long long)r<<32)|q;}
U __aeabi_uidiv(U a,U b){return (U)__aeabi_uidivmod(a,b);}

/* ---------- log ---------- */
typedef struct{U a[6];}CS; static CS logcs, outcs; static int cs_ok;
static const wchar LOGN[]=u"\\DiskA3\\dev\\usblink.log";
/* USBGUARD 1.4 skips its USB port power-cycles while \\DiskB exists (it thinks a USB stick is mounted).
   We create that folder while the Honor is attached and remove it on unplug. */
static const wchar DISKB[]=u"\\DiskB";
/* 0.8: Honor shell commands at each login. One command per line in \DiskA3\dev\honorcmd.txt ('#' = comment);
   if the file is missing the built-in default opens our DiPlay when nothing listens on port 7011 (0x1B63).
   A line starting with '!' is a raw ADB service instead of a shell command (e.g. !tcpip:5555 = wireless ADB on;
   note that restarts adbd and drops the cable link for a few seconds). Output goes to \DiskA3\dev\honorout.txt. */
static const wchar CMDN[]=u"\\DiskA3\\dev\\honorcmd.txt";
static const wchar OUTN[]=u"\\DiskA3\\dev\\honorout.txt";
/* 0.16: commands ON DEMAND while the cable is in. After the login commands, the same thread checks
   \DiskA3\dev\honornow.txt every second. When it exists and its size stayed the same for one check, it is read,
   deleted, and run like honorcmd.txt (one shell line each, '!' = raw ADB service, '#' = comment, a line
   "@N cmd" gives cmd N seconds instead of 30, max 600). Output: \DiskA3\dev\honornow.out, rewritten each run,
   first line "== run K ==", last line "== done K ==". Output above 512 KB per run is dropped ("[output cut]"). */
static const wchar NOWN[]=u"\\DiskA3\\dev\\honornow.txt";
static const wchar NOWO[]=u"\\DiskA3\\dev\\honornow.out";
static const wchar NOWR[]=u"\\DiskA3\\dev\\honornow.run"; /* the file is renamed to this before it is read, so a new honornow.txt can arrive meanwhile */
static const wchar*volatile curout=OUTN; static volatile U outbytes, outcap=0xFFFFFFFF; static volatile int outcut;
/* Android package to open when nothing serves port 7011 yet: change it to your own CarPlay app build */
#define PHONE_APP "com.shihab.diplay.hudtest"
static const char DEFCMD[]="grep -qi ':1B63 0' /proc/net/tcp6 /proc/net/tcp && echo DiPlay already serving 7011 || monkey -p " PHONE_APP " -c android.intent.category.LAUNCHER 1\n";
static void fapp(const wchar*fn,const void*d,U n){
  if(cs_ok)F(iEnterCriticalSection,void(*)(CS*))(&logcs);
  H f=F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(fn,0x40000000,1,0,4/*OPEN_ALWAYS*/,0x80,0);
  if(f!=(H)-1){ F(iSetFilePointer,U(*)(H,int,int*,U))(f,0,0,2); U w; F(iWriteFile,int(*)(H,const void*,U,U*,void*))(f,d,n,&w,0); F(iCloseHandle,int(*)(H))(f);}
  if(cs_ok)F(iLeaveCriticalSection,void(*)(CS*))(&logcs);
}
static void logs(const char*s){
  if(cs_ok)F(iEnterCriticalSection,void(*)(CS*))(&logcs);
  H f=F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(LOGN,0x40000000,1,0,4/*OPEN_ALWAYS*/,0x80,0);
  if(f!=(H)-1){ F(iSetFilePointer,U(*)(H,int,int*,U))(f,0,0,2); U n=0;while(s[n])n++; U w; F(iWriteFile,int(*)(H,const void*,U,U*,void*))(f,s,n,&w,0); F(iCloseHandle,int(*)(H))(f);}
  if(cs_ok)F(iLeaveCriticalSection,void(*)(CS*))(&logcs);
}
static char *ap(char*o,const char*s){while(*s)*o++=*s++;*o=0;return o;}
static char *apn(char*o,U v){char b[12];int i=11;b[i]=0;do{b[--i]='0'+v%10;v/=10;}while(v);return ap(o,b+i);}
static char *aph(char*o,U v,int n){for(int k=n-1;k>=0;k--)*o++="0123456789ABCDEF"[(v>>(4*k))&15];*o=0;return o;}
static void logv(const char*a,U v,const char*b){char l[200],*o=l;o=apn(o,F(iGetTickCount,U(*)(void))());o=ap(o," ");o=ap(o,a);o=apn(o,v);o=ap(o,b?b:"");o=ap(o,"\r\n");logs(l);}
static void logx(const char*a,U v){char l[200],*o=l;o=apn(o,F(iGetTickCount,U(*)(void))());o=ap(o," ");o=ap(o,a);o=aph(o,v,8);o=ap(o,"\r\n");logs(l);}
static void log1(const char*a){logv(a,0,0);} /* prints a then 0 - keep messages ending with ' ' readable */
/* 0.9: every thread we start is counted, so an unplug can wait until they have all left our code: the CE USB stack
   unloads this DLL after USB_CLOSE_DEVICE, and a thread still inside it (or a listening socket it owned) would be
   orphaned. In 0.8 an orphaned 127.0.0.1:7011 socket swallowed the viewer's connections after a re-plug. */
static volatile int nthr; typedef struct{void*fn;void*arg;}TA; static TA tas[32]; static U tai; static CS thrcs;
static void nadd(int d){ F(iEnterCriticalSection,void(*)(CS*))(&thrcs); nthr+=d; F(iLeaveCriticalSection,void(*)(CS*))(&thrcs); }
static U tramp(void*p){ TA*t=(TA*)p; U(*fn)(void*)=(U(*)(void*))t->fn; void*a=t->arg; U r=fn(a); nadd(-1); return r; }
static H thread(void*fn,void*arg){ F(iEnterCriticalSection,void(*)(CS*))(&thrcs); U i=(tai++)&31; tas[i].fn=fn; tas[i].arg=arg; nthr++; F(iLeaveCriticalSection,void(*)(CS*))(&thrcs);
  H h=F(iCreateThread,H(*)(void*,U,void*,void*,U,U*))(0,0,(void*)tramp,&tas[i],0,0); if(!h) nadd(-1); return h; }
static void slp(U ms){F(iSleep,void(*)(U))(ms);}

/* ---------- winsock (loaded at run time, like VNCV) ---------- */
typedef struct{u16 fam,port;U addr;B z[8];}SIN;
static int (*wsStartup)(u16,void*); static int (*wsSocket)(int,int,int); static int (*wsBind)(int,SIN*,int); static int (*wsListen)(int,int);
static int (*wsAccept)(int,SIN*,int*); static int (*wsRecv)(int,void*,int,int); static int (*wsSend)(int,const void*,int,int);
static int (*wsSetsockopt)(int,int,int,const void*,int); static int (*wsClose)(int); static int (*wsErr)(void);
static int ws_ok;
static int ws_init(void){
  if(ws_ok) return 1;
  H ws=F(iLoadLibraryW,H(*)(const wchar*))(u"ws2.dll"); if(!ws){log1("ws2.dll load failed ");return 0;}
  #define WS(n) F(iGetProcAddressW,void*(*)(H,const wchar*))(ws,n)
  wsStartup=WS(u"WSAStartup"); wsSocket=WS(u"socket"); wsBind=WS(u"bind"); wsListen=WS(u"listen"); wsAccept=WS(u"accept");
  wsRecv=WS(u"recv"); wsSend=WS(u"send"); wsErr=WS(u"WSAGetLastError"); wsSetsockopt=WS(u"setsockopt"); wsClose=WS(u"closesocket");
  if(!wsStartup||!wsSocket||!wsBind||!wsListen||!wsAccept||!wsRecv||!wsSend||!wsClose){log1("ws2 functions missing ");return 0;}
  B wd[512]; int r=wsStartup(0x0202,wd); if(r){logv("WSAStartup error ",r,0);return 0;}
  ws_ok=1; return 1;
}
static u16 hs(u16 v){return (u16)((v>>8)|(v<<8));}

/* ---------- USB stack interface (usbdi.h layout: dwCount then function pointers) ---------- */
typedef struct{U dwCount; void *f[45];}UF;
enum{fGetUSBDVersion,fOpenClientRegistryKey,fRegisterNotificationRoutine,fUnRegisterNotificationRoutine,fLoadGenericInterfaceDriver,
 fTranslateStringDesc,fFindInterface,fGetFrameNumber,fGetFrameLength,fTakeFrameLengthControl,fReleaseFrameLengthControl,fSetFrameLength,
 fGetDeviceInfo,fIssueVendorTransfer,fGetInterface,fSetInterface,fGetDescriptor,fSetDescriptor,fSetFeature,fClearFeature,fGetStatus,
 fSyncFrame,fOpenPipe,fAbortPipeTransfers,fResetPipe,fClosePipe,fIsPipeHalted,fIssueControlTransfer,fIssueBulkTransfer,
 fIssueInterruptTransfer,fIssueIsochTransfer,fIsTransferComplete,fGetTransferStatus,fGetIsochResults,fAbortTransfer,fCloseTransfer,
 fResetDefaultPipe,fIsDefaultPipeHalted,fDisableDevice};
#define UFN(i,T) ((T)uf->f[i])
#define USB_IN 0x80
#define USB_SEND_TO_DEVICE 0x1000
#define USB_SEND_TO_ENDPOINT 0x4000
#define USB_SHORT_OK 0x200
typedef struct{B bmRequestType,bRequest; u16 wValue,wIndex,wLength;}REQ;
/* USB_DEVICE: dwCount@0, USB_DEVICE_DESCRIPTOR(18, packed)@4, lpConfigs@24, lpActiveConfig@28
   USB_CONFIGURATION: dwCount@0, desc(9)@4, lpvExtended@16, dwNumInterfaces@20, lpInterfaces@24 (size 28)
   USB_INTERFACE: dwCount@0, desc(9)@4, lpvExtended@16, lpEndpoints@20 (size 24)
   USB_ENDPOINT: dwCount@0, desc(7)@4, lpvExtended@12 (size 16) */

static int xfer_wait(const UF*uf,void*t,U*got){ /* synchronous transfers: already done when the call returns */
  if(!t) return -1; U n=0,e=0; UFN(fGetTransferStatus,int(*)(void*,U*,U*))(t,&n,&e); UFN(fCloseTransfer,int(*)(void*))(t);
  if(got)*got=n; return (int)e;
}
static int vendor(const UF*uf,H dev,int in,B req,u16 val,u16 idx,void*buf,u16 len,U*got){
  REQ r; r.bmRequestType=in?0xC0:0x40; r.bRequest=req; r.wValue=val; r.wIndex=idx; r.wLength=len;
  void*t=UFN(fIssueVendorTransfer,void*(*)(H,void*,void*,U,REQ*,void*,U))(dev,0,0,in?USB_IN:0,&r,buf,0);
  return xfer_wait(uf,t,got);
}


#include "adbkey.h"
#include "rsa.h"
/* ---------- ADB over USB ---------- */
#define A_CNXN 0x4e584e43
#define A_AUTH 0x48545541
#define A_OPEN 0x4e45504f
#define A_OKAY 0x59414b4f
#define A_CLSE 0x45534c43
#define A_WRTE 0x45545257
#define NCH 16
static volatile int live, connected; static const UF*Uf; static void*pin,*pout; static U sess; static int auth_tries;
typedef struct{ volatile int sock; volatile U remote; volatile int ready; U sess; volatile U id; U port; U tocar; volatile int busy; U t0; }ST;
static CS slotcs; static int rr; /* 0.12b: slot claim/close under one lock; a slot is reused only after its thread left (busy=0) */
static U nextid, nrej, nclse; /* 0.12: ADB local ids are never reused quickly (stale CLSE/WRTE of a closed stream must not hit the new one) */
static ST st[NCH];
static int usb_out(const void*d,U n){ if(!live||!pout) return 0; const UF*uf=Uf;
  void*t=UFN(fIssueBulkTransfer,void*(*)(void*,void*,void*,U,U,void*,U))(pout,0,0,0,n,(void*)d,0);
  U got=0; int e=xfer_wait(uf,t,&got); if(e||got!=n){ logv("USB write error ",e,0); return 0; } return 1; }
static U xcb(void*p){ return 0; }
/* write with timeout (ms): 1 ok, 0 error, -2 timed out (transfer aborted) */
static U lastgot;
static int usb_out_to(const void*d,U n,U ms){ lastgot=0; if(!live||!pout) return 0; const UF*uf=Uf;
  void*t=UFN(fIssueBulkTransfer,void*(*)(void*,void*,void*,U,U,void*,U))(pout,(void*)xcb,0,0,n,(void*)d,0);
  if(!t) return 0;
  for(U w=0;!UFN(fIsTransferComplete,int(*)(void*))(t);){ if(w>=ms||!live){ U g=0,e=0; UFN(fGetTransferStatus,int(*)(void*,U*,U*))(t,&g,&e); lastgot=g; UFN(fAbortTransfer,int(*)(void*,U))(t,0); UFN(fCloseTransfer,int(*)(void*))(t); return -2; } U d=w<50?1:10; slp(d); w+=d; } /* 0.14: poll fast first (OKAYs and taps must not wait 20 ms) */
  U got=0,e=0; UFN(fGetTransferStatus,int(*)(void*,U*,U*))(t,&got,&e); UFN(fCloseTransfer,int(*)(void*))(t); lastgot=got;
  return (e==0&&got==n)?1:0; }
static H gdev; static int resets; static const void*geout;
static int usb_in(void*d,U n,U*got){ const UF*uf=Uf;
  void*t=UFN(fIssueBulkTransfer,void*(*)(void*,void*,void*,U,U,void*,U))(pin,0,0,USB_IN|USB_SHORT_OK,n,d,0);
  return xfer_wait(uf,t,got); }
static U nwto; static volatile int wdead; /* 0.14: after one failed write the ADB framing is unknown: the link is dead until replug */
static B obuf[1024+512] __attribute__((aligned(512))); static U ohdr[8] __attribute__((aligned(512)));
static int adb_send(U cmd,U a0,U a1,const void*data,U n){
  if(wdead||n>1024) return 0;
  const UF*uf=Uf;
  U sum=0; const B*p=data; for(U i=0;i<n;i++) sum+=p[i];
  F(iEnterCriticalSection,void(*)(CS*))(&outcs); /* every write has a 3 s limit; buffers are static (an aborted transfer must not touch a freed stack) */
  if(wdead){ F(iLeaveCriticalSection,void(*)(CS*))(&outcs); return 0; }
  ohdr[0]=cmd; ohdr[1]=a0; ohdr[2]=a1; ohdr[3]=n; ohdr[4]=sum; ohdr[5]=cmd^0xFFFFFFFF;
  for(U i=0;i<n;i++) obuf[i]=p[i];
  int part=0; int r=usb_out_to(ohdr,24,3000); if(r==1&&n){ part=1; r=usb_out_to(obuf,n,3000); }
  if(r!=1&&live){ U g=lastgot; wdead=1; live=0; connected=0;
    if(pin) UFN(fAbortPipeTransfers,int(*)(void*,U))(pin,0); /* wake the reader so it closes every stream */
    F(iLeaveCriticalSection,void(*)(CS*))(&outcs);
    logv(r==-2?"USB write timed out after 3 s, part (0 header, 1 data) ":"USB write error, part (0 header, 1 data) ",(U)part,0);
    logv("  message bytes ",n,0); logv("  bytes that went out ",g,0); logv("  command ",cmd,0);
    log1("link down after a write failure - unplug and replug the Honor ");
    return 0; }
  F(iLeaveCriticalSection,void(*)(CS*))(&outcs);
  return r==1; }
static U nweb, nwebbad, nwebrej;
#define QUIET(p) ((p)==8081)
static volatile U n7015; /* 0.15: sound streams opened; only the first 20 are logged (player retries while DiPlay has no sound port) */
#define LOUD(p) (!QUIET(p)&&((p)!=7015||n7015<=20))
static const char R_CARCLOSED[]="car program closed its socket", R_HONORCLOSED[]="Honor closed the stream";
static void st_closew(int c,int tell,const char*why,U want){ /* want=0: close whatever is there; else only if the slot still holds stream id 'want' */
  F(iEnterCriticalSection,void(*)(CS*))(&slotcs);
  int s=st[c].sock; if(s<0||(want&&st[c].id!=want)){ F(iLeaveCriticalSection,void(*)(CS*))(&slotcs); return; }
  U id=st[c].id, r=st[c].remote, port=st[c].port, tocar=st[c].tocar, age=F(iGetTickCount,U(*)(void))()-st[c].t0;
  st[c].sock=-1; st[c].ready=0; F(iLeaveCriticalSection,void(*)(CS*))(&slotcs);
  wsClose(s);
  if(why&&QUIET(port)&&(why==R_CARCLOSED||why==R_HONORCLOSED)) why=0; /* normal end of a web stream: no log */
  if(why&&QUIET(port)&&(nwebbad++>=50)) why=0;
  if(why&&port==7015&&n7015>20) why=0;
  if(why){ char l[200],*o=l; o=apn(o,F(iGetTickCount,U(*)(void))()); o=ap(o," stream closed, port "); o=apn(o,port); o=ap(o," id "); o=apn(o,id); o=ap(o,", bytes to car "); o=apn(o,tocar); o=ap(o,", open ms "); o=apn(o,age); o=ap(o,", reason: "); o=ap(o,why); o=ap(o,"\r\n"); logs(l); }
  if(tell&&r) adb_send(A_CLSE,id,r,0,0); }
#define st_close(c,t) st_closew(c,t,0,0)
static U sock2usb(void*p){ int c=(int)(U)p; U my=st[c].sess; U myid=st[c].id; int mys=st[c].sock; static B bufs[NCH][4096] __attribute__((aligned(512))); B*b=bufs[c];
  const char*why=0;
  for(int w=0;!st[c].ready;w++){ if(st[c].sock<0||st[c].id!=myid){ why=0; goto done; } if(!live||sess!=my){ why="link gone before the Honor answered"; goto out; } if(w>3000){ why="Honor did not answer OPEN in 3 s"; goto out; } slp(1); }
  for(;;){ if(st[c].sock<0||st[c].id!=myid){ why=0; break; } if(!live||sess!=my){ why="link gone"; break; }
    int k=wsRecv(mys,b,511,0); /* 0.14: car->Honor messages max 511 bytes (one short USB packet; bigger OUT writes hung the car's USB stack) */
    if(k<=0){ if(st[c].sock<0||st[c].id!=myid){ why=0; break; } if(k==0){ if(QUIET(st[c].port)){ /* 0.13: web client may half-close after its request: keep the stream until the Honor side ends it */
        for(int w=0;w<300&&st[c].sock>=0&&st[c].id==myid&&live&&sess==my;w++) slp(100);
        why=(st[c].sock<0||st[c].id!=myid)?0:(!live||sess!=my)?"link gone":"web half-close timeout 30 s"; break; }
      why=R_CARCLOSED; } else { why="car socket recv error"; if(wsErr&&(!QUIET(st[c].port)||nwebbad<50)) logv("  recv error ",(U)wsErr(),0); } break; }
    int o=0; while(o<k){ int w=0; while(!st[c].ready){ if(st[c].sock<0||st[c].id!=myid){ why=0; goto out; } if(!live||sess!=my){ why="link gone"; goto out; } if(++w>5000){ why="Honor did not acknowledge data for 5 s"; goto out; } slp(1); }
      int n=k-o; if((n&511)==0) n--; /* never a multiple of 512: no zero-length packet needed */
      st[c].ready=0; if(!adb_send(A_WRTE,myid,st[c].remote,b+o,(U)n)){ why="USB write failed"; goto out; } o+=n; } }
 out:
  if(why) st_closew(c,live&&sess==my,why,myid);
 done:
  st[c].busy=0; return 0; }
/* 0.13: 127.0.0.1:8081 -> Honor tcp:18080 = forwarder on the Honor to the CarLink relay (car internet over the cable) */
#define NLSN 4 /* 0.15: + 7015 CarPlay sound (PCM from our DiPlay) */
static u16 lports[NLSN]={7011,7013,8081,7015}; static u16 rports[NLSN]={7011,7013,18080,7015};
static volatile int lsock[NLSN]={-1,-1,-1,-1}; static volatile U lgen;
static U listener(void*p){ int li=(int)(U)p; u16 port=lports[li]; int ls=-1; U my=lgen;
  for(;;){ if(lgen!=my) break;
    if(ls<0){ ls=wsSocket(2,1,6); SIN a; memset(&a,0,sizeof a); a.fam=2; a.port=hs(port); a.addr=0x0100007F; /* 127.0.0.1 */
      int bad=wsBind(ls,&a,sizeof a);
      if(bad){ logv("port busy without reuse (old socket or TIME_WAIT?) ",port,", using SO_REUSEADDR"); int one=1; wsSetsockopt(ls,0xFFFF,4/*SO_REUSEADDR*/,&one,4); bad=wsBind(ls,&a,sizeof a); }
      if(bad||wsListen(ls,4)){ logv("listen failed on port ",port,", retry in 5 s"); wsClose(ls); ls=-1; for(int w=0;w<50&&lgen==my;w++) slp(100); continue; }
      lsock[li]=ls; logv("listening on 127.0.0.1:",port,0); }
    SIN r; int rl=sizeof r; int s=wsAccept(ls,&r,&rl); if(lgen!=my){ if(s>=0) wsClose(s); break; } if(s<0){ slp(200); continue; }
    if(!live||!connected){ wsClose(s); if(nrej<20){ nrej++; logv("car program connected before the link was up, refused, port ",port,0); } continue; }
    int one=1; wsSetsockopt(s,6,1/*TCP_NODELAY*/,&one,4);
    int sb=65536; wsSetsockopt(s,0xFFFF,0x1001/*SO_SNDBUF*/,&sb,4);
    if(port==7015){ int to=300; wsSetsockopt(s,0xFFFF,0x1005/*SO_SNDTIMEO*/,&to,4); n7015++; } /* 0.15: a stuck sound player must never block the USB reader (video/touch) for long */
    int c=-1; U id=0;
    F(iEnterCriticalSection,void(*)(CS*))(&slotcs);
    for(int k=0;k<NCH-1;k++){ int i=1+(rr+k)%(NCH-1); if(st[i].sock<0&&!st[i].busy){ c=i; break; } }
    if(c>0&&QUIET(port)){ int nw=0,nf=0; for(int i=1;i<NCH;i++){ if((st[i].sock>=0||st[i].busy)&&QUIET(st[i].port)) nw++; if(st[i].sock<0&&!st[i].busy) nf++; } if(nw>=6||nf<4) c=-2; } /* 0.13: web may never take the slots video/touch need */
    if(c>0){ rr=c; nextid++; if(nextid>0x7FFFFFF) nextid=1; id=(nextid<<4)|(U)c;
      st[c].remote=0; st[c].ready=0; st[c].sess=sess; st[c].port=port; st[c].tocar=0; st[c].t0=F(iGetTickCount,U(*)(void))(); st[c].id=id; st[c].busy=1; st[c].sock=s; }
    F(iLeaveCriticalSection,void(*)(CS*))(&slotcs);
    if(c==-2){ wsClose(s); if(nwebrej<20){ nwebrej++; logv("internet stream refused: too many open, port ",port,0); } continue; }
    if(c<0){ wsClose(s); if(nrej<20){ nrej++; logv("no free stream slot, refused, port ",port,0); } continue; }
    char dst[16]="tcp:"; char*o=apn(dst+4,rports[li]); (void)o;
    U L=0; while(dst[L])L++;
    adb_send(A_OPEN,id,0,dst,L+1); if(LOUD(port)){ logv("stream open to Honor port ",port,0); logv("  id ",id,0); } else if((++nweb%100)==1) logv("internet streams over the cable so far ",nweb,0);
    if(!thread(sock2usb,(void*)(U)c)){ st_closew(c,0,"could not start stream thread",id); st[c].busy=0; }
  }
  if(lsock[li]==ls) lsock[li]=-1; logv("listener stopped, port ",port,0); return 0; }
static int listeners_up;
static void start_listeners(void){ if(listeners_up||!ws_init()) return; listeners_up=1; for(int i=0;i<NLSN;i++) thread(listener,(void*)(U)i); }
static void stop_listeners(void){ if(!listeners_up) return; listeners_up=0; lgen++; for(int i=0;i<NLSN;i++){ int l=lsock[i]; lsock[i]=-1; if(l>=0) wsClose(l); } }

#define SH NCH /* local id of the shell stream (socket streams use 1..NCH-1) */
static volatile U sh_remote, sh_id=SH, sh_gen=1; static volatile int sh_state; /* 0.16: each shell stream gets its own local id (gen<<4, low 4 bits 0 = never a socket stream id), so a late answer to a timed-out command can't leak into the next one */ /* 0 idle, 1 opening, 2 open, 3 closed */
static char cmdbuf[4096];
static void run_lines(U my){ /* runs the lines in cmdbuf (0-terminated), output to curout */
  char*l=cmdbuf;
  while(*l&&live&&sess==my){ char*e=l; while(*e&&*e!='\n')e++; char*nx=*e?e+1:e; *e=0; if(e>l&&e[-1]=='\r')e[-1]=0;
    U tmo=30000; if(*l=='@'){ U v=0; char*q=l+1; while(*q>='0'&&*q<='9'){ v=v*10+(U)(*q-'0'); q++; } if(*q==' '&&v>0){ if(v>600) v=600; tmo=v*1000; l=q+1; } }
    if(*l&&*l!='#'){ { U k=0; while(l[k]&&k<580) k++; l[k]=0; } /* 0.16: echo buffer h[700] safe for any line length */ char dst[600]; char*o=dst; if(*l=='!') l++; else o=ap(dst,"shell:"); U k=0; /* '!' = raw ADB service, e.g. !tcpip:5555 */ while(l[k]&&k<580){*o++=l[k];k++;} *o=0; U L=(U)(o-dst);
      { char h[700],*q=h; q=ap(q,"\r\n$ "); q=ap(q,l); q=ap(q,"\r\n"); U hn=(U)(q-h); fapp(curout,h,hn); }
      sh_gen++; if((sh_gen<<4)==0) sh_gen=1; sh_remote=0; sh_id=sh_gen<<4; sh_state=1; adb_send(A_OPEN,sh_id,0,dst,L+1);
      U t0=F(iGetTickCount,U(*)(void))();
      while(sh_state<3&&live&&sess==my&&F(iGetTickCount,U(*)(void))()-t0<tmo) slp(50);
      if(sh_state<3){ if(sh_remote) adb_send(A_CLSE,sh_id,sh_remote,0,0); fapp(curout,"[timed out]\r\n",13); logv("Honor command timed out, s ",tmo/1000,0); }
      else log1("Honor command done ");
      sh_state=0; sh_remote=0; sh_id=0; for(int w=0;w<6&&live&&sess==my;w++) slp(50); }
    l=nx; } }
static U nruns; static volatile U cmdsess; /* 0.16: the command thread now lives until unplug: start it once per session */
static U honor_cmds(void*p){ U my=(U)p; for(int w=0;w<20&&live&&sess==my;w++) slp(50); if(!live||sess!=my||!connected) return 0;
  int n=0; H f=F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(CMDN,0x80000000,1,0,3/*OPEN_EXISTING*/,0x80,0);
  if(f!=(H)-1){ U r=0; F(iReadFile,int(*)(H,void*,U,U*,void*))(f,cmdbuf,sizeof cmdbuf-2,&r,0); F(iCloseHandle,int(*)(H))(f); n=(int)r; log1("Honor commands from honorcmd.txt "); }
  else { while(DEFCMD[n]){cmdbuf[n]=DEFCMD[n];n++;} log1("Honor command: built-in (open DiPlay if 7011 is not up) "); }
  cmdbuf[n]='\n'; cmdbuf[n+1]=0;
  curout=OUTN; outcap=0xFFFFFFFF; run_lines(my);
  /* 0.16: on-demand commands */
  log1("watching honornow.txt for commands on demand ");
  U last=0xFFFFFFFF; U nfail=0;
  while(live&&sess==my){
    for(int w=0;w<20&&live&&sess==my;w++) slp(50);
    if(!live||sess!=my) break;
    H g=F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(NOWN,0x80000000,1,0,3,0x80,0);
    if(g==(H)-1){ last=0xFFFFFFFF; continue; }
    U sz=F(iSetFilePointer,U(*)(H,int,int*,U))(g,0,0,2); F(iCloseHandle,int(*)(H))(g);
    if(sz==0||sz==0xFFFFFFFF||sz!=last){ last=sz; continue; } /* empty, or still growing: wait */
    last=0xFFFFFFFF;
    F(iDeleteFileW,int(*)(const wchar*))(NOWR); /* old leftover, if any */
    if(!F(iMoveFileW,int(*)(const wchar*,const wchar*))(NOWN,NOWR)){ if(nfail++<5) logv("could not take honornow.txt (in use?), error ",F(iGetLastError,U(*)(void))(),", retrying"); continue; }
    nruns++;
    { H o=F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(NOWO,0x40000000,1,0,2/*CREATE_ALWAYS*/,0x80,0); if(o!=(H)-1) F(iCloseHandle,int(*)(H))(o); }
    { char h[80],*q=h; q=ap(q,"== run "); q=apn(q,nruns); q=ap(q," =="); fapp(NOWO,h,(U)(q-h)); }
    U r=0; int ok=0; H g2=F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(NOWR,0x80000000,1,0,3,0x80,0);
    if(g2!=(H)-1){ U sz2=F(iSetFilePointer,U(*)(H,int,int*,U))(g2,0,0,2); F(iSetFilePointer,U(*)(H,int,int*,U))(g2,0,0,0);
      if(sz2<=sizeof cmdbuf-2 && F(iReadFile,int(*)(H,void*,U,U*,void*))(g2,cmdbuf,sz2,&r,0) && r==sz2) ok=1;
      F(iCloseHandle,int(*)(H))(g2); if(!ok){ char h[120],*q=h; q=ap(q,"\r\n[not run: file bigger than 4094 bytes or unreadable, size "); q=apn(q,sz2); q=ap(q,"]"); fapp(NOWO,h,(U)(q-h)); } }
    else fapp(NOWO,"\r\n[not run: could not open honornow.run]",40);
    F(iDeleteFileW,int(*)(const wchar*))(NOWR);
    logv("on-demand commands, run ",nruns,ok?0:" (not run)");
    if(ok){ cmdbuf[r]='\n'; cmdbuf[r+1]=0;
      outbytes=0; outcut=0; outcap=512*1024; curout=NOWO; run_lines(my); curout=OUTN; outcap=0xFFFFFFFF; }
    { char h[80],*q=h; q=ap(q,(live&&sess==my)?"\r\n== done ":"\r\n== aborted (Honor unplugged) "); q=apn(q,nruns); q=ap(q," ==\r\n"); fapp(NOWO,h,(U)(q-h)); }
  }
  return 0; }

static B ibuf[65536+64]; static U chunk, maxok, nrefused, nstale, nbusy;
static U usb_reader(void*p){ U my=(U)p; U tot=0,t0=F(iGetTickCount,U(*)(void))();
  static const char banner[]="host::\0"; auth_tries=0; connected=0; chunk=4096; maxok=0; nrefused=0; nstale=0; nbusy=0; nrej=0; nclse=0; nweb=0; nwebbad=0; nwebrej=0; nwto=0; wdead=0;
  slp(1500); /* let the phone settle after it is configured */
  { int ok=0; for(int k=0;k<20&&live&&sess==my;k++){
      U h[6]; const B*bp=(const B*)banner; U sum=0; for(int i=0;i<7;i++) sum+=bp[i];
      h[0]=A_CNXN; h[1]=0x01000001; h[2]=16384; h[3]=7; /* 0.10: smaller ADB packets */ h[4]=sum; h[5]=A_CNXN^0xFFFFFFFF;
      F(iEnterCriticalSection,void(*)(CS*))(&outcs);
      int r=usb_out_to(h,24,2000); if(r==1) r=usb_out_to(banner,7,2000);
      F(iLeaveCriticalSection,void(*)(CS*))(&outcs);
      if(r==1){ ok=1; break; }
      const UF*uf=Uf; int halted=-1; if(pout) UFN(fIsPipeHalted,int(*)(void*,int*))(pout,&halted);
      u16 stv=0xEEEE; U gs=1;
      { void*t=UFN(fGetStatus,void*(*)(H,void*,void*,U,B,u16*))(gdev,0,0,USB_SEND_TO_DEVICE,0,&stv); gs=xfer_wait(uf,t,0); }
      if(k<3||k%5==4){ logv("ADB: hello not taken by the Honor (",r,"), retrying"); logv("  out pipe halted ",halted,0); logv("  phone answers control request (0=yes) ",gs,0); }
      { void*t=UFN(fClearFeature,void*(*)(H,void*,void*,U,u16,B))(gdev,0,0,USB_SEND_TO_ENDPOINT,0/*ENDPOINT_HALT*/,((const B*)geout)[2]); U ce=xfer_wait(uf,t,0); if(k<3) logv("  clear halt on phone OUT ep ",ce,0); }
      if(pout) UFN(fResetPipe,int(*)(void*))(pout); if(pin) UFN(fResetPipe,int(*)(void*))(pin);
      if(k%3==2&&geout){ F(iEnterCriticalSection,void(*)(CS*))(&outcs); if(pout){ UFN(fAbortPipeTransfers,int(*)(void*,U))(pout,0); UFN(fClosePipe,int(*)(void*))(pout); }
        pout=UFN(fOpenPipe,void*(*)(H,const void*))(gdev,geout); F(iLeaveCriticalSection,void(*)(CS*))(&outcs); logv("  reopened OUT pipe ",pout?1:0,0); }
      slp(1000); }
    if(!ok){ const UF*uf=Uf;
      (void)uf; log1("ADB: hello failed for 60 s, giving up (no USB reset), unplug and replug the Honor ");
      live=0; connected=0; return 0; }
    resets=0; }
  log1("ADB: hello sent ");
  while(live&&sess==my){
    U h[6]; U got=0; int e=usb_in(h,24,&got);
    if(e==-1&&live&&sess==my){ slp(20); e=usb_in(h,24,&got); if(!e) log1("header read worked on 2nd try "); }
    if(e){ logv("USB read error ",e," - link down"); break; }
    if(got==0) continue;
    if(got!=24||h[5]!=(h[0]^0xFFFFFFFF)){ logv("bad ADB header, bytes ",got,0); continue; }
    U n=h[3]; if(n>65536){ logv("ADB message too big ",n,0); break; }
    U have=0; int tries=0; while(have<n){ U want=n-have; if(want>chunk) want=chunk;
      e=usb_in(ibuf+have,want,&got);
      if(e==-1&&live&&sess==my){ /* 0.11: the USB stack refused to start the read (nothing was transferred), retry same size once, then smaller */
        U le=F(iGetLastError,U(*)(void))();
        if(nrefused<20){ nrefused++; logv("read refused by USB stack, size ",want,0); logv("  message bytes ",n,0); logv("  GetLastError ",le,0); }
        if(tries++==0){ slp(5); continue; }
        if(chunk>512){ chunk>>=1; tries=0; logv("  trying smaller reads, size ",chunk,0); continue; }
        break; }
      if(e) break; tries=0; have+=got; if(got>maxok){ maxok=got; logv("largest read that worked, bytes ",maxok,0); } }
    if(e){ logv("USB read error (data) ",e,0); logv("  message bytes ",n,0); logv("  bytes read ",have,0); logv("  read size ",chunk,0); break; }
    tot+=24+n; U now=F(iGetTickCount,U(*)(void))(); if(now-t0>=10000){ logv("USB in: KB/s ",tot/(now-t0),0); tot=0; t0=now; }
    U cmd=h[0],a0=h[1],a1=h[2];
    if(cmd==A_AUTH && a0==1){ /* token */
      if(auth_tries++==0){ B sig[256]; U t=F(iGetTickCount,U(*)(void))(); adb_sign(ibuf,sig); logv("ADB: signed the login token in ms ",F(iGetTickCount,U(*)(void))()-t,0);
        adb_send(A_AUTH,2,0,sig,256); }
      else { U L=0; while(KPUB[L])L++; adb_send(A_AUTH,3,0,KPUB,L+1);
        log1("ADB: key not known yet - tap 'Always allow' on the Honor "); } }
    else if(cmd==A_CNXN){ connected=1; ibuf[n<64?n:63]=0; { char l[120],*o=l; o=ap(o,"ADB: connected to "); o=ap(o,(char*)ibuf); o=ap(o,"\r\n"); logs(l); }
      logv("ADB: max data ",a1,0); start_listeners(); if(cmdsess!=my){ cmdsess=my; thread(honor_cmds,(void*)my); } }
    else if(a1&&(a1&15)==0&&(cmd==A_OKAY||cmd==A_WRTE||cmd==A_CLSE)){
      if(a1!=sh_id){ if(cmd!=A_CLSE) adb_send(A_CLSE,a1,a0,0,0); } /* late answer to an old shell command */
      else if(cmd==A_OKAY){ if(sh_state==1){ sh_remote=a0; sh_state=2; } }
      else if(cmd==A_WRTE){ if(outbytes+n<=outcap){ fapp(curout,ibuf,n); outbytes+=n; } else if(!outcut){ outcut=1; fapp(curout,"\r\n[output cut]\r\n",16); } adb_send(A_OKAY,a1,a0,0,0); }
      else { if(sh_state==1) fapp(curout,"[refused]\r\n",11); sh_state=3; } }
    else if(cmd==A_OKAY){ int c=(int)(a1&15); if(c>0&&st[c].sock>=0&&st[c].id==a1){ if(st[c].remote&&st[c].remote!=a0) logv("OKAY from another remote id ",a0,0); if(!st[c].remote&&LOUD(st[c].port)){ logv("Honor opened port ",st[c].port,0); logv("  id ",a1,0); logv("  ms after OPEN ",F(iGetTickCount,U(*)(void))()-st[c].t0,0); } st[c].remote=a0; st[c].ready=1; } else { if(nstale<30){ nstale++; logv("stale OKAY, closing it, id ",a1,0); } adb_send(A_CLSE,0,a0,0,0); } }
    else if(cmd==A_WRTE){ int c=(int)(a1&15); if(c>0&&st[c].sock>=0&&st[c].id==a1){ U w=0; int s=st[c].sock; int busy=0; U err=0;
        if(!st[c].tocar&&LOUD(st[c].port)){ logv("first data from Honor, port ",st[c].port,0); logv("  id ",a1,0); logv("  bytes ",n,0); logv("  ms after OPEN ",F(iGetTickCount,U(*)(void))()-st[c].t0,0); }
        while(w<n){ U want=n-w; if(want>4096) want=4096; /* 0.12: small sends to the car program */
          int k=wsSend(s,ibuf+w,(int)want,0);
          if(k<=0){ err=wsErr?(U)wsErr():0; if((err==10035||err==10055)&&busy<40&&live){ busy++; slp(5); continue; } break; }
          w+=(U)k; }
        if(busy&&nbusy<20){ nbusy++; logv("car socket was busy, waits ",busy,0); }
        st[c].tocar+=w;
        if(w<n){ if(LOUD(st[c].port)||(QUIET(st[c].port)&&nwebbad<50)){ logv("send to car program failed, error ",err,0); logv("  bytes sent ",w,0); logv("  message bytes ",n,0); } st_closew(c,1,"send to car program failed",a1); }
        else adb_send(A_OKAY,a1,a0,0,0); }
      else { if(nstale<30){ nstale++; logv("stale WRTE refused, id ",a1,0); } adb_send(A_CLSE,0,a0,0,0); } }
    else if(cmd==A_CLSE){ int c=(int)(a1&15); if(c>0&&st[c].sock>=0&&st[c].id==a1){ if(!st[c].remote){ if(LOUD(st[c].port)) log1("Honor refused the port (DiPlay not running?) "); else if(QUIET(st[c].port)&&nwebbad<50){ nwebbad++; log1("Honor refused the internet port 18080 (forwarder not running?) "); } } st[c].remote=0; st_closew(c,0,R_HONORCLOSED,a1); } else if(nclse<10){ nclse++; logv("stale CLSE ignored, id ",a1,0); } }
  }
  live=0; connected=0; for(int i=0;i<NCH;i++) st_closew(i,0,"USB link down",0);
  return 0; }

static int notify(void*param,U code,U*a,U*b,U*c,U*d){
  if(code==1/*USB_CLOSE_DEVICE*/){ log1("Honor unplugged "); live=0; connected=0; sess++;
    { int r=F(iRemoveDirectoryW,int(*)(const wchar*))(DISKB); logv("guard pause off (removed DiskB folder) ",r,0); }
    stop_listeners();
    for(int i=0;i<NCH;i++) st_closew(i,0,"Honor unplugged",0);
    const UF*uf=Uf; if(pin){UFN(fAbortPipeTransfers,int(*)(void*,U))(pin,0);UFN(fClosePipe,int(*)(void*))(pin);pin=0;}
    if(pout){UFN(fAbortPipeTransfers,int(*)(void*,U))(pout,0); F(iEnterCriticalSection,void(*)(CS*))(&outcs);
      UFN(fClosePipe,int(*)(void*))(pout);pout=0; F(iLeaveCriticalSection,void(*)(CS*))(&outcs);}
    { U t0=F(iGetTickCount,U(*)(void))(); while(nthr>0&&F(iGetTickCount,U(*)(void))()-t0<3000) slp(20); slp(50);
      logv("threads still running after unplug (0 = clean) ",(U)nthr,0); }
    return 1; }
  return 0; }

static void bss_clear(void){ extern char __bss_start[],__bss_end[]; for(char*p=__bss_start;p<__bss_end;p++)*p=0; }
static void init_once(void){ bss_clear();
  F(iInitializeCriticalSection,void(*)(CS*))(&logcs); F(iInitializeCriticalSection,void(*)(CS*))(&outcs); F(iInitializeCriticalSection,void(*)(CS*))(&thrcs); F(iInitializeCriticalSection,void(*)(CS*))(&slotcs); cs_ok=1;
  for(int i=0;i<NCH;i++) st[i].sock=-1; }

__attribute__((section(".text.entry"))) int DllMain(H inst,U reason,void*res){ if(reason==1/*PROCESS_ATTACH*/) init_once(); return 1; }

int USBInstallDriver(const wchar*f){ return 1; }
int USBUnInstallDriver(void){ return 1; }

/* interface layout: USB_INTERFACE 24 bytes: desc@4 (bInterfaceNumber @+2, bNumEndpoints @+4, class @+5, sub @+6, proto @+7), lpEndpoints@20 */
static int is_adb(const B*ifc){ return ifc[4+5]==0xFF && ifc[4+6]==0x42 && ifc[4+7]==0x01; }
int USBDeviceAttach(H dev,const UF*uf,const void*intf,const wchar*id,int*accept,const void*settings,U unused){
  *accept=0;
  const B*d=UFN(fGetDeviceInfo,const B*(*)(H))(dev); if(!d){ log1("no device info "); return 0; }
  u16 vid=d[4+8]|(d[4+9]<<8), pid=d[4+10]|(d[4+11]<<8);
  { char l[120],*o=l; o=apn(o,F(iGetTickCount,U(*)(void))()); o=ap(o," USBLINK 0.16 attach VID "); o=aph(o,vid,4); o=ap(o," PID "); o=aph(o,pid,4);
    o=ap(o,intf?" (interface)":" (device)"); o=ap(o,"\r\n"); logs(l); }
  if(live){ log1("already linked, ignored "); return 0; }
  const B*ifc=0; U istride=24;
  if(intf){ if(is_adb(intf)) ifc=intf; }
  else { const B*cfg=*(const B**)(d+28);
    if(cfg){ U ni=*(const U*)(cfg+20); const B*ifs=*(const B**)(cfg+24);
      U sz=*(const U*)ifs; if(sz>=24&&sz<=64) istride=sz;
      logv("num interfaces ",ni,0); logv("interface struct size ",istride,0);
      for(U i=0;i<ni&&i<16;i++){ const B*x=ifs+istride*i;
        logx(" ifc num/alt/class/sub ",(x[4+2]<<24)|(x[4+3]<<16)|(x[4+5]<<8)|x[4+6]); logv("  proto*100+neps ",x[4+7]*100+x[4+4],0);
        if(!ifc&&is_adb(x)&&x[4+3]==0) ifc=x; } } }
  if(!ifc){ log1("no ADB interface (is USB debugging on?) "); return 0; }
  U nep=ifc[4+4]; const B*eps=0; const B*ein=0,*eout=0;
  { static const int offs[4]={20,16,24,28};
    for(int k=0;k<4&&!eps;k++){ const B*e=*(const B**)(ifc+offs[k]); U ea=(U)e;
      if(ea>0x10000 && (ea&3)==0){ U c=*(const U*)e; if(c>=12&&c<=40&&e[4]==7&&e[5]==5){ eps=e; logv("endpoint list at offset ",offs[k],0); } } } }
  if(!eps){ log1("endpoint list not found "); return 0; }
  U estride=*(const U*)eps; logv("endpoint struct size ",estride,0);
  for(U i=0;i<nep;i++){ const B*ed=eps+estride*i+4; logx("  ep addr/attr/maxpkt ",(ed[2]<<24)|(ed[3]<<16)|(ed[4]|(ed[5]<<8)));
    if((ed[3]&3)==2){ if(ed[2]&0x80) ein=ed; else eout=ed; } }
  if(!ein||!eout){ log1("ADB bulk endpoints not found "); return 0; }
  logx("ADB interface found, bulk IN/OUT ep ",(ein[2]<<8)|eout[2]); logv("max packet ",ein[4]|(ein[5]<<8),0);
  Uf=uf;
  pin=UFN(fOpenPipe,void*(*)(H,const void*))(dev,ein); pout=UFN(fOpenPipe,void*(*)(H,const void*))(dev,eout);
  if(!pin||!pout){ log1("OpenPipe failed "); return 0; }
  UFN(fRegisterNotificationRoutine,int(*)(H,void*,void*))(dev,notify,0);
  { int r=F(iCreateDirectoryW,int(*)(const wchar*,void*))(DISKB,0); logv("guard pause on (made DiskB folder, USBGUARD skips port power-cycles) ",r,0); }
  gdev=dev; geout=eout; sess++; live=1; *accept=1;
  thread(usb_reader,(void*)sess);
  return 1;
}

/* user-mode test: load the DLL from an EXE, check relocations, log, winsock and listeners */
int LinkSelfTest(U x){ logv("USBLINK 0.16 self-test, arg ",x,0);
  B tok[20],sig[256]; for(int i=0;i<20;i++)tok[i]=(B)(i*7+3); U t=F(iGetTickCount,U(*)(void))(); adb_sign(tok,sig);
  logv("RSA sign ms ",F(iGetTickCount,U(*)(void))()-t,0); logx("sig first word ",(sig[0]<<24)|(sig[1]<<16)|(sig[2]<<8)|sig[3]);
  start_listeners(); return ws_ok?42:1; }
