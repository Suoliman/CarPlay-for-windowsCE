/* tightdec.h - Tight encoding for VNCV: zlib inflate (persistent streams, sync-flush chunks) + baseline JPEG decoder.
   Client pixel format must be 32bpp depth 24 (TPIXEL = 3 bytes R,G,B). Output goes into the RGB565 framebuffer.
   The includer provides: types B,U,u16; memset/memcpy; u16*fb; SW,SH; int offx,offy,quit; rd(),r8(),skip(),fill(),putrow(),row[],logs(),logn(). */

/* ================= inflate ================= */
typedef struct{u16 cnt[16]; u16 sym[288];} ZH;
typedef struct{B win[32768]; U wp; int hdr;} ZS;
static ZS zs[4];
static const B*zi; static U zn,zp,zbb; static int zbc,zerr; static B*zo; static U zon,zop; static ZS*zcur; static ZH zl,zd;
static int zbit(void){ if(!zbc){ if(zp>=zn){zerr=1;return 0;} zbb=zi[zp++]; zbc=8; } int b=zbb&1; zbb>>=1; zbc--; return b; }
static U zbits(int n){ U v=0; for(int i=0;i<n;i++) v|=(U)zbit()<<i; return v; }
static void zbuild(ZH*t,const B*len,int n){ u16 offs[16]; memset(t->cnt,0,sizeof t->cnt); for(int i=0;i<n;i++) t->cnt[len[i]]++; t->cnt[0]=0;
  U s=0; for(int i=0;i<16;i++){ offs[i]=(u16)s; s+=t->cnt[i]; } for(int i=0;i<n;i++) if(len[i]) t->sym[offs[len[i]]++]=(u16)i; }
static int zdec(ZH*t){ int code=0,first=0,idx=0;
  for(int l=1;l<16;l++){ code|=zbit(); int c=t->cnt[l]; if(code-c<first) return t->sym[idx+(code-first)]; idx+=c; first+=c; first<<=1; code<<=1; if(zerr) return -1; }
  zerr=1; return -1; }
