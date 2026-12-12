// SPDX-License-Identifier: GPL-3.0-or-later
/* Em nexo, com um compilador C11
 * cc -std=c11 -Wall -Wextra -Werror -O2 tests/test_painel.c src/painel.c src/model.c src/controles.c -o teste_painel
 * ./teste_painel
 * Teste do modelo, sem criar arquivos do motor nem abrir o jogo. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/painel.h"
#include "../src/controles.h"

#define N(x) (sizeof(x)/sizeof((x)[0]))
#define HDR L"[larp-settings]\r\nformat = larp-settings\r\nversion = 1\r\n"
#define IS(p,key,v) assert(!wcscmp(opGet((p),L##key),L##v))
#define PUT(p,key,v) assert(opSet((p),opIndex(L##key),L##v))
#define HAS(t,s) (wcsstr((t),L##s)!=NULL)
/* Buffers estáticos mantêm o teste longe do limite de pilha do Windows. */
static wchar_t text[INI_CAP+1],work[INI_CAP+1];
static Panel base,a,b,c;
static unsigned escolhas,leituras;
static void equal(const Panel *x,const Panel *y){
    for(int i=0;i<optionCount;i++){
        if(wcscmp(x->value[i],y->value[i])){
            fprintf(stderr,"Diferença na opção %d, %ls\n",i,options[i].key);
            assert(0);
        }
    }
    assert(x->preset==y->preset && !wcscmp(x->mapa,y->mapa));
    if(x->preset)assert(!wcscmp(x->texOld,y->texOld)&&!wcscmp(x->modeOld,y->modeOld));
}
static int readin(Panel *p,const wchar_t *raw,int kind,int skips){
    assert(wcslen(raw)<INI_CAP);
    wcscpy(work,raw);
    int rejected=-1;
    int rc=opRead(p,work,kind,&rejected);
    if(rc>=0&&skips>=0)assert(rejected==skips);
    leituras++;
    return rc;
}
static void roundtrip(const Panel *p){
    assert(opWrite(p,WHOLE,NULL,text,INI_CAP));
    assert(!wcsncmp(text,HDR,wcslen(HDR)));
    assert(HAS(text,"[settings]\r\n")&&HAS(text,"[menu]\r\n")&&HAS(text,"[controls]\r\n")&&HAS(text,"[nexo]\r\n"));
    assert(!HAS(text,"heap = ")&&!HAS(text,"advice = ")&&!HAS(text,"restart = "));
    opDefault(&c);
    assert(readin(&c,text,WHOLE,0)>0);
    equal(p,&c);
    assert(opWrite(&c,WHOLE,NULL,work,INI_CAP)&&!wcscmp(text,work));
}
static void catalogo(void){
    int seen[OP_MAX]={0},ids[PG_SIZE],n[TOOL+1]={0};
    wchar_t caption[OP_LEN],t[OP_LEN];
    assert(optionCount>0&&optionCount<=OP_MAX);
    assert(!opPage(-1,0,ids)&&!opPage(CAT_MAX,0,ids)&&!opPage(0,-1,ids));
    assert(!opPage(0,OP_MAX+1,ids));
    for(int k=0;k<CAT_MAX;k++){
        int total=opPage(k,0,ids);
        assert(total>0 && total<=OP_MAX);
        for(int page=0;page<=(total+PG_SIZE-1)/PG_SIZE;page++){
            assert(opPage(k,page,ids)==total);
            for(int j=0;j<PG_SIZE;j++){
                int i=ids[j];
                if(page*PG_SIZE+j>=total){assert(i==-1);continue;}
                assert(i>=0&&i<optionCount&&!seen[i]++);
                assert(same(categories[k],options[i].group));
            }
        }
    }
    a=base;
    for(int i=0;i<optionCount;i++){
        const Option *o=&options[i];
        assert(seen[i]==1&&opIndex(o->key)==i);
        assert(o->file>=SETTING&&o->file<=TOOL);
        ++n[o->file];
        assert(o->group[0]&&o->key[0]&&o->tip[0]&&o->label[0]);
        assert(opLabel(&base,i,caption)&&caption[0]);
        if(o->file==TOOL||o->file==BINDING){
            assert(!optCount(i)&&!opPrevNext(&a,i,1));continue;
        }
        int m=optCount(i);
        assert(m>=2&&m<=32);
        assert(!opValue(&a,i,-1)&&!opValue(&a,i,m));
        if(o->file==SETTING||o->file==MENUFILE)assert(same(base.value[i],L"default"));
        for(int j=0;j<m;j++){
            a=base;
            assert(nth(o->values,j,t)&&opValue(&a,i,j)&&opPick(&a,i)==j);
            assert(!wcscmp(t,a.value[i]));
            b=base;
            assert(opSet(&b,i,t));
            equal(&a,&b);
            assert(nth(o->captions,j,t)&&opLabel(&b,i,caption)&&!wcscmp(caption,t));
            assert(opPrevNext(&b,i,1)&&opPick(&b,i)==(j+1)%m);
            assert(opPrevNext(&b,i,-1)&&opPick(&b,i)==j);
            roundtrip(&a);escolhas++;
        }
        assert(!nth(o->values,m,t)&&!nth(o->captions,m,t));
        assert(opReset(&a,i));
        assert(!wcscmp(a.value[i],base.value[i]));
    }
    assert(n[SETTING]==114&&n[MENUFILE]==24&&n[BINDING]==44&&n[CONTROL]==7);
    assert(opIndex(L"ReSoLuTiOn")==opIndex(L"resolution")&&opIndex(L"ausente")==-1);
    assert(!optCount(-1)&&!optCount(optionCount));
    assert(!opSet(&a,-1,L"0")&&!opSet(&a,optionCount,L"0")&&!opSet(&a,0,NULL));
    assert(!opLabel(&a,-1,t)&&!opLabel(&a,optionCount,t));
    assert(!opReset(&a,-1)&&!opReset(&a,optionCount));
    assert(!nth(NULL,0,t)&&!nth(L"abc",-1,t)&&!nth(L"abc||xyz",1,t));
}
static void perfis(void){
    IS(&base,"adaptive","off");IS(&base,"panel","auto");
    IS(&base,"profile","classic");IS(&base,"sensitivity","1.00");
    IS(&base,"move_up","W");IS(&base,"sprint","Space");IS(&base,"view","V, M");
    assert(!wcscmp(base.mapa,L"none"));
    for(int j=0;j<3;j++){
        a=base;
        PUT(&a,"object_detail_distance","0.5");PUT(&a,"gamma","16");
        opPreset(&a,j);
        IS(&a,"console","series-s");IS(&a,"frame_rate","60");IS(&a,"stream_budget","2688");
        IS(&a,"adaptive","020");IS(&a,"object_detail_distance","default");
        IS(&a,"mfg_unlocker","0");IS(&a,"ds_triggers","1");
        assert(same(opGet(&a,L"resolution"),j==1?L"1920x1080":L"1280x720"));
        assert(same(opGet(&a,L"frame_generation"),j==2?L"2x":L"off"));
        if(j==2){IS(&a,"upscaler","dlss");IS(&a,"frame_generator","dlss");}
        roundtrip(&a);
    }
    a=base;PUT(&a,"upscaler_mode","quality");PUT(&a,"texture_detail","full");
    b=a;
    assert(opPerformance(&a)==1);IS(&a,"upscaler_mode","ultra performance");IS(&a,"texture_detail","2 levels down");
    assert(opLabel(&a,opIndex(L"perf"),work)&&!wcscmp(work,L"Desfazer"));
    roundtrip(&a);
    assert(HAS(text,"back_mode = quality\r\n")&&HAS(text,"back_tex = full\r\n"));
    assert(!opPerformance(&c));equal(&b,&c);
    assert(!c.modeOld[0]&&!c.texOld[0]);
    assert(opWrite(&base,WHOLE,NULL,text,INI_CAP));
    c=a;assert(readin(&c,text,WHOLE,0)>0);equal(&c,&base);
    assert(opWrite(&a,EXCHANGE,NULL,text,INI_CAP)&&!HAS(text,"back_mode")&&!HAS(text,"back_tex"));
    a=base;
    PUT(&a,"profile","modern");IS(&a,"sprint","Shift");IS(&a,"view","V");
    assert(!wcscmp(a.mapa,L"M"));
    roundtrip(&a);
    PUT(&a,"move_up","rshift, xbutton1");IS(&a,"move_up","RShift, Mouse4");IS(&a,"profile","custom");
    PUT(&a,"sensitivity","1,67");IS(&a,"sensitivity","1.67");
    assert(opLabel(&a,opIndex(L"sensitivity"),work)&&same(work,L"1.67"));
    roundtrip(&a);
    assert(opReset(&a,opIndex(L"move_up")));IS(&a,"move_up","W");
    PUT(&a,"profile","classic");IS(&a,"sprint","Space");IS(&a,"view","V, M");
    assert(!wcscmp(a.mapa,L"none"));
    for(int i=0;i<optionCount;i++)if(options[i].file==BINDING){
        a=base;
        assert(opSet(&a,i,L"F12, Mouse5"));
        assert(!wcscmp(a.value[i],L"F12, Mouse5"));IS(&a,"profile","custom");
        assert(!opSet(&a,i,L"F10")&&!opSet(&a,i,L"0x79")&&!opSet(&a,i,L"A, F10"));
        assert(!wcscmp(a.value[i],L"F12, Mouse5"));
        roundtrip(&a);
        assert(opReset(&a,i)&&!wcscmp(a.value[i],base.value[i]));
    }
}
static void expor(void){
    a=base;
    for(int i=0;i<optionCount;i++)if(optCount(i))assert(opValue(&a,i,optCount(i)-1));
    PUT(&a,"move_up","F12");PUT(&a,"sprint","LShift");PUT(&a,"keyboard_driving","off");
    roundtrip(&a);
    b=base;
    for(int f=SETTING;f<=CONTROL;f++){
        assert(opWrite(&a,f,NULL,text,INI_CAP));
        assert(!HAS(text,"[larp-settings]")&&!HAS(text,"adaptive = ")&&!HAS(text,"[nexo]"));
        if(f==SETTING){assert(HAS(text,"resolution = 1280x720")&&!HAS(text,"console = "));}
        if(f==MENUFILE){assert(HAS(text,"stream_budget = 6000")&&HAS(text,"card_budget = 12288")&&!HAS(text,"gamma = "));}
        if(f==CONTROL){assert(HAS(text,"move_up = F12")&&HAS(text,"map = none")&&!HAS(text,"console = "));}
        assert(readin(&b,text,f,0)>0);
    }
    for(int i=0;i<optionCount;i++)if(options[i].file!=LOCAL)assert(!wcscmp(a.value[i],b.value[i]));
    assert(opWrite(&a,EXCHANGE,NULL,text,INI_CAP));
    assert(!HAS(text,"[nexo]")&&!HAS(text,"card_budget")&&!HAS(text,"stream_budget")&&!HAS(text,"\nmap = "));
    assert(HAS(text,"[controls]\r\n")&&HAS(text,"profile = custom")&&HAS(text,"move_up = F12"));
    b=base;
    PUT(&b,"stream_budget","3072");PUT(&b,"card_budget","8192");PUT(&b,"adaptive","020");
    assert(readin(&b,text,EXCHANGE,0)>0);
    IS(&b,"stream_budget","3072");IS(&b,"card_budget","8192");IS(&b,"adaptive","020");
    for(int i=0;i<optionCount;i++){
        if(options[i].file==LOCAL||same(options[i].key,L"stream_budget")||same(options[i].key,L"card_budget"))continue;
        assert(same(a.value[i],b.value[i]));
    }
    PUT(&a,"profile","modern");
    assert(opWrite(&a,EXCHANGE,NULL,text,INI_CAP));
    assert(HAS(text,"profile = modern")&&!HAS(text,"move_up = "));
    b=base;assert(readin(&b,text,EXCHANGE,0)>0);
    IS(&b,"profile","modern");IS(&b,"sprint","Shift");assert(same(b.mapa,L"M"));
    assert(opWrite(&base,MENUFILE,NULL,text,INI_CAP)&&!HAS(text,"= default"));
    assert(!HAS(text,"stream_budget = ")&&!HAS(text,"card_budget = ")&&!HAS(text,"console = "));
    assert(opWrite(&base,SETTING,NULL,text,INI_CAP)&&HAS(text,"resolution = default"));
    assert(opWrite(&base,EXCHANGE,NULL,text,INI_CAP));
    assert(HAS(text,"style = classic")&&HAS(text,"see = 20")&&HAS(text,"text = small"));
    assert(HAS(text,"panel_scale = 100")&&HAS(text,"panel_opacity = 50")&&!HAS(text,"console = "));
    assert(!HAS(text,"card_budget = ")&&!HAS(text,"stream_budget = "));
    b=base;PUT(&b,"see","60");PUT(&b,"panel_scale","80");PUT(&b,"console","series-x");
    assert(readin(&b,text,EXCHANGE,0)>0);IS(&b,"see","20");IS(&b,"panel_scale","100");IS(&b,"console","series-x");
}
static void legado(void){
    static const wchar_t *const aliases[][2]={
#include "../src/aliases.inc"
    };
    for(size_t i=0;i<N(aliases);i++){
        a=base;int k=opIndex(aliases[i][1]);
        assert(k>=0&&opValue(&a,k,1));
        assert(swprintf(text,INI_CAP,L"%ls = %ls\n",aliases[i][0],a.value[k])>0);
        b=base;assert(readin(&b,text,SETTING,0)==1);equal(&a,&b);
    }
    const wchar_t *const pairs[][2]={
        {L"720p",L"1280x720"},{L"936p",L"1664x936"},{L"1080p",L"1920x1080"},
        {L"1440p",L"2560x1440"},{L"2160p",L"3840x2160"},{L"4K",L"3840x2160"}};
    for(size_t i=0;i<N(pairs);i++){
        a=base;
        assert(swprintf(text,INI_CAP,L"\xFEFF[picture]\r\nresolution = \"%ls\" ; comentário\r\n",pairs[i][0])>0);
        assert(readin(&a,text,SETTING,0)==1&&same(opGet(&a,L"resolution"),pairs[i][1]));
    }
    a=base;
    assert(readin(&a,L" profile = modern\nMoveUp = P, Tab # nota\nMouse_Sensitivity = 0.25\nwheel_invert = yes\n",CONTROL,0)==4);
    IS(&a,"profile","custom");IS(&a,"move_up","P, Tab");IS(&a,"sensitivity","0.25");IS(&a,"wheel_invert","1");
    assert(readin(&a,L"style=new\nsee=50\ntext=xlarge\nconsole=SERIES-X",MENUFILE,0)==4);
    IS(&a,"style","new");IS(&a,"see","50");IS(&a,"text","xlarge");IS(&a,"console","series-x");
}
static void validacao(void){
    static const wchar_t *const bad[]={
        L"",L"[settings]\ngamma=8",L"[larp-settings]\nversion=0\n[settings]\ngamma=8",
        L"[larp-settings]\nversion=2\n[menu]\nstyle=new",L"[larp-settings]\nversion=1\nformat=outro\n[settings]\ngamma=7"};
    a=base;opPreset(&a,2);b=a;
    for(size_t i=0;i<N(bad);i++)for(int k=WHOLE;k<=EXCHANGE;k++){
        assert(readin(&b,bad[i],k,-1)<0);
        equal(&a,&b);
    }
    assert(readin(&b,HDR L"[menu]\nstream_budget=6000\ncard_budget=12288\n[settings]\n"
        L"resolution=1600x900\nframe_generation=10x\nstyle=new\npipeline_cache_dir=D:\\foo\n"
        L"[controls]\nmove_up=F10\nsprint=0x79\nview=C:\\foo\n[unknown]\ngamma=8\n[nexo]\nadaptive=off\n",EXCHANGE,11)==0);
    equal(&a,&b);
    assert(readin(&b,HDR L"[SetTings]\nframe_rate=40\nFRAME_RATE = 30 # o último prevalece\n"
        L"gamma = 0\n[MENU]\nstyle=NeW\n[controls]\nmouse_sensitivity = 0.75\nmove_down=NumPad1",EXCHANGE,0)==5);
    IS(&b,"frame_rate","30");IS(&b,"gamma","0");IS(&b,"style","new");
    IS(&b,"move_down","Num1");IS(&b,"sensitivity","0.75");
    wmemset(work,L'x',OP_LEN);work[OP_LEN]=0;
    assert(!opSet(&b,opIndex(L"move_up"),work));
    assert(swprintf(text,INI_CAP,L"gamma = %ls\n%ls = 1\n",work,work)>0);
    assert(readin(&b,text,SETTING,2)==0);IS(&b,"gamma","0");
    assert(opRead(&b,NULL,WHOLE,NULL)<0);
    assert(!opWrite(&b,WHOLE,NULL,NULL,10)&&!opWrite(&b,WHOLE,NULL,text,0));
    const int kinds[]={SETTING,MENUFILE,CONTROL,WHOLE,EXCHANGE,LIVE};
    for(size_t j=0;j<N(kinds);j++){
        int kind=kinds[j];
        assert(opWrite(&b,kind,&a,text,INI_CAP));
        size_t n=wcslen(text);
        assert(n&&n<INI_CAP-1);
        work[n]=L'X';
        assert(!opWrite(&b,kind,&a,work,n)&&work[n]==L'X');
        work[n+1]=L'X';
        assert(opWrite(&b,kind,&a,work,n+1)&&work[n+1]==L'X'&&!wcscmp(work,text));
    }
}
static void live(void){
    a=base;b=a;
    assert(!opWrite(&a,LIVE,NULL,text,INI_CAP));
    assert(opWrite(&a,LIVE,&a,text,INI_CAP));
    assert(!wcscmp(text,HDR L"[settings]\r\n[menu]\r\n[controls]\r\n[nexo]\r\n"));
    PUT(&b,"frame_rate","40");PUT(&b,"panel","mini");PUT(&b,"move_left","Z");
    PUT(&b,"display_mode","borderless");PUT(&b,"adaptive","020");
    assert(opWrite(&b,LIVE,&a,text,INI_CAP));
    assert(HAS(text,"[settings]\r\nframe_rate = 40\r\n")&&HAS(text,"[menu]\r\ndisplay_mode = borderless\r\n"));
    assert(HAS(text,"profile = custom")&&HAS(text,"move_left = Z")&&!HAS(text,"move_up = "));
    assert(HAS(text,"panel = mini")&&HAS(text,"toggle = 1")&&!HAS(text,"next = ")&&!HAS(text,"gamma = "));
    a=b;PUT(&b,"adaptive","nexo");PUT(&b,"panel","auto");PUT(&b,"perf_overlay","1");
    PUT(&b,"stream_budget","3072");PUT(&b,"card_budget","8192");
    assert(opWrite(&b,LIVE,&a,text,INI_CAP));
    assert(HAS(text,"panel = 1")&&HAS(text,"next = 1")&&!HAS(text,"toggle = "));
    assert(!HAS(text,"stream_budget")&&!HAS(text,"card_budget"));
    a=b;PUT(&b,"frame_rate","default");PUT(&b,"style","new");
    assert(opWrite(&b,LIVE,&a,text,INI_CAP));
    assert(HAS(text,"frame_rate = default")&&HAS(text,"style = new"));
    assert(!HAS(text,"panel = ")&&!HAS(text,"profile = "));
    a=base;PUT(&a,"console","series-x");PUT(&a,"style","new");PUT(&a,"see","30");
    PUT(&a,"panel_scale","90");PUT(&a,"panel_opacity","25");
    assert(opWrite(&base,LIVE,&a,text,INI_CAP));
    assert(HAS(text,"style = classic")&&HAS(text,"see = 20")&&HAS(text,"panel_scale = 100"));
    assert(HAS(text,"panel_opacity = 50")&&!HAS(text,"console = ")&&HAS(text,"next = 1"));
}
static void avisos(void){
    a=base;
    assert(!opAdvice(&a,0,1,1,0));equal(&a,&base);
    PUT(&a,"resolution","3840x2160");PUT(&a,"card_budget","12288");PUT(&a,"stream_budget","5000");
    assert(opAdvice(&a,8192,1,0,0));
    IS(&a,"console","series-s");IS(&a,"resolution","1920x1080");IS(&a,"upscaler_mode","balanced");
    IS(&a,"texture_detail","1 level down");IS(&a,"stream_budget","default");IS(&a,"card_budget","default");
    a=base;assert(opAdvice(&a,6144,0,0,0));IS(&a,"texture_detail","2 levels down");
    a=base;PUT(&a,"global_illumination_quality","ultra");
    assert(opAdvice(&a,16384,1,1,1));IS(&a,"frame_generation","2x");IS(&a,"global_illumination_quality","high");
    IS(&a,"resolution","2560x1440");IS(&a,"upscaler_mode","quality");
    assert(opLaunch(work,INI_CAP,L"C:\\NEXO motor\\larp.exe",L"D:\\Jogo 1\\game_scarlett_master.exe"));
    assert(HAS(work,"\"C:\\NEXO motor\\larp.exe\" run \"D:\\Jogo 1\\game_scarlett_master.exe\""));
    assert(!HAS(work,"--console")&&!HAS(work,"--stream-budget"));
    assert(!opLaunch(work,INI_CAP,L"C:\\tmp\\larp.exe",L"D:\\teste.exe"));
}
int main(void){
    opDefault(&base);
    catalogo();perfis();expor();legado();validacao();live();avisos();
    printf("Painel OK. %d itens, %u escolhas fixas, %u leituras em memória.\n",optionCount,escolhas,leituras);
    return 0;
}
