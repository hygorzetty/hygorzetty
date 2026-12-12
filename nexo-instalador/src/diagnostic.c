// SPDX-License-Identifier: GPL-3.0-or-later
/* NEXO 1.2. Só métricas numéricas ou textos fixos saem deste leitor.
 * Nenhum trecho livre de linha (caminho, usuário, dispositivo) é copiado. */
#include "diagnostic.h"
#include <limits.h>
#include <stdarg.h>
#include <string.h>

#ifndef NEXO_DIAG_MAX_BYTES
#define NEXO_DIAG_MAX_BYTES (64u * 1024u * 1024u)
#endif

typedef struct {
    unsigned line, n, draws, gpu, pcts, clock, time;
    double fps, ms, prep, p95, p99, peak;
} Window;
typedef struct {
    Window next, worst, longest;
    unsigned lines, incomplete, skipped, windows, game, pauses, slow, needVRAM;
    unsigned card, stream, memSamples, memPeak, budgetAtPeak, above;
    unsigned aboveWindows, maxWindowsExcess;
    unsigned external, pad, controls, end, pipelines, gotPipelines;
    unsigned rw, rh, ow, oh, fg;
    unsigned nReports, lastSeconds, overflow, shorter;
    unsigned long long refusals, lastRefusals;
    double frames, sumMS, sumPrep, peakAll, peakGame;
} Diagnosis;
typedef struct { wchar_t *p; size_t left; } Output;

