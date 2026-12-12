// NEXO • adaptador nativo da PLAY 020. A partida começa por CreateProcessW.
#include "win.h"
#include "poll.h"
#include <commdlg.h>
#include <shlobj.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <bcrypt.h>
#include <string.h>
#include <stdlib.h>
#include <wctype.h>

wchar_t home[PATHN],logs[PATHN],extraRoot[PATHN];
static wchar_t ini[PATHN],rootDefault[PATHN],stamp[80];
static HANDLE lockFile,tail;
static ULONGLONG begun;
HANDLE child;

static int join(wchar_t *dst,const wchar_t *base,const wchar_t *name){
    if(!*base||wcslen(base)+wcslen(name)+2>PATHN){dst[0]=0;return 0;}
    return swprintf(dst,PATHN,L"%ls\\%ls",base,name)>0;
}
static int regular(const wchar_t *p,int dir){
    DWORD attr=GetFileAttributesW(p);
    return attr!=INVALID_FILE_ATTRIBUTES && !(attr&FILE_ATTRIBUTE_REPARSE_POINT)
        && !!(attr&FILE_ATTRIBUTE_DIRECTORY)==dir;
}
static int folder(const wchar_t *p){
    return *p && (CreateDirectoryW(p,NULL)||GetLastError()==ERROR_ALREADY_EXISTS) && regular(p,1);
}
static void shut(HANDLE *h){
    if(*h&&*h!=INVALID_HANDLE_VALUE)CloseHandle(*h);
    *h=NULL;
}
static int err(HWND w,const wchar_t *msg){
    MessageBoxW(w,msg,L"NEXO   /   Verificação",MB_OK|MB_ICONWARNING);return 0;
}
static int ioerr(HWND w,const wchar_t *msg,DWORD code){
    wchar_t reason[320]={0},all[1000];
    FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM|FORMAT_MESSAGE_IGNORE_INSERTS,NULL,code,0,reason,LEN(reason),NULL);
    swprintf(all,LEN(all),L"%ls\n\nWindows %lu   %ls",msg,(unsigned long)code,reason);
    return err(w,all);
}
static int readSmall(const wchar_t *file,char *buf,DWORD cap){
    DWORD n=0;
    if(!regular(file,0))return 0;
    HANDLE h=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE)return 0;
    int ok=ReadFile(h,buf,cap,&n,NULL)&&n>0&&n<cap&&!memchr(buf,0,n);
    CloseHandle(h);
    if(ok)buf[n]=0;
    return ok;
}
static int textGame(const wchar_t *root,wchar_t *dst){
    wchar_t p[PATHN],v[PATHN];
    char b[4*PATHN];
    if(!join(p,root,L"jogo.txt")||!readSmall(p,b,sizeof b))return 0;
    char *t=b+(!strncmp(b,"\xef\xbb\xbf",3)?3:0);
    while(*t==' '||*t=='"')t++;
    t[strcspn(t,"\n\r")]=0;
    size_t n=strlen(t);
    while(n&&(t[n-1]=='"'||t[n-1]==' '))t[--n]=0;
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,t,-1,v,PATHN))return 0;
    if(!isGame(v)){
        if(!join(p,v,L"game_scarlett_master.exe"))return 0;
        wcscpy(v,p);
    }
    if(!isGame(v)||!regular(v,0))return 0;
    wcscpy(dst,v);
    return 1;
}
static int motorPaths(const wchar_t *root,wchar_t *exe,wchar_t *bin,wchar_t *manifest){
    wchar_t a[PATHN];
    return wcslen(root)>3 && root[1]==L':' && root[2]==L'\\' && regular(root,1)
        && join(a,root,L"Larp")&&regular(a,1)
        &&join(bin,a,L"bin")&&regular(bin,1)
        &&join(exe,bin,L"larp.exe")&&regular(exe,0)
        &&join(manifest,root,L"manifest.json")&&regular(manifest,0);
}
static int hasMotor(const wchar_t *root){
    wchar_t e[PATHN],b[PATHN],m[PATHN];
    return motorPaths(root,e,b,m);
}
static int portable14,validation14;
static int portable14Detect(App *);
static int portable14Defaults(App *);
static int portable14Discover(App *);
static HANDLE portable14Checked(wchar_t *,wchar_t *);
static int portable14Storage(wchar_t *,wchar_t *);
static int portable14Launch(App *,wchar_t *,size_t,const wchar_t *);
static wchar_t lastVerifiedReport[PATHN];
static void discover(App *s){
    if(portable14){portable14Discover(s);return;}
    s->installed=hasMotor(s->root);
    s->extra=hasMotor(extraRoot);
    s->gameOK=isGame(s->title)&&regular(s->title,0);

}
static HANDLE checked(const wchar_t *,int,wchar_t *,wchar_t *);
#include "perfil.inc"
static int digest(HANDLE file,char hex[65]);
#include "edicao12.inc"
static int import14(const wchar_t *old,const wchar_t *leaf,const wchar_t *target){
    wchar_t src[PATHN],tmp[PATHN];
    if(regular(target,0))return 1;
    if(!missing12(target)||!join(src,old,leaf))return 0;
    if(!regular(old,1))return GetFileAttributesW(old)==INVALID_FILE_ATTRIBUTES&&GetLastError()==ERROR_FILE_NOT_FOUND;
    if(missing12(src))return 1;
    if(swprintf(tmp,LEN(tmp),L"%ls.%lu.%llu.import",target,GetCurrentProcessId(),GetTickCount64())<=0)return 0;
    if(!snapshot12(src,tmp))return 0;
    int ok=MoveFileExW(tmp,target,MOVEFILE_WRITE_THROUGH)!=0;
    if(!ok)DeleteFileW(tmp);
    return ok;
}
static const wchar_t *keys[ROWS]={L"Resolucao",L"Limite",L"Gerador",L"Streaming",L"Distancia"};
int initPaths(App *s){
    int portableState=portable14Detect(s);
    if(portableState){s->portable=portableState>0;return s->portable&&initProfile(s);}
    wchar_t local[PATHN],other[PATHN],p[PATHN],old[PATHN];
    SetLastError(ERROR_SUCCESS);
    DWORD n=GetEnvironmentVariableW(L"NEXO_VALIDATION15_ROOT",home,PATHN);
    if(!n&&GetLastError()!=ERROR_ENVVAR_NOT_FOUND)return 0;
    validation14=n!=0;
    if(validation14&&(n>=PATHN||n<4||home[1]!=L':'||home[2]!=L'\\'||!regular(home,1)))return 0;
    if(FAILED(SHGetFolderPathW(NULL,CSIDL_LOCAL_APPDATA,NULL,SHGFP_TYPE_CURRENT,local))
        || !join(old,local,L"NEXO")||(!validation14&&!join(home,local,L"NEXO-1.5"))||!folder(home)
        ||!join(ini,home,L"caminhos15.ini")||!join(userPanel,home,L"opcoes15.ini")
        ||!join(rootDefault,local,L"VICTORY-PLAY-020")||!join(logs,home,L"sessoes")
        ||!join(extraRoot,old,L"motor-v2"))return 0;
    if(!join(other,local,L"NEXO-1.4")||!import14(other,L"opcoes14.ini",userPanel)
        ||!import14(other,L"caminhos14.ini",ini)||!import14(old,L"opcoes12.ini",userPanel)
        ||!import14(old,L"caminhos12.ini",ini))return 0;
    s->tab=TAB_HOME;s->c=presets[0];
    wcscpy(s->root,rootDefault);
    if(regular(ini,0)){
        GetPrivateProfileStringW(L"NEXO",L"Raiz",rootDefault,s->root,PATHN,ini);
        GetPrivateProfileStringW(L"NEXO",L"Jogo",L"",s->title,PATHN,ini);
        for(int j=0;j<ROWS;j++)setoptN(&s->c,j,(int)GetPrivateProfileIntW(L"NEXO",keys[j],getoptN(&s->c,j),ini));
    }
    if(!hasMotor(s->root))wcscpy(s->root,rootDefault);
    if(!isGame(s->title)||!regular(s->title,0)){
        s->title[0]=0;
        if(!textGame(s->root,s->title)&&join(other,local,L"VICTORY-PLAY-008")&&!textGame(other,s->title)){
            DWORD len=GetModuleFileNameW(NULL,other,PATHN);
            if(len&&len<PATHN&&wcsrchr(other,L'\\')){
                *wcsrchr(other,L'\\')=0;
                if(join(p,other,L"game_scarlett_master.exe")&&regular(p,0))wcscpy(s->title,p);
            }
        }
    }
    discover(s);return initProfile(s);
}
// UTF-16LE, arquivo temporário criado exclusivamente e publicação atômica.
int saveConfig(App *s){
    wchar_t tmp[PATHN],name[80],data[PATHN*3];
    swprintf(name,LEN(name),L"perfil-%lu-%llu.tmp",GetCurrentProcessId(),GetTickCount64());
    if(!join(tmp,home,name))return 0;
    int n=swprintf(data,LEN(data),L"\xfeff[NEXO]\r\nRaiz=%ls\r\nJogo=%ls\r\n",s->root,s->title);
    if(n<=0)return 0;
    for(int i=0;i<ROWS;i++){
        int k=swprintf(data+n,LEN(data)-n,L"%ls=%d\r\n",keys[i],getoptN(&s->c,i));
        if(k<1)return 0;
        n+=k;
    }
    HANDLE f=CreateFileW(tmp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE)return 0;
    DWORD wrote,bytes=(DWORD)n*sizeof(wchar_t);
    int ok=WriteFile(f,data,bytes,&wrote,NULL)&&wrote==bytes;
    CloseHandle(f);
    if(ok)ok=MoveFileExW(tmp,ini,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    if(!ok)DeleteFileW(tmp);
    return ok;
}
static int digest(HANDLE file,char hex[65]){
    BCRYPT_ALG_HANDLE alg=NULL;
    BCRYPT_HASH_HANDLE hash=NULL;
    unsigned char sha[32],buf[65536];
    DWORD n=0;
    int ok=BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)>=0
        &&BCryptCreateHash(alg,&hash,NULL,0,NULL,0,0)>=0;
    while(ok){
        ok=ReadFile(file,buf,sizeof buf,&n,NULL)!=0;
        if(!ok||!n)break;
        ok=BCryptHashData(hash,buf,n,0)>=0;
    }
    if(ok)ok=BCryptFinishHash(hash,sha,sizeof sha,0)>=0;
    if(hash)BCryptDestroyHash(hash);
    if(alg)BCryptCloseAlgorithmProvider(alg,0);
    if(ok)for(int i=0;i<32;i++)snprintf(hex+i*2,3,"%02x",sha[i]);
    return ok;
}
static HANDLE checked(const wchar_t *root,int extra,wchar_t *exe,wchar_t *bin){
    wchar_t manifest[PATHN],d3d[PATHN];
    char m[32768],hex[65];
    if(!motorPaths(root,exe,bin,manifest)||!readSmall(manifest,m,sizeof m)
        ||!join(d3d,bin,L"D3D12\\D3D12Core.dll")||!regular(d3d,0))return NULL;
    HANDLE h=CreateFileW(exe,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if(h==INVALID_HANDLE_VALUE)return NULL;
    if(!digest(h,hex)||!manifestMatches(m,hex,extra)){CloseHandle(h);return NULL;}
    return h;
}
static int otherGame(void){
    PROCESSENTRY32W p={.dwSize=sizeof(p)};
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    if(snapshot==INVALID_HANDLE_VALUE)return -1;
    int v=-1;
    if(Process32FirstW(snapshot,&p))do{
        v=0;
        if(!_wcsicmp(p.szExeFile,L"larp.exe")||!_wcsicmp(p.szExeFile,L"victory.exe")||!_wcsicmp(p.szExeFile,L"vodka.exe")){
            v=1;break;
        }
    }while(Process32NextW(snapshot,&p));
    CloseHandle(snapshot);return v;
}
typedef struct {
    wchar_t *entry[2048],buf[65536];
    size_t used,count;
} Vars;
static int compareVars(const void *a,const void *b){
    return _wcsicmp(*(wchar_t *const *)a,*(wchar_t *const *)b);
}
static int addVar(Vars *v,const wchar_t *key,const wchar_t *value){
    size_t n=wcslen(key)+1+(value?1+wcslen(value):0);
    if(n+v->used>=LEN(v->buf)||v->count>=LEN(v->entry))return 0;
    wchar_t *t=v->buf+v->used;
    v->entry[v->count++]=t;v->used+=n;
    wcscpy(t,key);
    if(value){wcscat(t,L"=");wcscat(t,value);}
    return 1;
}
#include "portable14.inc"
static int makeEnv(App *s,const wchar_t *bin,const wchar_t *data,const wchar_t *cache,const wchar_t *pipes,wchar_t *env){
    Vars *v=calloc(1,sizeof(Vars));if(!v)return 0;
    wchar_t sys[PATHN],windir[PATHN],path[PATHN],dlss[PATHN],fsr[PATHN],shader[PATHN];
    DWORD a=GetSystemDirectoryW(sys,PATHN),b=GetWindowsDirectoryW(windir,PATHN);
    if(!a||!b||a+b+2>PATHN||!join(dlss,bin,L"dlss")||!join(fsr,bin,L"fsr")||!join(shader,bin,L"shader-replace")){free(v);return 0;}
    swprintf(path,PATHN,L"%ls;%ls",sys,windir);
    wchar_t *all=GetEnvironmentStringsW();
    if(!all){free(v);return 0;}
    int ok=1;
    for(const wchar_t *p=all;*p&&ok;p+=wcslen(p)+1){
        if(!_wcsnicmp(p,L"LARP_",5)||!_wcsnicmp(p,L"V24_",4)||!_wcsnicmp(p,L"VICTORY_",8)||!_wcsnicmp(p,L"NEXO_",5)
            ||!_wcsnicmp(p,L"NO_COLOR=",9)||!_wcsnicmp(p,L"PATH=",5))continue;
        ok=addVar(v,p,NULL);
    }
    FreeEnvironmentStringsW(all);
    const wchar_t *vars[][2]={
        {L"PATH",path},{L"NO_COLOR",L"1"},{L"VICTORY_020",same(opGet(&s->panel,L"adaptive"),L"off")?L"0":L"1"},
        {L"NEXO_LOD",same(opGet(&s->panel,L"adaptive"),L"nexo")?L"1":L"0"},
        {L"NEXO_PROFILE",sessionDir},{L"LARP_CONTROLS_INI",controlPath},
        {L"LARP_DATA_DIR",data},{L"LARP_CACHE_DIR",cache},{L"LARP_PIPELINE_CACHE_DIR",pipes},
        {L"LARP_SHADER_REPLACE",shader},{L"LARP_DLSS_PATH",dlss},{L"LARP_FSR_PATH",fsr},
        {L"LARP_CARD_TIMES",L"0"},{L"LARP_NO_MODS",L"1"},
        {L"LARP_LOG",L"info"}
    };
    if(portable14){ok=ok&&portable14Env(s,v,path,bin,data,cache,pipes);}
    else for(size_t i=0;ok&&i<LEN(vars);i++)ok=addVar(v,vars[i][0],vars[i][1]);
    wchar_t ditto[PATHN];
    if(ok&&!portable14&&join(ditto,s->root,L"Larp\\bin\\dittosr")&&regular(ditto,1))ok=addVar(v,L"LARP_DITTOSR_PATH",ditto);
    if(ok){
        qsort(v->entry,v->count,sizeof(wchar_t*),compareVars);
        for(size_t j=0;j<v->count;j++){wcscpy(env,v->entry[j]);env+=wcslen(env)+1;}
        *env=0;
    }
    free(v);return ok;
}
static void cleanFlow(App *s){
    lastVerifiedReport[0]=0;
    memset(&s->flow,0,sizeof(s->flow));s->seq=s->code=s->seconds=0;
    s->logerror=0;s->session=1;s->note[0]=0;
    s->tab=TAB_STATS;s->focus=s->down=s->hover=0;
}
static int consume(App *s,HANDLE h,unsigned blocks,DWORD *readBytes){
    char buf[32768];DWORD n;
    while(blocks--){
        if(!ReadFile(h,buf,sizeof buf,&n,NULL))return 0;
        if(!n)break;
        if(readBytes)*readBytes+=n;
        // Dividir nas quebras para conservar uma amostra por ponto, mesmo ao importar.
        for(DWORD i=0;i<n;){
            const char *end=memchr(buf+i,'\n',n-i);
            DWORD take=end?(DWORD)(end-(buf+i)+1):n-i;
            unsigned before=s->flow.amostras;
            fluxo_feed(&s->flow,buf+i,take);i+=take;
            if(s->flow.amostras>before)s->series[s->seq++%LEN(s->series)]=s->flow.fps;
        }
    }
    return 1;
}
void browse(App *s,HWND w,int what){
    if(portable14&&(what==PICK_GAME||what==PICK_ENGINE)){
        err(w,L"Os caminhos desta instalação estão vinculados ao nexo-portable.ini ao lado de NEXO.exe.");return;
    }
    wchar_t p[PATHN]={0},exe[PATHN],bin[PATHN];
    OPENFILENAMEW op={.lStructSize=sizeof(op),.hwndOwner=w,.lpstrFile=p,.nMaxFile=PATHN,
        .Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_EXPLORER|OFN_DONTADDTORECENT};
    if(what==PICK_GAME){
        op.lpstrTitle=L"NEXO   /   Localize o jogo instalado";
        op.lpstrFilter=L"Jogo instalado (game_scarlett_master.exe)\0game_scarlett_master.exe\0";
    }else if(what==PICK_ENGINE){
        op.lpstrTitle=L"NEXO   /   Selecione Larp\\bin\\larp.exe da PLAY 020";
        op.lpstrFilter=L"Motor da PLAY 020 (larp.exe)\0larp.exe\0";
        op.lpstrInitialDir=rootDefault;
    }else{
        op.lpstrTitle=L"NEXO   /   Abrir registro da partida";
        op.lpstrFilter=L"Sessões (*.err.log)\0*.err.log\0Registros (*.log)\0*.log\0";
        if(regular(logs,1))op.lpstrInitialDir=logs;
    }
    if(!GetOpenFileNameW(&op)){
        DWORD why=CommDlgExtendedError();if(why)err(w,L"Não foi possível abrir a seleção. Confira o caminho e tente de novo.");return;
    }
    if(!regular(p,0)){err(w,L"Escolha um arquivo local sem redirecionamento.");return;}
    if(what==PICK_GAME){
        if(!isGame(p)){err(w,L"Escolha game_scarlett_master.exe em uma unidade local.");return;}
        wcscpy(s->title,p);
    }else if(what==PICK_ENGINE){
        wchar_t base[PATHN];wcscpy(base,p);
        for(int j=0;j<3;j++){
            wchar_t *sep=wcsrchr(base,L'\\');if(!sep){err(w,L"Caminho incompleto.");return;}*sep=0;
        }
        HANDLE h=checked(base,0,exe,bin);
        if(!h||_wcsicmp(exe,p)){
            shut(&h);err(w,L"Este arquivo não corresponde à PLAY 020. Selecione Larp\\bin\\larp.exe na pasta com o manifesto original e as dependências.");return;
        }
        shut(&h);wcscpy(s->root,base);
        if(!s->gameOK)textGame(base,s->title);
        if(!regular(userPanel,0)&&!initProfile(s))err(w,L"Não foi possível ler o perfil do NEXO.");
    }else{
        HANDLE h=CreateFileW(p,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
        LARGE_INTEGER n;
        if(h==INVALID_HANDLE_VALUE||!GetFileSizeEx(h,&n)||n.QuadPart>32*1024*1024){
            shut(&h);err(w,L"Selecione um .err.log legível de até 32 MiB.");return;
        }
        cleanFlow(s);s->history=1;
        const wchar_t *leaf=wcsrchr(p,L'\\');wcsncpy(s->last,leaf?leaf+1:p,LEN(s->last)-1);s->last[LEN(s->last)-1]=0;
        s->logerror=!consume(s,h,1025,NULL);fluxo_end(&s->flow);shut(&h);
        if(!s->flow.amostras)err(w,L"Nenhuma janela de jogo compatível. Confira se selecionou o arquivo .err.log da PLAY 020.");
        return;
    }
    discover(s);
    if(!saveConfig(s))err(w,L"O caminho foi aceito para esta sessão. O perfil não pôde ser gravado.");
}
static int logPath(wchar_t *p,const wchar_t *suffix){
    wchar_t leaf[120];swprintf(leaf,LEN(leaf),L"%ls.%ls",stamp,suffix);
    return join(p,logs,leaf);
}
#include "receipt14.inc"
int startSession(App *s,HWND w){
    wchar_t engine[PATHN],bin[PATHN],line[PATHN*3],data[PATHN],cache[PATHN],pipes[PATHN],
            lock[PATHN],out[PATHN],errfile[PATHN];
    discover(s);
    if(!s->installed)return err(w,L"Motor não encontrado. Selecione o larp.exe da instalação PLAY 020 no rodapé de Início.");
    if(!s->gameOK)return err(w,L"Selecione game_scarlett_master.exe no rodapé de Início.");
    if(!s->extra){if(portable14)return err(w,L"O runtime portátil não foi localizado.");prepareMotor(s,w);if(!s->extra)return 0;}
    if(!storePanel(s))return err(w,L"O perfil não pôde ser salvo. A partida não foi iniciada.");
    if(otherGame())return err(w,L"Feche a partida do LARP, VICTORY ou VODKA antes de abrir outra. Se o aviso persistir, confira os processos da sua conta.");
    if(!join(lock,validation14||portable14?home:s->root,L"sessao.lock")||
       (GetFileAttributesW(lock)!=INVALID_FILE_ATTRIBUTES&&!regular(lock,0)))return err(w,L"Caminho da trava de sessão inválido.");
    lockFile=CreateFileW(lock,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(lockFile==INVALID_HANDLE_VALUE){lockFile=NULL;return err(w,L"A instalação está em uso ou sem permissão de escrita. Encerre a outra partida e tente novamente.");}
    HANDLE guard=portable14?portable14Checked(engine,bin):checked(extraRoot,1,engine,bin);
    HANDLE streamOut=NULL,streamErr=NULL,input=NULL;
    const wchar_t *reason=L"A identidade do motor diverge do esperado ou uma dependência está ausente.";
    wchar_t *env=NULL;
    DWORD why=0;
    if(!guard)goto fail;
    reason=L"A pasta data da PLAY 020 não foi localizada. Confira a instalação que contém seu progresso ou abra a PLAY 020 uma vez para preparar os dados.";
    if(portable14){if(!portable14Storage(data,cache))goto fail;}
    else if(!join(data,validation14?home:s->root,L"data")||!regular(data,1)||
            !join(cache,validation14?home:extraRoot,L"cache"))goto fail;
    reason=L"Falha ao preparar as pastas de cache ou registros.";
    if(!folder(cache)||!join(pipes,cache,L"pipelines")||
        !folder(pipes)||!folder(logs)||!sessionPanel(s))goto fail;
    if(portable14 && !portable14Controls(s))goto fail;
    reason=L"Confira o caminho do jogo e as opções de vídeo.";
    if(!(portable14?portable14Launch(s,line,LEN(line),engine):opLaunch(line,LEN(line),engine,s->title)))goto fail;
    env=calloc(65536,sizeof(wchar_t));
    reason=L"O ambiente local é muito grande ou há um caminho incompleto.";
    if(!env||!makeEnv(s,bin,data,cache,pipes,env))goto fail;
    SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};
    reason=L"Não foi possível criar os arquivos da sessão.";
    if(!logPath(out,L"out.log")||!logPath(errfile,L"err.log"))goto fail;
    streamOut=CreateFileW(out,GENERIC_WRITE,FILE_SHARE_READ,&sa,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(streamOut==INVALID_HANDLE_VALUE)goto fail;
    streamErr=CreateFileW(errfile,GENERIC_WRITE,FILE_SHARE_READ,&sa,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(streamErr==INVALID_HANDLE_VALUE)goto fail;
    input=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,NULL);
    if(input==INVALID_HANDLE_VALUE)goto fail;
    tail=CreateFileW(errfile,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(tail==INVALID_HANDLE_VALUE)goto fail;
    STARTUPINFOW si={0};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES;
    si.hStdInput=input;si.hStdOutput=streamOut;si.hStdError=streamErr;
    PROCESS_INFORMATION pi={0};
    reason=L"Não foi possível identificar o motor e os arquivos de configuração desta sessão.";
    if(!prepareReceipt14(engine,line,env))goto fail;
    if(!CreateProcessW(engine,line,NULL,NULL,TRUE,CREATE_UNICODE_ENVIRONMENT|CREATE_NO_WINDOW,env,bin,&si,&pi)){
        why=GetLastError();reason=L"O Windows não conseguiu iniciar o motor. Confira os componentes da instalação.";goto fail;
    }
    CloseHandle(pi.hThread);child=pi.hProcess;free(env);
    beginReceipt14(child,pi.dwProcessId,engine,s->title,data,cache,out,errfile);
    shut(&guard);shut(&input);shut(&streamOut);shut(&streamErr);
    cleanFlow(s);s->running=1;s->history=0;
    if(!portable14)setupLive(s,pi.dwProcessId);
    if(!evidence.opened)wcscpy(s->note,L"A partida iniciou. A identidade da execução não pôde ser registrada.");
    begun=GetTickCount64();
    swprintf(s->last,LEN(s->last),L"%ls.err.log",stamp);
    return 1;
fail:
    free(env);shut(&guard);shut(&input);shut(&streamOut);shut(&streamErr);
    shut(&tail);shut(&lockFile);
    if(why)return ioerr(w,reason,why);
    return err(w,reason);
}
void tickSession(App *s,unsigned interval){
    s->seconds=(unsigned)((GetTickCount64()-begun)/1000);
    DWORD bytes=0;
    if(tail){
        int ok=consume(s,tail,pollBlocks(interval),&bytes);
        if(!ok)s->logerror=1;
        if(interval==HIDDEN_POLL_MS)++evidence.hiddenPolls;
        else ++evidence.regularPolls;
        if(ok && !bytes)++evidence.emptyPolls;
    }
    if(!portable14)readLive(s);
}
void releaseSession(void){shut(&child);shut(&tail);shut(&lockFile);}
static int summary(App *s){
    wchar_t file[PATHN],str[2048];char bytes[8192];DWORD written=0;
    Fluxo *f=&s->flow;
    int count=swprintf(str,LEN(str),
        L"NEXO 1.5   /   %ls\r\nCódigo de saída: %u   Tempo: %u s\r\n"
        L"Perfil selecionado: %ls, limite %ls, geração %ls, streaming %ls, orçamento da GPU %ls, distância %ls. Marcador do menu externo: %ls\r\n"
        L"Janelas de jogo: %u   Média estimada: %.1f FPS   Pausas de 100 ms ou mais: %u janelas\r\n"
        L"Maior intervalo em jogo: %.1f ms   Maior intervalo geral: %.1f ms   Maior espera de pipeline: %.1f ms\r\n"
        L"Pico de memória local: %.0f MB   Recusas de streaming com repetições: %llu\r\n"
        L"Leitura interrompida: %ls   Divergências de distância: %u\r\n%ls\r\n"
        L"Valores de desempenho iguais a zero podem indicar falta de amostras. O gerador solicitado pode não ter sido ativado pelo motor.\r\n",
        stamp,s->code,s->seconds,opGet(&started,L"resolution"),opGet(&started,L"frame_rate"),opGet(&started,L"frame_generation"),
        opGet(&started,L"stream_budget"),opGet(&started,L"card_budget"),opGet(&started,L"adaptive"),f->externo?L"confirmado":L"sem confirmação",f->amostras,f->mediaFps,f->pausas,
        f->picoMs,f->picoGeral,f->esperaMs,f->picoVram,f->recusas,s->logerror?L"sim":L"não",f->divergencias,fluxo_dica(f));
    if(count<=0||!logPath(file,L"resumo.txt"))return 0;
    int nb=WideCharToMultiByte(CP_UTF8,0,str,count,bytes,sizeof bytes,NULL,NULL);
    if(nb<=0)return 0;
    HANDLE h=CreateFileW(file,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE)return 0;
    int ok=WriteFile(h,bytes,nb,&written,NULL)&&written==(DWORD)nb;CloseHandle(h);
    return ok;
}
void endSession(App *s){
    s->seconds=(unsigned)((GetTickCount64()-begun)/1000);
    if(!consume(s,tail,1024+pollBlocks(HIDDEN_POLL_MS),NULL))s->logerror=1;
    if(!portable14)readLive(s);
    LARGE_INTEGER size,offset,zero={0};
    if(!GetFileSizeEx(tail,&size)||!SetFilePointerEx(tail,zero,&offset,FILE_CURRENT)||offset.QuadPart<size.QuadPart)s->logerror=1;
    fluxo_end(&s->flow);
    DWORD result=0;
    int exitKnown=GetExitCodeProcess(child,&result)!=0;
    if(!exitKnown)result=0xffffffff;
    opSet(&s->panel,opIndex(L"panel"),L"auto");
    s->code=result;s->running=0;s->waiting=s->binding=0;s->note[0]=0;s->tab=TAB_STATS;s->hover=s->focus=s->down=0;
    int sealed=endReceipt14(s,exitKnown,result);
    releaseSession();
    if(!sealed)wcscpy(s->note,L"Os registros brutos foram preservados. Identidade ou encerramento sem confirmação.");
    else if(!writeSession12(s)||!summary(s))wcscpy(s->note,L"O recibo da sessão foi salvo. Confira os registros brutos para o diagnóstico.");
}
void openLogs(HWND w){
    if(!folder(logs)||(INT_PTR)ShellExecuteW(w,L"open",logs,NULL,NULL,SW_SHOWNORMAL)<=32)
        err(w,L"Confira o acesso à pasta de sessões do modo atual.");
}
void showHelp(HWND w,int engine){
    (void)engine;
    if(portable14){
        MessageBoxW(w,L"Esta cópia usa o runtime descrito em nexo-portable.ini. O menu externo salva o perfil no diretório portátil. Na abertura, o launcher envia apenas as opções suportadas pelo runtime. Veja lancamento.txt na pasta da sessão.\n\n"
            L"O F10 segue a implementação do runtime oficial. Para alterar a configuração, use Ajustes e abra novamente o jogo. Ao sair pelo jogo, o NEXO registra o encerramento.",
            L"NEXO 1.5   /   Edição portátil",MB_OK|MB_ICONINFORMATION);
        return;
    }
    MessageBoxW(w,L"Memória A/B altera apenas os orçamentos. Em Sessão, Diagnóstico abre o diagnóstico desta partida ou confere a instalação.\n\n1. Localize a PLAY 020.1 e o jogo no rodapé de Início. Preparar e jogar compila uma cópia com o painel F10 desativado. Os saves continuam na PLAY.\n\n"
        L"2. Em Ajustes, clique no valor ou use as setas. A roda e Page Up/Down mudam as páginas. Em Teclas, selecione uma ação e pressione a nova tecla. Esc cancela e Delete remove.\n\n"
        L"3. O perfil fica salvo para a próxima partida. Durante o jogo, use Alt+Tab, Ajustes e Aplicar na partida. Se preciso, volte ao jogo para o motor ler o pedido.\n\n"
        L"4. Ferramentas importa e exporta perfis, sugere opções e agenda o reinício. Saia pelo menu do jogo para reiniciar sem perder a sessão.\n\n"
        L"Tab navega, Enter seleciona, Esc volta ao início. F1 abre a ajuda.",
        L"NEXO 1.5   /   Ajuda",MB_OK|MB_ICONINFORMATION);
}
// Compilação da cópia privada separada da partida. Somente por escolha explícita na interface.
static int extractText(const wchar_t *dir,const wchar_t *leaf,WORD id){
    wchar_t name[PATHN];
    HMODULE module=GetModuleHandleW(NULL);
    HRSRC r=FindResourceW(module,MAKEINTRESOURCEW(id),RT_RCDATA);
    if(!r||!join(name,dir,leaf))return 0;
    DWORD len=SizeofResource(module,r),count=0;
    HGLOBAL h=LoadResource(module,r);
    const void *bytes=h?LockResource(h):NULL;
    if(!bytes||!len)return 0;
    HANDLE f=CreateFileW(name,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE)return 0;
    int ok=WriteFile(f,bytes,len,&count,NULL)&&count==len;
    CloseHandle(f);return ok;
}
static int motorOK(void){
    wchar_t file[PATHN],bin[PATHN];
    HANDLE h=checked(extraRoot,1,file,bin);
    if(!h)return 0;
    shut(&h);return 1;
}
void prepareMotor(App *s,HWND w){
    wchar_t kit[PATHN],sub[90],sys[PATHN],ps[PATHN],script[PATHN],line[PATHN*3],src[PATHN];
    if(s->running)return;
    discover(s);
    if(!s->extra){
        if(!s->installed||!join(src,s->root,L"src")||!regular(src,1)){
            err(w,L"A preparação exige a pasta src da PLAY 020.1. Confira o motor selecionado no rodapé de Início.");return;
        }
        if(otherGame()){err(w,L"Feche a partida antes de preparar o motor.");return;}
        if(MessageBoxW(w,L"Preparar a cópia do motor sem F10 e abrir o jogo?\n\n"
            L"O PowerShell vai preparar e testar uma cópia separada do motor em %LOCALAPPDATA%\\NEXO. "
            L"O processo usa Rust, Cargo offline, MSVC e Windows SDK já instalados. Pode levar vários minutos e ocupar vários GB.\n\n"
            L"O motor original permanece disponível. O NEXO preserva os saves na PLAY e mantém o cache e as opções em separado. "
            L"Escolha Não para voltar ao menu sem iniciar a partida.",L"NEXO   /   Preparar motor",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return;
        swprintf(sub,LEN(sub),L"kit-%lu-%llu",GetCurrentProcessId(),GetTickCount64());
        UINT n=GetSystemDirectoryW(sys,PATHN);
        if(!n||n>=PATHN||!join(ps,sys,L"WindowsPowerShell\\v1.0\\powershell.exe")||
            !join(kit,home,sub)||!CreateDirectoryW(kit,NULL)||!regular(kit,1)||
            !extractText(kit,L"Preparar-NEXO.ps1",120)||!extractText(kit,L"controle.c",121)||
            !extractText(kit,L"ffi_test.rs.txt",122)||!extractText(kit,L"painel.rs",123)||!join(script,kit,L"Preparar-NEXO.ps1")){
            err(w,L"Não foi possível preparar os arquivos locais. Confira a pasta %LOCALAPPDATA%\\NEXO.");return;
        }
        swprintf(line,LEN(line),L"\"%ls\" -NoLogo -NoProfile -File \"%ls\" -Interativo -BasePath \"%ls\"",ps,script,s->root);
        STARTUPINFOW si={.cb=sizeof(si)};
        PROCESS_INFORMATION pi={0};
        if(!CreateProcessW(ps,line,NULL,NULL,FALSE,CREATE_NEW_CONSOLE,NULL,kit,&si,&pi)){
            ioerr(w,L"O PowerShell não iniciou. Seu perfil foi mantido.",GetLastError());return;
        }
        CloseHandle(pi.hThread);
        EnableWindow(w,FALSE);
        SetWindowTextW(w,L"NEXO   /   Preparando o motor na janela do PowerShell…");
        for(;;){
            DWORD wait=MsgWaitForMultipleObjectsEx(1,&pi.hProcess,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            if(wait!=WAIT_OBJECT_0+1)break;
            MSG m;
            while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)){
                if(m.message==WM_QUIT){PostQuitMessage((int)m.wParam);CloseHandle(pi.hProcess);return;}
                if(m.hwnd==w && (m.message==WM_CLOSE||m.message==WM_KEYDOWN||m.message==WM_LBUTTONUP))continue;
                TranslateMessage(&m);DispatchMessageW(&m);
            }
        }
        DWORD result=1;
        GetExitCodeProcess(pi.hProcess,&result);
        CloseHandle(pi.hProcess);EnableWindow(w,TRUE);SetWindowTextW(w,L"NEXO 1.5");SetForegroundWindow(w);
        if(result!=0){
            err(w,L"O motor NEXO não foi preparado. Confira os requisitos e as permissões do PowerShell. O perfil anterior continua selecionado.");return;
        }
    }
    if(!motorOK()){err(w,L"Não foi possível validar a cópia em motor-v2. O perfil anterior foi mantido.");return;}
    discover(s);
    s->note[0]=0;
}
