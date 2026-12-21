// OpenMagicKeyboardWin - local A2450 helper. MIT. No packet or keystroke logging.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <dbt.h>
#include <shellapi.h>
#include <strsafe.h>
#include <wbemidl.h>
#include <wtsapi32.h>
#include <stdio.h>
#pragma comment(lib,"gdi32")
#pragma comment(lib,"user32")
#pragma comment(lib,"shell32")
#pragma comment(lib,"ole32")
#pragma comment(lib,"oleaut32")
#pragma comment(lib,"wbemuuid")
#pragma comment(lib,"wtsapi32")
static const GUID keyboards={0x884b96c3,0x56ef,0x11d1,{0xbc,0x8c,0,0xa0,0xc9,0x14,5,0xdd}};
static const wchar_t usbKey[]=L"\\\\?\\HID#VID_05AC&PID_029C&MI_01&COL01#";
static const wchar_t btKey[]=L"\\\\?\\HID#{00001124-0000-1000-8000-00805F9B34FB}_VID&0001004C_PID&029C&COL01#";
enum Mode {None,USB,BT};
using byte_t=unsigned char;
static HWND wnd;
static NOTIFYICONDATAW tray={};
static HHOOK hook;
static bool allowBT=false,missing=false,failed=false;
static bool locked=false,paused=false,done=false,testing=false,ownsCtrl=false,physicalRight=false;
static int nPress,nRelease,nMedia,nLayer,nCopy,nPaste;
static ULONGLONG lastSignal;
static const UINT TRAY=WM_APP+10;
static const DWORD tag=0x414b3235;
static Mode mode=None;
static USHORT u16(const byte_t*p){return USHORT(p[0]|(p[1]<<8));}
static DWORD u32(const byte_t*p){return u16(p)|(DWORD(u16(p+2))<<16);}
static bool prefix(const WCHAR*s,const WCHAR*t){return !_wcsnicmp(s,t,wcslen(t));}
static Mode detect(){
 RAWINPUTDEVICELIST list[96]; UINT n=ARRAYSIZE(list);
 UINT got=GetRawInputDeviceList(list,&n,sizeof(list[0]));
 if(got==UINT(-1))return None;
 int usb=0,bt=0,wireless=0;
 for(UINT i=0;i<got;i++)if(list[i].dwType==RIM_TYPEKEYBOARD){
  WCHAR name[1024]={}; UINT length=ARRAYSIZE(name);
  if(GetRawInputDeviceInfoW(list[i].hDevice,RIDI_DEVICENAME,name,&length)==UINT(-1))continue;
  if(prefix(name,usbKey))usb++;
  if(prefix(name,btKey))bt++;
  if(prefix(name,L"\\\\?\\HID#{00001124-"))wireless++;
 }
 return usb==1?USB:(!usb && bt==1 && wireless==1?BT:None);
}
static HANDLE openDev(const WCHAR* name,DWORD access,DWORD share=3,DWORD flags=0){
 return CreateFileW(name,access,share,nullptr,OPEN_EXISTING,flags,nullptr);
}
static bool io(HANDLE h,DWORD op,void*in,DWORD size,void*out=nullptr,DWORD outSize=0){
 DWORD bytes=0;
 return DeviceIoControl(h,op,in,size,out,outSize,&bytes,nullptr)!=0;
}
struct Port {
 WCHAR dev[64],hub[1024]; DWORD index=0,id=0; int addr=0;
 int query(HANDLE h){
  byte_t b[4096]={};
  if(!io(h,0x220448,&index,4,b,sizeof b)||u32(b+12)!=id||b[31]!=1)return 0;
  return u16(b+25);
 }
 bool online(){
  HANDLE u=openDev(hub,GENERIC_WRITE);if(u==INVALID_HANDLE_VALUE)return false;
  int result=query(u);CloseHandle(u);return addr && result==addr;
 }
 bool find(Mode m){
  id=m==USB?0x029c05ac:0x00328087;
  for(int i=1;i<=32;i++){
   StringCchPrintfW(dev,64,L"\\\\.\\USBPcap%d",i);
   HANDLE h=openDev(dev,0);if(h==INVALID_HANDLE_VALUE)continue;
   WCHAR s[1024]={};bool ok=io(h,0x22200c,nullptr,0,s,sizeof(s)-2);CloseHandle(h);
   if(!ok||wcslen(s)<5)continue;
   StringCchPrintfW(hub,1024,L"\\\\.\\%s",s+4);
   HANDLE u=openDev(hub,GENERIC_WRITE);if(u==INVALID_HANDLE_VALUE)continue;
   for(index=1;index<=32;index++){
    addr=query(u);if(addr>0&&addr<128){CloseHandle(u);return true;}
   }
   CloseHandle(u);
  }
  return false;
 }
};
static INPUT key(WORD vk,bool up=false){
 INPUT in={};in.type=INPUT_KEYBOARD;in.ki.wVk=vk;in.ki.dwExtraInfo=tag;
 in.ki.wScan=WORD(MapVirtualKeyW(vk,MAPVK_VK_TO_VSC));
 if(up)in.ki.dwFlags|=KEYEVENTF_KEYUP;
 if(vk==VK_RCONTROL||vk==VK_LWIN||vk>=VK_VOLUME_MUTE||(vk>=VK_PRIOR&&vk<=VK_DOWN)||vk==VK_DELETE)
  in.ki.dwFlags|=KEYEVENTF_EXTENDEDKEY;
 return in;
}
static void setCtrl(bool down){
 if(down==ownsCtrl)return;
#ifdef SELFTEST
 ownsCtrl=down;if(down)nPress++;else nRelease++;return;
#else
 if(down&&(physicalRight||(GetAsyncKeyState(VK_RCONTROL)&0x8000)))return;
 if(!down&&physicalRight){ownsCtrl=false;return;}
 INPUT in=key(VK_RCONTROL,!down);
 if(SendInput(1,&in,sizeof in)==1){ownsCtrl=down;if(down)nPress++;else nRelease++;}
#endif
}
static void tap(WORD k,bool win=false){
 INPUT in[4]={key(VK_LWIN),key(k),key(k,true),key(VK_LWIN,true)};
 if(win && ((GetAsyncKeyState(VK_LWIN)|GetAsyncKeyState(VK_RWIN)|GetAsyncKeyState(VK_CONTROL)|GetAsyncKeyState(VK_MENU)|GetAsyncKeyState(VK_SHIFT))&0x8000))return;
 UINT sent=SendInput(win?4:2,in+(win?0:1),sizeof(INPUT));
 if(win&&sent&&sent<4)SendInput(4-sent,in+sent,sizeof(INPUT));
 if(!win&&sent==1)SendInput(1,in+2,sizeof(INPUT));
}
// Use WMI only for internal panel brightness, on a worker so the keyboard never waits.
static volatile LONG levelDelta, busy;
static IWbemClassObject* query(IWbemServices*s,const wchar_t*q){
 IEnumWbemClassObject* rows=nullptr; IWbemClassObject* obj=nullptr;ULONG n=0;
 BSTR w=SysAllocString(L"WQL"),b=SysAllocString(q);
 if(SUCCEEDED(s->ExecQuery(w,b,WBEM_FLAG_FORWARD_ONLY|WBEM_FLAG_RETURN_IMMEDIATELY,nullptr,&rows))){
  rows->Next(1500,1,&obj,&n);rows->Release();
 }
 SysFreeString(b);SysFreeString(w);return obj;
}
static void brightness(int delta){
 IWbemLocator*l=nullptr;IWbemServices*s=nullptr;
 if(FAILED(CoCreateInstance(CLSID_WbemLocator,nullptr,CLSCTX_INPROC_SERVER,IID_IWbemLocator,(void**)&l)))return;
 BSTR ns=SysAllocString(L"ROOT\\WMI");
 HRESULT hr=l->ConnectServer(ns,nullptr,nullptr,nullptr,0,nullptr,nullptr,&s);
 SysFreeString(ns);l->Release();if(FAILED(hr))return;
 CoSetProxyBlanket(s,RPC_C_AUTHN_WINNT,RPC_C_AUTHZ_NONE,nullptr,RPC_C_AUTHN_LEVEL_CALL,RPC_C_IMP_LEVEL_IMPERSONATE,nullptr,EOAC_NONE);
 auto a=query(s,L"SELECT * FROM WmiMonitorBrightness WHERE Active=True");
 auto m=query(s,L"SELECT * FROM WmiMonitorBrightnessMethods WHERE Active=True");
 VARIANT value={},path={};
 if(a&&m&&SUCCEEDED(a->Get(L"CurrentBrightness",0,&value,nullptr,nullptr))&&value.vt==VT_UI1&&
    SUCCEEDED(m->Get(L"__PATH",0,&path,nullptr,nullptr))&&path.vt==VT_BSTR){
  BSTR meth=SysAllocString(L"WmiSetBrightness"),type=SysAllocString(L"WmiMonitorBrightnessMethods");
  IWbemClassObject*c=nullptr,*def=nullptr,*args=nullptr;
  if(SUCCEEDED(s->GetObject(type,0,nullptr,&c,nullptr))&&SUCCEEDED(c->GetMethod(meth,0,&def,nullptr))&&def&&SUCCEEDED(def->SpawnInstance(0,&args))){
   VARIANT timeout={};timeout.vt=VT_I4;timeout.lVal=0;
   int next=int(value.bVal)+delta; value.bVal=BYTE(next<1?1:next>100?100:next);
   if(SUCCEEDED(args->Put(L"Brightness",0,&value,0))&&SUCCEEDED(args->Put(L"Timeout",0,&timeout,0)))
    s->ExecMethod(path.bstrVal,meth,0,nullptr,args,nullptr,nullptr);
  }
  if(args)args->Release();if(def)def->Release();if(c)c->Release();
  SysFreeString(meth);SysFreeString(type);
 }
 VariantClear(&path);VariantClear(&value);
 if(m)m->Release();if(a)a->Release();s->Release();
}
static DWORD WINAPI changeLight(void*){
 HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
 if(SUCCEEDED(hr)){
  for(;;){LONG v=InterlockedExchange(&levelDelta,0);if(!v)break;brightness(v);}
  CoUninitialize();
 }
 InterlockedExchange(&busy,0);return 0;
}
static void action(int k){
 if(k<=1){
  InterlockedExchangeAdd(&levelDelta,k?5:-5);
  if(!InterlockedExchange(&busy,1)){
   HANDLE t=CreateThread(nullptr,0,changeLight,nullptr,0,nullptr);
   if(t)CloseHandle(t);else InterlockedExchange(&busy,0);
  }
 }else if(k<6){static const WORD chords[]={VK_TAB,'S','H','N'};tap(chords[k-2],true);}
 else {static const WORD media[]={177,179,176,173,174,175};tap(media[k-6]);}
 nMedia++;
}
static bool fn,layer,phaseBlocked,inside;
static bool held[256],prev[256],atLayer[256];
static DWORD tick[256];
static WORD delayed[24];static UINT pending;
static DWORD pendingAt;
static bool oldC,oldV;
static void flush(){
 if(!pending)return;
 if(GetTickCount()-pendingAt>2500){pending=0;return;}
 if(layer||fn||((GetAsyncKeyState(VK_CONTROL)|GetAsyncKeyState(VK_LWIN)|GetAsyncKeyState(VK_RWIN))&0x8000))return;
 UINT n=pending;pending=0;
 for(UINT i=0;i<n;i++){tap(delayed[i]);nLayer++;}
}
static void reset(){
 setCtrl(false);fn=layer=phaseBlocked=oldC=oldV=false;pending=0;
 ZeroMemory(tick,sizeof tick);ZeroMemory(prev,sizeof prev);ZeroMemory(held,sizeof held);
 KillTimer(wnd,2);KillTimer(wnd,3);
}
static void report(const BYTE*r){
 bool f=(r[9]&2)!=0, l=(r[1]&1)!=0;
 lastSignal=GetTickCount64();
 if(!f)phaseBlocked=false;
 if(f!=fn){
  fn=f;setCtrl(f&&!phaseBlocked);
  if(wnd){if(f)SetTimer(wnd,2,300,nullptr);else KillTimer(wnd,2);}
 }
 bool cur[256]={};bool c=false,v=false;
 for(int j=3;j<=8;j++){
  int u=r[j];
  if(u>=58&&u<=69)cur[VK_F1+u-58]=true;
  if(u>=79&&u<=82){static const int dirs[]={VK_RIGHT,VK_LEFT,VK_DOWN,VK_UP};cur[dirs[u-79]]=true;}
  if(u==42)cur[VK_BACK]=true;
  if(testing&&u==6)c=true;
  if(testing&&u==25)v=true;
 }
 if(testing&&f&&!l){if(c&&!oldC)nCopy++;if(v&&!oldV)nPaste++;}
 oldC=c;oldV=v;
 for(int k=8;k<=VK_F12;k++)if(cur[k]!=prev[k]){
  prev[k]=cur[k];
  if(cur[k]){atLayer[k]=l;tick[k]=GetTickCount();}
 }
 layer=l;
 if(!l&&pending)SetTimer(wnd,3,20,nullptr);
}
// Keep the read buffer in zero-initialized storage, outside the initialized PE data.
static BYTE buf[32768];
struct Capture {
 Port port={};
 HANDLE h=INVALID_HANDLE_VALUE,ev=nullptr;
 OVERLAPPED ov={};
 bool waiting=false,broken=false;
 BYTE packet[64]={};DWORD filled=0,need=24;bool header=true;
 int link=-1,cid=-1;
 bool control(DWORD op,void*in,DWORD n){
  DWORD got=0;OVERLAPPED o={};o.hEvent=ev;ResetEvent(ev);
  if(DeviceIoControl(h,op,in,n,nullptr,0,&got,&o))return true;
  return GetLastError()==ERROR_IO_PENDING && GetOverlappedResult(h,&o,&got,TRUE);
 }
 void parse(const BYTE*p,DWORD n){
  if(n<37||u32(p+10)||u16(p+19)!=port.addr||!(p[16]&1))return;
  DWORD j=u16(p),len=u32(p+23);
  if(j<27||j>n||len!=n-j)return;
  const BYTE*b=p+j;
  if(mode==USB){
   if((p[21]==0x82||p[21]==255)&&len==10&&b[0]==1)report(b);
   return;
  }
  if(mode!=BT||p[22]!=3||!(p[21]&128))return;
  if(len==20&&b[0]==2){++b;--len;}
  if(len!=19||(u16(b)&0x3000)==0x1000||u16(b+2)!=15||u16(b+4)!=11||
     u16(b+6)<64||b[8]!=0xa1||b[9]!=1||b[11]!=0)return;
  int handle=u16(b)&4095,channel=u16(b+6);
  if(link<0){
   if(detect()!=BT)return;
   link=handle;cid=channel;
  }
  if(link==handle&&cid==channel)report(b+9);
 }
 void feed(const BYTE*data,DWORD n){
  while(n&&!broken){
   DWORD use=need-filled;if(use>n)use=n;
   CopyMemory(packet+filled,data,use);data+=use;n-=use;filled+=use;
   if(filled!=need)continue;
   if(header){
    if(u32(packet)!=0xa1b2c3d4||u32(packet+20)!=249){broken=true;break;}
    header=false;need=16;filled=0;
   }else if(need==16){
    DWORD size=u32(packet+8);
    if(size<1||size>48){broken=true;break;}
    need=16+size;
   }else{
    parse(packet+16,need-16);filled=0;need=16;
   }
  }
 }
 void pump(){
  if(inside||broken||h==INVALID_HANDLE_VALUE)return;
  inside=true;
  for(int pass=0;pass<8&&!broken;pass++){
   DWORD n=0;
   if(waiting){
    if(!GetOverlappedResult(h,&ov,&n,FALSE)){
     if(GetLastError()!=ERROR_IO_INCOMPLETE)broken=true;
     break;
    }
    waiting=false;
   }else{
    ov={};ov.hEvent=ev;ResetEvent(ev);
    if(!ReadFile(h,buf,sizeof(buf),&n,&ov)){
     if(GetLastError()==ERROR_IO_PENDING)waiting=true;else broken=true;
     break;
    }
   }
   if(!n){broken=true;break;}
   feed(buf,n);
  }
  if(!waiting)SetEvent(ev);
  inside=false;
 }
 void close(){
  reset();
  if(h!=INVALID_HANDLE_VALUE){
   if(waiting){CancelIoEx(h,&ov);DWORD got;GetOverlappedResult(h,&ov,&got,TRUE);}
   CloseHandle(h);h=INVALID_HANDLE_VALUE;
  }
  mode=None;waiting=broken=false;link=cid=-1;filled=0;need=24;header=true;
  ResetEvent(ev);SecureZeroMemory(buf,sizeof buf);
 }
 bool start(Mode m){
  if(!port.find(m))return false;
  h=openDev(port.dev,GENERIC_READ|GENERIC_WRITE,0,FILE_FLAG_OVERLAPPED);
  if(h==INVALID_HANDLE_VALUE)return false;
  DWORD snap=48,capacity=65536;BYTE mask[17]={};mask[port.addr/8]=BYTE(1u<<(port.addr%8));
  if(!port.online()||!control(0x226010,&snap,4)||!control(0x226000,&capacity,4)||!control(0x22e004,mask,sizeof mask)){
   close();return false;
  }
  mode=m;pump();return !broken;
 }
} cap;
static LRESULT CALLBACK keyboard(int n,WPARAM w,LPARAM l){
 if(n==HC_ACTION&&!inside&&mode!=None){
  auto p=(KBDLLHOOKSTRUCT*)l;DWORD k=p->vkCode;
  if(!(p->flags&LLKHF_INJECTED)&&k<256){
   bool up=(p->flags&LLKHF_UP)!=0,top=k>=VK_F1&&k<=VK_F12;
   if(k==VK_RCONTROL){physicalRight=!up;if(!up)ownsCtrl=false;}
   // Physical Ctrl, letters, and all other ordinary keys always pass through.
   if(top||((layer||held[k])&&(k==VK_BACK||(k>=VK_LEFT&&k<=VK_DOWN)))){
    if(up&&held[k]){held[k]=false;return 1;}
    if(!up){
     bool repeat=held[k];
     if(!repeat){
      if(!tick[k]&&WaitForSingleObject(cap.ev,9)==WAIT_OBJECT_0)cap.pump();
      if(!tick[k]||GetTickCount()-tick[k]>55||(!top&&!atLayer[k]))return CallNextHookEx(nullptr,n,w,l);
      tick[k]=0;held[k]=true;
     }
     if(atLayer[k]){
      // Never force another keyboard's Ctrl up. Defer until Control is released.
      static const WORD nav[]={VK_HOME,VK_PRIOR,VK_END,VK_NEXT};
      if(!repeat&&pending<ARRAYSIZE(delayed)){
       delayed[pending++]=top?WORD(k):k==VK_BACK?WORD(VK_DELETE):nav[k-VK_LEFT];
       pendingAt=GetTickCount();SetTimer(wnd,3,30,nullptr);
      }
     }else if(top&&(!repeat||k<=VK_F2||k>=VK_F11))PostMessageW(wnd,WM_APP+2,k-VK_F1,0);
     return 1;
    }
   }
  }
 }
 return CallNextHookEx(nullptr,n,w,l);
}
static UINT shellRestart;
static const WCHAR* label(){
 if(paused)return L"已暂停";
 if(missing)return L"未检测到 USBPcap";
 if(failed)return L"连接失败，请直连或检查占用";
 if(mode!=None&&!hook)return L"仅 Fn，顶排不可用";
 if(mode==USB)return L"USB 已连接";
 if(mode==BT)return L"蓝牙已连接";
 return allowBT?L"等待 A2450":L"等待 A2450 · 仅 USB";
}
static bool haveCapture(){
 WCHAR path[32], target[512];
 for(int i=1;i<=32;++i){
  StringCchPrintfW(path,32,L"USBPcap%d",i);
  if(QueryDosDeviceW(path,target,512))return true;
 }
 return false;
}
static void status(bool create=false){
 WCHAR s[256];StringCchPrintfW(s,256,L"OpenMagic %s | Fn %d/%d | Media %d | Layer %d | FnC %d FnV %d",label(),nPress,nRelease,nMedia,nLayer,nCopy,nPaste);
 SetWindowTextW(wnd,s);
 StringCchPrintfW(tray.szTip,ARRAYSIZE(tray.szTip),L"妙控键盘 · %s\n地球键 = Ctrl  |  右键管理",label());
 Shell_NotifyIconW(create?NIM_ADD:NIM_MODIFY,&tray);
}
static void disconnect(){
 if(hook){UnhookWindowsHookEx(hook);hook=nullptr;}
 cap.close();
}
static void sync(){
 const WCHAR* before=label();
 Mode target=locked||paused?None:detect();
 if(target==BT&&!allowBT)target=None;
 if(mode==None)missing=!haveCapture();
 failed=false;
 if(mode!=None&&(target!=mode||cap.broken||!cap.port.online()))disconnect();
 if(!missing&&mode==None&&target!=None&&cap.start(target)){
  physicalRight=(GetAsyncKeyState(VK_RCONTROL)&0x8000)!=0&&!ownsCtrl;
  hook=SetWindowsHookExW(WH_KEYBOARD_LL,keyboard,GetModuleHandleW(nullptr),0);
 }
 failed=target!=None&&mode==None;
 if(testing||before!=label())status();
}
static void menu(){
 HMENU m=CreatePopupMenu();
 WCHAR title[96];StringCchPrintfW(title,96,L"妙控键盘 · %s",label());
 AppendMenuW(m,MF_GRAYED,0,title);
 AppendMenuW(m,MF_STRING,1,paused?L"恢复映射":L"暂停映射");
 AppendMenuW(m,MF_STRING,2,L"重新连接");
 AppendMenuW(m,MF_STRING,4,L"按键说明与隐私");
 AppendMenuW(m,MF_STRING,3,L"退出本次运行");
 POINT pt;GetCursorPos(&pt);SetForegroundWindow(wnd);
 int choice=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,wnd,nullptr);
 DestroyMenu(m);
 if(choice==4)MessageBoxW(wnd,
  L"地球键 = 右 Ctrl。原 Control 配 F 键、方向键、退格，松开 Control 后生效。\n"
  L"F1–2 内置屏亮度，F3–6 任务视图、搜索、语音、通知中心，F7–12 媒体和音量。\n\n"
  L"程序使用 USBPcap 和键盘钩子，不保存或发送按键。异常时先松开地球键，再暂停或退出。",
  allowBT?L"OpenMagic Lite · USB 和蓝牙":L"OpenMagic Lite · 仅 USB",MB_OK);
 if(choice==1)paused=!paused;
 if(choice==2)disconnect();
 if(choice==3)DestroyWindow(wnd);else {sync();status();}
}
static LRESULT CALLBACK windowProc(HWND h,UINT msg,WPARAM w,LPARAM l){
 if(shellRestart&&msg==shellRestart){status(true);return 0;}
 switch(msg){
 case TRAY:if(l==WM_RBUTTONUP||l==WM_LBUTTONUP)menu();return 0;
 case WM_APP+2:if(w<12&&mode!=None)action(int(w));return 0;
 case WM_TIMER:
  if(w==1||w==4){if(w==4)KillTimer(h,4);sync();}
  if(w==2&&fn&&(!cap.port.online()||GetTickCount64()-lastSignal>12000)){
    phaseBlocked=true;setCtrl(false);if(!ownsCtrl)KillTimer(h,2);
  }
  if(w==3){flush();if(!pending)KillTimer(h,3);}
  return 0;
 case WM_DEVICECHANGE:
  if(w==DBT_DEVICEREMOVECOMPLETE||w==DBT_DEVICEARRIVAL||w==DBT_DEVNODES_CHANGED){
   if(w==DBT_DEVICEREMOVECOMPLETE&&mode!=None){disconnect();status();}
   SetTimer(h,4,400,nullptr);
  }
  break;
 case WM_WTSSESSION_CHANGE:
  if(w==WTS_SESSION_LOCK||w==WTS_CONSOLE_DISCONNECT){locked=true;disconnect();}
  if(w==WTS_SESSION_UNLOCK||w==WTS_CONSOLE_CONNECT){locked=false;SetTimer(h,4,500,nullptr);}
  return 0;
 case WM_POWERBROADCAST:
  if(w==PBT_APMSUSPEND)disconnect();
  if(w==PBT_APMRESUMEAUTOMATIC)SetTimer(h,4,800,nullptr);
  return TRUE;
 case WM_ENDSESSION:if(w)disconnect();return 0;
 case WM_DESTROY:
  disconnect();Shell_NotifyIconW(NIM_DELETE,&tray);WTSUnRegisterSessionNotification(h);
  done=true;PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,msg,w,l);
}
#ifndef SELFTEST
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int){
 HANDLE mutex=CreateMutexW(nullptr,FALSE,L"Local\\OMK_A2450_Tray_v1");
 const bool background=!wcscmp(args,L"/usb")||!wcscmp(args,L"/both");
 if(!mutex||GetLastError()==ERROR_ALREADY_EXISTS){
  if(!background)MessageBoxW(nullptr,L"已有实例在运行，请查看任务栏右下角的托盘菜单。",L"OpenMagic Lite",MB_OK);
  return 1;
 }
 if(!background){
  if(!haveCapture()){
   MessageBoxW(nullptr,L"没有检测到 USBPcap。请从 desowin.org/usbpcap/ 安装后重启，再运行本程序。\n本工具不会自动下载或安装驱动。",L"OpenMagic Lite · 缺少组件",MB_ICONWARNING);
   return 5;
  }
  int consent=MessageBoxW(nullptr,
    L"A2450 · 地球键用作 Ctrl，顶排调亮度与音量。\n\n"
    L"是否同时启用蓝牙？蓝牙会读取本机 Intel 8087:0032 适配器的数据片段，可能涉及其他设备。\n"
    L"使用 USBPcap 处理按键，不保存、不上传。只试用一次，不改自启。\n\n"
    L"是  =  USB 和蓝牙\n否  =  仅 USB\n取消  =  不运行\n\n运行后请看右下角托盘图标。",
    L"OpenMagic Lite · 选择连接方式",MB_YESNOCANCEL|MB_DEFBUTTON2|MB_ICONINFORMATION);
  if(consent==IDCANCEL||!consent)return 0;
  allowBT=consent==IDYES;
 }else allowBT=!wcscmp(args,L"/both");
 testing=!wcscmp(args,L"/test");
 WNDCLASSW wc={};wc.lpfnWndProc=windowProc;wc.lpszClassName=L"OpenMagicKeyboard.A2450";wc.hInstance=instance;
 if(!RegisterClassW(&wc))return 2;
 cap.ev=CreateEventW(nullptr,TRUE,FALSE,nullptr);if(!cap.ev)return 3;
 wnd=CreateWindowW(wc.lpszClassName,L"OpenMagic",testing?WS_OVERLAPPED|WS_SYSMENU|WS_CAPTION|WS_MINIMIZEBOX:WS_POPUP,70,70,760,122,nullptr,nullptr,instance,nullptr);if(!wnd)return 4;
 if(testing){
  HWND labelWnd=CreateWindowW(L"STATIC",L"  妙控键盘 · 地球键 Fn = Ctrl    |    F11 / F12 调音量\n  仅显示测试计数。关闭本窗口即停止映射。",WS_CHILD|WS_VISIBLE,0,0,760,100,wnd,nullptr,instance,nullptr);
  SendMessageW(labelWnd,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);ShowWindow(wnd,SW_SHOWNOACTIVATE);
 }
 DEV_BROADCAST_DEVICEINTERFACE_W f={};f.dbcc_size=sizeof f;f.dbcc_devicetype=DBT_DEVTYP_DEVICEINTERFACE;f.dbcc_classguid=keyboards;
 HDEVNOTIFY notify=RegisterDeviceNotificationW(wnd,&f,DEVICE_NOTIFY_WINDOW_HANDLE);
 WTSRegisterSessionNotification(wnd,NOTIFY_FOR_THIS_SESSION);
 tray.cbSize=sizeof tray;tray.hWnd=wnd;tray.uID=1;tray.uFlags=NIF_TIP|NIF_ICON|NIF_MESSAGE;
 tray.uCallbackMessage=TRAY;tray.hIcon=LoadIconW(nullptr,IDI_APPLICATION);
 shellRestart=RegisterWindowMessageW(L"TaskbarCreated");status(true);sync();
 SetTimer(wnd,1,testing?1500:15000,nullptr);
 while(!done){
  DWORD a=MsgWaitForMultipleObjectsEx(1,&cap.ev,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
  if(a==WAIT_FAILED)break;
  if(a==WAIT_OBJECT_0){cap.pump();if(cap.broken){disconnect();SetTimer(wnd,4,800,nullptr);}}
  MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
   if(msg.message==WM_QUIT){done=true;break;}
   TranslateMessage(&msg);DispatchMessageW(&msg);
  }
 }
 if(IsWindow(wnd))DestroyWindow(wnd);
 if(notify)UnregisterDeviceNotification(notify);
 CloseHandle(cap.ev);CloseHandle(mutex);return 0;
}
#endif
