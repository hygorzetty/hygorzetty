// SPDX-License-Identifier: GPL-3.0-or-later
#include "nexo.h"
#include "controles.h"
#include <stdio.h>
#include <stdlib.h>
#include <wctype.h>
#include <string.h>
const wchar_t *const categories[CAT_MAX]={
    L"Imagem",L"Quadros",L"Câmera",L"Controles",L"Teclado e mouse",L"Teclas",L"Painel",L"Sistema",
    L"Qualidade",L"Sombras",L"Texturas",L"Ambiente",L"Ferramentas"};
const Option options[]={
    { LOCAL,L"Sistema",L"adaptive",L"Distância adaptativa",L"020|off|nexo",L"Auto 020|Do jogo|NEXO",L"O ajuste manual de distância dos objetos tem prioridade sobre o automático." },
    { LOCAL,L"Painel",L"panel",L"Painel nesta partida",L"auto|0|mini|1",L"Usar o inicial|Desligado|Pequeno|Médio",L"Use Aplicar na partida ou F9 no jogo. O ajuste inicial permanece independente." },
#include "catalogo.inc"
#include "controles.inc"
    { TOOL,L"Ferramentas",L"advice",L"Recomendações para o PC",L"",L"Revisar",L"Veja sugestões para a placa de vídeo e aprove as mudanças antes de aplicar." },
    { TOOL,L"Ferramentas",L"perf",L"Perfil de desempenho",L"",L"Aplicar",L"Ativa ultradesempenho e reduz dois níveis de textura. Você pode desfazer." },
    { TOOL,L"Ferramentas",L"imp",L"Importar configurações",L"",L"Abrir INI",L"Importa um perfil compartilhado pelo menu original ou pelo NEXO." },
    { TOOL,L"Ferramentas",L"exp",L"Exportar configurações",L"",L"Salvar INI",L"Compartilha opções e controles sem caminhos, dados do dispositivo ou orçamentos." },
    { TOOL,L"Ferramentas",L"heap",L"Heap de shaders NVIDIA",L"",L"Configurar",L"Altera o perfil do driver somente após confirmação e autorização do Windows." },
    { TOOL,L"Ferramentas",L"restart",L"Reiniciar o jogo",L"",L"Agendar",L"Após sair normalmente do jogo, abre outra partida com as opções salvas." },
    { TOOL,L"Ferramentas",L"defaults",L"Restaurar todos os ajustes",L"",L"Restaurar",L"Restaura os padrões do motor e dos controles. Mantém os saves e os caminhos." },
    { TOOL,L"Ferramentas",L"old",L"Recuperar ajustes da PLAY",L"",L"Ler originais",L"Relê os arquivos da PLAY 020 e atualiza apenas o perfil do NEXO." },
    { TOOL,L"Ferramentas",L"keys",L"Restaurar teclado e mouse",L"",L"Restaurar",L"Volta ao perfil clássico de controles e restaura todas as teclas." }
};
const int optionCount=(int)LEN(options);
_Static_assert(LEN(options)<=OP_MAX,"Catálogo maior que o perfil");
int same(const wchar_t *a,const wchar_t *b){
    if(!a||!b)return 0;
    while(*a&&*b&&towlower(*a)==towlower(*b)){a++;b++;}
    return !*a&&!*b;
}
int nth(const wchar_t *s,int n,wchar_t *v){
    if(!s||n<0)return 0;
    while(n--){s=wcschr(s,L'|');if(!s)return 0;s++;}
    size_t len=wcscspn(s,L"|");
    if(!len||len>=OP_LEN)return 0;
    wmemcpy(v,s,len);v[len]=0;return 1;
}
int optCount(int i){
    if(i<0||i>=optionCount)return 0;
    const wchar_t *s=options[i].values;
    int n=*s!=0;
    while(*s)if(*s++==L'|')n++;
    return n;
}
int opIndex(const wchar_t *key){
    for(int i=0;i<optionCount;i++)if(same(key,options[i].key))return i;
    return -1;
}
const wchar_t *opGet(const Panel *p,const wchar_t *key){
    int i=opIndex(key);
    return i<0?L"":p->value[i];
}
static int findValue(int i,const wchar_t *s){
    wchar_t next[OP_LEN];
    for(int j=0;nth(options[i].values,j,next);j++)if(same(next,s))return j;
    return -1;
}
int opPick(const Panel *p,int i){return findValue(i,p->value[i]);}
static int firstBind(void){return opIndex(L"move_up");}
static void setLayout(Panel *p,int n){
    if(n==2)return;
    controlePerfil(n,&p->value[firstBind()]);
    wcscpy(p->mapa,n==1?L"M":L"none");
}
int opValue(Panel *p,int i,int n){
    if(i<0||i>=optionCount||!nth(options[i].values,n,p->value[i]))return 0;
    if(same(options[i].key,L"profile"))setLayout(p,n);
    return 1;
}
int opSet(Panel *p,int i,const wchar_t *s){
    if(i<0||i>=optionCount||!s||wcslen(s)>=OP_LEN)return 0;
    const Option *o=options+i;
    if(o->file==BINDING){
        if(!controleNormalizar(s,p->value[i]))return 0;
        wcscpy(p->value[opIndex(L"profile")],L"custom");
        return 1;
    }
    if(o->file==CONTROL){
        wchar_t v[OP_LEN];
        if(!controleValor(o->key,s,v))return 0;
        if(same(o->key,L"sensitivity")){wcscpy(p->value[i],v);return 1;}
        return opValue(p,i,findValue(i,v));
    }
    return opValue(p,i,findValue(i,s));
}
static void put(Panel *p,const wchar_t *key,const wchar_t *s){opSet(p,opIndex(key),s);}
int opPrevNext(Panel *p,int i,int d){
    int count=optCount(i);
    if(!count)return 0;
    int j=opPick(p,i);
    return opValue(p,i,j<0?0:(j+d+count)%count);
}
int opPage(int cat,int pg,int out[PG_SIZE]){
    if(cat<0||cat>=CAT_MAX||pg<0||pg>OP_MAX)return 0;
    int all=0;
    for(int k=0;k<PG_SIZE;k++)out[k]=-1;
    for(int i=0;i<optionCount;i++)if(same(options[i].group,categories[cat])){
        int j=all++-pg*PG_SIZE;
        if(j>=0&&j<PG_SIZE)out[j]=i;
    }
    return all;
}
int opLabel(const Panel *p,int i,wchar_t *out){
    if(i<0||i>=optionCount)return 0;
    if(options[i].file==TOOL){
        wcscpy(out,p->preset&&same(options[i].key,L"perf")?L"Desfazer":options[i].captions);return 1;
    }
    if(nth(options[i].captions,opPick(p,i),out))return 1;
    wcscpy(out,same(p->value[i],L"none")?L"Sem tecla":p->value[i]);
    return 1;
}
int opReset(Panel *p,int i){
    if(i<0||i>=optionCount)return 0;
    if(options[i].file==BINDING){
        wchar_t base[44][128];controlePerfil(0,base);
        return opSet(p,i,base[i-firstBind()]);
    }
    if(same(options[i].key,L"adaptive"))return opValue(p,i,1);
    return opValue(p,i,0);
}
void opDefault(Panel *p){
    memset(p,0,sizeof(*p));
    for(int i=0;i<optionCount;i++)opValue(p,i,0);
    put(p,L"adaptive",L"off");
}
void opPreset(Panel *p,int preset){
    put(p,L"adaptive",L"020");put(p,L"object_detail_distance",L"default");
    put(p,L"console",L"series-s");put(p,L"resolution",preset==1?L"1920x1080":L"1280x720");
    put(p,L"frame_rate",L"60");put(p,L"stream_budget",L"2688");
    put(p,L"frame_generation",preset==2?L"2x":L"off");
    put(p,L"frame_generator",preset==2?L"dlss":L"default");
    put(p,L"upscaler",preset==2?L"dlss":L"default");
    put(p,L"ds_triggers",L"1");put(p,L"mfg_unlocker",L"0");
}
int opPerformance(Panel *p){
    if(!p->preset){
        wcscpy(p->modeOld,opGet(p,L"upscaler_mode"));wcscpy(p->texOld,opGet(p,L"texture_detail"));
        put(p,L"upscaler_mode",L"ultra performance");put(p,L"texture_detail",L"2 levels down");
    }else{
        put(p,L"upscaler_mode",p->modeOld);put(p,L"texture_detail",p->texOld);p->modeOld[0]=p->texOld[0]=0;
    }
    return p->preset=!p->preset;
}
int opAdvice(Panel *p,unsigned mem,int fg,int wide,int rdna4){
    if(!mem)return 0;
    if(mem<13500)put(p,L"console",L"series-s");
    if(mem<9000){
        if(same(opGet(p,L"resolution"),L"3840x2160"))put(p,L"resolution",L"1920x1080");
        put(p,L"texture_detail",mem<7000?L"2 levels down":L"1 level down");
    }else{
        if(wide)put(p,L"resolution",L"2560x1440");
        if(fg&&same(opGet(p,L"frame_generation"),L"default"))put(p,L"frame_generation",L"2x");
    }
    if(mem>=7000)put(p,L"upscaler_mode",mem<9000?L"balanced":L"quality");
    if(mem<9000||wcstoul(opGet(p,L"stream_budget"),NULL,10)>mem/2)put(p,L"stream_budget",L"default");
    if(wcstoul(opGet(p,L"card_budget"),NULL,10)>mem)put(p,L"card_budget",L"default");
    if(rdna4&&same(opGet(p,L"global_illumination_quality"),L"ultra"))put(p,L"global_illumination_quality",L"high");
    return 1;
}
static wchar_t *trim(wchar_t *p){
    while(*p&&iswspace(*p))p++;
    size_t n=wcslen(p);
    while(n&&iswspace(p[n-1]))p[--n]=0;
    return p;
}
static int budget(int i){
    return same(options[i].key,L"stream_budget")||same(options[i].key,L"card_budget");
}
static int part(int file){return file==BINDING?CONTROL:file;}
static const wchar_t *aliases[][2]={
#include "aliases.inc"
    {L"720p",L"1280x720"},{L"936p",L"1664x936"},{L"1080p",L"1920x1080"},{L"1440p",L"2560x1440"},{L"2160p",L"3840x2160"},{L"4k",L"3840x2160"}
};
static const wchar_t *alias(const wchar_t *x){
    for(size_t j=0;j<LEN(aliases);j++)if(same(aliases[j][0],x))return aliases[j][1];
    return x;
}
static const wchar_t *const spaces[]={L"",L"settings",L"menu",L"controls",L"",L"nexo"};
int opRead(Panel *p,wchar_t *text,int kind,int *rejected){
    // Analisar em cópia temporária. Um cabeçalho inválido nunca altera o perfil.
    Panel *tmp=malloc(sizeof *tmp);
    if(!tmp||!text){free(tmp);return -1;}
    *tmp=*p;
    if(kind==WHOLE)tmp->texOld[0]=tmp->modeOld[0]=0;
    int sec=-1,version=0,fmt=1,ignored=0,count=0,hasProfile=0,hasBinding=0;
    wchar_t *list[OP_MAX]={0},*map=NULL;
    if(*text==0xfeff)text++;
    while(text){
        wchar_t *line=text;
        text=wcschr(text,L'\n');if(text)*text++=0;
        line[wcscspn(line,L";#")]=0;
        line=trim(line);if(!*line)continue;
        if(*line==L'['){
            size_t n=wcslen(line);sec=-1;
            if(n<3||line[n-1]!=L']')continue;
            line[n-1]=0;line=trim(line+1);
            if(same(line,L"larp-settings"))sec=0;
            for(int k=1;k<=LOCAL;k++)if(*spaces[k]&&same(line,spaces[k]))sec=k;
            continue;
        }
        wchar_t *eq=wcschr(line,L'=');if(!eq)continue;
        *eq++=0;
        const wchar_t *key=trim(line);wchar_t *val=trim(eq);
        size_t n=wcslen(val);
        if(n>1&&val[0]==L'"'&&val[n-1]==L'"'){val[n-1]=0;val++;n-=2;}
        if(n>=OP_LEN||wcslen(key)>100){ignored++;continue;}
        int f=kind==WHOLE||kind==EXCHANGE?sec:kind;
        if(f==0){
            if(same(key,L"version"))version=same(val,L"1");
            if(same(key,L"format"))fmt=same(val,L"larp-settings");
            continue;
        }
        if(f==LOCAL&&kind==WHOLE){
            if(same(key,L"back_mode")){if(findValue(opIndex(L"upscaler_mode"),val)>=0)wcscpy(tmp->modeOld,val);continue;}
            if(same(key,L"back_tex")){if(findValue(opIndex(L"texture_detail"),val)>=0)wcscpy(tmp->texOld,val);continue;}
        }
        if(f==CONTROL&&same(key,L"map")&&kind!=EXCHANGE){map=val;continue;}
        if(f==CONTROL){const wchar_t *c=controleCanonico(key);if(c)key=c;}
        if(f==SETTING)key=alias(key);
        int i=opIndex(key);
        if(i<0||part(options[i].file)!=f||f==TOOL||(kind==EXCHANGE&&(f==LOCAL||budget(i)||wcspbrk(val,L"\\:")))){
            ignored++;continue;
        }
        list[i]=val;
    }
    if((kind==WHOLE||kind==EXCHANGE)&&(!version||!fmt)){free(tmp);return -1;}
    int profileIdx=opIndex(L"profile");
    if(kind==CONTROL){
        int raw=map!=NULL;
        for(int i=0;i<optionCount;i++)if(list[i]&&options[i].file==BINDING)raw=1;
        opValue(tmp,profileIdx,raw||same(list[profileIdx],L"custom")?1:0);
    }
    wchar_t profileName[OP_LEN]={0};
    for(int i=0;i<optionCount;i++)if(list[i]){
        const wchar_t *v=list[i];
        if(same(options[i].key,L"resolution"))v=alias(v);
        if(!opSet(tmp,i,v)){ignored++;continue;}
        if(i==profileIdx){hasProfile=1;wcscpy(profileName,tmp->value[i]);}
        if(options[i].file==BINDING)hasBinding=1;
        count++;
    }
    if(map)controleNormalizar(map,tmp->mapa);
    if(hasBinding&&kind!=EXCHANGE){
        int n=controleIdentificar(&tmp->value[firstBind()]);
        if((hasProfile&&same(profileName,L"custom"))||!same(tmp->mapa,n==1?L"M":L"none"))n=2;
        nth(options[profileIdx].values,n,tmp->value[profileIdx]);
    }
    if(kind==CONTROL&&!list[opIndex(L"keyboard_driving")])put(tmp,L"keyboard_driving",same(tmp->value[profileIdx],L"classic")?L"1":L"0");
    if(kind==WHOLE)tmp->preset=*tmp->modeOld&&*tmp->texOld;
    if(kind==EXCHANGE&&count)tmp->preset=0;
    *p=*tmp;free(tmp);
    if(rejected)*rejected=ignored;
    return count;
}
static int append(wchar_t **out,size_t *cap,const wchar_t *key,const wchar_t *value){
    size_t n=wcslen(key)+wcslen(value)+5;
    if(*cap<=n)return 0;
    int written=swprintf(*out,*cap,L"%ls = %ls\r\n",key,value);
    if(written<0||(size_t)written>=*cap)return 0;
    *out+=written;*cap-=(size_t)written;return 1;
}
static int line(wchar_t **out,size_t *cap,const wchar_t *s){
    size_t n=wcslen(s);if(n>=*cap)return 0;
    wcscpy(*out,s);*out+=n;*cap-=n;return 1;
}
int opWrite(const Panel *p,int kind,const Panel *prev,wchar_t *text,size_t cap){
    const wchar_t *const headers[]={L"",L"[settings]\r\n",L"[menu]\r\n",L"[controls]\r\n",L"",L"[nexo]\r\n"};
    int multi=kind==WHOLE||kind==EXCHANGE||kind==LIVE;
    if(!cap||!text||(kind==LIVE&&!prev))return 0;
    *text=0;
    if(multi&&!line(&text,&cap,L"[larp-settings]\r\nformat = larp-settings\r\nversion = 1\r\n"))return 0;
    int bindCustom=same(opGet(p,L"profile"),L"custom"),later=0;
    for(int f=SETTING;f<=LOCAL;f++){
        if(f==BINDING||(!multi&&f!=kind)||(kind==EXCHANGE&&f==LOCAL))continue;
        if(multi&&!line(&text,&cap,headers[f]))return 0;
        if(!multi&&f==SETTING&&!line(&text,&cap,L"[picture]\r\n"))return 0;
        if(!multi&&f==MENUFILE&&!line(&text,&cap,L"; NEXO 1.5\r\n"))return 0;
        for(int i=0;i<optionCount;i++){
            const Option *o=options+i;
            const wchar_t *v=p->value[i];
            if(part(o->file)!=f||!*v)continue;
            if(kind==LIVE&&same(v,prev->value[i]))continue;
            if(o->file==BINDING&&(kind==EXCHANGE||kind==LIVE)&&!bindCustom)continue;
            if((kind==EXCHANGE||kind==LIVE)&&budget(i)){later=1;continue;}
            if(f==MENUFILE&&same(v,L"default")&&kind!=WHOLE){
                if(kind==MENUFILE)continue;
                if(same(o->key,L"console")){later=1;continue;}
                if(same(o->key,L"panel_scale"))v=L"100";
                else if(same(o->key,L"see"))v=L"20";
                else {
                    wchar_t effective[OP_LEN];
                    if(!nth(o->values,1,effective)||!append(&text,&cap,o->key,effective))return 0;
                    continue;
                }
            }
            if(f==LOCAL&&kind==LIVE){
                if(same(o->key,L"adaptive")){
                    if(!same(v,L"off")&&!same(prev->value[i],L"off"))later=1;
                    else if(!append(&text,&cap,L"toggle",L"1"))return 0;
                    continue;
                }
                if(same(o->key,L"panel")&&same(v,L"auto")){
                    v=opGet(p,L"perf_overlay");if(same(v,L"default"))v=L"0";
                }
            }
            if(!append(&text,&cap,o->key,v))return 0;
        }
        if(f==CONTROL&&(kind==WHOLE||kind==CONTROL)&&!append(&text,&cap,L"map",p->mapa))return 0;
    }
    if(kind==LIVE&&later&&!append(&text,&cap,L"next",L"1"))return 0;
    if(kind==WHOLE&&p->preset&&(!append(&text,&cap,L"back_mode",p->modeOld)||!append(&text,&cap,L"back_tex",p->texOld)))return 0;
    return 1;
}
