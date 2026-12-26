#define UNICODE
#define _UNICODE
#include <windows.h>
#include <windowsx.h>
#include <math.h>
#include <stdio.h>
#define C RGB
HWND clockH,panel;
int x,y,w,h,sec=300,zoom=100,alpha=72,color=0,blink=1;
double dpi;
BOOL running=0,drag;
POINT anchor;
ULONGLONG end,left,hover,away,top;
COLORREF colors[]={C(255,62,76),C(255,157,78),C(255,215,130),C(99,233,187),C(108,189,255),C(192,158,255),C(250,250,255)};
int limit(int a,int b,int c){return a<b?b:a>c?c:a;}
int D(int n){return (int)round(n*dpi);}
HFONT font(int n,const WCHAR*face,int weight){return CreateFontW(-n,0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,face);}
void label(HDC dc,LPCWSTR s,int a,int b,int r,int t,int size,COLORREF col,LPCWSTR face,int weight){
 HFONT f=font(size,face,weight),old=SelectObject(dc,f);
 RECT q={a,b,r,t}; SetBkMode(dc,TRANSPARENT);SetTextColor(dc,col);
 DrawTextW(dc,s,-1,&q,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
 SelectObject(dc,old);DeleteObject(f);
}
double veil;
int dirty=1;
void draw(double light){
 HDC dc=CreateCompatibleDC(NULL);BITMAPINFO bi={0};bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
 DWORD *p;HBITMAP bm=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&p,NULL,0),old=SelectObject(dc,bm);
 ZeroMemory(p,w*h*4);int n=(int)((left+999)/1000);WCHAR s[16];swprintf(s,16,L"%02d:%02d",n/60,n%60);
 int cell=h*43/100;
 for(int i=0;i<5;i++){WCHAR ch[]={s[i],0};int mid=w/2+(i-2)*cell+(i<2?h/9:i>2?-h/9:0);
 label(dc,ch,mid-cell,-h/20,mid+cell,h-h/20,h*76/100,C(255,255,255),L"Segoe UI",600);}
 GdiFlush();COLORREF k=colors[color];double radius=h*.224;
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){
 int idx=j*w+i; double ink=(p[idx]&255)/255.0*light;
 double a=fmax(0,fabs(i+.5-w*.5)-w*.5+radius),b=fmax(0,fabs(j+.5-h*.5)-h*.5+radius);
 double edge=radius-sqrt(a*a+b*b),cover=fmin(1,fmax(0,edge+.5));
 unsigned seed=idx*2654435761u;seed^=seed>>15;
 double v=16+17*(1.-(double)j/h)+(int)(seed%7)-3;
 double op=alpha*.01;
 double rim=fmin(1,fmax(0,1.35*dpi+.5-edge));v+=rim*(55-32.*j/h);op=fmin(1,op+.14*rim);
 double base=op*(1-ink);
 int A=round(255*cover*(ink+base)),R=round(cover*(v*base+GetRValue(k)*ink)),G=round(cover*((v+3)*base+GetGValue(k)*ink)),B=round(cover*((v+11)*base+GetBValue(k)*ink));
 if(veil>0){
 double u=i+.5-w*.5,z=fabs(j+.5-h*.5);
 double dist=running?fmin(.144*h-z,.037*h-fabs(fabs(u)-.071*h)):fmin(u+.087*h,(.168*h-u-1.16*z)/1.532);
 double icon=fmin(1,fmax(0,dist+.5))*veil*cover,shade=.47*veil;
 A=round((A*(1-shade)+255*cover*shade)*(1-icon)+255*icon);
 R=round(R*(1-shade)*(1-icon)+255*icon);G=round(G*(1-shade)*(1-icon)+255*icon);B=round(B*(1-shade)*(1-icon)+255*icon);}
 p[idx]=((DWORD)A<<24)|(R<<16)|(G<<8)|B;}
 POINT pos={x,y},zero={0};SIZE sz={w,h};BLENDFUNCTION blend={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
 UpdateLayeredWindow(clockH,NULL,&pos,&sz,dc,&zero,0,&blend,ULW_ALPHA);
 SelectObject(dc,old);DeleteObject(bm);DeleteDC(dc);
}
RECT area(){
 RECT q={x,y,x+w,y+h};MONITORINFO m={sizeof(m)};GetMonitorInfo(MonitorFromRect(&q,MONITOR_DEFAULTTONEAREST),&m);return m.rcWork;
}
void layout(){
 RECT r=area();h=D(96)*zoom/100;w=h*5/2;x=limit(x,r.left,r.right-w);y=limit(y,r.top,r.bottom-h);
 draw(1);
 int px=limit(x+w/2-D(160),r.left,r.right-D(320)),py=y+h+D(7);
 if(py+D(332)>r.bottom)py=y-D(339);
 SetWindowPos(panel,HWND_TOPMOST,px,max(py,r.top),D(320),D(332),SWP_NOACTIVATE);
 dirty=1;
}
int S(int n){return 3*D(n);}
void box(HDC dc,int a,int b,int width,int height,COLORREF c,int rad){
 HBRUSH br=CreateSolidBrush(c),old=SelectObject(dc,br);SelectObject(dc,GetStockObject(NULL_PEN));
 RoundRect(dc,S(a),S(b),S(a+width),S(b+height),S(rad),S(rad));SelectObject(dc,old);DeleteObject(br);
}
#define TXT(str,X,Y,W,H,F,K) label(dc,str,S(X),S(Y),S((X)+(W)),S((Y)+(H)),S(F),K,L"Microsoft YaHei UI",500)
#define WHITE C(243,245,250)
#define DIM C(166,174,192)
#define TILE C(46,50,62)
int choice=1,manual,field,fresh,error,slide,press;
int val[2];
double tab=1,tv,sw=1,sv;
#define BG C(25,28,36)
#define ACC C(190,215,255)
void paint(){
 int W=D(320),H=D(332);
 HDC dc=CreateCompatibleDC(NULL),out=CreateCompatibleDC(NULL);
 BITMAPINFO bi={0};bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),3*W,-3*H,1,32,BI_RGB};
 DWORD *p,*q;HBITMAP bm=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&p,NULL,0),old=SelectObject(dc,bm);
 bi.bmiHeader.biWidth=W;bi.bmiHeader.biHeight=-H;
 HBITMAP small=CreateDIBSection(out,&bi,DIB_RGB_COLORS,(void**)&q,NULL,0),prev=SelectObject(out,small);
 box(dc,0,0,321,333,BG,0);
 TXT(L"会议汇报倒计时",14,5,129,44,16,WHITE);TXT(L"重置",195,5,54,44,13,ACC);TXT(L"退出",250,5,54,44,13,DIM);
 box(dc,16,53,288,44,C(13,16,22),26);
 box(dc,20+round(fmin(3.06,fmax(-.06,tab))*71),57,67,36,ACC,20);
 LPCWSTR options[]={L"3 分钟",L"5 分钟",L"10 分钟",L"手动设置"};
 for(int i=0;i<4;i++)TXT(options[i],20+71*i,57,67,36,13,fabs(tab-i)<.5?BG:WHITE);
 if(manual){
 box(dc,16,109,288,206,TILE,26);
 TXT(error?L"请输入 00:01 至 99:59":L"设置倒计时时长",20,116,280,37,14,error?colors[0]:WHITE);
 for(int i=0;i<2;i++){
 int X=36+127*i;WCHAR buf[8];swprintf(buf,8,L"%02d",val[i]);
 box(dc,X,164,83,58,field==i?ACC:BG,20);box(dc,X+2,166,79,54,BG,16);
 TXT(buf,X,164,83,58,28,field==i?ACC:WHITE);TXT(i?L"秒":L"分",X+83,164,36,58,15,DIM);}
 TXT(L"点击数字框输入，Tab 切换分秒",26,222,268,36,12,DIM);
 box(dc,36,260,95,38,BG,18);TXT(L"取消",36,260,95,38,14,WHITE);
 box(dc,141,260,142,38,ACC,18);TXT(L"应用",141,260,142,38,14,BG);
 }else{
 WCHAR info[64];swprintf(info,64,L"当前时长   %02d:%02d    ·    点击数字%ls",sec/60,sec%60,running?L"暂停":L"开始");
 TXT(info,10,102,300,30,13,DIM);
 TXT(L"数字颜色",16,146,65,32,14,DIM);
 for(int i=0;i<7;i++){int z=98+29*i;if(i==color){box(dc,z-4,149,26,26,WHITE,26);box(dc,z-2,151,22,22,C(24,27,35),22);}box(dc,z,153,18,18,colors[i],18);}
 for(int i=0;i<2;i++){
 int Y=188+i*46,val=i?alpha:zoom;WCHAR buf[12];swprintf(buf,12,L"%d%%",val);
 TXT(i?L"不透明度":L"界面大小",16,Y,65,32,14,DIM);
 int pos=99+139*(val-(i?5:50))/(i?95:200);
 box(dc,99,Y+14,139,4,C(65,71,86),4);box(dc,99,Y+14,pos-99,4,C(184,199,234),4);
 box(dc,pos-7,Y+9,14,14,WHITE,14);TXT(buf,247,Y,54,32,14,WHITE);}
 TXT(L"最后 10 秒闪烁",16,281,144,32,14,DIM);
 double f=fmin(1,fmax(0,sw));
 box(dc,255,286,44,23,C(61+32*f,67+111*f,82+66*f),23);
 box(dc,258+round(21*sw),289,17,17,WHITE,17);}
 GdiFlush();
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){
 int r=0,g=0,b=0;
 for(int m=0;m<3;m++)for(int n=0;n<3;n++){DWORD k=p[(3*j+m)*3*W+3*i+n];r+=k>>16&255;g+=k>>8&255;b+=k&255;}
 double rad=D(18),dx=fmax(0,fabs(i+.5-W*.5)-W*.5+rad),dy=fmax(0,fabs(j+.5-H*.5)-H*.5+rad);
 double a=fmin(1,fmax(0,rad+.5-sqrt(dx*dx+dy*dy)));
 q[j*W+i]=((DWORD)round(a*255)<<24)|((DWORD)round(r*a/9)<<16)|((DWORD)round(g*a/9)<<8)|(DWORD)round(b*a/9);}
 POINT zero={0};SIZE sz={W,H};BLENDFUNCTION blend={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
 UpdateLayeredWindow(panel,NULL,NULL,&sz,out,&zero,0,&blend,ULW_ALPHA);
 SelectObject(dc,old);SelectObject(out,prev);DeleteObject(bm);DeleteObject(small);DeleteDC(dc);DeleteDC(out);dirty=0;
}
void reset(){running=0;left=sec*1000;manual=0;dirty=1;draw(1);}
void toggle(){
 ULONGLONG now=GetTickCount64();
 if(running){left=end>now?end-now:0;running=0;}else{if(!left)left=sec*1000;end=now+left;running=1;}
 dirty=1;draw(1);
}
void apply(){
 int t=val[0]*60+val[1];dirty=1;
 if(t<1||val[1]>59){error=1;fresh=1;return;}
 sec=t;choice=3;reset();away=GetTickCount64();
}
void adjust(int X){
 if(slide==1){int old=w;zoom=50+5*limit((X-99)*40/139,0,40);x+=(old-D(96)*zoom/100*5/2)/2;RECT r=area();h=D(96)*zoom/100;w=h*5/2;x=limit(x,r.left,r.right-w);y=limit(y,r.top,r.bottom-h);}
 else alpha=5+limit((X-99)*95/139,0,95);
 draw(1);dirty=1;
}
void spring(double *z,double *speed,double goal,double dt){
 if(*z==goal&&!*speed)return;
 double d=*z-goal,v=*speed,c=cos(19*dt),s=sin(19*dt),e=exp(-16*dt);
 *z=goal+e*(d*c+(v+16*d)*s/19);
 *speed=e*(v*c-(16*v+617*d)*s/19);
 if(fabs(*z-goal)<.002&&fabs(*speed)<.05){*z=goal;*speed=0;}dirty=1;
}
void tick(){
 ULONGLONG now=GetTickCount64();static int last=-1;static ULONGLONG before;
 double dt=fmin(.05,(now-before)*.001);before=now;
 if(running){left=end>now?end-now:0;if(!left){running=0;dirty=1;}}
 POINT pt;GetCursorPos(&pt);RECT r;GetWindowRect(clockH,&r);
 BOOL over=PtInRect(&r,pt);GetWindowRect(panel,&r);
 double old=veil,aim=over&&!drag&&!slide;
 veil+=(aim-veil)*(1-exp(-dt*22));if(fabs(aim-veil)<.005)veil=aim;
 int n=(left+999)/1000;
 BOOL pulse=running&&blink&&left<=10000;
 if(pulse||n!=last||veil!=old){double t=10-left*.001;draw(pulse?.72+.28*cos(6.283185307*(.6*t+.09*t*t)):1);last=n;}
 if(!press&&!slide){
 if(over){if(!hover)hover=now;if(now-hover>330&&!IsWindowVisible(panel)){layout();paint();ShowWindow(panel,SW_SHOWNOACTIVATE);}}
 else hover=0;
 if(over||(IsWindowVisible(panel)&&PtInRect(&r,pt))||manual)away=now;
 else if(now-away>550&&IsWindowVisible(panel))ShowWindow(panel,SW_HIDE);
 }
 spring(&tab,&tv,manual?3:choice,dt);spring(&sw,&sv,blink,dt);
 if(dirty&&IsWindowVisible(panel))paint();
 if(now-top>800){top=now;SetWindowPos(clockH,HWND_TOPMOST,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE);}
}
LRESULT CALLBACK proc(HWND a,UINT m,WPARAM b,LPARAM l){
 int X=round(GET_X_LPARAM(l)/dpi),Y=round(GET_Y_LPARAM(l)/dpi);
 switch(m){
 case WM_CLOSE:PostQuitMessage(0);return 0;
 case WM_TIMER:tick();return 0;
 case WM_KEYDOWN:
 if(b==VK_ESCAPE){manual=0;ShowWindow(panel,SW_HIDE);hover=0;return 0;}
 if(manual){
 dirty=1;error=0;
 if(b==VK_RETURN)apply();
 else if(b==VK_TAB||b==VK_LEFT||b==VK_RIGHT){field^=1;fresh=1;}
 else if(b==VK_BACK){val[field]=fresh?0:val[field]/10;fresh=0;}
 else{
 if(b>=VK_NUMPAD0&&b<=VK_NUMPAD9)b=b-VK_NUMPAD0+'0';
 if(b>='0'&&b<='9'){val[field]=(fresh?0:val[field]%10)*10+b-'0';fresh=0;}}
 return 0;}
 break;
 case WM_LBUTTONDOWN:
 if(a==clockH){press=1;anchor=(POINT){GET_X_LPARAM(l),GET_Y_LPARAM(l)};SetCapture(a);return 0;}
 SetFocus(panel);dirty=1;
 if(Y<46&&X>252)PostQuitMessage(0);
 else if(Y<46&&X>195)reset();
 else if(Y>=53&&Y<=97&&X>=16&&X<304){
 int i=(X-16)/72;
 if(i==3){manual=1;val[0]=sec/60;val[1]=sec%60;fresh=1;field=error=0;}
 else{choice=i;sec=(int[]){180,300,600}[i];reset();}}
 else if(manual){
 if(Y>=160&&Y<=227){field=X>=155;fresh=1;error=0;}
 if(Y>=258&&Y<=301){if(X>=141&&X<=283)apply();else if(X>=36&&X<=131)manual=0;}}
 else if(Y>=145&&Y<179&&X>=93)color=limit((X-93)/29,0,6);
 else if(Y>=188&&Y<=266&&X>=88&&X<=250){slide=Y<227?1:2;SetCapture(a);adjust(X);}
 else if(Y>278&&Y<318)blink=!blink;
 draw(1);return 0;
 case WM_MOUSEMOVE:
 if(slide)adjust(X);
 if(press){POINT p;GetCursorPos(&p);
 if(!drag&&(abs(p.x-x-anchor.x)>D(5)||abs(p.y-y-anchor.y)>D(5))){drag=1;manual=0;ShowWindow(panel,SW_HIDE);}
 if(drag){x=p.x-anchor.x;y=p.y-anchor.y;SetWindowPos(clockH,HWND_TOPMOST,x,y,0,0,SWP_NOSIZE|SWP_NOACTIVATE);}}
 return 0;
 case WM_LBUTTONUP:
 if(press&&!drag){manual=0;toggle();ShowWindow(panel,SW_HIDE);hover=GetTickCount64();}
 ReleaseCapture();return 0;
 case WM_CAPTURECHANGED:press=0;if(drag){drag=0;hover=0;layout();}if(slide){slide=0;layout();away=GetTickCount64();}return 0;
 }
 return DefWindowProc(a,m,b,l);
}
int WINAPI WinMain(HINSTANCE ins,HINSTANCE prev,LPSTR args,int show){
 SetProcessDPIAware();HDC dc=GetDC(NULL);dpi=GetDeviceCaps(dc,LOGPIXELSX)/96.;ReleaseDC(NULL,dc);
 WNDCLASS wc={0};wc.hInstance=ins;wc.lpfnWndProc=proc;wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.lpszClassName=L"MeetingTimerOverlay";RegisterClass(&wc);
 DWORD style=WS_EX_TOPMOST|WS_EX_TOOLWINDOW;
 clockH=CreateWindowEx(style|WS_EX_LAYERED|WS_EX_NOACTIVATE,wc.lpszClassName,L"会议汇报倒计时",WS_POPUP,0,0,1,1,NULL,NULL,ins,NULL);
 panel=CreateWindowEx(style|WS_EX_LAYERED,wc.lpszClassName,L"会议汇报倒计时 设置",WS_POPUP|WS_CLIPCHILDREN,0,0,D(320),D(332),clockH,NULL,ins,NULL);
 RECT work;SystemParametersInfo(SPI_GETWORKAREA,0,&work,0);x=work.right-D(270);y=work.top+D(30);
 left=sec*1000;layout();ShowWindow(clockH,SW_SHOWNOACTIVATE);end=GetTickCount64()+left;SetTimer(clockH,1,16,NULL);
 MSG msg;while(GetMessage(&msg,NULL,0,0)>0){
 TranslateMessage(&msg);DispatchMessage(&msg);}
 return 0;
}
