#include <stdint.h>
// NEXO • Win32 x64. Uma janela dirigida por eventos, sem biblioteca de interface externa.
#include "win.h"
#include "poll.h"
#include "controles.h"
#include <xinput.h>
#include <objidl.h>
#include <shlwapi.h>
#include <gdiplus.h>
#include <dwmapi.h>
#include <windowsx.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
static App ui;
static HDC dc;
static double scale=1.0;
static HFONT fonts[64][3];
static HBITMAP back,orig;
static HDC canvas;
static int cw,ch,tracking;
static uint32_t *pixels;
static BITMAPINFO info;
static int px(int n){return (int)(n*scale+0.5);}
static COLORREF rgb(unsigned c){return RGB((c>>16)&255,(c>>8)&255,c&255);}
void box(int x,int y,int w,int h,int r,unsigned c){
    HBRUSH brush=CreateSolidBrush(rgb(c));int x0=px(x),x1=px(x+w),y0=px(y),y1=px(y+h);
    if(x1<=x0)x1=x0+1;if(y1<=y0)y1=y0+1;
    if(!r){RECT z={x0,y0,x1,y1};FillRect(dc,&z,brush);}
    else{
        HGDIOBJ ob=SelectObject(dc,brush),op=SelectObject(dc,GetStockObject(NULL_PEN));
        RoundRect(dc,x0,y0,x1+1,y1+1,px(2*r),px(2*r));
        SelectObject(dc,op);SelectObject(dc,ob);
    }
    DeleteObject(brush);
}
void stroke(int x,int y,int x2,int y2,int width,unsigned c){
    HPEN pen=CreatePen(PS_SOLID,px(width),rgb(c));
    HGDIOBJ old=SelectObject(dc,pen);
    MoveToEx(dc,px(x),px(y),NULL);LineTo(dc,px(x2),px(y2));
    SelectObject(dc,old);DeleteObject(pen);
}
void txt(int x,int y,int w,int h,int size,int weight,int align,unsigned color,const wchar_t *s){
    if(!s||!*s)return;
    int rank=weight>=680?2:weight>=550?1:0;
    HFONT *f=&fonts[size][rank];
    if(!*f)*f=CreateFontW(-px(size),0,0,0,rank==2?700:rank?600:400,0,0,0,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,rank==1?L"Segoe UI Semibold":L"Segoe UI");
    RECT q={px(x),px(y),px(x+w),px(y+h)};
    HGDIOBJ old=SelectObject(dc,*f);
    SetTextColor(dc,rgb(color));SetBkMode(dc,TRANSPARENT);
    DrawTextW(dc,s,-1,&q,DT_NOPREFIX|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|
        (align==1?DT_CENTER:align==2?DT_RIGHT:DT_LEFT));
    SelectObject(dc,old);
}
static void cleanCanvas(void){
    for(size_t j=0;j<LEN(fonts);j++)for(int i=0;i<3;i++){
        if(fonts[j][i])DeleteObject(fonts[j][i]);
        fonts[j][i]=NULL;
    }
    if(canvas){SelectObject(canvas,orig);DeleteObject(back);DeleteDC(canvas);canvas=NULL;}
}
static void drawWindow(HWND win){
    PAINTSTRUCT ps;HDC display=BeginPaint(win,&ps);
    RECT area;GetClientRect(win,&area);
    int width=area.right,height=area.bottom;
    if(width<1||height<1){EndPaint(win,&ps);return;}
    if(!canvas||cw!=width||ch!=height){
        cleanCanvas();cw=width;ch=height;
        scale=fmin(width/(double)WW,height/(double)HH);
        canvas=CreateCompatibleDC(display);back=CreateCompatibleBitmap(display,width,height);
        if(canvas&&back)orig=SelectObject(canvas,back);
        else {if(canvas)DeleteDC(canvas);if(back)DeleteObject(back);canvas=NULL;}
    }
    dc=canvas?canvas:display;
    draw(&ui);
    if(canvas)BitBlt(display,0,0,width,height,dc,0,0,SRCCOPY);
    EndPaint(win,&ps);
}
// A arte original é lida uma vez, apenas na memória. Desenhar o menu não recodifica o PNG.
static double easing(double t){return t<=0?0:t>=1?1:t*t*(3-2*t);}
static void loadArt(HINSTANCE instance){
    HRSRC r=FindResourceW(instance,MAKEINTRESOURCEW(110),RT_RCDATA);
    if(!r)return;
    HGLOBAL handle=LoadResource(instance,r);
    const BYTE *src=handle?(const BYTE*)LockResource(handle):NULL;
    if(!src)return;
    GdiplusStartupInput init={.GdiplusVersion=1};
    ULONG_PTR token=0;
    if(GdiplusStartup(&token,&init,NULL)!=Ok)return;
    IStream *stream=SHCreateMemStream(src,SizeofResource(instance,r));
    GpImage *image=NULL;
    int w=628*2,h=290*2;
    info.bmiHeader=(BITMAPINFOHEADER){.biSize=sizeof(BITMAPINFOHEADER),.biWidth=w,.biHeight=-h,
        .biPlanes=1,.biBitCount=32,.biCompression=BI_RGB};
    void *mem=NULL;
    HBITMAP bmp=CreateDIBSection(NULL,&info,DIB_RGB_COLORS,&mem,NULL,0);
    HDC stage=CreateCompatibleDC(NULL);
    if(stream&&bmp&&stage&&mem&&GdipLoadImageFromStream(stream,&image)==Ok){
        HGDIOBJ old=SelectObject(stage,bmp);
        GpGraphics *g=NULL;
        if(GdipCreateFromHDC(stage,&g)==Ok){
            GdipGraphicsClear(g,0xff0a101d);
            GdipSetInterpolationMode(g,InterpolationModeHighQualityBicubic);
            GdipDrawImageRectI(g,image,0,-132,1516,1168);
            GdipDeleteGraphics(g);
            GdiFlush();
            pixels=malloc((size_t)w*h*4);
            if(pixels)for(int y=0;y<h;y++){
                double row=0.92*(1-0.84*easing(((double)y/2-212)/78));
                for(int x=0;x<w;x++){
                    uint32_t c=((uint32_t*)mem)[y*w+x];
                    double alpha=row*easing(x/560.0);
                    uint32_t v=0;
                    for(int k=0;k<24;k+=8)v|=(uint32_t)(((c>>k)&255)*alpha+((0x0a101d>>k)&255)*(1-alpha))<<k;
                    pixels[y*w+x]=v;
                }
            }
        }
        SelectObject(stage,old);
    }
    if(image)GdipDisposeImage(image);
    if(stage)DeleteDC(stage);if(bmp)DeleteObject(bmp);
    if(stream)IStream_Release(stream);
    GdiplusShutdown(token);
}
void hero(void){
    if(!pixels)return;
    SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,NULL);
    StretchDIBits(dc,px(360),px(72),px(988)-px(360),px(362)-px(72),0,0,1256,580,pixels,&info,DIB_RGB_COLORS,SRCCOPY);
}
static void refresh(HWND w){
    ui.hover=ui.down=ui.focus=0;InvalidateRect(w,NULL,FALSE);UpdateWindow(w);
}
static void changed(void){
    ui.applied=-1;
    if(!storePanel(&ui))wcscpy(ui.note,L"Não foi possível gravar as opções no disco.");
    else if(ui.running)wcscpy(ui.note,L"Salvo no perfil. Clique em Aplicar na partida para enviar ao motor.");
    else ui.note[0]=0;
}
static void turnPage(HWND w,int step){
    int rows[PG_SIZE],n=opPage(ui.category,0,rows);
    int to=ui.page+step;
    if(to>=0&&to*PG_SIZE<n){ui.page=to;refresh(w);}
}
static void group(HWND w,int k){
    ui.category=(k+CAT_MAX)%CAT_MAX;ui.page=0;ui.binding=0;
    refresh(w);
}
static void captureKey(HWND w,unsigned key){
    if(!ui.binding)return;
    int i=ui.binding-1;
    wchar_t val[OP_LEN];
    if(key==VK_ESCAPE){ui.binding=0;ui.note[0]=0;refresh(w);return;}
    if(!controleKey(key,0,val)||!opSet(&ui.panel,i,val)){
        wcscpy(ui.note,L"Tecla não aceita. Escolha outra ou pressione Esc.");refresh(w);return;
    }
    ui.binding=0;changed();refresh(w);
}
static void edit(HWND w,int id){
    int i=(id-CHOOSE)%300;
    if(i<0||i>=optionCount)return;
    const Option *o=options+i;
    if(o->file==TOOL){
        ui.note[0]=0;
        if(panelTool(&ui,w,i))changed();
        return;
    }
    if(id==RESETONE+i){if(opReset(&ui.panel,i))changed();return;}
    if(o->file==BINDING){ui.binding=i+1;ui.note[0]=0;return;}
    int old=opPick(&ui.panel,i),count=optCount(i);
    if(count<=0)return;
    int n=old;
    if(id==PLUS+i||id==MINUS+i)n=old<0?0:(count+old+(id==PLUS+i?1:-1))%count;
    else{
        HMENU popup=CreatePopupMenu();
        if(!popup)return;
        for(int j=0;j<count;j++){
            wchar_t label[OP_LEN];
            if(nth(o->captions,j,label))AppendMenuW(popup,MF_STRING|(old==j?MF_CHECKED:0),j+1,label);
        }
        POINT at={px(635),px(155)};
        for(int j=0;j<ui.count;j++)if(ui.hit[j].id==id){at.x=px(ui.hit[j].x);at.y=px(ui.hit[j].y+ui.hit[j].h);break;}
        ClientToScreen(w,&at);
        n=(int)TrackPopupMenu(popup,TPM_RETURNCMD|TPM_NONOTIFY,at.x,at.y,0,w,NULL)-1;
        DestroyMenu(popup);
    }
    if(n<0||n==old)return;
    if(same(o->key,L"profile")&&n<2&&MessageBoxW(w,L"Substituir as teclas atuais pelas do perfil selecionado?",L"NEXO   /   Teclas",MB_ICONQUESTION|MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
    if(opValue(&ui.panel,i,n))changed();
}
static void action(HWND w,int id){
    if(id>=100&&id<200)id-=100;
    if(!id)return;
    if(id==TAB_HOME||id==TAB_GRAPH||id==TAB_STATS)ui.tab=id;
    else if(id==HELP||id==ENGINEINFO)showHelp(w,id==ENGINEINFO);
    else if(id==LOGS)openLogs(w);
    else if(id==MEMORY_PICK&&!ui.running)selectMemory12(&ui,w);
    else if(id==DIAGNOSE&&!ui.running)report12(&ui,w);
    else if(id>=CAT&&id<CAT+CAT_MAX){group(w,id-CAT);return;}
    else if(id==PREVIOUS||id==NEXT){turnPage(w,id==PREVIOUS?-1:1);return;}
    else if(id==RESETCAT){
        if(MessageBoxW(w,L"Restaurar todos os itens desta aba, inclusive os das outras páginas?",L"NEXO   /   Restaurar aba",MB_ICONQUESTION|MB_YESNO|MB_DEFBUTTON2)==IDYES){
            for(int i=0;i<optionCount;i++)if(same(options[i].group,categories[ui.category]))opReset(&ui.panel,i);
            changed();
        }
    }
    else if(id==APPLY)applyLive(&ui,w);
    else if(id>=CHOOSE){edit(w,id);refresh(w);if(!ui.binding){ui.focus=id;InvalidateRect(w,NULL,FALSE);}return;}
    else if(ui.running)return;
    else if(id==PICK_GAME||id==PICK_ENGINE||id==LOADLOG)browse(&ui,w,id);
    else if(id>=PROFILE&&id<PROFILE+3){
        opPreset(&ui.panel,id-PROFILE);changed();ui.applied=id-PROFILE;
    }else if(id==START){
        SetCursor(LoadCursorW(NULL,IDC_WAIT));
        if(startSession(&ui,w))ShowWindow(w,SW_MINIMIZE);
        SetCursor(LoadCursorW(NULL,IDC_ARROW));
    }
    refresh(w);
}
static int cursorHit(LPARAM p){
    return hitAt(&ui,(int)(GET_X_LPARAM(p)/scale),(int)(GET_Y_LPARAM(p)/scale));
}
static void nav(HWND w,int reverse){
    int n=ui.count,i;
    if(n==0)return;
    for(i=0;i<n;i++)if(ui.hit[i].id==ui.focus)break;
    if(i==n)i=reverse?n-1:0;
    else i=(i+(reverse?n-1:1))%n;
    ui.focus=ui.hit[i].id;ui.hover=0;InvalidateRect(w,NULL,FALSE);
}
static int itemIndexPad(int id){
    if(id<CHOOSE||id>=RESETONE+OP_MAX)return -1;
    int i=(id-CHOOSE)%300;
    return i<optionCount?i:-1;
}
static void pad(HWND w){
    static WORD prior;
    static DWORD (WINAPI *state)(DWORD,XINPUT_STATE*);
    static int checked;
    if(ui.binding||!IsWindowEnabled(w)||GetForegroundWindow()!=w||IsIconic(w))return;
    if(!checked){
        HMODULE dll=LoadLibraryExW(L"xinput1_4.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(dll)state=(void*)GetProcAddress(dll,"XInputGetState");
        checked=1;
    }
    if(!state)return;
    XINPUT_STATE v;
    if(state(0,&v)!=ERROR_SUCCESS){prior=0;return;}
    WORD current=v.Gamepad.wButtons;
    if(v.Gamepad.sThumbLY>18000)current|=XINPUT_GAMEPAD_DPAD_UP;
    if(v.Gamepad.sThumbLY< -18000)current|=XINPUT_GAMEPAD_DPAD_DOWN;
    WORD pressed=(WORD)(current&~prior);prior=current;
    if(pressed&XINPUT_GAMEPAD_B)action(w,TAB_HOME);
    else if(pressed&XINPUT_GAMEPAD_A)action(w,ui.focus);
    else if(pressed&XINPUT_GAMEPAD_LEFT_SHOULDER)action(w,(ui.tab+1)%3+1);
    else if(pressed&XINPUT_GAMEPAD_RIGHT_SHOULDER)action(w,ui.tab%3+1);
    else if(pressed&XINPUT_GAMEPAD_DPAD_UP)nav(w,1);
    else if(pressed&XINPUT_GAMEPAD_DPAD_DOWN)nav(w,0);
    else if(ui.tab==TAB_GRAPH){
        int k=itemIndexPad(ui.focus);
        if(pressed&XINPUT_GAMEPAD_X&&k>=0&&options[k].file!=TOOL)action(w,RESETONE+k);
        else if(pressed&XINPUT_GAMEPAD_Y&&ui.category<CAT_MAX-1)action(w,RESETCAT);
        else if(pressed&(XINPUT_GAMEPAD_DPAD_LEFT|XINPUT_GAMEPAD_DPAD_RIGHT)){
            int right=(pressed&XINPUT_GAMEPAD_DPAD_RIGHT)!=0;
            if(k>=0&&optCount(k))action(w,(right?PLUS:MINUS)+k);
            else turnPage(w,right?1:-1);
        }
    }
}
static LRESULT CALLBACK events(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    if(ui.binding){
        if(msg==WM_KEYDOWN||msg==WM_SYSKEYDOWN){
            if(!(lp&0x40000000))captureKey(w,(unsigned)wp);
            return 0;
        }
        if(msg==WM_LBUTTONDOWN||msg==WM_RBUTTONDOWN||msg==WM_MBUTTONDOWN||msg==WM_XBUTTONDOWN){
            captureKey(w,msg==WM_LBUTTONDOWN?VK_LBUTTON:msg==WM_RBUTTONDOWN?VK_RBUTTON:
                msg==WM_MBUTTONDOWN?VK_MBUTTON:GET_XBUTTON_WPARAM(wp)==XBUTTON1?VK_XBUTTON1:VK_XBUTTON2);
            return 1;
        }
        if(msg==WM_KILLFOCUS){ui.binding=0;InvalidateRect(w,NULL,FALSE);}
    }
    switch(msg){
    case WM_ACTIVATE:
        if(LOWORD(wp)==WA_INACTIVE)KillTimer(w,42);
        else SetTimer(w,42,85,NULL);
        return 0;
    case WM_TIMER:if(wp==42)pad(w);return 0;
    case WM_MOUSEWHEEL:
        if(ui.tab==TAB_GRAPH&&!ui.binding)turnPage(w,GET_WHEEL_DELTA_WPARAM(wp)<0?1:-1);
        return 0;
    case WM_SYSKEYDOWN:case WM_SYSKEYUP:
        if(wp==VK_F10)return 0;
        break;
    case WM_PAINT:drawWindow(w);return 0;
    case WM_ERASEBKGND:return 1;
    case WM_MOUSEMOVE:{
        int hover=cursorHit(lp);
        if(ui.hover!=hover){ui.hover=hover;InvalidateRect(w,NULL,FALSE);}
        if(!tracking){TRACKMOUSEEVENT t={sizeof(t),TME_LEAVE,w,0};tracking=TrackMouseEvent(&t);}
        SetCursor(LoadCursorW(NULL,hover?IDC_HAND:IDC_ARROW));return 0;
    }
    case WM_MOUSELEAVE:tracking=ui.hover=0;InvalidateRect(w,NULL,FALSE);return 0;
    case WM_LBUTTONDOWN:
        SetFocus(w);ui.focus=0;ui.down=cursorHit(lp);if(ui.down)SetCapture(w);
        InvalidateRect(w,NULL,FALSE);return 0;
    case WM_LBUTTONUP:{
        int id=ui.down;ui.down=0;ReleaseCapture();
        if(id&&id==cursorHit(lp))action(w,id);else InvalidateRect(w,NULL,FALSE);
        return 0;
    }
    case WM_CAPTURECHANGED:ui.down=0;return 0;
    case WM_KEYDOWN:
        if(wp==VK_TAB||wp==VK_RIGHT||wp==VK_LEFT||wp==VK_DOWN||wp==VK_UP){
            nav(w,wp==VK_LEFT||wp==VK_UP||(wp==VK_TAB&&(GetKeyState(VK_SHIFT)&0x8000)));return 0;
        }
        if(lp&0x40000000)return 0;
        if(wp==VK_F1)action(w,HELP);
        if(wp==VK_RETURN||wp==VK_SPACE)action(w,ui.focus);
        if(wp==VK_ESCAPE)action(w,TAB_HOME);return 0;
    case WM_DPICHANGED:{
        RECT *r=(RECT*)lp;
        SetWindowPos(w,NULL,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
        return 0;
    }
    case WM_CLOSE:
        if(ui.running){
            MessageBoxW(w,L"O jogo está aberto. Encerre a partida pelo jogo para concluir o registro. O menu será minimizado.",L"NEXO",MB_ICONINFORMATION);
            ShowWindow(w,SW_MINIMIZE);return 0;
        }
        DestroyWindow(w);return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE old,PWSTR args,int show){
    (void)old;(void)show;
    int setup=args&&!wcsncmp(args,L"/instalar ",10);
    int direct=args&&same(args,L"/play");
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    const wchar_t *name=L"NexoLauncherV1";
    HANDLE single=CreateMutexW(NULL,FALSE,L"Local\\NexoLauncherV1.Run");
    if(!single||GetLastError()==ERROR_ALREADY_EXISTS){
        if(setup||direct){if(single)CloseHandle(single);return 10;}
        HWND running=FindWindowW(name,NULL);
        if(running){
            wchar_t title[180]={0};GetWindowTextW(running,title,LEN(title));
            ShowWindow(running,SW_RESTORE);SetForegroundWindow(running);
            if(!wcscmp(title,L"NEXO"))MessageBoxW(running,L"Feche a versão anterior do NEXO e abra o NEXO 1.5.",L"NEXO 1.5",MB_OK|MB_ICONINFORMATION);
        }
        if(single)CloseHandle(single);return 0;
    }
    if(setup&&!verifySelf12(args+10)){CloseHandle(single);return 12;}
    if(!initPaths(&ui)){
        if(!setup)MessageBoxW(NULL,L"Não foi possível abrir as opções do NEXO 1.5. Verifique se os arquivos do perfil e do runtime estão íntegros e acessíveis. A versão anterior permanece disponível.",L"NEXO",MB_ICONERROR);
        CloseHandle(single);return 11;
    }
    if(setup){int rc=preflight12(&ui);CloseHandle(single);return rc;}
    HRESULT com=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
    loadArt(instance);
    WNDCLASSEXW c={.cbSize=sizeof(c),.hInstance=instance,.lpfnWndProc=events,.lpszClassName=name,
        .hIcon=LoadIconW(instance,MAKEINTRESOURCEW(100)),.hCursor=LoadCursorW(NULL,IDC_ARROW),
        .style=CS_HREDRAW|CS_VREDRAW};
    if(!RegisterClassExW(&c))return 2;
    DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    RECT desk;
    SystemParametersInfoW(SPI_GETWORKAREA,0,&desk,0);
    UINT dpi=GetDpiForSystem();double fit=fmin((desk.right-desk.left-24.0)/WW,(desk.bottom-desk.top-72.0)/HH);
    scale=fmin(dpi/96.0,fit);
    RECT size={0,0,px(WW),px(HH)};AdjustWindowRectExForDpi(&size,style,FALSE,0,dpi);
    int ww=size.right-size.left,hh=size.bottom-size.top;
    HWND w=CreateWindowExW(0,name,L"NEXO 1.5",style,(desk.right+desk.left-ww)/2,(desk.top+desk.bottom-hh)/2,ww,hh,NULL,NULL,instance,NULL);
    if(!w){MessageBoxW(NULL,L"O Windows não conseguiu criar a janela.",L"NEXO",MB_ICONERROR);return 2;}
    BOOL on=TRUE;DwmSetWindowAttribute(w,20,&on,sizeof(on));
    COLORREF title=rgb(0x0d1525);DwmSetWindowAttribute(w,35,&title,sizeof(title));
    ShowWindow(w,SW_SHOWNORMAL);UpdateWindow(w);
    if(direct){action(w,START);if(!child){DestroyWindow(w);}}
    MSG m;
    DWORD sessionResult=direct?14:0;
    ULONGLONG last=0;
    for(;;){
        if(child){
            ULONGLONG now=GetTickCount64();
            DWORD interval=pollInterval(IsIconic(w),ui.waiting);
            if(now-last>=interval){
                tickSession(&ui,interval);last=now;
                if(!IsIconic(w)&&(ui.tab==TAB_STATS||ui.tab==TAB_GRAPH))InvalidateRect(w,NULL,FALSE);
            }
            DWORD wait=MsgWaitForMultipleObjectsEx(1,&child,(DWORD)(interval-(now-last)),QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            if(wait==WAIT_OBJECT_0){
                int again=ui.queued;ui.queued=0;
                endSession(&ui);
                if(direct&&!again){sessionResult=ui.code;DestroyWindow(w);continue;}
                ShowWindow(w,SW_RESTORE);refresh(w);
                if(again&&!ui.code)action(w,START);
                continue;
            }
            if(wait==WAIT_TIMEOUT)continue;
            if(wait==WAIT_FAILED)break;
            if(!PeekMessageW(&m,NULL,0,0,PM_REMOVE))continue;
            if(m.message==WM_QUIT)break;
        }else if(GetMessageW(&m,NULL,0,0)<=0)break;
        TranslateMessage(&m);DispatchMessageW(&m);
    }
    releaseSession();cleanCanvas();free(pixels);CloseHandle(single);
    if(SUCCEEDED(com))CoUninitialize();
    return (int)sessionResult;
}