static void zput(B c){ zcur->win[zcur->wp++&32767]=c; if(zop<zon) zo[zop++]=c; else zerr=2; }
static const u16 ZLB[29]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
static const B ZLE[29]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
static const u16 ZDB[30]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
static const B ZDE[30]={0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
static void zcodes(void){ for(;;){ int s=zdec(&zl); if(zerr) return;
    if(s<256){ zput((B)s); continue; } if(s==256) return;
    s-=257; if(s>=29){zerr=1;return;} U len=ZLB[s]+zbits(ZLE[s]); int ds=zdec(&zd); if(zerr||ds>=30){zerr=1;return;}
    U d=ZDB[ds]+zbits(ZDE[ds]); while(len--) zput(zcur->win[(zcur->wp-d)&32767]); if(zerr) return; } }
static void zfixed(void){ B len[288+32]; int i=0; for(;i<144;i++)len[i]=8; for(;i<256;i++)len[i]=9; for(;i<280;i++)len[i]=7; for(;i<288;i++)len[i]=8;
  zbuild(&zl,len,288); for(i=0;i<30;i++)len[i]=5; zbuild(&zd,len,30); zcodes(); }
static void zdyn(void){ B len[320]; static const B ord[19]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
  int nl=(int)zbits(5)+257, nd=(int)zbits(5)+1, nc=(int)zbits(4)+4; if(nl>286||nd>30){zerr=1;return;}
  memset(len,0,19); for(int i=0;i<nc;i++) len[ord[i]]=(B)zbits(3); zbuild(&zl,len,19);
  int i=0; while(i<nl+nd){ int s=zdec(&zl); if(zerr) return;
    if(s<16){ len[i++]=(B)s; continue; }
    int r; B v=0; if(s==16){ if(!i){zerr=1;return;} v=len[i-1]; r=3+(int)zbits(2);} else if(s==17) r=3+(int)zbits(3); else r=11+(int)zbits(7);
    if(i+r>nl+nd){zerr=1;return;} while(r--) len[i++]=v; }
  zbuild(&zl,len,nl); zbuild(&zd,len+nl,nd); zcodes(); }
/* Decode one sync-flushed chunk of zlib stream sid. Returns bytes written, or <0 on error. */
static int inflate_chunk(int sid,const B*in,U n,B*out,U on){
  zcur=&zs[sid]; zi=in; zn=n; zp=0; zbc=0; zerr=0; zo=out; zon=on; zop=0;
  if(!zcur->hdr){ if(n<2) return -1; zp=2; zcur->hdr=1; }
  while(!zerr && zp<zn){ int fin=zbit(); int t=(int)zbits(2); if(zerr) break;
    if(t==0){ zbc=0; if(zp+4>zn){zerr=1;break;} U L=zi[zp]|(zi[zp+1]<<8); zp+=4; if(zp+L>zn){zerr=1;break;} while(L--){ zput(zi[zp++]); if(zerr)break; } }
    else if(t==1) zfixed(); else if(t==2) zdyn(); else zerr=1;
    if(fin){ zcur->hdr=0; break; } }
  return zerr? -zerr : (int)zop; }

/* ================= baseline JPEG ================= */
typedef struct{ B look[512]; B lookn[512]; int maxcode[18]; int valptr[17]; int mincode[17]; B val[256]; } JH;
static JH jh[2][4]; static u16 jq[4][64];
static const B JZZ[64]={0,1,8,16,9,2,3,10,17,24,32,25,18,11,4,5,12,19,26,33,40,48,41,34,27,20,13,6,7,14,21,28,35,42,49,56,57,50,43,36,29,22,15,23,30,37,44,51,58,59,52,45,38,31,39,46,53,60,61,54,47,55,62,63};
static const B*jp,*je; static U jbuf; static int jcnt,jmark;
static int jcr_r[256],jcb_b[256],jcr_g[256],jcb_g[256]; static int jtab_ok; static u16 jR[1024],jG[1024],jB[1024]; /* index value+384, clamped, pre-shifted RGB565 parts */
static void jfill(void){ while(jcnt<=24){ U b=0;
    if(!jmark && jp<je){ b=*jp++; if(b==0xFF){ B nx= jp<je? *jp : 0xD9; if(nx==0) jp++; else { jmark=1; jp--; b=0; } } }
    jbuf|=b<<(24-jcnt); jcnt+=8; } }
static int jget(int n){ if(!n) return 0; jfill(); int v=(int)(jbuf>>(32-n)); jbuf<<=n; jcnt-=n; return v; }
static int jext(int v,int s){ return v<(1<<(s-1)) ? v-(1<<s)+1 : v; }
static int jdecode(JH*h){ jfill(); U p=jbuf>>23; int n=h->lookn[p]; if(n){ jbuf<<=n; jcnt-=n; return h->look[p]; }
  for(int l=10;l<=16;l++){ int code=(int)(jbuf>>(32-l)); if(code<=h->maxcode[l]){ jbuf<<=l; jcnt-=l; int k=h->valptr[l]+code-h->mincode[l]; return k>=0&&k<256? h->val[k]:0; } }
  jbuf<<=16; jcnt-=16; return 0; }
static void jbuild(JH*h,const B*cnt,const B*vals){ int k=0; U code=0; memset(h->lookn,0,512);
  for(int l=1;l<=16;l++){ h->valptr[l]=k; h->mincode[l]=(int)code; int c=cnt[l-1];
    for(int i=0;i<c&&k<256;i++){ h->val[k]=vals[k]; if(l<=9){ int sh=9-l; U base=code<<sh; for(U j=0;j<(1u<<sh);j++){ if(base+j<512){ h->look[base+j]=vals[k]; h->lookn[base+j]=(B)l; } } } k++; code++; }
    h->maxcode[l]= c? (int)code-1 : -1; code<<=1; } }
/* integer IDCT (libjpeg islow) */
#define JC 13
#define JP 2
#define JDS(x,n) (((x)+(1<<((n)-1)))>>(n))
static B jclamp(int v){ return v<0?0:v>255?255:(B)v; }
static void jidct(const int*in,B*out,int stride){ int ws[64];
  for(int c=0;c<8;c++){ const int*s=in+c; int*w=ws+c;
    if(!(s[8]|s[16]|s[24]|s[32]|s[40]|s[48]|s[56])){ int dc=s[0]<<JP; for(int r=0;r<8;r++) w[r*8]=dc; continue; }
    int z2=s[16],z3=s[48]; int z1=(z2+z3)*4433; int t2=z1+z3*(-15137); int t3=z1+z2*6270;
    z2=s[0]; z3=s[32]; int t0=(z2+z3)<<JC; int t1=(z2-z3)<<JC;
    int t10=t0+t3,t13=t0-t3,t11=t1+t2,t12=t1-t2;
    t0=s[56]; t1=s[40]; t2=s[24]; t3=s[8];
    z1=t0+t3; z2=t1+t2; z3=t0+t2; int z4=t1+t3; int z5=(z3+z4)*9633;
    t0*=2446; t1*=16819; t2*=25172; t3*=12299; z1*=-7373; z2*=-20995; z3*=-16069; z4*=-3196; z3+=z5; z4+=z5;
    t0+=z1+z3; t1+=z2+z4; t2+=z2+z3; t3+=z1+z4;
    w[0]=JDS(t10+t3,JC-JP); w[56]=JDS(t10-t3,JC-JP); w[8]=JDS(t11+t2,JC-JP); w[48]=JDS(t11-t2,JC-JP);
    w[16]=JDS(t12+t1,JC-JP); w[40]=JDS(t12-t1,JC-JP); w[24]=JDS(t13+t0,JC-JP); w[32]=JDS(t13-t0,JC-JP); }
  for(int r=0;r<8;r++){ int*w=ws+r*8; B*o=out+r*stride; const int S=JC+JP+3;
    if(!(w[1]|w[2]|w[3]|w[4]|w[5]|w[6]|w[7])){ B v=jclamp(JDS(w[0],JP+3)+128); for(int i=0;i<8;i++) o[i]=v; continue; }
    int z2=w[2],z3=w[6]; int z1=(z2+z3)*4433; int t2=z1+z3*(-15137); int t3=z1+z2*6270;
    int t0=(w[0]+w[4])<<JC; int t1=(w[0]-w[4])<<JC;
    int t10=t0+t3,t13=t0-t3,t11=t1+t2,t12=t1-t2;
    t0=w[7]; t1=w[5]; t2=w[3]; t3=w[1];
    z1=t0+t3; z2=t1+t2; z3=t0+t2; int z4=t1+t3; int z5=(z3+z4)*9633;
    t0*=2446; t1*=16819; t2*=25172; t3*=12299; z1*=-7373; z2*=-20995; z3*=-16069; z4*=-3196; z3+=z5; z4+=z5;
    t0+=z1+z3; t1+=z2+z4; t2+=z2+z3; t3+=z1+z4;
    o[0]=jclamp(JDS(t10+t3,S)+128); o[7]=jclamp(JDS(t10-t3,S)+128); o[1]=jclamp(JDS(t11+t2,S)+128); o[6]=jclamp(JDS(t11-t2,S)+128);
    o[2]=jclamp(JDS(t12+t1,S)+128); o[5]=jclamp(JDS(t12-t1,S)+128); o[3]=jclamp(JDS(t13+t0,S)+128); o[4]=jclamp(JDS(t13-t0,S)+128); } }
typedef struct{ int id,h,v,tq,td,ta,pred,shx,shy; } JCmp;
static B jplane[3][256]; static int jblk[64]; static B jnz[64];
/* Draw a JPEG at rect (rx,ry) (rect coords, offset by offx/offy, clipped to screen and to rw x rh). Returns 0 ok, <0 error. */
static int jpeg_draw(const B*d,U n,int rx,int ry,int rw,int rh){
  if(!jtab_ok){ for(int i=0;i<256;i++){ int c=i-128; jcr_r[i]=(91881*c+32768)>>16; jcb_b[i]=(116130*c+32768)>>16; jcr_g[i]=-46802*c; jcb_g[i]=-22554*c+32768; } for(int i=0;i<1024;i++){ int v=i-384; v=v<0?0:v>255?255:v; jR[i]=(u16)((v&0xF8)<<8); jG[i]=(u16)((v&0xFC)<<3); jB[i]=(u16)(v>>3); } jtab_ok=1; }
  const B*p=d,*end=d+n; JCmp cm[3]; int nc=0,W=0,Hh=0,ri=0;
  if(n<4||p[0]!=0xFF||p[1]!=0xD8) return -1; p+=2;
  while(p+4<=end){
    if(p[0]!=0xFF){ p++; continue; } int m=p[1]; p+=2; if(m==0xFF){ p--; continue; } if(m==0xD8||(m>=0xD0&&m<=0xD7)||m==0x01) continue; if(m==0xD9) return -2;
    U L=(p[0]<<8)|p[1]; if(L<2||p+L>end) return -3; const B*s=p+2,*se=p+L; p+=L;
    if(m==0xDB){ while(s<se){ int pq=s[0]>>4,tq=s[0]&3; s++; for(int k=0;k<64;k++){ jq[tq][k]= pq? (u16)((s[0]<<8)|s[1]) : s[0]; s+= pq?2:1; } } }
    else if(m==0xC0||m==0xC1){ if(s[0]!=8) return -4; Hh=(s[1]<<8)|s[2]; W=(s[3]<<8)|s[4]; nc=s[5]; if(nc!=1&&nc!=3) return -5;
      for(int i=0;i<nc;i++){ cm[i].id=s[6+i*3]; cm[i].h=s[7+i*3]>>4; cm[i].v=s[7+i*3]&15; cm[i].tq=s[8+i*3]&3; } }
    else if(m==0xC4){ while(s+17<=se){ int tc=s[0]>>4,th=s[0]&3; int tot=0; for(int i=0;i<16;i++) tot+=s[1+i]; if(tc>1||s+17+tot>se) return -6; jbuild(&jh[tc][th],s+1,s+17); s+=17+tot; } }
    else if(m==0xDD){ ri=(s[0]<<8)|s[1]; }
    else if(m>=0xC2&&m<=0xCF&&m!=0xC4&&m!=0xC8&&m!=0xCC) return -7; /* progressive/other: unsupported */
    else if(m==0xDA){ if(!nc||!W||!Hh) return -8; int ns=s[0]; JCmp*order[3]; if(ns!=nc) return -9;
      for(int i=0;i<ns;i++){ int id=s[1+i*2],t=s[2+i*2]; order[i]=0; for(int k=0;k<nc;k++) if(cm[k].id==id){ order[i]=&cm[k]; cm[k].td=t>>4; cm[k].ta=t&15; } if(!order[i]) return -10; }
      int hm=1,vm=1; if(nc==1){ cm[0].h=cm[0].v=1; } for(int i=0;i<nc;i++){ if(cm[i].h>hm)hm=cm[i].h; if(cm[i].v>vm)vm=cm[i].v; }
      if(hm>2||vm>2) return -11;
      for(int i=0;i<nc;i++){ cm[i].pred=0; int rx_=hm/cm[i].h, ry_=vm/cm[i].v; if(rx_*cm[i].h!=hm||ry_*cm[i].v!=vm) return -12; cm[i].shx=rx_==2; cm[i].shy=ry_==2; }
      int mw=8*hm,mh=8*vm; int mx_n=(W+mw-1)/mw, my_n=(Hh+mh-1)/mh;
      jp=se; je=end; jbuf=0; jcnt=0; jmark=0; int mcu=0;
      if(W>rw) W=rw; if(Hh>rh) Hh=rh;
      for(int my=0;my<my_n;my++) for(int mx=0;mx<mx_n;mx++){
        if(ri && mcu==ri){ mcu=0; jbuf=0; jcnt=0; jmark=0; while(jp+1<je && !(jp[0]==0xFF && jp[1]>=0xD0 && jp[1]<=0xD7)) jp++; if(jp+1<je) jp+=2; for(int i=0;i<nc;i++) cm[i].pred=0; }
        mcu++;
        for(int i=0;i<nc;i++){ JCmp*c=order[i]; int ci=(int)(c-cm); int st=8*c->h; JH*dc=&jh[0][c->td&3],*ac=&jh[1][c->ta&3]; const u16*q=jq[c->tq];
          for(int bv=0;bv<c->v;bv++) for(int bh=0;bh<c->h;bh++){
            int t=jdecode(dc); int dif= t? jext(jget(t),t) : 0; c->pred+=dif; jblk[0]=c->pred*q[0]; int nn=0;
            for(int k=1;k<64;){ int rs=jdecode(ac); int r=rs>>4,sz=rs&15; if(sz){ k+=r; if(k>63)break; int zp=JZZ[k]; jblk[zp]=jext(jget(sz),sz)*q[k]; jnz[nn++]=(B)zp; k++; } else { if(r!=15) break; k+=16; } }
            B*dst=jplane[ci]+bv*8*st+bh*8;
            if(!nn){ int v=JDS(jblk[0],3)+128; B b=jclamp(v); for(int r=0;r<8;r++){ B*o=dst+r*st; o[0]=o[1]=o[2]=o[3]=o[4]=o[5]=o[6]=o[7]=b; } }
            else { jidct(jblk,dst,st); while(nn) jblk[jnz[--nn]]=0; }
            jblk[0]=0; } }
        /* colour convert this MCU into fb */
        int x0=mx*mw, y0=my*mh;
        { int ox=rx+x0+offx, oy=ry+y0+offy;
          if(nc==3 && !cm[0].shx && !cm[0].shy && cm[1].shx==cm[2].shx && cm[1].shy==cm[2].shy && cm[1].h==cm[2].h &&
             x0+mw<=W && y0+mh<=Hh && ox>=0 && ox+mw<=SW && oy>=0 && oy+mh<=SH){
            int sx=cm[1].shx, sy=cm[1].shy, ys=8*cm[0].h, cs=8*cm[1].h; u16*o0=fb+oy*SW+ox;
            for(int cy=0;cy<(mh>>sy);cy++){ const B*cbr=jplane[1]+cy*cs,*crr=jplane[2]+cy*cs;
              for(int cx=0;cx<(mw>>sx);cx++){ int cb=cbr[cx],cr=crr[cx]; int dR=jcr_r[cr]+384, dG=((jcb_g[cb]+jcr_g[cr])>>16)+384, dB=jcb_b[cb]+384;
                for(int j=0;j<=sy;j++){ int yy=(cy<<sy)+j; const B*yr=jplane[0]+yy*ys+(cx<<sx); u16*o=o0+yy*SW+(cx<<sx);
                  int y=yr[0]; o[0]=jR[y+dR]|jG[y+dG]|jB[y+dB]; if(sx){ y=yr[1]; o[1]=jR[y+dR]|jG[y+dG]|jB[y+dB]; } } } }
            continue; } }
        for(int yy=0;yy<mh;yy++){ int iy=y0+yy; if(iy>=Hh) break; int sy=ry+iy+offy; if(sy<0||sy>=SH) continue;
          u16*o=fb+sy*SW; const B*Y=jplane[0]+(cm[0].shy?yy>>1:yy)*(8*cm[0].h);
          if(nc==1){ for(int xx=0;xx<mw;xx++){ int ix=x0+xx; if(ix>=W) break; int sx=rx+ix+offx; if(sx<0||sx>=SW) continue; int y=Y[xx]; o[sx]=(u16)(((y&0xF8)<<8)|((y&0xFC)<<3)|(y>>3)); } continue; }
          const B*Cb=jplane[1]+(cm[1].shy?yy>>1:yy)*(8*cm[1].h), *Cr=jplane[2]+(cm[2].shy?yy>>1:yy)*(8*cm[2].h);
          for(int xx=0;xx<mw;xx++){ int ix=x0+xx; if(ix>=W) break; int sx=rx+ix+offx; if(sx<0||sx>=SW) continue;
            int y=Y[cm[0].shx?xx>>1:xx]; int cb=Cb[cm[1].shx?xx>>1:xx], cr=Cr[cm[2].shx?xx>>1:xx];
            int R=y+jcr_r[cr], G=y+((jcb_g[cb]+jcr_g[cr])>>16), Bb=y+jcb_b[cb];
            R=R<0?0:R>255?255:R; G=G<0?0:G>255?255:G; Bb=Bb<0?0:Bb>255?255:Bb;
            o[sx]=(u16)(((R&0xF8)<<8)|((G&0xFC)<<3)|(Bb>>3)); } } }
      return 0; } }
  return -13; }

/* ================= Tight rectangle ================= */
static B tz_in[300000], tz_out[300000];
static U st_jpg,st_jms,st_jerr;
static U rd_clen(void){ U b=(U)r8(); U n=b&0x7F; if(b&0x80){ b=(U)r8(); n|=(b&0x7F)<<7; if(b&0x80){ b=(U)r8(); n|=b<<14; } } return n; }
static u16 c565(const B*c){ return (u16)(((c[0]&0xF8)<<8)|((c[1]&0xFC)<<3)|(c[2]>>3)); }
static U (*tight_ticks)(void);
static void tight(int x,int y,int w,int h){
  int cc=r8(); for(int i=0;i<4;i++) if(cc&(1<<i)){ zs[i].hdr=0; zs[i].wp=0; } cc>>=4;
  if(cc==8){ B c[3]; rd(c,3); fill(x,y,w,h,c565(c)); return; }
  if(cc==9){ U n=rd_clen(); if(n>sizeof tz_in){ logn("jpeg too big ",(int)n); logs("\r\n"); skip(n); return; }
    if(!rd(tz_in,n)){ quit=1; return; } U t0=tight_ticks?tight_ticks():0; int e=jpeg_draw(tz_in,n,x,y,w,h); if(tight_ticks) st_jms+=tight_ticks()-t0; st_jpg++;
    if(e<0){ if(st_jerr<5){ logn("jpeg err ",e); logs("\r\n"); } st_jerr++; } return; }
  if(cc>9){ logn("tight bad ctl ",cc); logs("\r\n"); quit=1; return; }
  int filt=0; if(cc&4) filt=r8(); int sid=cc&3; static u16 pal[256]; int npal=0; U rowsz=(U)w*3;
  if(filt==1){ npal=r8()+1; for(int i=0;i<npal;i++){ B c[3]; rd(c,3); pal[i]=c565(c); } rowsz= npal==2? (U)((w+7)>>3) : (U)w; }
  else if(filt!=0){ logn("tight filter ",filt); logs("\r\n"); quit=1; return; }
  U sz=rowsz*(U)h; if(sz>sizeof tz_out||w>4096){ logn("tight rect too big ",(int)sz); logs("\r\n"); quit=1; return; }
  if(sz<12){ if(!rd(tz_out,sz)){quit=1;return;} }
  else { U n=rd_clen(); if(n>sizeof tz_in){ logs("tight zlib too big\r\n"); quit=1; return; } if(!rd(tz_in,n)){quit=1;return;}
    int got=inflate_chunk(sid,tz_in,n,tz_out,sz); if(got!=(int)sz){ logn("inflate err ",got); logn(" want ",(int)sz); logs("\r\n"); quit=1; return; } }
  const B*dp=tz_out;
  for(int j=0;j<h;j++,dp+=rowsz){
    if(filt==0){ for(int i=0;i<w;i++) row[i]=c565(dp+i*3); }
    else if(npal==2){ for(int i=0;i<w;i++) row[i]=pal[(dp[i>>3]>>(7-(i&7)))&1]; }
    else { for(int i=0;i<w;i++){ int k=dp[i]; row[i]= k<npal? pal[k] : 0; } }
    putrow(x,y+j,w); } }
