/* Linux ou Windows: cc -std=c11 tests/test_model.c src/model.c src/ui.c src/fluxo.c
 * Testa a lógica de desenho sem chamar o sistema de janelas nem executar o jogo. */
#include "../src/nexo.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define MOTOR L"C:\\Meus Jogos (x64)\\Ação & teste\\larp.exe"
#define JOGO L"d:\\Pasta %01 com espaços\\GAME_SCARLETT_MASTER.exe"
#define INICIO L"\"" MOTOR L"\" run \"" JOGO L"\" --execute --console series-s --stream-budget "
#define FIM L" -- -skipToIIS"
static const wchar_t *const linhas[]={INICIO L"2688" FIM, INICIO L"3072" FIM};

static void caminhos(void){
    wchar_t cmd[2*PATHN+256];
    const Config *c=presets;
    assert(opLaunch(cmd,LEN(cmd),MOTOR,JOGO));
    assert(!wcscmp(cmd,L"\"" MOTOR L"\" run \"" JOGO L"\" --execute -- -skipToIIS"));
    assert(isGame(JOGO) && isGame(L"Z:\\game_scarlett_master.exe"));
    const wchar_t *invalidos[]={
        NULL,L"",L"Z",L"C:",L"C:\\",L"D:\\Pasta com espaço\\",
        L"\\\\servidor\\jogos\\game_scarlett_master.exe",
        L"game_scarlett_master.exe",L"X:game_scarlett_master.exe",
        L"1:\\game_scarlett_master.exe",L"C:/game_scarlett_master.exe",
        L"X:\\a\t\\game_scarlett_master.exe",L"X:\\z\" x\\game_scarlett_master.exe",
        L"X:\\a|b\\game_scarlett_master.exe",L"X:\\b:c\\game_scarlett_master.exe"
    };
    for(size_t i=0;i<LEN(invalidos);i++){
        assert(!isGame(invalidos[i]));
        assert(!opLaunch(cmd,LEN(cmd),MOTOR,invalidos[i]));
        assert(!command(cmd,LEN(cmd),MOTOR,invalidos[i],c));
        assert(!command(cmd,LEN(cmd),invalidos[i],JOGO,c));
    }
    assert(!isGame(MOTOR) && !isGame(JOGO L".bak") && !isGame(JOGO L" "));
    assert(!isGame(L"D:\\subgame_scarlett_master.exe"));
    wchar_t longo[PATHN+1];
    wcscpy(longo,L"C:\\");
    wmemset(longo+3,L'a',PATHN-3);
    const wchar_t *fim=L"\\game_scarlett_master.exe";
    wcscpy(longo+PATHN-wcslen(fim),fim);
    assert(!isGame(longo) && !command(cmd,LEN(cmd),longo,JOGO,c));
    wmemmove(longo+3,longo+4,PATHN-3);
    assert(isGame(longo));
    size_t n=wcslen(linhas[0]);
    assert(!command(cmd,0,MOTOR,JOGO,c));
    cmd[n]=L'#';
    assert(!command(cmd,n,MOTOR,JOGO,c) && cmd[n]==L'#');
    assert(command(cmd,n+1,MOTOR,JOGO,c) && !wcscmp(cmd,linhas[0]));
    for(int row=0;row<ROWS;row++){
        Config bad=*c;
        int *field[]={&bad.res,&bad.fps,&bad.fg,&bad.stream,&bad.lod};
        *field[row]=-1;
        assert(!command(cmd,LEN(cmd),MOTOR,JOGO,&bad));
        *field[row]=limits[row];
        assert(!command(cmd,LEN(cmd),MOTOR,JOGO,&bad));
    }
}

#define COMMIT "68ab8ca4225e43c7211ad1c96bd2a43694b760ef"
#define PLAY "VICTORY_PLAY020_RC4_V1"
#define EXTRA "NEXO_MENU_V2_2026"
#define HASH "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
#define MAIUSCULAS "0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF"
#define DOC(m,c,h) "{\n  \"marker\" : \"" m "\",\"sha256\":\"" h "\",\r\n\"commit\"\t:\t\"" c "\"}"
static void manifestos(void){
    const char play[]=DOC(PLAY,COMMIT,HASH), extra[]=DOC(EXTRA,COMMIT,MAIUSCULAS);
    assert(manifestMatches(play,MAIUSCULAS,0) && manifestMatches(extra,HASH,1));
    assert(!manifestMatches(play,HASH,1) && !manifestMatches(extra,HASH,0));
    assert(!manifestMatches(NULL,HASH,0) && !manifestMatches(play,NULL,0));
    assert(!manifestMatches(play,&HASH[1],0) && !manifestMatches(play,HASH "a",0));
    assert(!manifestMatches(play,"f123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef",0));
    char invalido[]=HASH;
    invalido[20]='g';
    assert(!manifestMatches(play,invalido,0));
    const char *recusados[]={
        "", "{}", DOC(PLAY "Z",COMMIT,HASH), DOC(PLAY,COMMIT "1",HASH),
        DOC(PLAY,COMMIT,HASH "f"), DOC(PLAY,"",HASH), DOC(PLAY,COMMIT,""),
        DOC(PLAY,COMMIT,HASH) "\"marker\":\"outro\"",
        "\"sha256\":\"outra\"" DOC(PLAY,COMMIT,HASH),
        DOC(PLAY,COMMIT,HASH) "\"commit\":\"outro\"",
        "{\"commit\":\"" COMMIT "\",\"marker\":\"" PLAY "\",\"sha256\":\"" HASH
    };
    for(size_t i=0;i<LEN(recusados);i++)assert(!manifestMatches(recusados[i],HASH,0));
}

