// SPDX-License-Identifier: GPL-3.0-or-later
/* cc -std=c11 -O2 -Wall -Wextra -Werror test_diagnostic.c diagnostic.c -o testdiag
 * ./testdiag [arquivos .err.log opcionais]
 * NEXO_DIAG_REGRESSION=1 ./testdiag ../upload/2026*.err.log
 * A regressão opcional requer as cinco sessões de referência, em ordem.
 * Os arquivos privados não integram esta distribuição. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "diagnostic.h"
#include <assert.h>
#include <locale.h>
#include <stdlib.h>
#include <string.h>
#define CAP 4096
static wchar_t out[CAP];
static void includes(const wchar_t *s){
    if(!wcsstr(out,s)){fwprintf(stderr,L"Ausente  %ls\n%ls\n",s,out);assert(0);}
}
static void excludes(const wchar_t *s){assert(!wcsstr(out,s));}
static FILE *temporary(void){FILE *f=tmpfile();assert(f);return f;}
static void inspect(FILE *f){rewind(f);assert(sessionDiagnostics(f,out,CAP));fclose(f);}
#define WINDOW "2026-01-01T02:27:59.998Z  INFO larp_gpu::host: times between presents over 100 frames: shortest 10.0 ms, median 20.5, 95th percentile 32.3, 99th 41.6, longest 121.1; change from one to the next: median 1.6 ms, 95th percentile 8.3, largest 100.1\r\n"
#define GAME "larp_gpu::host: 40.0 fps, 25.0 ms/frame (6.7 ms preparing: copies 0.0 ms 0.2 MB; 0.0 ms on the GPU; 0.1 ms copying back 0.0 MB), 1200 draws/frame; dropped per frame: 0 without a host pipeline (0 being made), 0 indirect executions; the card about 96% busy\n"
#define VRAM "larp_gpu::host:   card memory, the system's count: the card's own in use 5003 MB of a budget of 7100 MB, the PC's shared with the card in use 1143 MB of 15073 MB\n"
static void units(void){
    FILE *f=temporary();
    out[0]='X';assert(!sessionDiagnostics(f,out,3)&&!out[0]);
    assert(!sessionDiagnostics(NULL,out,CAP));
    assert(!sessionDiagnostics(f,NULL,CAP));
    assert(!sessionDiagnostics(f,out,0));
    inspect(f);includes(L"Sem amostras");excludes(L"recusas em");excludes(L"nan");
    f=temporary();
    fputs("larp_gpu::pager: streamed memory: 1 refusal of 0.1 MB in all for the title's budget and 4 of 0.3 MB for room in the arena in the last 61 s (in use 21.0 MB of a 40.0 MB budget, default); while refused, the title may show lower-detail or missing streamed models and textures\n"
          "larp_gpu::pager: streamed memory: the title's budget of 40 MB was asked for at launch, and 1 streamed load was refused for it since the start\n"
          "larp_gpu::pager: streamed memory: 2 refusal of 1.0 MB in all for the title's budget since the start\n"
          "larp_gpu::pager: streamed memory: 1 refusal of 1.0 MB for room in the arena in the last 61 s\n",f);
    inspect(f);includes(L"1 em 1 relatório");includes(L"1 recusa em 61 s");
    f=temporary();
    fputs("larp::run: NEXO_MENU_V2_2026 menu=externo f10=off\n"
          "PlayStation pad connected path=PRIVATE pad=\"DualSense\" bluetooth=false\n"
          "loaded custom controls.ini path=PRIVATE entries=47\n"
          "DLSS: feature made render=640x368 output=1280x720 perf_quality=0\n"
          "DLSS frame generation: feature made picture=1280x720 format 28 render=1280x720 generated_each=1\n"
          "larp_gpu::cardmem: card memory: budget 4096 MB (--card-budget)\n"
          "larp_gpu::pager: streamed memory: the title's pool budget lowered from 3977 MB to 3072 MB (--stream-budget)\n"
          "larp_gpu::pager: streamed memory: 91 refusals of 1.2 MB in all for the title's budget since the start\n"
          "larp_gpu::pager: streamed memory: the title's budget of 3072 MB was asked for at launch, and 91 streamed loads were refused for it since the start\n"
          "larp_gpu::pager: streamed memory: 11 refusals of 0.4 MB in all for the title's budget in the last 61 s\n"
          "larp_gpu::host: times between presents over 7 frames: longest n/a, longest 1234.5;\n"
          "larp_gpu::host: 1.0 fps, 1000.0 ms/frame (1.0 ms preparing: ...), 22 draws/frame\n"
          WINDOW GAME VRAM
          "larp_gpu::host: times between presents over 200 frames: shortest 11.9 ms, longest 40.2;\n"
          "larp_gpu::host: 80.0 fps, 12.5 ms/frame (3.1 ms preparing: ...), 3400 draws/frame",f);
    inspect(f);
    includes(L"F10 desligado.");includes(L"DualSense reconhecido.");includes(L"carregadas  47");
    includes(L"640×368 internos para 1280×720"); includes(L"DLSS 2× inicializada");
    includes(L"3072 MiB"); includes(L"102 em 2"); includes(L"11 recusas em 61 s");
    includes(L"1 de 1"); includes(L"1234,5 ms"); includes(L"121,1 ms");
    includes(L"2 de 3"); includes(L"60,00 FPS em 5,0 s");includes(L"4,3 ms por quadro");
    includes(L"23:27:59 UTC−3");includes(L"GPU  96%");includes(L"P95 32,3 ms  |  P99 41,6 ms");
    excludes(L"PRIVATE");
    includes(L"acima do orçamento do Windows  0 de 1");
    f=temporary();
    fputs(WINDOW GAME
          "larp_gpu::host: times between presents over 291 frames: shortest 4.0 ms, median 9.0, 95th percentile 15.4, 99th 17.9, longest 324.1;\n"
          "larp_gpu::host: 58.0 fps, 17.2 ms/frame (3.1 ms preparing: ...), 2300 draws/frame\n",f);
    inspect(f);
    includes(L"linha 3  |  291 quadros  |  2300 draws/quadro");
    includes(L"P95 15,4 ms  |  P99 17,9 ms  |  máximo 324,1 ms nessa janela");
    includes(L"Menor média de FPS em janela de jogo  |  linha 1");
    includes(L"Intervalos nessa janela  P95 32,3 ms  |  P99 41,6 ms");
    f=temporary();
    fputs(WINDOW GAME VRAM
          WINDOW GAME "larp_gpu::host: the card's own in use 4990 MB of a budget of 4800 MB\n"
          WINDOW GAME "larp_gpu::host: the card's own in use 4990 MB of a budget of 4990 MB\n"
          WINDOW GAME "larp_gpu::host: the card's own in use 9000 MB of a budget of 0 MB\n",f);
    inspect(f);
    includes(L"Sem registro de orçamento manual");
    includes(L"5003 MB com orçamento do Windows de 7100 MB");
    includes(L"acima do orçamento do Windows  1 de 3");
    includes(L"própria amostra  190 MB");
    f=temporary();
    fputs(WINDOW "intercalada\n" GAME VRAM WINDOW, f);
    for(unsigned i=0;i<9000;++i) fputc('X',f);
    fputs(" lar" "p::run: NEXO_MENU_V2_2026 menu=externo f10=off\n" GAME "\n" WINDOW, f);
    fputc(0,f);fputs(GAME VRAM, f);inspect(f);
    includes(L"Sem amostras");includes(L"ignoradas 2");includes(L"Sem confirmação do modo externo");
    f=temporary();
    fputs("larp_gpu::pager: streamed memory: 18446744073709551615 refusals of ... for the title's budget since the start\n"
          "larp_gpu::pager: streamed memory: 42 refusals of ... for the title's budget in the last 60 s\n",f);
    inspect(f);includes(L"fora do intervalo");
}
static void regression(unsigned i){
    const wchar_t *const expected[5][7]={
        {L"36 de 43",L"29,27 FPS",L"1124,5 ms",L"210,6 ms",L"10211715 em 3",L"5632 MB",L"100 ms  1\r"},
        {L"32 de 39",L"24,61 FPS",L"1208,0 ms",L"1208,0 ms",L"82939440 em 3",L"6272 MB",L"100 ms  6\r"},
        {L"12 de 18",L"25,91 FPS",L"1247,3 ms",L"232,0 ms",L"22764502 em 2",L"5602 MB",L"100 ms  3\r"},
        {L"24 de 77",L"24,13 FPS",L"1641,9 ms",L"176,1 ms",L"68544211 em 3",L"5249 MB",L"100 ms  5\r"},
        {L"56 de 65",L"33,58 FPS",L"1183,7 ms",L"1183,7 ms",L"4621002 em 4",L"5138 MB",L"100 ms  9\r"}
    };
    assert(i<5);
    for(unsigned k=0;k<7;++k) includes(expected[i][k]);
    includes(L"DualSense reconhecido.");
    if(i>=3){includes(L"F10 desligado.");includes(L"carregadas  52");includes(L"4096 MB");}
    if(i==2) includes(L"DLSS 2× inicializada");
    if(i==4){
        includes(L"640×368 internos para 1280×720");
        includes(L"16,9 FPS");includes(L"22,1 ms por quadro");includes(L"GPU  65%");
        includes(L"P95 106,6 ms  |  P99 142,8 ms");includes(L"56 de 56");
    }
}
int main(int argc,char **argv){
    setlocale(LC_CTYPE,"");units();
    const char *check=getenv("NEXO_DIAG_REGRESSION");
    int compare=check&&strcmp(check,"1")==0;
    if(compare) assert(argc==6);
    for(int i=1;i<argc;++i){
        FILE *f=fopen(argv[i],"rb");assert(f);
        assert(sessionDiagnostics(f,out,CAP));fclose(f);
        if(compare) regression((unsigned)(i-1));
        wprintf(L"%ls\n",out);
    }
    return 0;
}
