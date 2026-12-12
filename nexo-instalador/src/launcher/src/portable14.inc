// SPDX-License-Identifier: GPL-3.0-or-later
// Adapter for the unmodified FULL packages. The private motor uses its own adapter.
static wchar_t portRoot[PATHN], portGame[PATHN], portId[9];
static const char *portEngineHash;

static int portField(const wchar_t *file,const wchar_t *key,wchar_t *out,DWORD cap){
    DWORD n=GetPrivateProfileStringW(L"Portable",key,L"",out,cap,file);
    return n>0 && n<cap-1;
}
static int portFieldIs(const wchar_t *file,const wchar_t *name,const wchar_t *expected){
    wchar_t value[PATHN];
    return portField(file,name,value,PATHN) && same(value,expected);
}
static int portDir(const wchar_t *path){
    wchar_t prefix[PATHN];
    size_t n=wcslen(path);
    if(n<3 || n>=LEN(prefix) || path[1]!=L':' || path[2]!=L'\\')return 0;
    wcscpy(prefix,path);
    for(size_t i=3;i<=n;i++){
        if(prefix[i]!=L'\\' && i!=n)continue;
        wchar_t keep=prefix[i];prefix[i]=0;
        if(!regular(prefix,1))return 0;
        prefix[i]=keep;
    }
    return 1;
}
static int portEnginePaths(wchar_t *exe,wchar_t *bin){
    wchar_t lib[PATHN];
    return join(bin,portRoot,L"Larp\\bin") && portDir(bin)
        && join(exe,bin,L"larp.exe") && regular(exe,0)
        && join(lib,bin,L"D3D12") && regular(lib,1)
        && join(lib,bin,L"D3D12\\D3D12Core.dll") && regular(lib,0);
}
static int portable14Discover(App *s){
    wchar_t exe[PATHN],bin[PATHN];
    s->installed=portEnginePaths(exe,bin);
    s->extra=s->installed;
    s->gameOK=same(s->title,portGame) && isGame(s->title) && regular(s->title,0);
    return s->installed && s->gameOK;
}
// Tri-state: absent enables the private adapter. A broken sidecar must fail closed.
static int portable14Detect(App *s){
    wchar_t file[PATHN],dir[PATHN],expected[PATHN],hash[80],channel[16];
    DWORD n=GetModuleFileNameW(NULL,portRoot,PATHN);
    if(!n || n>=PATHN)return -1;
    wchar_t *leaf=wcsrchr(portRoot,L'\\');
    if(!leaf)return -1;
    *leaf=0;
    if(!join(file,portRoot,L"nexo-portable.ini"))return -1;
    if(GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES)
        return GetLastError()==ERROR_FILE_NOT_FOUND ? 0 : -1;
    portable14=1;
    if(!portDir(portRoot) || !regular(file,0) || !portFieldIs(file,L"Version",L"1.5")
        || !portFieldIs(file,L"Runtime",L"Larp\\bin\\larp.exe") || !portFieldIs(file,L"Console",L"series-s")
        || !portFieldIs(file,L"Data",L"Dados\\Data") || !portFieldIs(file,L"Cache",L"Dados\\Cache")
        || !portFieldIs(file,L"Sessions",L"Dados\\Sessions")
        || !portField(file,L"GameExe",portGame,PATHN) || !isGame(portGame)
        || !portField(file,L"GameDir",dir,PATHN) || !join(expected,dir,L"game_scarlett_master.exe")
        || !same(expected,portGame) || !portField(file,L"Channel",channel,LEN(channel))
        || !portField(file,L"EngineSHA256",hash,LEN(hash)))return -1;
    if(same(channel,L"AMD"))portEngineHash="31dc46a7a7c46732b7b8bca0a7e2efe91008fc9c763eca566b15e85564d41e4b";
    else if(same(channel,L"NVIDIA"))portEngineHash="486050ec3b81a4688138f298db549116249ffe67e558eeb55b51638903c4115c";
    else return -1;
    if(wcslen(hash)!=64)return -1;
    for(size_t i=0;i<64;i++)if(towlower(hash[i])!=(wint_t)portEngineHash[i])return -1;
    wchar_t id[20]={0};
    if(GetPrivateProfileStringW(L"Portable",L"TitleId",L"",id,LEN(id),file)){
        if(wcslen(id)!=8 || wcsspn(id,L"0123456789abcdefABCDEF")!=8)return -1;
        wcscpy(portId,id);
    }
    if(!join(home,portRoot,L"Dados") || !folder(home) || !join(logs,home,L"Sessions") || !folder(logs)
        || !join(userPanel,home,L"opcoes15.ini") || !join(ini,home,L"caminhos15.ini"))return -1;
    wcscpy(rootDefault,portRoot);wcscpy(s->root,portRoot);wcscpy(s->title,portGame);
    if(!import14(home,L"opcoes14.ini",userPanel)||!import14(home,L"caminhos14.ini",ini))return -1;
    s->tab=TAB_HOME;s->c=presets[0];
    portable14Discover(s);
    return 1;
}
static int portable14Storage(wchar_t *data,wchar_t *cache){
    return portDir(home) && join(data,home,L"Data") && folder(data)
        && join(cache,home,L"Cache") && folder(cache);
}
static HANDLE portable14Checked(wchar_t *exe,wchar_t *bin){
    if(!portEngineHash || !portEnginePaths(exe,bin))return NULL;
    HANDLE h=CreateFileW(exe,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE)return NULL;
    char found[65];
    if(!digest(h,found) || strcmp(found,portEngineHash)){CloseHandle(h);return NULL;}
    return h;
}
static int portReadProfile(Panel *panel,const wchar_t *file,int format){
    WIN32_FILE_ATTRIBUTE_DATA attributes;
    if(!GetFileAttributesExW(file,GetFileExInfoStandard,&attributes))return -1;
    if(!attributes.nFileSizeHigh && !attributes.nFileSizeLow)return 0;
    return panelLoad(panel,file,format,NULL);
}
static int portable14Defaults(App *s){
    wchar_t data[PATHN],cache[PATHN],title[PATHN],file[PATHN];
    if(!portable14Storage(data,cache))return 0;
    Panel *panel=&s->panel;
    opDefault(panel);
    opSet(panel,opIndex(L"console"),L"series-s");
    opSet(panel,opIndex(L"frame_rate"),L"60");
    opSet(panel,opIndex(L"frame_generation"),L"off");
    opSet(panel,opIndex(L"ds_triggers"),L"1");
    if(*portId && join(title,data,portId) && portDir(title)){
        const wchar_t *files[]={L"settings.ini",L"menu_style.ini",L"controls.ini"};
        for(size_t i=0;i<LEN(files);i++)
            if(join(file,title,files[i]) && regular(file,0) && portReadProfile(panel,file,(int)i+SETTING)<0)return 0;
    }
    if(same(opGet(panel,L"frame_rate"),L"default"))opSet(panel,opIndex(L"frame_rate"),L"60");
    if(same(opGet(panel,L"frame_generation"),L"default"))opSet(panel,opIndex(L"frame_generation"),L"off");
    if(same(opGet(panel,L"ds_triggers"),L"default"))opSet(panel,opIndex(L"ds_triggers"),L"1");
    return 1;
}
// The runtime uses the last assignment of each key. Keep the complete source
// (including keys NEXO cannot represent) and append only an explicit change.
static int portAppendControl(HANDLE out,int encoding,const wchar_t *key,const wchar_t *value){
    wchar_t line[2*OP_LEN+16];
    int n=swprintf(line,LEN(line),L"\r\n%ls = %ls",key,value);
    if(n<=0 || (size_t)n>=LEN(line))return 0;
    char bytes[sizeof(line)*2];
    DWORD size=0,written=0;
    if(!encoding){
        int converted=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,line,n,bytes,sizeof bytes,NULL,NULL);
        if(converted<=0)return 0;
        size=(DWORD)converted;
    }else{
        for(int i=0;i<n;i++){
            bytes[2*i+(encoding==2)]=(char)(line[i]&255);
            bytes[2*i+(encoding==1)]=(char)(line[i]>>8);
        }
        size=(DWORD)n*2;
    }
    return WriteFile(out,bytes,size,&written,NULL) && written==size;
}
static int portable14Controls(App *s){
    wchar_t title[PATHN],src[PATHN],tmp[PATHN];
    if(!*portId)return 1;
    wchar_t data[PATHN],cache[PATHN];
    if(!portable14Storage(data,cache) || !join(title,data,portId) || !join(src,title,L"controls.ini"))return 0;
    if(GetFileAttributesW(src)==INVALID_FILE_ATTRIBUTES){
        DWORD why=GetLastError();return why==ERROR_FILE_NOT_FOUND || why==ERROR_PATH_NOT_FOUND;
    }
    if(!portDir(title) || !regular(src,0) || !join(tmp,sessionDir,L"controls-base.tmp"))return 0;
    HANDLE in=CreateFileW(src,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if(in==INVALID_HANDLE_VALUE)return 0;
    LARGE_INTEGER count;
    int ok=GetFileSizeEx(in,&count) && count.QuadPart<=1048576;
    Panel *base=malloc(sizeof(*base));
    HANDLE out=INVALID_HANDLE_VALUE;
    if(ok && base){
        opDefault(base);
        ok=portReadProfile(base,src,CONTROL)>=0;
    }else ok=0;
    if(ok)out=CreateFileW(tmp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(out==INVALID_HANDLE_VALUE)ok=0;
    int encoding=0;
    unsigned char buffer[16384];
    for(LONGLONG total=0;ok && total<count.QuadPart;){
        DWORD n=0,written=0;
        ok=ReadFile(in,buffer,sizeof buffer,&n,NULL) && n>0;
        if(ok && !total && n>=2){
            if(buffer[0]==255 && buffer[1]==254)encoding=1;
            else if(buffer[0]==254 && buffer[1]==255)encoding=2;
        }
        if(ok)ok=WriteFile(out,buffer,n,&written,NULL) && written==n;
        total+=n;
    }
    for(int i=0;ok && i<optionCount;i++){
        if(options[i].file!=CONTROL && options[i].file!=BINDING)continue;
        if(!same(base->value[i],s->panel.value[i]))
            ok=portAppendControl(out,encoding,options[i].key,s->panel.value[i]);
    }
    if(ok && !same(base->mapa,s->panel.mapa))ok=portAppendControl(out,encoding,L"map",s->panel.mapa);
    if(out!=INVALID_HANDLE_VALUE)CloseHandle(out);
    free(base);CloseHandle(in);
    if(ok)ok=MoveFileExW(tmp,controlPath,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    if(!ok && out!=INVALID_HANDLE_VALUE)DeleteFileW(tmp);
    return ok;
}
static int portBudgetArg(const Panel *panel,const wchar_t *key,const wchar_t *flag,wchar_t *out,size_t cap){
    const wchar_t *value=opGet(panel,key);
    if(same(value,L"default")){out[0]=0;return 1;}
    if(!*value || value[0]==L'0' || wcslen(value)>7 || wcsspn(value,L"0123456789")!=wcslen(value))return 0;
    int n=swprintf(out,cap,L" %ls %ls",flag,value);
    return n>0 && (size_t)n<cap;
}
static int portable14Launch(App *s,wchar_t *out,size_t cap,const wchar_t *engine){
    wchar_t stream[48],card[48];
    const wchar_t *console=opGet(&s->panel,L"console");
    if(same(console,L"default"))console=L"series-s";
    if((!same(console,L"series-s") && !same(console,L"series-x"))
        || !opLaunch(out,cap,engine,s->title)
        || !portBudgetArg(&s->panel,L"stream_budget",L"--stream-budget",stream,LEN(stream))
        || !portBudgetArg(&s->panel,L"card_budget",L"--card-budget",card,LEN(card)))return 0;
    int n=swprintf(out,cap,L"\"%ls\" run \"%ls\" --execute --console %ls%ls%ls -- -skipToIIS",
                   engine,s->title,console,stream,card);
    return n>0 && (size_t)n<cap;
}
// The official run path has no NEXO_PROFILE reader. Supply supported overrides
// directly to the child; its own settings file remains authoritative for defaults.
static const struct {const wchar_t *option,*env;} portMapping[]={
    {L"resolution",L"LARP_RESOLUTION"},{L"frame_rate",L"LARP_FRAME_RATE"},
    {L"upscaler",L"LARP_UPSCALER"},{L"upscaler_mode",L"LARP_UPSCALER_SCALE"},
    {L"upscaler_sharpening",L"LARP_SHARPENING"},{L"frame_generation",L"LARP_FRAME_GENERATION"},
    {L"frame_generator",L"LARP_FRAME_GENERATOR"},{L"exposure",L"LARP_EXPOSURE"},
    {L"reflex",L"LARP_REFLEX"},{L"texture_detail",L"LARP_TEXTURE_DETAIL"},
    {L"controls",L"LARP_CONTROLS"},{L"prompts",L"LARP_PROMPTS"},
    {L"ds_triggers",L"LARP_DS_TRIGGERS"},{L"ds_trigger_strength",L"LARP_DS_TRIGGER_STRENGTH"},
    {L"ds_lightbar",L"LARP_DS_LIGHTBAR"},{L"ds_haptics",L"LARP_DS_HAPTICS"},
    {L"haptics_gain",L"LARP_HAPTICS_GAIN_DB"},{L"display_mode",L"LARP_DISPLAY_MODE"},
    {L"stretch",L"LARP_STRETCH"},{L"perf_overlay",L"LARP_PERF_OVERLAY"},
    {L"panel_scale",L"LARP_PANEL_SCALE"},{L"panel_corner",L"LARP_PANEL_CORNER"},
    {L"panel_color",L"LARP_PANEL_COLOR"},{L"panel_opacity",L"LARP_PANEL_OPACITY"},
    {L"panel_small_detail",L"LARP_PANEL_SMALL_DETAIL"}
};
static int portable14Env(App *s,Vars *v,const wchar_t *path,const wchar_t *bin,const wchar_t *data,
                         const wchar_t *cache,const wchar_t *pipes){
    wchar_t dlss[PATHN],fsr[PATHN],shaderDir[PATHN];
    if(!join(dlss,bin,L"dlss") || !join(fsr,bin,L"fsr") || !join(shaderDir,bin,L"shader-replace"))return 0;
    const wchar_t *fixed[][2]={{L"PATH",path},{L"NO_COLOR",L"1"},{L"LARP_DATA_DIR",data},
        {L"LARP_CACHE_DIR",cache},{L"LARP_PIPELINE_CACHE_DIR",pipes},{L"LARP_CONTROLS_INI",controlPath},
        {L"LARP_DLSS_PATH",dlss},{L"LARP_FSR_PATH",fsr},{L"LARP_SHADER_REPLACE",shaderDir},
        {L"LARP_TRAINER",L"1"},{L"LARP_LOG",L"info"}};
    for(size_t i=0;i<LEN(fixed);i++)if(!addVar(v,fixed[i][0],fixed[i][1]))return 0;
    for(size_t i=0;i<LEN(portMapping);i++){
        const wchar_t *value=opGet(&s->panel,portMapping[i].option);
        if(*value && !same(value,L"default") && !addVar(v,portMapping[i].env,value))return 0;
    }
    return 1;
}