static void put(Output *o, const wchar_t *fmt, ...){
    if (!o->left) return;
    va_list ap;
    va_start(ap,fmt);
    int n=vswprintf(o->p,o->left,fmt,ap);
    va_end(ap);
    if(n<0 || (size_t)n>=o->left){o->left=0; return;}
    o->p+=n; o->left-=(size_t)n;
}
static const char *after(const char *line, const char *key){
    const char *p=line ? strstr(line,key) : NULL;
    return p ? p+strlen(key) : NULL;
}
static int digit(char c){return c>='0' && c<='9';}
static const char *count(const char *p,const char *suffix,unsigned *v){
    if(!p||!digit(*p)) return NULL;
    unsigned num=0;
    while(digit(*p)){
        unsigned d=(unsigned)(*p++-'0');
        if(num>(UINT_MAX-d)/10u) return NULL;
        num=10u*num+d;
    }
    size_t len=strlen(suffix);
    if(strncmp(p,suffix,len)) return NULL;
    *v=num;
    return p+len;
}
/* O arquivo usa ponto mesmo em máquinas configuradas para vírgula decimal. */
static const char *number(const char *p,const char *suffix,double *v){
    unsigned n;
    p=count(p,"",&n);
    if(!p||n>3600000u) return NULL;
    double x=(double)n;
    if(*p=='.'){
        if(!digit(*++p)) return NULL;
        double factor=1;
        while(digit(*p)){
            if(factor>=1e9) return NULL;
            factor*=10;
            x+=(*p++-'0')/factor;
        }
    }
    size_t len=strlen(suffix);
    if(strncmp(p,suffix,len)) return NULL;
    *v=x;
    return p+len;
}
static int readClock(const char *s,unsigned *secs){
    if(strlen(s)<20 || s[10]!='T' || !digit(s[11]) || !digit(s[12]) ||
       s[13]!=':'|| !digit(s[14]) || !digit(s[15]) || s[16]!=':' ||
       !digit(s[17]) || !digit(s[18])) return 0;
    const char *p=s+19;
    if(*p=='.') for(++p;digit(*p);++p){}
    if(*p!='Z') return 0;
    unsigned h=10*(s[11]-'0')+s[12]-'0',m=10*(s[14]-'0')+s[15]-'0',sec=10*(s[17]-'0')+s[18]-'0';
    if(h>=24||m>=60||sec>=60) return 0;
    *secs=((h+21)%24)*3600+60*m+sec;
    return 1;
}
static void beginWindow(Diagnosis *d, const char *line,const char *p){
    Window w={0};
    if(!count(p," frames:",&w.n)||!w.n||w.n>10000000||
       !number(after(p,", longest "),";",&w.peak)){d->incomplete++; return;}
    w.line=d->lines;
    w.clock=readClock(line,&w.time);
    w.pcts=number(after(p,", 95th percentile "),",",&w.p95) &&
           number(after(p,", 99th "),",",&w.p99) && w.p95<=w.p99 && w.p99<=w.peak;
    d->next=w;
    if(!d->windows||w.peak>d->peakAll) d->peakAll=w.peak;
    ++d->windows;
}
static void finishWindow(Diagnosis *d,Window w,const char *p){
    while(p&&*p==' ') ++p;
    const char *ms=number(p," fps, ",&w.fps);
    const char *prep=number(ms," ms/frame (",&w.ms);
    const char *draws=after(prep,"), ");
    if(!w.fps||!w.ms||w.fps>10000||!number(prep," ms preparing:",&w.prep) ||
       !count(draws," draws/frame",&w.draws)){++d->incomplete;return;}
    if(w.draws<1000) return;
    if(!count(after(draws,"the card about "),"% busy",&w.gpu)||w.gpu>100) w.gpu=101;
    if(!d->game||w.fps<d->worst.fps) d->worst=w;
    if(!d->game||w.peak>d->longest.peak) d->longest=w;
    ++d->game;
    if(w.fps<30) ++d->slow;
    if(w.peak>=100) ++d->pauses;
    if(w.peak>d->peakGame) d->peakGame=w.peak;
    d->frames+=w.n;
    d->sumMS+=w.ms*w.n;
    d->sumPrep+=w.prep*w.n;
    d->needVRAM=1;
}
static void readMemory(Diagnosis *d,const char *host){
    unsigned mem,budget;
    const char *p=count(after(host,"the card's own in use ")," MB of a budget of ",&mem);
    if(!count(p," MB",&budget)||!budget) return;
    if(!d->memSamples||mem>d->memPeak){ d->memPeak=mem; d->budgetAtPeak=budget; }
    ++d->memSamples;
    if(mem>budget){
        unsigned excess=mem-budget;
        ++d->aboveWindows;
        if(excess>d->maxWindowsExcess) d->maxWindowsExcess=excess;
    }
    if(d->card&&mem>d->card) ++d->above;
}
static void readStream(Diagnosis *d, const char *p){
    const char *to=after(p,"the title's pool budget lowered from ");
    unsigned mb;
    if(count(after(to," MB to ")," MB",&mb) && mb) d->stream=mb;
    /* Some apenas os resumos numéricos. O WARN também traz o total
     * inicial e por isso nunca entra nesta soma. */
    if(!digit(*p)) return;
    unsigned long long n=0;
    while(digit(*p)){
        unsigned digitValue=(unsigned)(*p++-'0');
        if(n>(ULLONG_MAX-digitValue)/10){d->overflow=1;return;}
        n=10*n+digitValue;
    }
    if(strncmp(p," refusals of ",13) && !(n==1 && !strncmp(p," refusal of ",12))) return;
    if(!strstr(p,"for the title's budget")) return;
    unsigned seconds=0;
    if(!strstr(p,"since the start") &&
       !count(after(p,"in the last ")," s",&seconds)) return;
    if(n>ULLONG_MAX-d->refusals){d->overflow=1;return;}
    ++d->nReports; d->refusals+=n;
    d->lastSeconds=seconds; d->lastRefusals=n;
}
static void eventLine(Diagnosis *d,const char *line){
    /* Não agrupar linhas separadas ou truncadas como se fossem do mesmo período. */
    const char *host=after(line,"larp_gpu::host:");
    Window prev=d->next;
    d->next.n=0;
    if(d->needVRAM){d->needVRAM=0; readMemory(d,host);}
    if(prev.n) finishWindow(d,prev,host);
    const char *p;
    unsigned a,b,c,e;
    if((p=after(host,"times between presents over "))) beginWindow(d,line,p);
    else if((p=after(line,"larp_gpu::pager: streamed memory: "))) readStream(d,p);
    else if(count(after(line,"larp_gpu::cardmem: card memory: budget ")," MB (--card-budget)",&a)) d->card=a;
    else if(strstr(line,"larp::run: NEXO_MENU_V2_2026 menu=externo f10=off")) d->external=1;
    else if(strstr(line,"PlayStation pad connected ")&&strstr(line,"pad=\"DualSense\"")) d->pad=1;
    else if((p=after(line,"loaded custom controls.ini "))&&count(after(p," entries="),"",&a)) d->controls=a;
    else if((p=after(line,"DLSS: feature made render=")) &&
            (p=count(p,"x",&a))&&(p=count(p," output=",&b))&&
            (p=count(p,"x",&c))&&count(p,"",&e)&&a&&b&&c&&e){
        d->rw=a; d->rh=b; d->ow=c; d->oh=e;
    }else if((p=after(line,"DLSS frame generation: feature made ")) &&
             count(after(p," generated_each="),"",&a)&&a>0&&a<32) d->fg=a+1;
    else if((p=after(line,"pipelines: every queued one is made,")) &&
             count(after(p," resident_graphics="),"",&a)){d->gotPipelines=1;d->pipelines=a;}
    else if(strstr(line,"larp_hle::modules::lifecycle: title: ending (suspended)")) d->end=1;
}
static void readLine(Diagnosis *d,char *s,size_t length,int bad){
    ++d->lines;
    if(bad){++d->skipped; d->next.n=0; d->needVRAM=0;return;}
    if(length&&s[length-1]=='\r') --length;
    s[length]=0;
    eventLine(d,s);
}
static int readLog(Diagnosis *d, FILE *f){
    char buf[16384],line[8192];
    size_t used=0,left=NEXO_DIAG_MAX_BYTES;
    int bad=0;
    while(left){
        size_t n=fread(buf,1,left<sizeof buf?left:sizeof buf,f);
        if(!n) break;
        left-=n;
        for(size_t i=0;i<n;++i){
            if(buf[i]=='\n'){
                readLine(d,line,used,bad);
                used=0;bad=0;
            }else if(!buf[i]||used==sizeof line-1) bad=1;
            else if(!bad) line[used++]=buf[i];
        }
    }
    if(!left&&fgetc(f)!=EOF) d->shorter=1;
    if(ferror(f)) return 0;
    if(!d->shorter&&(used||bad)) readLine(d,line,used,bad);
    if(d->next.n) ++d->incomplete;
    return 1;
}
int sessionDiagnostics(FILE *errLog,wchar_t *report,size_t capacity){
    Diagnosis d={0};
    if(!report||!capacity) return 0;
    *report=0;
    if(!errLog || !readLog(&d,errLog)) return 0;
    Output out={report,capacity};
    Output *o=&out;
    if(d.shorter) put(o,L"Leitura parcial. O arquivo excedeu o limite de leitura.\r\n");
    if(d.skipped||d.incomplete) put(o,L"Linhas inválidas ou longas ignoradas %u. Janelas incompletas %u.\r\n",d.skipped,d.incomplete);
    put(o,d.external?L"Motor com menu externo e F10 desligado. O registro confirma a inicialização.\r\n":
                     L"Sem confirmação do modo externo e do F10 desligado.\r\n");
    put(o,d.pad?L"DualSense reconhecido.\r\n":L"Sem registro de conexão do DualSense.\r\n");
    if(d.controls) put(o,L"Entradas do arquivo de controles carregadas  %u\r\n",d.controls);
    if(d.ow) put(o,L"Última criação do DLSS  %u×%u internos para %u×%u de saída\r\n",d.rw,d.rh,d.ow,d.oh);
    if(d.fg) put(o,L"Geração de quadros DLSS %u× inicializada.\r\n",d.fg);
    else put(o,L"Sem confirmação de geração de quadros por DLSS.\r\n");
    if(d.gotPipelines) put(o,L"Pipelines gráficos residentes ao terminar a fila inicial  %u\r\n",d.pipelines);
    if(d.card) put(o,L"Orçamento manual da placa registrado  %u MB\r\n",d.card);
    else put(o,L"Sem registro de orçamento manual da placa.\r\n");
    if(d.stream) put(o,L"Limite de streaming registrado  %u MiB\r\n",d.stream);
    if(d.overflow) put(o,L"Contagem de recusas fora do intervalo numérico.\r\n");
    else if(d.nReports){
        put(o,L"Recusas de streaming com repetições  %llu em %u relatório(s)\r\n",d.refusals,d.nReports);
        if(d.lastSeconds) put(o,L"Último período informado  %llu recusa%ls em %u s\r\n",d.lastRefusals,d.lastRefusals==1?L"":L"s",d.lastSeconds);
    }else put(o,L"Sem relatório numérico de recusas de streaming.\r\n");
    if(d.windows) put(o,L"\r\nMaior intervalo da sessão, incluindo transições  %.1f ms\r\n",d.peakAll);
    if(d.game){
        put(o,L"Janelas com pelo menos mil chamadas de desenho por quadro  %u de %u\r\n",d.game,d.windows);
        put(o,L"Média estimada do motor  %.2f FPS em %.1f s de amostras\r\n",1000.*d.frames/d.sumMS,d.sumMS/1000.);
        put(o,L"Preparação média  %.1f ms por quadro\r\n",d.sumPrep/d.frames);
        put(o,L"Janelas com média inferior a 30 FPS  %u\r\n",d.slow);
        put(o,L"Janelas com intervalo de pelo menos 100 ms  %u\r\n",d.pauses);
        put(o,L"Maior intervalo nessas janelas  %.1f ms\r\n",d.peakGame);
        if(d.memSamples){
            put(o,L"Pico de VRAM local amostrado  %u MB com orçamento do Windows de %u MB\r\n",d.memPeak,d.budgetAtPeak);
            put(o,L"Amostras acima do orçamento do Windows  %u de %u\r\n",d.aboveWindows,d.memSamples);
            if(d.aboveWindows) put(o,L"Maior excesso sobre o orçamento da própria amostra  %u MB\r\n",d.maxWindowsExcess);
            if(d.card) put(o,L"Leituras acima do orçamento manual  %u de %u\r\n",d.above,d.memSamples);
        }
        Window peak=d.longest;
        put(o,L"Janela do maior intervalo  |  linha %u  |  %u quadros  |  %u draws/quadro\r\n",peak.line,peak.n,peak.draws);
        if(peak.pcts) put(o,L"P95 %.1f ms  |  P99 %.1f ms  |  máximo %.1f ms nessa janela\r\n",peak.p95,peak.p99,peak.peak);
        Window w=d.worst;
        put(o,L"\r\nMenor média de FPS em janela de jogo  |  linha %u",w.line);
        if(w.clock) put(o,L"  |  fim às %02u:%02u:%02u UTC−3",w.time/3600,w.time/60%60,w.time%60);
        put(o,L"\r\n%.1f FPS em %u quadros com %.1f ms por quadro\r\n",w.fps,w.n,w.ms);
        put(o,L"Preparação  %.1f ms por quadro  |  Chamadas de desenho por quadro  %u",w.prep,w.draws);
        if(w.gpu<=100) put(o,L"  |  GPU  %u%%",w.gpu);
        put(o,L"\r\n");
        if(w.pcts) put(o,L"Intervalos nessa janela  P95 %.1f ms  |  P99 %.1f ms\r\n",w.p95,w.p99);
        put(o,L"A taxa exibida no monitor não foi medida.\r\n");
    }else put(o,L"Sem amostras de jogo suficientes para calcular FPS.\r\n");
    put(o,d.end?L"O título registrou encerramento após suspensão.\r\n":L"Sem confirmação de encerramento após suspensão.\r\n");
    if(!out.left){*report=0;return 0;}
    for(wchar_t *p=report+1;*p;++p)
        if(*p==L'.' && p[-1]>=L'0' && p[-1]<=L'9' && p[1]>=L'0' && p[1]<=L'9') *p=L',';
    return 1;
}
