#include <initializer_list>
#define SELFTEST
#include <cassert>
#include "lite.cpp"
int main(int argc,char**argv){
 printf("Device mode: %d (1=USB 2=BT)\n",int(detect()));
 testing=true;mode=USB;cap.port.addr=2;
 // Synthetic USB vectors run without private captures or a connected keyboard.
 BYTE usb[37]={27}; usb[16]=1;usb[19]=2;usb[21]=0x82;usb[22]=1;usb[23]=10;usb[27]=1;
 usb[36]=2;usb[30]=6;cap.parse(usb,37);assert(ownsCtrl&&nCopy==1);
 usb[30]=25;cap.parse(usb,37);assert(ownsCtrl&&nPaste==1);
 usb[36]=0;cap.parse(usb,37);assert(!ownsCtrl);
 usb[28]=1;cap.parse(usb,37);assert(!ownsCtrl&&nPaste==1);
 usb[28]=0;usb[30]=0;cap.parse(usb,37);
 for(int k=0;k<12;k++){
  usb[30]=BYTE(58+k);cap.parse(usb,37);assert(prev[VK_F1+k]&&!atLayer[VK_F1+k]);
  usb[30]=0;cap.parse(usb,37);
  usb[28]=1;usb[30]=BYTE(58+k);cap.parse(usb,37);assert(atLayer[VK_F1+k]);
  usb[28]=0;usb[30]=0;cap.parse(usb,37);
 }
 printf("PASS: simulated USB Globe C/V, plain Control excluded, 24 top-row states\n");
 nCopy=nPaste=nPress=nRelease=0;
 for(int i=1;i<argc;i++){
  auto file=argv[i];
  FILE* fp=nullptr;assert(!fopen_s(&fp,file,"rb"));
  BYTE h[24];assert(fread(h,1,24,fp)==24);cap.feed(h,24);
  BYTE p[65536];BYTE rec[16];int n=0;
  while(fread(rec,1,16,fp)==16){
   DWORD size=u32(rec+8);assert(size<=sizeof p && fread(p,1,size,fp)==size);
   if(size!=37||p[21]!=0x82||p[27]!=1)continue;
   cap.port.addr=u16(p+19);cap.feed(rec,16);cap.feed(p,11);cap.feed(p+11,size-11);n++;
  }
  fclose(fp);assert(n>0 && !cap.broken && !ownsCtrl);printf("%d reports; fn %d/%d\n",n,nPress,nRelease);
  cap.header=true;cap.need=24;cap.filled=0;
 }
 if(argc>1)assert(nPress>0&&nPress==nRelease);
 mode=BT;cap.link=42;cap.cid=65;cap.port.addr=1;
 BYTE pkt[46]={27};pkt[16]=1;pkt[19]=1;pkt[21]=130;pkt[22]=3;pkt[23]=19;
 pkt[27]=43;pkt[28]=32;pkt[29]=15;pkt[31]=11;pkt[33]=65;pkt[35]=161;pkt[36]=1;pkt[45]=2;
 cap.parse(pkt,46);assert(!ownsCtrl);
 pkt[27]=42;pkt[33]=66;cap.parse(pkt,46);assert(!ownsCtrl);
 pkt[33]=65;pkt[39]=6;cap.parse(pkt,46);assert(ownsCtrl&&nCopy==1);
 pkt[39]=25;cap.parse(pkt,46);assert(nPaste==1);
 pkt[45]=0;cap.parse(pkt,46);assert(!ownsCtrl);
 printf("PASS: BT mock, other handle/audio channel ignored, Globe C V, release\n");
 return 0;
}