/* As primitivas conferem coordenadas e o intervalo de índices de fontes. */
static unsigned arte,telas,regioes;
static void retangulo(int x,int y,int w,int h){
    assert(x>=0 && y>=0 && w>0 && h>0 && x+w<=WW && y+h<=HH);
}
void hero(void){arte++;}
void box(int x,int y,int w,int h,int r,unsigned c){
    retangulo(x,y,w,h);
    assert(r>=0 && c<=0xffffff);
}
void stroke(int x,int y,int x2,int y2,int peso,unsigned c){
    retangulo(x,y,1,1);
    retangulo(x2,y2,1,1);
    assert(peso>0 && c<=0xffffff);
}
void txt(int x,int y,int w,int h,int tamanho,int peso,int alin,unsigned cor,const wchar_t *s){
    retangulo(x,y,w,h);
    assert(s && *s && tamanho>0 && tamanho<64 && peso>0);
    assert(alin>=0 && alin<=2 && cor<=0xffffff);
}
static int acao(int id){return id>=100&&id<200?id-100:id;}
static void conferir(App *a){
    arte=0;
    draw(a);
    assert(arte==(unsigned)(a->tab==TAB_HOME));
    assert(a->count>=4 && (size_t)a->count<LEN(a->hit));
    assert(!hitAt(a,-1,-1) && !hitAt(a,WW,HH) && !hitAt(a,0,0));
    assert(hitAt(a,368,36)==TAB_HOME && hitAt(a,488,36)==TAB_GRAPH);
    assert(hitAt(a,608,36)==TAB_STATS && hitAt(a,934,36)==HELP);
    int pronto=a->installed && a->gameOK;
    int esperadas=4;
    if(a->tab==TAB_HOME){
        int jogar=a->running?TAB_STATS:!a->installed?PICK_ENGINE:!a->gameOK?PICK_GAME:START;
        assert(acao(hitAt(a,140,294))==jogar);
        assert(acao(hitAt(a,342,294))==(a->running?0:TAB_GRAPH));
        for(int i=0;i<3;i++)assert(hitAt(a,180+306*i,490)==(a->running?0:PROFILE+i));
        assert(hitAt(a,120,610)==(a->running?0:PICK_ENGINE));
        assert(hitAt(a,340,610)==(a->running?0:PICK_GAME));
        assert(hitAt(a,510,290)==(a->running?0:MEMORY_PICK));
        esperadas+=a->running?1:8;
    }else if(a->tab==TAB_GRAPH){
        int items[PG_SIZE];
        int total=opPage(a->category,a->page,items);
        for(int j=0;j<CAT_MAX;j++)assert(hitAt(a,100,150+j*32)==CAT+j);
        assert(acao(hitAt(a,855,596))==(a->running?APPLY:pronto?START:TAB_HOME));
        assert((hitAt(a,744,108)==PREVIOUS)==(a->page>0));
        assert((hitAt(a,790,108)==NEXT)==(total>(a->page+1)*PG_SIZE));
        esperadas+=CAT_MAX+1+(a->page>0)+(total>(a->page+1)*PG_SIZE)+(a->category!=CAT_MAX-1);
        for(int r=0;r<PG_SIZE&&items[r]>=0;r++){
            int i=items[r];
            assert(hitAt(a,754,160+54*r)==CHOOSE+i);
            esperadas+=options[i].file==BINDING?2:options[i].file==TOOL?1:4;
        }
    }else{
        assert(acao(hitAt(a,690,120))==(a->running?0:LOADLOG));
        assert(acao(hitAt(a,860,120))==LOGS);
        assert(acao(hitAt(a,863,580))==TAB_HOME);
        assert(hitAt(a,510,120)==(a->running?0:DIAGNOSE));
        esperadas+=a->running?2:4;
    }
    assert(a->count==esperadas);
    telas++;
    for(int i=0;i<a->count;i++){
        Hit q=a->hit[i];
        retangulo(q.x,q.y,q.w,q.h);
        assert(q.id>0);
        for(int j=0;j<i;j++){
            Hit p=a->hit[j];
            assert(q.id!=p.id);
            assert(q.x>=p.x+p.w || p.x>=q.x+q.w || q.y>=p.y+p.h || p.y>=q.y+q.h);
        }
        assert(hitAt(a,q.x,q.y)==q.id && hitAt(a,q.x+q.w-1,q.y+q.h-1)==q.id);
        assert(hitAt(a,q.x+q.w,q.y)!=q.id && hitAt(a,q.x,q.y+q.h)!=q.id);
        assert(hitAt(a,q.x+q.w/2,q.y+q.h/2)==q.id);
        regioes++;
    }
}
static void interface(Config c){
    /* Motor ausente, jogo ausente, disponíveis, partida e histórico. */
    for(int estado=0;estado<10;estado++){
        App a={0};
        a.c=c;opDefault(&a.panel);opPreset(&a.panel,0);a.category=estado%CAT_MAX;
        a.installed=estado!=0 && estado!=2;
        a.gameOK=estado>=2;
        a.extra=c.lod==2 || estado==5;
        a.running=estado==4 || estado==5;
        a.issued=a.extra;
        a.session=estado>=4;
        a.history=estado==7;
        a.logerror=estado==8;
        a.code=estado==9?1:0;
        a.seconds=3671;
        if(a.history)wcscpy(a.last,L"teste.err.log");
        if(estado==1)wcscpy(a.note,L"Verifique o jogo.");
        if(estado>=5){
            a.seq=a.flow.amostras=estado==5?1:estado==6?60:123;
            a.flow.fps=50;
            a.flow.mediaFps=48;
            a.flow.picoMs=115;
            a.flow.distancia=75;
            a.flow.temGpu=1;
            a.flow.gpu=90;
            for(size_t i=0;i<LEN(a.series);i++)a.series[i]=20+i;
        }
        for(int tab=TAB_HOME;tab<=TAB_STATS;tab++){
            a.tab=tab;
            a.focus=a.hover=a.down=0;
            conferir(&a);
            int count=a.count;
            for(int i=0;i<count;i++){
                int id=a.hit[i].id;
                a.focus=a.hover=a.down=id;
                draw(&a);
                assert(a.count==count && a.hit[i].id==id);
            }
        }
    }
}
int main(void){
    App menu={.tab=TAB_GRAPH,.gameOK=1,.installed=1,.extra=1};
    opDefault(&menu.panel);
    int seen=0;
    for(int c=0;c<CAT_MAX;c++){
        menu.category=c;int rows[PG_SIZE],n=opPage(c,0,rows);
        assert(n>0);seen+=n;
        for(int pg=0;pg*PG_SIZE<n;pg++){
            menu.page=pg;menu.running=0;conferir(&menu);
            menu.running=1;conferir(&menu);
        }
    }
    assert(seen==optionCount);
    caminhos();
    manifestos();
    assert(!wcscmp(choices[RES][0],L"1280x720") && !wcscmp(choices[RES][1],L"1664x936"));
    assert(!wcscmp(choices[RES][2],L"1920x1080"));
    assert(!*fgMode(0) && !wcscmp(fgMode(1),L"dlss") && !wcscmp(fgMode(2),L"fsr"));
    assert(!*fgMode(-1) && !*fgMode(3));
    Config c=presets[0];
    assert(getoptN(&c,-1)==-1 && getoptN(&c,ROWS)==-1);
    assert(!setoptN(&c,-1,0) && !setoptN(&c,ROWS,0));
    int total=1,perfis=0;
    for(int r=0;r<ROWS;r++){
        assert(!setoptN(&c,r,-1) && !setoptN(&c,r,limits[r]));
        assert(profile(&c)==0);
        total*=limits[r];
    }
    assert(total==108);
    for(int k=0;k<total;k++){
        int index=k;
        for(int r=0;r<ROWS;r++){
            int v=index%limits[r];
            index/=limits[r];
            assert(setoptN(&c,r,v) && getoptN(&c,r)==v && choices[r][v] && *choices[r][v]);
        }
        int p=-1;
        if(c.fps==1 && !c.stream && !c.lod){
            if(!c.res && !c.fg)p=0;
            if(c.res==2 && !c.fg)p=1;
            if(!c.res && c.fg==1)p=2;
        }
        assert(profile(&c)==p);
        perfis+=p>=0;
        wchar_t cmd[2*PATHN+256];
        assert(command(cmd,LEN(cmd),MOTOR,JOGO,&c) && !wcscmp(cmd,linhas[c.stream]));
        interface(c);
    }
    assert(perfis==3);
    printf("OK: %d combinações, %u estados de tela, %u regiões de clique.\n",total,telas,regioes);
    return 0;
}
