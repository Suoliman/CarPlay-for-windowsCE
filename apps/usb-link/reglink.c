/* REGLINK.EXE add | del  - add/remove the USBLINK.DLL USB client driver registry keys (HKLM, flushed to the hive).
   add: Drivers\USB\LoadClients\4817\Default\Default\USBLINK   (Huawei VID 0x12D1, phone in normal mode)
        Drivers\USB\LoadClients\6353\Default\Default\USBLINK   (Google VID 0x18D1, phone in accessory mode)
        each with Dll = "\DiskA3\dev\USBLINK.DLL"
   del: deletes the two USBLINK keys again (the stock drivers are untouched). Result in \DiskA3\dev\reglink.txt */
typedef unsigned short wchar; typedef void* H; typedef unsigned int U;
extern void *IAT[]; enum{iRegCreateKeyExW,iRegSetValueExW,iRegCloseKey,iRegFlushKey,iRegDeleteKeyW,iCreateFileW,iWriteFile,iCloseHandle};
#define F(i,T) ((T)IAT[i])
static H g; static void ps(const char*s){U n=0;while(s[n])n++;U w;F(iWriteFile,int(*)(H,const void*,U,U*,void*))(g,s,n,&w,0);}
static void pn(int v){char b[12];int i=11;b[i]=0;U u=v<0?-v:v;do{b[--i]='0'+u%10;u/=10;}while(u);if(v<0)b[--i]='-';ps(b+i);}
#define HKLM ((H)0x80000002)
static const wchar *K[2]={u"Drivers\\USB\\LoadClients\\4817\\Default\\Default\\USBLINK",u"Drivers\\USB\\LoadClients\\6353\\Default\\Default\\USBLINK"};
static int NK=1; /* 0.2 (ADB) needs only the Huawei key; "add2" also adds the Google key for the old accessory-mode 0.1 */
static const wchar DLL[]=u"\\DiskA3\\dev\\USBLINK.DLL";
__attribute__((section(".text.entry"))) int entry(H a,H b,const wchar*cmd,int d){
  g=F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(u"\\DiskA3\\dev\\reglink.txt",0x40000000,0,0,2,0,0);
  while(*cmd==' ')cmd++; int add=(cmd[0]=='a'), del=(cmd[0]=='d'); if(add&&cmd[3]=='2') NK=2; if(del) NK=2;
  if(!add&&!del){ ps("usage: add | del\r\n"); F(iCloseHandle,int(*)(H))(g); return 1; }
  for(int i=0;i<NK;i++){
    if(add){ H k; U disp; long r=F(iRegCreateKeyExW,long(*)(H,const wchar*,U,const wchar*,U,U,void*,H*,U*))(HKLM,K[i],0,0,0,0,0,&k,&disp);
      ps("create key "); pn(i); ps(": "); pn(r);
      if(!r){ U n=0; while(DLL[n])n++; r=F(iRegSetValueExW,long(*)(H,const wchar*,U,U,const void*,U))(k,u"Dll",0,1,DLL,(n+1)*2);
        ps(" set Dll: "); pn(r); F(iRegCloseKey,long(*)(H))(k); } ps("\r\n"); }
    else { long r=F(iRegDeleteKeyW,long(*)(H,const wchar*))(HKLM,K[i]); ps("delete key "); pn(i); ps(": "); pn(r); ps("\r\n"); }
  }
  long r=F(iRegFlushKey,long(*)(H))(HKLM); ps("flush: "); pn(r); ps("\r\n");
  F(iCloseHandle,int(*)(H))(g); return 0; }
