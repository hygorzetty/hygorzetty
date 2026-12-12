// NEXO 1.2 • política de configuração. Não acessa arquivos nem processos.
#include "nexo.h"
#include <string.h>
#include <stdio.h>
#include <wctype.h>
#include <ctype.h>

const Config presets[3]={{0,1,0,0,0},{2,1,0,0,0},{0,1,1,0,0}};
const int limits[ROWS]={3,2,3,2,3};
const wchar_t *const choices[ROWS][4]={
    {L"1280x720",L"1664x936",L"1920x1080"},
    {L"30",L"60"},
    {L"Desligada",L"DLSS 2×",L"FSR 2×"},
    {L"2688",L"3072"},
    {L"Auto 020",L"Do jogo",L"NEXO"}
};
const wchar_t *fgMode(int v){return v==1?L"dlss":v==2?L"fsr":L"";}
int getoptN(const Config *c,int row){
    switch(row){case RES:return c->res;case FPS:return c->fps;case FG:return c->fg;
        case STREAM:return c->stream;case LOD:return c->lod;default:return -1;}
}
int setoptN(Config *c,int row,int val){
    if(row<0||row>=ROWS||val<0||val>=limits[row]) return 0;
    int *dest[]={&c->res,&c->fps,&c->fg,&c->stream,&c->lod};
    *dest[row]=val;
    return 1;
}
int profile(const Config *c){
    for(int p=0;p<3;p++){
        int r=0;
        while(r<ROWS && getoptN(c,r)==getoptN(&presets[p],r))r++;
        if(r==ROWS)return p;
    }
    return -1;
}
static int pathValid(const wchar_t *s){
    if(!s||!((s[0]>=L'A'&&s[0]<=L'Z')||(s[0]>=L'a'&&s[0]<=L'z'))||s[1]!=L':'||s[2]!=L'\\')return 0;
    if(wcslen(s)>=PATHN)return 0;
    for(s+=3;*s;s++)if(*s<32||wcschr(L"\"<>|?*:/",*s))return 0;
    return 1;
}
int isGame(const wchar_t *s){
    if(!pathValid(s))return 0;
    const wchar_t *t=wcsrchr(s,L'\\')+1,*name=L"game_scarlett_master.exe";
    while(*name && towlower(*t)==(wint_t)*name){t++;name++;}
    return !*t&&!*name;
}
int command(wchar_t *cmd,size_t cap,const wchar_t *exe,const wchar_t *title,const Config *c){
    if(!cap||!isGame(title)||!pathValid(exe)||exe[wcslen(exe)-1]==L'\\')return 0;
    for(int r=0;r<ROWS;r++){int v=getoptN(c,r); if(v<0||v>=limits[r])return 0;}
    int n=swprintf(cmd,cap,L"\"%ls\" run \"%ls\" --execute --console series-s --stream-budget %ls -- -skipToIIS",
                   exe,title,choices[STREAM][c->stream]);
    return n>0&&(size_t)n<cap;
}
static int field(const char *text,const char *key,const char *val,int hex){
    const char *t=strstr(text,key);
    if(!t||strstr(t+strlen(key),key))return 0;
    t+=strlen(key);
    while(*t&&isspace((unsigned char)*t))++t;
    if(*t++!=':')return 0;
    while(*t&&isspace((unsigned char)*t))++t;
    if(*t++!='"')return 0;
    while(*val){
        unsigned char ch=(unsigned char)*t++,target=(unsigned char)*val++;
        if(hex?(tolower(ch)!=tolower(target)):(ch!=target))return 0;
    }
    return *t=='"';
}
int manifestMatches(const char *s,const char *hash,int extra){
    if(!s||!hash||strlen(hash)!=64||strspn(hash,"0123456789abcdefABCDEF")!=64)return 0;
    return field(s,"\"commit\"","68ab8ca4225e43c7211ad1c96bd2a43694b760ef",0)
        &&field(s,"\"marker\"",extra?"NEXO_MENU_V2_2026":"VICTORY_PLAY020_RC4_V1",0)
        &&field(s,"\"sha256\"",hash,1);
}

int opLaunch(wchar_t *line,size_t cap,const wchar_t *engine,const wchar_t *title){
    if(!line||!cap||!isGame(title)||!pathValid(engine)||engine[wcslen(engine)-1]==L'\\')return 0;
    int n=swprintf(line,cap,L"\"%ls\" run \"%ls\" --execute -- -skipToIIS",engine,title);
    return n>0&&(size_t)n<cap;
}
