// Desenho independente da plataforma e regiões de entrada do NEXO.
#include "nexo.h"
#include <stdio.h>
#define BG 0x0a101d
#define HD 0x0d1525
#define TEXT 0xf3f7ff
#define SUB 0xa7b8ce
#define DIM 0x98abc5
#define LINE 0x253248
#define ACC 0x5ce5eb
#define ACTIVE 0x153740
#define HOT 0x1a2b43
#define PANEL 0x111d30
#define WARN 0xffc477
#define ON 0x54e3af
#define INK 0x071725
static const wchar_t *const names[]={L"Base 020",L"Nitidez",L"Fluidez 2×",L"Personalizado"};
static const wchar_t *const expl[]={L"Ajustes da instalação atual",L"Saída em Full HD",L"Geração DLSS experimental"};
static int hot(App *a,int id){return a->hover==id||a->focus==id;}
static void area(App *a,int id,int x,int y,int w,int h){
    if(a->count<(int)LEN(a->hit))a->hit[a->count++]=(Hit){id,x,y,w,h};
    if(a->focus==id)box(x+5,y+h-3,w-10,2,1,0x89acff);
}
int hitAt(const App *a,int x,int y){
    for(int i=0;i<a->count;i++){
        const Hit *q=&a->hit[i];
        if(x>=q->x&&y>=q->y&&x<q->x+q->w&&y<q->y+q->h)return q->id;
    }
    return 0;
}
static void arrow(int x,int y,unsigned c){
    stroke(x,y-4,x+4,y,2,c);stroke(x+4,y,x,y+4,2,c);
}
static void dot(int x,int y,int r,unsigned c){box(x-r,y-r,r*2,r*2,r,c);}
static void button(App *a,int id,int x,int y,int w,int h,const wchar_t *v,int main){
    if(id<=PICK_ENGINE)id+=100; // Atalhos têm foco próprio, mesmo quando repetem uma ação.
    int hi=hot(a,id);
    unsigned c=main?INK:TEXT;
    box(x,y,w,h,8,main?(a->down==id?0x27b9c7:hi?0x93f6f9:ACC):hi?0x2b405f:0x1a2940);
    int play=main&&id==START&&a->extra;
    if(play){
        int xx=x+w/2-45;
        for(int i=0;i<=10;i++)box(xx+i,y+h/2-7+7*i/10,1,15-14*i/10,0,c);
    }
    txt(x+(play?12:0),y,w,h,16,650,1,c,v);
    area(a,id,x,y,w,h);
}
static void header(App *a){
    box(0,0,WW,72,0,HD);
    // Monograma N em três traços.
    stroke(36,49,45,22,6,ACC);stroke(45,22,57,49,6,0x689fff);stroke(57,49,66,22,6,ACC);
    txt(80,0,140,71,25,750,0,TEXT,L"N E X O");
    const wchar_t *tabs[]={L"Início",L"Ajustes",L"Sessão"};
    for(int i=0;i<3;i++){
        int x=311+i*120,id=i+1,sel=a->tab==id;
        txt(x,0,114,72,16,600,1,sel?ACC:hot(a,id)?TEXT:SUB,tabs[i]);
        if(sel)box(x+24,69,66,3,1,ACC);
        area(a,id,x,4,114,68);
    }
    int ready=a->installed&&a->gameOK;
    dot(780,36,4,ready&&a->extra?ON:WARN);
    txt(794,0,122,72,14,550,0,ready?TEXT:WARN,a->running?L"Em partida":ready?(a->extra?L"Tudo pronto":L"Preparar"):L"Configurar");
    dot(934,36,16,hot(a,HELP)?0x304561:0x1e2d44);
    txt(918,19,32,33,17,700,1,TEXT,L"?");area(a,HELP,914,15,40,42);
    box(0,71,WW,1,0,LINE);
}
static void linkFile(App *a,int id,int x,int ok,const wchar_t *s){
    if(hot(a,id))box(x-10,590,190,40,7,HOT);
    dot(x+4,610,4,ok?ON:WARN);
    txt(x+18,590,145,40,14,550,0,hot(a,id)?TEXT:SUB,s);arrow(x+159,610,DIM);
    area(a,id,x-10,590,190,40);
}
static void homePage(App *a){
    wchar_t b[180];
    hero();
    int ready=a->installed&&a->gameOK;
    int id=a->running?TAB_STATS:!a->installed?PICK_ENGINE:!a->gameOK?PICK_GAME:START;
    int p=a->applied;
    txt(42,104,410,23,13,700,0,ACC,same(opGet(&a->panel,L"console"),L"series-s")?L"XBOX SERIES S     /     DIRECTX 12":L"XBOX SERIES X     /     DIRECTX 12");
    txt(39,135,535,68,47,700,0,TEXT,a->running?L"Partida em curso":!a->installed?L"Localize o motor":!a->gameOK?L"Localize o jogo":a->extra?L"Pronto para jogar":L"Prepare o motor");
    if(ready){
        wchar_t res[OP_LEN],fps[OP_LEN];opLabel(&a->panel,opIndex(L"resolution"),res);opLabel(&a->panel,opIndex(L"frame_rate"),fps);
        swprintf(b,LEN(b),L"%ls   /   %ls   /   %ls",names[p<0?3:p],res,fps);
    }
    else wcscpy(b,!a->installed?L"Selecione o larp.exe da PLAY 020 instalada.":L"Selecione o arquivo game_scarlett_master.exe.");
    txt(43,209,505,30,17,450,0,0xc6d6eb,b);
    button(a,id,43,268,199,52,a->running?L"Ver sessão":!a->installed?L"Localizar motor":!a->gameOK?L"Localizar jogo":a->extra?L"Jogar":L"Preparar e jogar",1);
    if(!a->running)button(a,TAB_GRAPH,255,268,175,52,L"Todos os ajustes",0);
    if(!a->running)button(a,MEMORY_PICK,443,268,156,52,L"Memória A/B",0);
    box(0,362,WW,1,0,LINE);
    txt(42,381,345,36,21,650,0,TEXT,L"Perfis de vídeo");
    txt(438,381,507,36,14,450,2,SUB,a->running?L"Use Ajustes para editar durante a partida":p<0?L"Configuração personalizada":L"Escolha um perfil antes de jogar");
    for(int j=0;j<3;j++){
        int x=42+306*j,y=433,k=PROFILE+j,sel=j==p,hi=hot(a,k);
        unsigned fill=sel?0x102934:hi?HOT:PANEL;
        box(x,y,291,117,10,sel?ACC:hi?0x557189:LINE);box(x+1,y+1,289,115,9,fill);
        txt(x+19,y+11,226,30,19,650,0,sel?ACC:TEXT,names[j]);
        dot(x+263,y+26,9,sel?ACC:0x51667f);dot(x+263,y+26,7,fill);if(sel)dot(x+263,y+26,4,ACC);
        txt(x+19,y+42,260,25,14,450,0,SUB,expl[j]);
        txt(x+19,y+76,264,26,14,600,0,TEXT,j==0?L"720p   /   Sem geração":j==1?L"1080p   /   Sem geração":L"720p   /   DLSS 2×");
        if(!a->running)area(a,k,x,y,291,117);
    }
    box(42,572,904,1,0,LINE);
    if(!a->running){
        linkFile(a,PICK_ENGINE,42,a->installed,a->installed?(a->portable?L"Motor portátil":L"Motor PLAY 020"):L"Escolher motor");
        linkFile(a,PICK_GAME,260,a->gameOK,a->gameOK?L"Jogo localizado":L"Escolher jogo");
    }else txt(42,582,510,54,15,500,0,SUB,L"Saia pelo jogo para voltar ao menu.");
    if(a->note[0])txt(447,584,503,48,13,550,2,WARN,a->note);
    else {
        const wchar_t *card=opGet(&a->panel,L"card_budget"),*stream=opGet(&a->panel,L"stream_budget");
        swprintf(b,LEN(b),L"NEXO 1.5   /   VRAM %ls   /   Streaming %ls",same(card,L"default")?L"automática":card,same(stream,L"default")?L"padrão":stream);
        txt(447,584,502,48,14,500,2,DIM,b);
    }
}
static int itemIndex(int id){
    if(id<CHOOSE||id>=RESETONE+OP_MAX)return -1;
    return (id-CHOOSE)%300;
}
static unsigned mixRow(unsigned fg,unsigned bg,unsigned alpha){
    unsigned c=0;
    for(unsigned k=0;k<24;k+=8)c|=((((fg>>k)&255)*(100-alpha)+((bg>>k)&255)*alpha)/100)<<k;
    return c;
}
static void graphPage(App *a){
    int modern=same(opGet(&a->panel,L"style"),L"new");
    int textStep=opPick(&a->panel,opIndex(L"text"));
    int pts=textStep>1?14+textStep:15;
    int see=opPick(&a->panel,opIndex(L"see"));
    unsigned alpha=see<=0?20:(unsigned)(see-1)*10;
    unsigned base=modern?0x362449:0x111e34;
    unsigned rowColor=mixRow(base,BG,alpha);
    unsigned focusColor=modern?0xe8b9ff:ACC;
    int cat=a->category,ids[PG_SIZE];
    int total=opPage(cat,a->page,ids),pages=(total+PG_SIZE-1)/PG_SIZE;
    wchar_t t[210]={0};
    txt(32,87,199,40,25,700,0,TEXT,L"Ajustes");
    txt(260,89,250,36,22,700,0,TEXT,categories[cat]);
    swprintf(t,LEN(t),L"%d itens   /   %d de %d",total,a->page+1,pages);
    txt(508,88,200,38,14,500,2,SUB,t);
    if(a->page>0)button(a,PREVIOUS,724,90,40,34,L"‹",0);
    if(a->page+1<pages)button(a,NEXT,770,90,40,34,L"›",0);
    if(cat!=CAT_MAX-1)button(a,RESETCAT,819,90,136,34,L"Restaurar aba",0);
    box(235,91,1,465,0,LINE);
    for(int j=0;j<CAT_MAX;j++){
        int id=CAT+j,y=135+j*32;
        if(j==cat||hot(a,id))box(21,y,202,31,5,j==cat?ACTIVE:HOT);
        txt(34,y,180,31,15,j==cat?650:500,0,j==cat?ACC:hot(a,id)?TEXT:SUB,categories[j]);
        if(j>=8&&j<12)dot(203,y+15,3,WARN);
        area(a,id,21,y,202,31);
    }
    for(int j=0;j<PG_SIZE&&ids[j]>=0;j++){
        int k=ids[j],y=138+54*j,act=CHOOSE+k;
        const Option *o=options+k;
        int hi=hot(a,act)||hot(a,MINUS+k)||hot(a,PLUS+k)||hot(a,RESETONE+k);
        int sel=a->binding==k+1,tool=o->file==TOOL,bind=o->file==BINDING;
        box(255,y,700,50,modern?12:7,hi||sel?HOT:rowColor);
        txt(268,y,322,50,pts,550,0,hi?focusColor:TEXT,o->label);
        opLabel(&a->panel,k,t);
        if(tool&&!a->running&&same(o->key,L"restart"))wcscpy(t,L"Somente em partida");
        if(tool&&a->queued&&same(o->key,L"restart"))wcscpy(t,L"Cancelar reinício");
        if(sel)wcscpy(t,L"Pressione uma tecla");
        int x=bind||tool?597:634,w=tool?343:bind?301:227;
        box(x,y+7,w,36,modern?12:6,sel?focusColor:hot(a,act)?0x295065:modern?0x482e5b:0x1b3146);
        txt(x+2,y+7,w-4,36,pts,600,1,sel?INK:focusColor,t);area(a,act,x,y+7,w,36);
        if(!bind&&!tool){
            txt(595,y+3,37,44,23,600,1,hot(a,MINUS+k)?ACC:TEXT,L"‹");
            txt(862,y+3,37,44,23,600,1,hot(a,PLUS+k)?ACC:TEXT,L"›");
            area(a,MINUS+k,595,y+3,37,44);area(a,PLUS+k,862,y+3,37,44);
        }
        if(!tool){
            txt(903,y+3,44,44,20,500,1,hot(a,RESETONE+k)?ACC:DIM,L"↺");
            area(a,RESETONE+k,903,y+3,44,44);
        }
    }
    int k=itemIndex(a->hover);if(k<0)k=itemIndex(a->focus);
    const wchar_t *line=a->binding?L"Esc cancela. Delete remove a tecla. Clique para atribuir um botão do mouse.":
        k>=0&&k<optionCount?options[k].tip:
        cat>=8&&cat<12?L"Opções experimentais do motor. Altere uma de cada vez.":
        cat==5?L"Clique em uma tecla para trocar a atribuição. Use a roda para mudar de página.":
        L"Escolha um valor na lista. Use as setas para alternar e ↺ para restaurar.";
    txt(260,519,693,39,14,500,0,cat>=8&&cat<12?WARN:SUB,line);
    box(32,569,922,1,0,LINE);
    txt(33,583,681,25,15,600,0,a->note[0]?WARN:TEXT,a->note[0]?a->note:
        a->portable?L"Runtime portátil. Ajustes suportados são enviados na abertura.":a->running?L"Aplique as mudanças com a partida em andamento.":a->extra?L"Motor NEXO localizado. Ajustes salvos neste PC.":L"Na primeira partida, prepare a cópia do motor sem F10.");
    txt(33,610,694,23,13,500,0,DIM,a->running?L"Alguns ajustes entram em vigor quando você reinicia o jogo.":L"A marca laranja indica opções experimentais. Ferramentas inclui importar e exportar.");
    int ready=a->gameOK&&a->installed;
    button(a,a->running?(a->portable?TAB_STATS:APPLY):ready?START:TAB_HOME,736,581,219,50,a->running?(a->portable?L"Ver sessão":a->waiting?L"Aguardando…":L"Aplicar na partida"):ready?(a->extra?L"Jogar":L"Preparar e jogar"):L"Configurar",1);
}
static void metric(int x,int y,const wchar_t *name,const wchar_t *value,int first){
    if(!first)box(x-17,y+3,1,66,0,LINE);
    txt(x,y,207,25,14,500,0,SUB,name);
    txt(x,y+26,207,46,28,650,0,first?ACC:TEXT,value);
}
static void number(wchar_t *b,const wchar_t *fmt,double n,int valid){
    if(!valid)wcscpy(b,L"—");
    else {swprintf(b,64,fmt,n);wchar_t *p=wcschr(b,L'.');if(p)*p=L',';}
}
static void statsPage(App *a){
    Fluxo *f=&a->flow;
    wchar_t b[200];
    int m=f->amostras!=0;
    txt(41,90,405,48,29,700,0,TEXT,a->running?L"Partida em curso":a->history?L"Registro importado":a->session?L"Resumo da partida":L"Sessão");
    if(a->running)swprintf(b,LEN(b),L"%02u:%02u:%02u   /   %u janelas   /   %ls",a->seconds/3600,(a->seconds/60)%60,a->seconds%60,f->amostras,a->portable?L"Runtime portátil":a->issued?L"F10 desligado no motor":L"Aguardando confirmação do motor");
    else if(a->history)swprintf(b,LEN(b),L"%u janelas   /   %ls",f->amostras,a->last);
    else if(a->session)swprintf(b,LEN(b),L"Saída %u   /   %u min %02u s   /   %u janelas",a->code,a->seconds/60,a->seconds%60,f->amostras);
    else wcscpy(b,L"Jogue ou abra um arquivo .err.log para ver as medições.");
    txt(43,139,562,26,15,450,0,a->code?WARN:SUB,b);
    if(!a->running)button(a,DIAGNOSE,453,103,151,42,L"Diagnóstico",0);
    if(!a->running)button(a,LOADLOG,615,103,150,42,L"Abrir registro",0);
    button(a,LOGS,776,103,169,42,L"Pasta de sessões",0);
    box(42,190,904,1,0,LINE);
    number(b,L"%.1f",a->running?f->fps:f->mediaFps,m);
    metric(44,211,a->running?L"FPS do motor":L"FPS médio estimado",b,1);
    number(b,L"%.1f ms",f->picoMs,f->picoMs>0);
    metric(276,211,L"Pico em jogo",b,0);
    number(b,L"%.0f MB",f->picoVram,f->picoVram>0);metric(510,211,L"Pico de VRAM",b,0);
    number(b,L"%.0f%%",f->distancia,f->distancia>0);metric(745,211,L"Distância mais recente",b,0);
    box(42,305,904,165,9,PANEL);
    txt(61,315,470,24,14,650,0,TEXT,L"FPS registrados pelo motor");
    if(f->picoGeral>0)swprintf(b,LEN(b),L"Pico geral com transições    %.1f ms",f->picoGeral);
    else wcscpy(b,L"Até 60 medições recentes");
    txt(572,315,350,24,13,500,2,SUB,b);
    int n=a->seq<60?(int)a->seq:60;
    double top=60;
    for(int j=0;j<n;j++)if(a->series[(a->seq-n+j)%60]>top)top=a->series[(a->seq-n+j)%60];
    for(int h=0;h<=2;h++){
        int y=357+h*45;
        box(112,y,809,1,0,LINE);
        swprintf(b,LEN(b),L"%.0f",top*(2-h)*0.5);
        txt(50,y-11,47,22,12,500,2,DIM,b);
    }
    if(!m)txt(124,367,758,57,15,500,1,SUB,a->running?L"Aguardando os primeiros quadros da partida…":L"Nenhuma janela de jogo disponível.");
    int px=0,py=0;
    for(int i=0;i<n;i++){
        double v=a->series[(a->seq-n+i)%60];
        int x=113+i*806/(n>1?n-1:1),y=447-(int)(90*v/top);
        if(i)stroke(px,py,x,y,2,ACC);
        if(i==n-1)dot(x,y,4,ACC);
        px=x;py=y;
    }
    if(m){
        wchar_t wait[64],gpu[64];
        number(wait,L"%.1f ms",f->esperaMs,f->esperaMs>0);number(gpu,L"%.0f%%",f->gpu,f->temGpu);
        swprintf(b,LEN(b),L"GPU recente   %ls       /       Maior espera de pipeline   %ls       /       Janelas com pausa de 100 ms ou mais   %u",gpu,wait,f->pausas);
    }else wcscpy(b,L"A leitura acompanha os registros do motor sem desenhar sobre o jogo.");
    txt(43,482,902,38,14,450,0,SUB,b);
    box(42,534,904,1,0,LINE);
    const wchar_t *lead=a->note[0]?a->note:a->logerror?L"Leitura incompleta. Confira o registro no disco.":a->code?L"Saída com erro. Confira o .err.log na pasta de sessões.":a->running&&!a->portable&&!a->issued?L"Verificando a inicialização do motor sem F10…":!a->session?L"Os registros originais permanecem no computador.":fluxo_dica(f);
    txt(43,552,708,32,15,600,0,(a->code||a->logerror||a->note[0])?WARN:TEXT,lead);
    txt(43,588,680,27,13,500,0,DIM,L"Amostras com pelo menos 1.000 chamadas de desenho por quadro.");
    button(a,TAB_HOME,782,560,163,45,L"Voltar ao início",0);
}
void draw(App *a){
    a->count=0;box(0,0,WW,HH,0,BG);header(a);
    if(a->tab==TAB_GRAPH)graphPage(a);
    else if(a->tab==TAB_STATS)statsPage(a);
    else homePage(a);
}
