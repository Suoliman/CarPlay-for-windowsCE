/* ULTEST.EXE: load USBLINK.DLL in user mode, call LinkSelfTest, keep it alive 20 s. Result in usblink.log */
typedef unsigned short wchar; typedef void* H; typedef unsigned int U;
extern void *IAT[]; enum{iLoadLibraryW,iGetProcAddressW,iSleep,iCreateFileW,iWriteFile,iCloseHandle};
#define F(i,T) ((T)IAT[i])
static void wr(const char*s){ H f=F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(u"\\DiskA3\\dev\\ultest.txt",0x40000000,0,0,2,0,0);
  if(f==(H)-1)return; U n=0;while(s[n])n++; U w; F(iWriteFile,int(*)(H,const void*,U,U*,void*))(f,s,n,&w,0); F(iCloseHandle,int(*)(H))(f);}
__attribute__((section(".text.entry"))) int entry(H a,H b,const wchar*c,int d){
  H m=F(iLoadLibraryW,H(*)(const wchar*))(u"\\DiskA3\\dev\\USBLINK.DLL"); if(!m){wr("load failed\r\n");return 1;}
  int(*t)(U)=F(iGetProcAddressW,void*(*)(H,const wchar*))(m,u"LinkSelfTest"); if(!t){wr("no export\r\n");return 2;}
  int r=t(7); wr(r==42?"selftest 42 OK\r\n":"selftest returned other\r\n"); F(iSleep,void(*)(U))(20000); return 0; }
