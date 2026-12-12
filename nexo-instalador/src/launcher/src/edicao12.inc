// SPDX-License-Identifier: GPL-3.0-or-later
// NEXO 1.5. A migração é exclusiva da versão nova, sob o mutex do iniciador.
#include "../../profile.h"
#include "../../diagnostic.h"
#define KNOWN_V2 "0b7504456c60a032932a102a1cd27203a9c34cd128e484b38e0d4fdabc178b9a"
static int hash12(const wchar_t *file,char hex[65]){
    if(!regular(file,0))return 0;
    HANDLE h=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE)return 0;
    int ok=digest(h,hex);CloseHandle(h);return ok;
}
static int missing12(const wchar_t *file){
    return GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES&&GetLastError()==ERROR_FILE_NOT_FOUND;
}
static int snapshot12(const wchar_t *file,const wchar_t *dest){
    char a[65],b[65];WIN32_FILE_ATTRIBUTE_DATA info;
    return regular(file,0)&&GetFileAttributesExW(file,GetFileExInfoStandard,&info)&&
        !info.nFileSizeHigh&&info.nFileSizeLow<=1048576&&hash12(file,a)&&
        CopyFileW(file,dest,TRUE)&&hash12(dest,b)&&!strcmp(a,b);
}
static int uniqueDir12(wchar_t *dir){
    wchar_t base[PATHN],leaf[128];SYSTEMTIME t;GetLocalTime(&t);
    if(!join(base,home,L"backups")||!folder(base))return 0;
    swprintf(leaf,LEN(leaf),L"NEXO12-%04u%02u%02u-%02u%02u%02u-%03u-%lu",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,GetCurrentProcessId());
    return join(dir,base,leaf)&&CreateDirectoryW(dir,NULL)&&regular(dir,1);
}
// Grava em um arquivo novo, no mesmo diretório. Nunca substitui um perfil existente.
static int publish12(const wchar_t *dest,const wchar_t *text){
    int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text,-1,NULL,0,NULL,NULL);
    if(n<2||n>1048577)return 0;
    char *b=malloc((size_t)n);int ok=0;
    if(!b)return 0;
    wchar_t name[PATHN];DWORD wrote=0;
    int size=swprintf(name,LEN(name),L"%ls.%lu.%llu.tmp",dest,GetCurrentProcessId(),GetTickCount64());
    if(size>0&&size<(int)LEN(name)&&WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text,-1,b,n,NULL,NULL)==n){
        HANDLE h=CreateFileW(name,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
        if(h!=INVALID_HANDLE_VALUE){
            ok=WriteFile(h,b,(DWORD)n-1,&wrote,NULL)&&wrote==(DWORD)n-1&&FlushFileBuffers(h);
            CloseHandle(h);
            if(ok)ok=MoveFileExW(name,dest,MOVEFILE_WRITE_THROUGH);
            if(!ok)DeleteFileW(name);
        }
    }
    free(b);return ok;
}
// O formato persistido por 1.1 é UTF-8. Aceita também as duas ordens UTF-16 com BOM.
static int importProfile12(const wchar_t *src,const wchar_t *dest){
    char *b=malloc(1048577);
    if(!b)return 0;
    HANDLE h=CreateFileW(src,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    DWORD n=0;
    int ok=h!=INVALID_HANDLE_VALUE&&ReadFile(h,b,1048577,&n,NULL)&&n>1&&n<=1048576;
    shut(&h);
    if(!ok){free(b);return 0;}
    wchar_t *in=calloc(n+1,sizeof(wchar_t)),*out=calloc(n+128,sizeof(wchar_t));
    int len=0;
    if(in&&out){
        const unsigned char *u=(const unsigned char *)b;
        if(!(n%2)&&((u[0]==255&&u[1]==254)||(u[0]==254&&u[1]==255))){
            int le=u[0]==255;
            for(DWORD i=2;i<n;i+=2)in[len++]=(wchar_t)(u[i+!le]|(u[i+le]<<8));
        }else len=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,b,(int)n,in,(int)n);
    }
    wchar_t card[32],stream[32];
    ok=len>0&&!wmemchr(in,0,len)&&patchProfile(in,L"2688",out,n+128)&&
       readBudgets(out,card,stream)&&same(card,L"default")&&same(stream,L"2688")&&publish12(dest,out);
    free(b);free(in);free(out);return ok;
}
int migrate12(void){
    wchar_t panel11[PATHN],path11[PATHN],dir[PATHN],opt[PATHN],loc[PATHN];
    if(!join(panel11,home,L"opcoes11.ini")||!join(path11,home,L"nexo.ini"))return 0;
    if((!regular(userPanel,0)&&!missing12(userPanel))||(!regular(ini,0)&&!missing12(ini)))return 0;
    int p=missing12(userPanel)&&!missing12(panel11),c=missing12(ini)&&!missing12(path11);
    if(!p&&!c)return 1;
    if(!uniqueDir12(dir)||!join(opt,dir,L"opcoes11.ini")||!join(loc,dir,L"nexo.ini"))return 0;
    if((p&&!snapshot12(panel11,opt))||(c&&!snapshot12(path11,loc)))return 0;
    if(c&&!snapshot12(loc,ini))return 0;
    if(p&&!importProfile12(opt,userPanel))return 0;
    return 1;
}
// A/B/C só afetam a placa e o streaming. O restante segue a configuração atual.
void selectMemory12(App *s,HWND w){
    if(s->running)return;
    wchar_t backup[PATHN];if(!join(backup,home,L"memoria-antes-12.ini"))return;
    const wchar_t *opts[]={L"2688",L"3072",L"default"};
    const wchar_t *labels[]={L"A   •   2.688 MiB   (inicial)",L"B   •   3.072 MiB   (teste)",L"C   •   Padrão do motor   (teste)"};
    HMENU menu=CreatePopupMenu();if(!menu)return;
    AppendMenuW(menu,MF_STRING|MF_GRAYED,0,L"VRAM automática  /  Streaming");
    int autoCard=same(opGet(&s->panel,L"card_budget"),L"default");
    for(int i=0;i<3;++i){
        int chosen=autoCard&&same(opGet(&s->panel,L"stream_budget"),opts[i]);
        AppendMenuW(menu,MF_STRING|(chosen?MF_CHECKED:0),i+1,labels[i]);
    }
    AppendMenuW(menu,MF_SEPARATOR,0,L"");
    AppendMenuW(menu,MF_STRING|(regular(backup,0)?0:MF_GRAYED),4,L"Restaurar orçamentos anteriores ao teste");
    POINT pt;RECT rect;GetWindowRect(w,&rect);
    if(!GetCursorPos(&pt)||!PtInRect(&rect,pt)){pt.x=(rect.left+rect.right)/2;pt.y=(rect.top+rect.bottom)/2;}
    int k=(int)TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,w,NULL);DestroyMenu(menu);
    if(k<1||k>4)return;
    Panel tmp=s->panel;
    if(k==4){
        Panel old;opDefault(&old);
        int ignored=0;if(panelLoad(&old,backup,WHOLE,&ignored)<180||ignored){err(w,L"Não foi possível ler o perfil anterior.");return;}
        opSet(&tmp,opIndex(L"card_budget"),opGet(&old,L"card_budget"));
        opSet(&tmp,opIndex(L"stream_budget"),opGet(&old,L"stream_budget"));
    }else{
        if(!regular(backup,0)&&(!missing12(backup)||!panelWrite(&s->panel,backup,WHOLE,NULL))){
            err(w,L"Falha ao gravar a referência. As opções estão intactas.");return;
        }
        opSet(&tmp,opIndex(L"card_budget"),L"default");
        opSet(&tmp,opIndex(L"stream_budget"),opts[k-1]);
    }
    if(!panelWrite(&tmp,userPanel,WHOLE,NULL)){err(w,L"Não foi possível salvar o teste.");return;}
    s->panel=tmp;s->applied=-1;s->note[0]=0;
    if(k==4&&!DeleteFileW(backup))wcscpy(s->note,L"Orçamentos restaurados. A referência foi mantida.");
}
static int details12(const wchar_t *path,wchar_t *out,size_t cap){
    if(!regular(path,0))return 0;
    FILE *f=_wfopen(path,L"rb");if(!f)return 0;
    int ok=sessionDiagnostics(f,out,cap);fclose(f);return ok;
}
static int writeSession12(App *s){
    wchar_t leaf[140],file[PATHN],dest[PATHN],report[4096],body[5420];
    swprintf(leaf,LEN(leaf),L"%ls.err.log",stamp);
    if(!join(file,logs,leaf)||!details12(file,report,LEN(report)))return 0;
    swprintf(leaf,LEN(leaf),L"%ls.diagnostico.txt",stamp);
    int n=swprintf(body,LEN(body),L"\xfeffNEXO 1.5  /  %ls\r\nCódigo de saída  %u  |  Duração  %u s\r\n"
        L"Perfil selecionado  %ls  |  Limite %ls  |  Geração %ls  |  VRAM %ls  |  Streaming %ls\r\n\r\n%ls",stamp,s->code,s->seconds,
        opGet(&started,L"resolution"),opGet(&started,L"frame_rate"),opGet(&started,L"frame_generation"),
        opGet(&started,L"card_budget"),opGet(&started,L"stream_budget"),report);
    if(n<=0||n>=(int)LEN(body)||!join(dest,logs,leaf)||!publish12(dest,body))return 0;
    wcscpy(lastVerifiedReport,dest);return 1;
}
static int localReport12(App *s,wchar_t *file,int latest,const char *core){
    wchar_t dir[PATHN],leaf[120],engine[PATHN],bin[PATHN],data[PATHN],report[4096]={0},body[7000],title[256];
    char actual[65]="";wchar_t hash[70]=L"indisponível",coreHash[70]=L"indisponível";
    if(!join(dir,home,L"diagnosticos")||!folder(dir))return 0;
    HANDLE h=portable14?portable14Checked(engine,bin):checked(extraRoot,1,engine,bin);
    int ok=h!=NULL;shut(&h);
    int intact=ok&&hash12(engine,actual);
    if(intact)MultiByteToWideChar(CP_UTF8,0,actual,-1,hash,70);
    if(core&&*core)MultiByteToWideChar(CP_UTF8,0,core,-1,coreHash,70);
    const wchar_t *status=!intact?L"ausente ou divergente do manifesto local":portable14?L"corresponde ao hash do runtime portátil":!strcmp(actual,KNOWN_V2)?
        L"igual ao motor das partidas confirmadas":L"corresponde ao manifesto local, diferente da compilação anterior";
    wchar_t runtimeCache[PATHN];
    int hasData=portable14?portable14Storage(data,runtimeCache):(join(data,validation14?home:s->root,L"data")&&regular(data,1));
    wcscpy(title,L"Verificação local. Cada partida tem seu diagnóstico vinculado ao processo.");
    int n=swprintf(body,LEN(body),L"\xfeffNEXO 1.5  /  Windows x64\r\n\r\n"
        L"SHA-256 do iniciador  %ls\r\nMotor  %ls\r\nSHA-256 do motor  %ls\r\n"
        L"Pasta de dados do modo atual  %ls\r\nCaminho do jogo  %ls\r\n"
        L"Perfil atual   VRAM %ls   |   Streaming %ls   |   Distância %ls\r\n\r\n%ls\r\n\r\n%ls",
        coreHash,status,hash,hasData?L"localizadas":L"conferir no menu inicial",
        s->gameOK?L"localizado":L"selecione o jogo no menu inicial",opGet(&s->panel,L"card_budget"),
        opGet(&s->panel,L"stream_budget"),opGet(&s->panel,L"adaptive"),title,report);
    SYSTEMTIME t;GetLocalTime(&t);
    swprintf(leaf,LEN(leaf),L"%ls-%04u%02u%02u-%02u%02u%02u-%03u-%lu.txt",latest?L"diagnostico":L"instalacao",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,GetCurrentProcessId());
    return n>0&&n<(int)LEN(body)&&join(file,dir,leaf)&&publish12(file,body);
}
static int self12(char hex[65]){
    wchar_t app[PATHN];DWORD n=GetModuleFileNameW(NULL,app,PATHN);
    return n>0&&n<PATHN&&hash12(app,hex);
}
static char setupHash12[65];
int verifySelf12(const wchar_t *expected){
    wchar_t wide[65];
    return self12(setupHash12)&&MultiByteToWideChar(CP_UTF8,0,setupHash12,-1,wide,65)&&same(expected,wide);
}
int preflight12(App *s){
    wchar_t file[PATHN];
    if(portable14){
        wchar_t engine[PATHN],bin[PATHN],data[PATHN],cache[PATHN];
        HANDLE proof=portable14Checked(engine,bin);
        if(!proof)return 11;
        shut(&proof);
        if(!s->gameOK||!portable14Storage(data,cache))return 11;
    }
    if(missing12(userPanel)&&s->installed&&!storePanel(s))return 11;
    return localReport12(s,file,0,setupHash12)?0:13;
}
void report12(App *s,HWND w){
    if(s->running)return;
    char core[65]={0};self12(core);
    wchar_t file[PATHN];
    if(lastVerifiedReport[0]&&!s->history)wcscpy(file,lastVerifiedReport);
    else if(!localReport12(s,file,1,core)){err(w,L"Não foi possível gravar o diagnóstico local.");return;}
    if((INT_PTR)ShellExecuteW(w,L"open",file,NULL,NULL,SW_SHOWNORMAL)<=32)
        err(w,L"Confira a pasta de diagnósticos ou de sessões do modo atual.");
}
