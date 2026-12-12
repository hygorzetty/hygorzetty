// SPDX-License-Identifier: GPL-3.0-or-later
// Build in a dedicated empty QA folder. Test the exact adapter without launching a game.
#undef NDEBUG
#include <assert.h>
#include "../src/session.c"

static void createBytes(const wchar_t *path,const void *text,DWORD size){
    HANDLE f=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    DWORD n=0;
    assert(f!=INVALID_HANDLE_VALUE && WriteFile(f,text,size,&n,NULL) && n==size);
    CloseHandle(f);
}
static void field(const wchar_t *path,const wchar_t *key,const wchar_t *value){
    assert(WritePrivateProfileStringW(L"Portable",key,value,path));
}
static void phase(const char *label){printf("PASS %s\n",label);}
int wmain(void){
    static App s;
    static Vars vars;
    wchar_t exe[PATHN],dir[PATHN],side[PATHN],game[PATHN],larp[PATHN],bin[PATHN],buf[PATHN],title[PATHN];
    assert(GetModuleFileNameW(NULL,dir,PATHN)>0 && wcsrchr(dir,L'\\'));
    *wcsrchr(dir,L'\\')=0;
    assert(join(side,dir,L"nexo-portable.ini"));
    assert(GetFileAttributesW(side)==INVALID_FILE_ATTRIBUTES);
    assert(!portable14Detect(&s));
    assert(join(game,dir,L"game_scarlett_master.exe"));
    createBytes(game,"fixture",7);
    wchar_t mark=0xfeff;createBytes(side,&mark,sizeof mark);
    field(side,L"Version",L"1.5");field(side,L"Runtime",L"Larp\\bin\\larp.exe");
    field(side,L"GameDir",dir);field(side,L"GameExe",game);field(side,L"Channel",L"AMD");
    field(side,L"Console",L"series-s");field(side,L"Data",L"Dados\\Data");
    field(side,L"Cache",L"Dados\\Cache");field(side,L"Sessions",L"Dados\\Sessions");
    field(side,L"TitleId",L"7952987A");field(side,L"EngineSHA256",L"invalid");
    assert(portable14Detect(&s)<0);
    field(side,L"EngineSHA256",L"31DC46A7A7C46732B7B8BCA0A7E2EFE91008FC9C763ECA566B15E85564D41E4B");
    field(side,L"Channel",L"NVIDIA");assert(portable14Detect(&s)<0);
    field(side,L"Channel",L"AMD");field(side,L"Cache",L"..\\Cache");assert(portable14Detect(&s)<0);
    field(side,L"Cache",L"Dados\\Cache");assert(portable14Detect(&s)==1);
    phase("sidecar absent, invalid, mismatched identity, private paths and valid");
    assert(join(larp,dir,L"Larp")&&folder(larp)&&join(bin,larp,L"bin")&&folder(bin));
    assert(join(buf,bin,L"D3D12")&&folder(buf)&&join(buf,bin,L"D3D12\\D3D12Core.dll"));
    createBytes(buf,"fixture",7);
    assert(join(exe,bin,L"larp.exe"));createBytes(exe,"wrong",5);
    assert(portable14Discover(&s));assert(!portable14Checked(exe,bin));
    phase("runtime with wrong content refused");
    wchar_t data[PATHN],cache[PATHN],pipes[PATHN],controls[PATHN];
    assert(portable14Storage(data,cache)&&join(title,data,portId)&&folder(title));
    assert(join(buf,title,L"settings.ini"));
    const char *settings="resolution = 1920x1080\nframe_rate = default\nframe_generation = default\n";
    createBytes(buf,settings,(DWORD)strlen(settings));
    const char *base="; private\r\nprofile = classic\r\ninvert_y = 0\r\nvendor_extra = keep\r\n";
    assert(join(controls,title,L"controls.ini"));createBytes(controls,base,(DWORD)strlen(base));
    assert(portable14Defaults(&s));assert(same(opGet(&s.panel,L"resolution"),L"1920x1080"));
    assert(same(opGet(&s.panel,L"frame_rate"),L"60") && same(opGet(&s.panel,L"frame_generation"),L"off"));
    assert(same(opGet(&s.panel,L"ds_triggers"),L"1") && same(opGet(&s.panel,L"stream_budget"),L"default"));
    assert(storePanel(&s));assert(opSet(&s.panel,opIndex(L"frame_rate"),L"40") && storePanel(&s));
    assert(initProfile(&s) && same(opGet(&s.panel,L"frame_rate"),L"40"));
    phase("private defaults, title resolution and persisted user override");
    wchar_t line[PATHN*3];
    assert(portable14Launch(&s,line,LEN(line),exe) && wcsstr(line,L"--execute --console series-s -- -skipToIIS"));
    assert(opSet(&s.panel,opIndex(L"stream_budget"),L"2688") && opSet(&s.panel,opIndex(L"card_budget"),L"6144"));
    assert(portable14Launch(&s,line,LEN(line),exe) && wcsstr(line,L"--stream-budget 2688 --card-budget 6144"));
    wcscpy(s.panel.value[opIndex(L"stream_budget")],L"1 --bad");assert(!portable14Launch(&s,line,LEN(line),exe));
    phase("native argument vector, no implicit budgets, refusal of malformed number");
    assert(sessionPanel(&s) && portable14Controls(&s));
    char text[8192];assert(readSmall(controlPath,text,sizeof text) && !strcmp(text,base));
    assert(join(pipes,cache,L"pipelines") && portable14Env(&s,&vars,L"C:\\Windows",bin,data,cache,pipes));
    int seenRate=0,seenControl=0,seenFg=0;
    for(size_t i=0;i<vars.count;i++){
        seenRate+=same(vars.entry[i],L"LARP_FRAME_RATE=40");seenFg+=same(vars.entry[i],L"LARP_FRAME_GENERATION=off");
        if(!wcsncmp(vars.entry[i],L"LARP_CONTROLS_INI=",18))seenControl+=same(vars.entry[i]+18,controlPath);
        assert(wcsncmp(vars.entry[i],L"NEXO_PROFILE=",13) && wcsncmp(vars.entry[i],L"VICTORY_",8));
    }
    assert(seenRate==1 && seenControl==1 && seenFg==1);
    assert(opSet(&s.panel,opIndex(L"invert_y"),L"1") && portable14Controls(&s));
    assert(readSmall(controlPath,text,sizeof text) && !strncmp(text,base,strlen(base)) && strstr(text+strlen(base), "invert_y = 1"));
    assert(readSmall(controls,text,sizeof text) && !strcmp(text,base));
    phase("environment, unchanged bindings exact, edited bindings overlay with unknown keys intact");
    assert(DeleteFileW(controls));
    createBytes(controls,"",0);
    assert(portable14Defaults(&s) && portable14Controls(&s));
    WIN32_FILE_ATTRIBUTE_DATA empty;
    assert(GetFileAttributesExW(controlPath,GetFileExInfoStandard,&empty) && !empty.nFileSizeLow && !empty.nFileSizeHigh);
    assert(opSet(&s.panel,opIndex(L"invert_y"),L"1") && portable14Controls(&s));
    assert(readSmall(controlPath,text,sizeof text) && strstr(text,"invert_y = 1"));
    assert(GetFileAttributesExW(controls,GetFileExInfoStandard,&empty) && !empty.nFileSizeLow && !empty.nFileSizeHigh);
    phase("empty native controls preserved and explicit override applied");
    return 0;
}
