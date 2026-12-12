// Persistência do painel. Os únicos perfis gravados automaticamente são do NEXO.
#include <dxgi.h>
static wchar_t userPanel[PATHN],sessionDir[PATHN],controlPath[PATHN],requestFile[PATHN],responseFile[PATHN];
static Panel started,committed,proposed;
static ULONGLONG requested;
static int panelWrite(const Panel *p,const wchar_t *path,int format,const Panel *prior){
    wchar_t tmp[PATHN];
    if(!*path||wcslen(path)+50>=PATHN)return 0;
    if(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES&&!regular(path,0))return 0;
    swprintf(tmp,LEN(tmp),L"%ls.%lu.%llu.tmp",path,GetCurrentProcessId(),GetTickCount64());
    wchar_t *body=calloc(INI_CAP,sizeof(wchar_t));
    char *utf=malloc(INI_CAP*4);
    int ok=0;
    if(body&&utf&&opWrite(p,format,prior,body,INI_CAP)){
        int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,body,-1,utf,INI_CAP*4,NULL,NULL);
        if(n>1){
            DWORD written=0;
            HANDLE f=CreateFileW(tmp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
            if(f!=INVALID_HANDLE_VALUE){
                ok=WriteFile(f,utf,(DWORD)n-1,&written,NULL)&&written==(DWORD)n-1;
                CloseHandle(f);
                if(ok)ok=MoveFileExW(tmp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
                if(!ok)DeleteFileW(tmp);
            }
        }
    }
    free(utf);free(body);return ok;
}
static int panelLoad(Panel *p,const wchar_t *path,int format,int *skipped){
    if(!regular(path,0))return -1;
    HANDLE h=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE)return -1;
    LARGE_INTEGER size;int result=-1;
    if(GetFileSizeEx(h,&size)&&size.QuadPart>0&&size.QuadPart<=1048576){
        DWORD n=(DWORD)size.QuadPart,done=0;
        unsigned char *b=calloc(n+4,1);
        wchar_t *s=calloc(n+2,sizeof(wchar_t));
        if(s&&b&&ReadFile(h,b,n,&done,NULL)&&n==done){
            int len=0;
            if(n>=2&&n%2==0&&((b[0]==255&&b[1]==254)||(b[0]==254&&b[1]==255))){
                int le=b[0]==255;
                for(DWORD i=2;i<n;i+=2)s[len++]=(wchar_t)(b[i+!le]|(b[i+le]<<8));
            }else len=MultiByteToWideChar(CP_UTF8,0,(const char*)b,(int)n,s,(int)n+1);
            if(len>0&&!wmemchr(s,0,len))result=opRead(p,s,format,skipped);
        }
        free(b);free(s);
    }
    CloseHandle(h);return result;
}
static int originalPanel(App *s,Panel *p){
    wchar_t path[PATHN];
    int read=0;
    opDefault(p);
    const wchar_t *source[]={L"data\\7952987A\\settings.ini",L"data\\7952987A\\menu_style.ini",L"Larp\\controls.ini",L"Larp\\data\\7952987A\\controls.ini",L"Larp\\bin\\controls.ini",L"data\\7952987A\\controls.ini"};
    for(size_t i=0;i<LEN(source);i++){
        if(!join(path,s->root,source[i]))continue;
        int n=panelLoad(p,path,i==0?SETTING:i==1?MENUFILE:CONTROL,NULL);
        if(n>0)read+=n;
        if(n>=0&&i>1)break;
    }
    return read;
}
static int initProfile(App *s){
    opDefault(&s->panel);s->applied=-1;
    if(GetFileAttributesW(userPanel)!=INVALID_FILE_ATTRIBUTES){
        if(panelLoad(&s->panel,userPanel,WHOLE,NULL)<=0)return 0;
        opSet(&s->panel,opIndex(L"panel"),L"auto");
        return 1;
    }
    if(portable14)return portable14Defaults(s);
    originalPanel(s,&s->panel);
    Panel *p=&s->panel;
    opSet(p,opIndex(L"console"),L"series-s");
    opSet(p,opIndex(L"resolution"),choices[RES][s->c.res]);
    opSet(p,opIndex(L"frame_rate"),choices[FPS][s->c.fps]);
    opSet(p,opIndex(L"frame_generation"),s->c.fg?L"2x":L"off");
    if(s->c.fg){
        opSet(p,opIndex(L"frame_generator"),fgMode(s->c.fg));
        opSet(p,opIndex(L"upscaler"),fgMode(s->c.fg));
    }
    opSet(p,opIndex(L"card_budget"),L"default");
    opSet(p,opIndex(L"stream_budget"),L"2688");
    opValue(p,opIndex(L"adaptive"),s->c.lod);
    opSet(p,opIndex(L"ds_triggers"),L"1");opSet(p,opIndex(L"mfg_unlocker"),L"0");
    s->c.stream=0;s->applied=profile(&s->c);return 1;
}
int storePanel(App *s){return panelWrite(&s->panel,userPanel,WHOLE,NULL);}
static int sessionPanel(App *s){
    wchar_t path[PATHN];
    SYSTEMTIME t;GetLocalTime(&t);
    swprintf(stamp,LEN(stamp),L"%04u%02u%02u-%02u%02u%02u-%03u-%lu",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,GetCurrentProcessId());
    if(!join(sessionDir,logs,stamp)||!CreateDirectoryW(sessionDir,NULL)||!regular(sessionDir,1)||
       !join(controlPath,sessionDir,L"controls.ini"))return 0;
    started=committed=s->panel;
    const wchar_t *panel=opGet(&started,L"panel");
    if(!same(panel,L"auto"))opSet(&started,opIndex(L"perf_overlay"),panel);
    if(!join(path,sessionDir,L"settings.ini")||!panelWrite(&started,path,SETTING,NULL)||
       !join(path,sessionDir,L"menu_style.ini")||!panelWrite(&started,path,MENUFILE,NULL)||
       !panelWrite(&started,controlPath,CONTROL,NULL))return 0;
    if(!join(path,sessionDir,L"perfil.ini")||!panelWrite(&s->panel,path,WHOLE,NULL))return 0;
    return 1;
}
static void setupLive(App *s,DWORD pid){
    wchar_t name[90];
    swprintf(name,LEN(name),L"aplicar-%lu.ini",pid);join(requestFile,sessionDir,name);
    swprintf(name,LEN(name),L"retorno-%lu.txt",pid);join(responseFile,sessionDir,name);
    s->waiting=s->issued=s->queued=0;
}
void applyLive(App *s,HWND w){
    if(portable14){err(w,L"Neste runtime, as configurações portáteis suportadas são enviadas durante a abertura.");return;}
    if(!s->running||s->waiting)return;
    if(!s->issued){err(w,L"O motor ainda não confirmou a abertura da partida. Aguarde a inicialização.");return;}
    if(!storePanel(s)){err(w,L"Não foi possível gravar o perfil.");return;}
    if(GetFileAttributesW(requestFile)!=INVALID_FILE_ATTRIBUTES||GetFileAttributesW(responseFile)!=INVALID_FILE_ATTRIBUTES){
        err(w,L"A sessão já tem um pedido pendente. Confira o registro.");return;
    }
    proposed=s->panel;
    if(!panelWrite(&proposed,requestFile,LIVE,&committed)){err(w,L"Não foi possível enviar as mudanças ao motor.");return;}
    s->waiting=1;requested=GetTickCount64();wcscpy(s->note,L"Aguardando o motor. Se necessário, volte ao jogo por alguns segundos.");
}
static void readLive(App *s){
    if(s->flow.externo)s->issued=1;
    if(!s->waiting)return;
    char reply[256];
    if(!readSmall(responseFile,reply,sizeof reply)){
        if(GetTickCount64()-requested>10000)wcscpy(s->note,L"Sem resposta ainda. Volte ao jogo para retomar a leitura do motor.");
        return;
    }
    if(!DeleteFileW(responseFile))return;
    s->waiting=0;
    unsigned applied=0,rejected=0,deferred=0;
    if(sscanf(reply,"ok %u %u %u",&applied,&rejected,&deferred)!=3){
        wcscpy(s->note,L"O motor recusou o pedido. O perfil fica salvo para a próxima partida.");return;
    }
    committed=proposed;
    swprintf(s->note,LEN(s->note),L"Motor recebeu %u. Ignorados %u. %ls",applied,rejected,
        deferred||rejected?L"Reinicie para carregar o perfil completo.":L"Pedido processado.");
}
static int review(App *s,HWND w,Panel *next,const wchar_t *title,int skipped){
    wchar_t message[2000],list[1480]={0},row[320],a[128],b[128];
    int changes=0,shown=0;
    for(int i=0;i<optionCount;i++){
        if(same(next->value[i],s->panel.value[i]))continue;
        changes++;
        if(shown>=10)continue;
        opLabel(&s->panel,i,a);opLabel(next,i,b);
        int n=swprintf(row,LEN(row),L"%ls    %ls → %ls\n",options[i].label,a,b);
        if(n>0&&wcslen(list)+(size_t)n<LEN(list)){wcscat(list,row);shown++;}
    }
    if(!changes){swprintf(message,LEN(message),L"O perfil já coincide com as opções válidas. Itens ignorados ou incompatíveis: %d.",skipped);MessageBoxW(w,message,title,MB_OK);return 0;}
    swprintf(message,LEN(message),L"Alterações propostas: %d. Itens ignorados: %d.\n\n%ls%ls\nAplicar ao perfil NEXO?",changes,skipped,list,shown<changes?L"… e outras opções.\n":L"");
    if(MessageBoxW(w,message,title,MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES)return 0;
    s->panel=*next;
    return 1;
}
static int recommend(App *s,HWND w,Panel *p){
    IDXGIFactory1 *factory=NULL;
    if(FAILED(CreateDXGIFactory1(&IID_IDXGIFactory1,(void**)&factory)))return err(w,L"O Windows não identificou a placa de vídeo.");
    DXGI_ADAPTER_DESC1 best={0},cur;
    for(UINT i=0;i<64;i++){
        IDXGIAdapter1 *adapter=NULL;
        if(FAILED(IDXGIFactory1_EnumAdapters1(factory,i,&adapter)))break;
        if(SUCCEEDED(IDXGIAdapter1_GetDesc1(adapter,&cur))&&!(cur.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)&&cur.DedicatedVideoMemory>best.DedicatedVideoMemory)best=cur;
        IDXGIAdapter1_Release(adapter);
    }
    IDXGIFactory1_Release(factory);
    unsigned mem=(unsigned)(best.DedicatedVideoMemory>>20);
    int width=GetSystemMetrics(SM_CXSCREEN),height=GetSystemMetrics(SM_CYSCREEN);
    int nvidia=wcsstr(best.Description,L"RTX")!=NULL,amd=wcsstr(best.Description,L"RX ")!=NULL;
    int arc=wcsstr(best.Description,L"Arc")&&wcsstr(best.Description,L" B");
    int rx=amd?_wtoi(wcsstr(best.Description,L"RX ")+3):0;
    int fg=wcsstr(best.Description,L"RTX 40")||wcsstr(best.Description,L"RTX 50")||rx>=6000;
    if(!(nvidia||rx>=6000||arc)||!opAdvice(p,mem,fg,height>=1440&&width*9==height*16,rx>=9000))
        return err(w,L"Não há sugestão automática para a placa detectada. O perfil foi mantido.");
    wchar_t title[200];
    swprintf(title,LEN(title),L"%ls   /   %u MiB",best.Description,mem);
    return review(s,w,p,title,0);
}
static int sharePanel(App *s,HWND w,int save,Panel *tmp){
    wchar_t path[PATHN]=L"larp-settings-export.ini";
    OPENFILENAMEW op={.lStructSize=sizeof(op),.hwndOwner=w,.lpstrFile=path,.nMaxFile=PATHN,
        .lpstrDefExt=L"ini",.lpstrFilter=L"Perfil compartilhado (*.ini)\0*.ini\0",
        .Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_EXPLORER|OFN_DONTADDTORECENT};
    if(save){
        op.Flags|=OFN_OVERWRITEPROMPT;
        if(!GetSaveFileNameW(&op))return 0;
        const wchar_t *ext=wcsrchr(path,L'.');
        if(!ext||!same(ext,L".ini")||same(path,userPanel)||same(path,ini)||!panelWrite(&s->panel,path,EXCHANGE,NULL))
            return err(w,L"Escolha um novo arquivo .ini em uma pasta de sua conta.");
        wcscpy(s->note,L"Perfil compartilhável exportado sem caminhos e limites de memória.");
    }else{
        path[0]=0;op.Flags|=OFN_FILEMUSTEXIST;
        if(!GetOpenFileNameW(&op))return 0;
        int ignored=0;int n=panelLoad(tmp,path,EXCHANGE,&ignored);
        if(n<1)return err(w,L"Escolha um arquivo .ini exportado pelo menu do motor ou pelo NEXO, de até 1 MiB.");
        return review(s,w,tmp,L"NEXO   /   Revisar importação",ignored);
    }
    return 0;
}
static void shaderHeap(App *s,HWND w){
    if(portable14){err(w,L"Esta ferramenta exige o utilitário do motor privado. O perfil do driver foi preservado.");return;}
    if(s->running||!s->installed||!s->gameOK){err(w,L"Localize a instalação e encerre o jogo antes de configurar o driver.");return;}
    wchar_t exe[PATHN],bin[PATHN],args[180],msg[700];
    HANDLE keep=checked(s->extra?extraRoot:s->root,s->extra,exe,bin);
    if(!keep){err(w,L"Não foi possível verificar o motor.");return;}
    HMENU popup=CreatePopupMenu();POINT pt;
    AppendMenuW(popup,MF_STRING,1,L"1.024 MiB");AppendMenuW(popup,MF_STRING,2,L"2.048 MiB");
    GetCursorPos(&pt);int k=TrackPopupMenu(popup,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,w,NULL);DestroyMenu(popup);
    if(!k){shut(&keep);return;}
    swprintf(msg,LEN(msg),L"Solicitar %d MiB de heap de shaders para larp.exe e game_scarlett_master.exe no perfil do driver NVIDIA?\n\nO Windows solicitará permissão de administrador para executar\n%ls\n\nA alteração persiste no driver. Use apenas uma instalação de confiança.",k*1024,exe);
    if(MessageBoxW(w,msg,L"NEXO   /   Perfil NVIDIA",MB_ICONWARNING|MB_YESNO|MB_DEFBUTTON2)==IDYES){
        swprintf(args,LEN(args),L"nv-profile --mb %d --exe \"game_scarlett_master.exe\"",k*1024);
        if((INT_PTR)ShellExecuteW(w,L"runas",exe,args,bin,SW_SHOWNORMAL)<=32)err(w,L"Pedido cancelado ou indisponível. Confira a autorização do Windows.");
        else wcscpy(s->note,L"Solicitação enviada ao utilitário NVIDIA do motor. Veja o resultado na janela.");
    }
    shut(&keep);
}
int panelTool(App *s,HWND w,int i){
    const wchar_t *key=options[i].key;
    static Panel tmp;
    tmp=s->panel;
    if(same(key,L"defaults")){opDefault(&tmp);return review(s,w,&tmp,L"NEXO   /   Padrões do motor",0);}
    if(same(key,L"old")){
        if(!originalPanel(s,&tmp))return err(w,L"Não encontrei configurações para ler na PLAY 020.");
        return review(s,w,&tmp,L"NEXO   /   Ajustes originais",0);
    }
    if(same(key,L"keys")){
        for(int j=0;j<optionCount;j++)if(options[j].file==CONTROL&&!same(options[j].key,L"keyboard_driving"))opReset(&tmp,j);
        return review(s,w,&tmp,L"NEXO   /   Restaurar controles",0);
    }
    if(same(key,L"advice"))return recommend(s,w,&tmp);
    if(same(key,L"perf")){opPerformance(&s->panel);return 1;}
    if(same(key,L"imp")||same(key,L"exp"))return sharePanel(s,w,same(key,L"exp"),&tmp);
    if(same(key,L"heap"))shaderHeap(s,w);
    if(same(key,L"restart")){
        if(!s->running)return err(w,L"Esta ação fica disponível durante uma partida.");
        s->queued=!s->queued;
        wcscpy(s->note,s->queued?L"Saia normalmente do jogo para reabrir com o perfil salvo.":L"Reinício cancelado.");
    }
    return 0;
}
