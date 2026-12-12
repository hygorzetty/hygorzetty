// SPDX-License-Identifier: GPL-3.0-or-later
// One receipt pair per launched process. FILETIME fields are UTC 100 ns ticks.
typedef struct {
    DWORD pid;
    ULONGLONG created;
    char engine[65], panel[65], settings[65], style[65], controls[65], launch[65], opening[65];
    int opened, sealed;
    unsigned regularPolls,hiddenPolls,emptyPolls;
} Session14;
static Session14 evidence;
static ULONGLONG filetime14(FILETIME value){
    return ((ULONGLONG)value.dwHighDateTime<<32)|value.dwLowDateTime;
}
static int hashSessionFile14(const wchar_t *leaf,char hex[65]){
    wchar_t path[PATHN];
    return join(path,sessionDir,leaf)&&hash12(path,hex);
}
static int snapshotSession14(const wchar_t *leaf,const wchar_t *archive,char hex[65]){
    wchar_t src[PATHN],dst[PATHN];
    return join(src,sessionDir,leaf)&&join(dst,archive,leaf)&&snapshot12(src,dst)&&hash12(dst,hex);
}
static int recordLaunch14(const wchar_t *command,const wchar_t *env){
    size_t used=wcslen(command)+6,cap=used;
    for(const wchar_t *p=env;*p;p+=wcslen(p)+1)cap+=wcslen(p)+2;
    wchar_t *text=calloc(cap+1,sizeof(wchar_t)),dest[PATHN];
    if(!text)return 0;
    wcscpy(text,command);wcscat(text,L"\r\n");used=wcslen(text);
    for(const wchar_t *p=env;*p;p+=wcslen(p)+1){
        if(wcsncmp(p,L"LARP_",5)&&wcsncmp(p,L"NEXO_",5)&&wcsncmp(p,L"VICTORY_",8)&&wcsncmp(p,L"V24_",4))continue;
        size_t len=wcslen(p);wmemcpy(text+used,p,len);used+=len;text[used++]=L'\r';text[used++]=L'\n';
    }
    int ok=join(dest,sessionDir,L"lancamento.txt")&&publish12(dest,text)&&hash12(dest,evidence.launch);
    free(text);return ok;
}
static int prepareReceipt14(const wchar_t *engine,const wchar_t *command,const wchar_t *env){
    wchar_t archive[PATHN];
    memset(&evidence,0,sizeof(evidence));
    return join(archive,sessionDir,L"inicial")&&CreateDirectoryW(archive,NULL)&&recordLaunch14(command,env)&&
        hash12(engine,evidence.engine)&&snapshotSession14(L"perfil.ini",archive,evidence.panel)&&
        snapshotSession14(L"settings.ini",archive,evidence.settings)&&snapshotSession14(L"menu_style.ini",archive,evidence.style)&&
        snapshotSession14(L"controls.ini",archive,evidence.controls);
}
static int beginReceipt14(HANDLE process,DWORD pid,const wchar_t *engine,const wchar_t *title,
                          const wchar_t *data,const wchar_t *cache,const wchar_t *out,const wchar_t *errfile){
    FILETIME born,exited,kernel,user;wchar_t image[PATHN],dest[PATHN],body[PATHN*9];
    DWORD len=LEN(image);
    if(GetProcessId(process)!=pid||!QueryFullProcessImageNameW(process,0,image,&len)||
       _wcsicmp(engine,image)||!GetProcessTimes(process,&born,&exited,&kernel,&user))return 0;
    evidence.pid=pid;evidence.created=filetime14(born);
    int n=swprintf(body,LEN(body),L"[Process]\r\nSession=%ls\r\nMode=%ls\r\nPID=%lu\r\nCreatedFiletime=%llu\r\nLauncherPID=%lu\r\n"
        L"Image=%ls\r\nImageSHA256=%hs\r\nGame=%ls\r\nData=%ls\r\nCache=%ls\r\nStdout=%ls\r\nStderr=%ls\r\n"
        L"LaunchRequestSHA256=%hs\r\n[ProfileSnapshot]\r\nPanelSHA256=%hs\r\nSettingsSHA256=%hs\r\nStyleSHA256=%hs\r\nControlsSHA256=%hs\r\n"
        L"Scope=%ls\r\nResolution=%ls\r\nFrameRate=%ls\r\nFrameGeneration=%ls\r\nConsole=%ls\r\n"
        L"CardBudget=%ls\r\nStreamBudget=%ls\r\n",
        stamp,portable14?L"portable":L"private",pid,evidence.created,GetCurrentProcessId(),image,evidence.engine,title,data,cache,out,errfile,
        evidence.launch,evidence.panel,evidence.settings,evidence.style,evidence.controls,
        portable14?L"menu snapshot; runtime receives supported portable arguments and environment":L"submitted; per-option application unverified",
        opGet(&started,L"resolution"),opGet(&started,L"frame_rate"),opGet(&started,L"frame_generation"),
        opGet(&started,L"console"),opGet(&started,L"card_budget"),opGet(&started,L"stream_budget"));
    evidence.opened=n>0&&n<(int)LEN(body)&&join(dest,sessionDir,L"sessao-inicio.ini")&&
        publish12(dest,body)&&hash12(dest,evidence.opening);
    return evidence.opened;
}
static int endReceipt14(App *s,int exitKnown,DWORD result){
    FILETIME born,exited,kernel,user;
    wchar_t dest[PATHN],out[PATHN],errfile[PATHN],body[1800];
    char startHash[65],outHash[65],errHash[65];
    if(!evidence.opened||!exitKnown||GetProcessId(child)!=evidence.pid||
       WaitForSingleObject(child,0)!=WAIT_OBJECT_0||!GetProcessTimes(child,&born,&exited,&kernel,&user)||
       filetime14(born)!=evidence.created||!filetime14(exited)||!hashSessionFile14(L"sessao-inicio.ini",startHash)||
       strcmp(startHash,evidence.opening)||!logPath(out,L"out.log")||!logPath(errfile,L"err.log")||
       !hash12(out,outHash)||!hash12(errfile,errHash))return 0;
    int n=swprintf(body,LEN(body),L"[Completion]\r\nSession=%ls\r\nPID=%lu\r\nCreatedFiletime=%llu\r\nExitedFiletime=%llu\r\n"
        L"ExitCode=%lu\r\nStartReceiptSHA256=%hs\r\nStdoutSHA256=%hs\r\nStderrSHA256=%hs\r\n"
        L"PerformanceLogReadComplete=%d\r\nGameWindows=%u\r\nExternalMenuMarkerObserved=%u\r\n"
        L"RegularPolls=%u\r\nHiddenPolls=%u\r\nEmptyPolls=%u\r\n",
        stamp,evidence.pid,evidence.created,filetime14(exited),result,startHash,outHash,errHash,!s->logerror,s->flow.amostras,s->flow.externo,
        evidence.regularPolls,evidence.hiddenPolls,evidence.emptyPolls);
    evidence.sealed=n>0&&n<(int)LEN(body)&&join(dest,sessionDir,L"sessao-fim.ini")&&publish12(dest,body);
    return evidence.sealed;
}
