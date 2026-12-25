/* RSA-2048 private-key operation for ADB AUTH (Montgomery, 32-bit limbs). Needs KN, KD, KRR, KN0INV. */
#define NL 64
static void mont(U*r,const U*a,const U*b){ U t[NL+2]; for(int i=0;i<NL+2;i++)t[i]=0;
  for(int i=0;i<NL;i++){ unsigned long long C=0; U bi=b[i];
    for(int j=0;j<NL;j++){ unsigned long long x=(unsigned long long)a[j]*bi+t[j]+C; t[j]=(U)x; C=x>>32; }
    unsigned long long x=(unsigned long long)t[NL]+C; t[NL]=(U)x; t[NL+1]=(U)(x>>32);
    U m=t[0]*KN0INV; x=(unsigned long long)m*KN[0]+t[0]; C=x>>32;
    for(int j=1;j<NL;j++){ x=(unsigned long long)m*KN[j]+t[j]+C; t[j-1]=(U)x; C=x>>32; }
    x=(unsigned long long)t[NL]+C; t[NL-1]=(U)x; t[NL]=t[NL+1]+(U)(x>>32); }
  /* if t >= n subtract */
  int ge=t[NL]!=0; if(!ge){ ge=1; for(int i=NL-1;i>=0;i--){ if(t[i]!=KN[i]){ ge=t[i]>KN[i]; break; } } }
  if(ge){ unsigned long long br=0; for(int i=0;i<NL;i++){ unsigned long long x=(unsigned long long)t[i]-KN[i]-br; r[i]=(U)x; br=(x>>63)&1; } }
  else for(int i=0;i<NL;i++) r[i]=t[i];
}
/* sig = (em)^d mod n; em/sig are 256-byte big-endian */
static void rsa_sign_raw(const unsigned char*em,unsigned char*sig){
  static U m[NL],x[NL],am[NL],one[NL];
  for(int i=0;i<NL;i++){ int o=255-4*i; m[i]=em[o]|(em[o-1]<<8)|(em[o-2]<<16)|((U)em[o-3]<<24); one[i]=0; }
  one[0]=1;
  mont(am,m,KRR);            /* am = m*R mod n */
  mont(x,one,KRR);           /* x = R mod n (=1 in Montgomery form) */
  for(int i=NL*32-1;i>=0;i--){ mont(x,x,x); if((KD[i>>5]>>(i&31))&1) mont(x,x,am); }
  mont(x,x,one);             /* out of Montgomery form */
  for(int i=0;i<NL;i++){ int o=255-4*i; sig[o]=(unsigned char)x[i]; sig[o-1]=(unsigned char)(x[i]>>8); sig[o-2]=(unsigned char)(x[i]>>16); sig[o-3]=(unsigned char)(x[i]>>24); }
}
static const unsigned char SHA1_DI[15]={0x30,0x21,0x30,0x09,0x06,0x05,0x2b,0x0e,0x03,0x02,0x1a,0x05,0x00,0x04,0x14};
static void adb_sign(const unsigned char*token20,unsigned char*sig){ unsigned char em[256]; em[0]=0; em[1]=1;
  int ps=256-3-15-20; for(int i=0;i<ps;i++) em[2+i]=0xFF; em[2+ps]=0; for(int i=0;i<15;i++) em[3+ps+i]=SHA1_DI[i];
  for(int i=0;i<20;i++) em[256-20+i]=token20[i]; rsa_sign_raw(em,sig); }
