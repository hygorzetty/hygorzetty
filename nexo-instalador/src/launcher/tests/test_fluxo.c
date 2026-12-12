#include "../src/fluxo.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <wchar.h>

#define TEMPO "INFO larp_gpu::host: times between presents over 200 frames: shortest 13.1 ms, median 16.6, 95th percentile 18.8, 99th 22.4, longest "
#define AMOSTRA "INFO larp_gpu::host: 40.0 fps, 25.0 ms/frame (6.9 ms preparing), "
#define CORPO " draws/frame; dropped per frame: 0 without a host pipeline; the card about 97% busy"
#define MEM "INFO larp_gpu::host: card memory, the system's count: the card's own in use 5700 MB of a budget of 6000 MB, the PC's shared with the card in use 740 MB of 15000 MB"
#define BLOCO TEMPO "100.0; change from one to the next: median 1.5 ms\r\n" AMOSTRA "1000" CORPO "\n" MEM
#define MANDAR(f,s) fluxo_feed(&(f), s, sizeof(s)-1)
#define PERTO(a,b) assert((a)-(b) < 0.00001 && (b)-(a) < 0.00001)

static void leitura(void) {
    const char entrada[] =
        TEMPO "7400.0; change\n" AMOSTRA "999" CORPO "\n"
        BLOCO "\r\n"
        "INFO larp_gpu::pipeline::make: pipeline: a draw or dispatch waited for its pipeline in play ms=282 made_by_this_thread=true\n"
        "INFO larp_gpu::pager: streamed memory: 133 refusals of 0.1 MB in all for the title's budget\n"
        "INFO larp_gpu::pager: streamed memory: 1 refusal of 0.1 MB in all for the title's budget and 4 of 0.3 MB for room in the arena in the last 61 s (in use 21.0 MB of a 40.0 MB budget, default); while refused, the title may show lower-detail or missing streamed models and textures\n"
        "INFO larp_gpu::pager: streamed memory: 2 refusal of 0.1 MB in all for the title's budget since the start\n"
        "INFO larp_gpu::pager: streamed memory: 1 refusal of 0.1 MB for room in the arena in the last 61 s\n"
        "WARN larp_gpu::pager: streamed memory: the title's budget of 4096 MB was asked for at launch, and 133 streamed loads were refused\n"
        "INFO PLAY020 target percent=85 lod=0.425\n"
        "INFO PLAY020 check ok=true changed=true requested=0.425 seen=0.425";
    for (size_t i = 0; i < sizeof entrada; ++i) {
        Fluxo f = {0};
        fluxo_feed(&f, entrada, i);
        fluxo_feed(&f, entrada + i, sizeof entrada - 1 - i);
        fluxo_end(&f);
        fluxo_end(&f);
        assert(f.amostras == 1 && f.pausas == 1 && f.descartadas == 1);
        assert(f.picoGeral==7400.0 && f.preparo>6.89 && f.picoPreparo<6.91);
        assert(f.fps == 40 && f.ms == 25 && f.gpu == 97 && f.temGpu);
        assert(f.temMemoria && f.vram == 5700 && f.orcamento == 6000);
        assert(f.picoMs == 100 && f.esperaMs == 282 && f.distancia == 85);
        assert(f.recusas == 134 && !f.divergencias);
        assert(wcslen(fluxo_dica(&f)) < 90);
        MANDAR(f, "PLAY020 check ok=false changed=true requested=0.6 seen=0.75\n");
        assert(f.divergencias == 1 && f.distancia == 0);
    }
}

static void limites(void) {
    Fluxo f = {0};
    assert(sizeof f < 8192);
    fluxo_feed(NULL, "", 0);
    fluxo_end(NULL);
    fluxo_feed(&f,NULL,1);
    assert(fluxo_dica(NULL) && fluxo_dica(&f));
    MANDAR(f, AMOSTRA "1000" CORPO "\n");
    MANDAR(f, TEMPO "123.4; change\nextra\n" AMOSTRA "1000" CORPO "\n");
    MANDAR(f, TEMPO "NaN; change\n" AMOSTRA "1000" CORPO "\n");
    MANDAR(f, TEMPO "2.2; change\n" AMOSTRA "-1000" CORPO "\n");
    MANDAR(f, TEMPO "2.2; change\n" AMOSTRA "0.000001" CORPO "\n");
    MANDAR(f, TEMPO "2.2; change\n" AMOSTRA "2000\0" CORPO "\n");
    MANDAR(f, TEMPO "2.2; change\n" AMOSTRA "2000" CORPO);
    for (unsigned i = 0; i < 5000; ++i) fluxo_feed(&f,"a",1);
    MANDAR(f, "\n" MEM "\n");
    assert(!f.amostras && f.picoMs == 0 && !f.temMemoria);
    MANDAR(f,BLOCO "\n" BLOCO "\n");
    assert(f.amostras == 2 && f.pausas == 2 && wcsstr(fluxo_dica(&f),L"Memória"));
    MANDAR(f,TEMPO "99.9; change\n" AMOSTRA "7000 draws/frame; the card about 700% busy\n");
    assert(f.amostras == 3 && f.pausas == 2 && !f.temGpu);
    PERTO(f.janelaMs,99.9);
    MANDAR(f,"PLAY020 target percent=70 lod=1.4\nPLAY020 check ok=true changed=true requested=1.4 seen=1.4\n");
    assert(f.distancia == 70);
    MANDAR(f,"PLAY020 manual lod=0.8\n");
    assert(f.distancia == 0);
}

static int replay(const char *file) {
    FILE *log = fopen(file, "rb");
    if (!log) return 1;
    Fluxo f = {0}, cada_byte = {0};
    char dados[613];
    size_t n;
    while ((n = fread(dados,1,sizeof dados,log))) {
        fluxo_feed(&f, dados, n);
        for (size_t i=0; i<n; ++i) fluxo_feed(&cada_byte, dados+i, 1);
    }
    int erro = ferror(log);
    fclose(log);
    fluxo_end(&f);
    fluxo_end(&cada_byte);
    assert(f.amostras == cada_byte.amostras && f.pausas == cada_byte.pausas);
    assert(f.fps == cada_byte.fps && f.mediaFps == cada_byte.mediaFps);
    assert(f.esperaMs == cada_byte.esperaMs && f.recusas == cada_byte.recusas);
    assert(f.distancia == cada_byte.distancia && f.picoVram == cada_byte.picoVram);
    printf("Janelas %u, descartes %u, pausas %u, pico %.1f ms, espera %.1f ms, FPS %.1f, "
           "media %.2f, GPU %.0f%%, VRAM %.0f/%.0f MB (pico %.0f MB), distancia %.0f%%, "
           "divergencias %u, recusas %llu\n", f.amostras,f.descartadas,f.pausas,f.picoMs,
           f.esperaMs,f.fps,f.mediaFps,f.gpu,f.vram,f.orcamento,f.picoVram,f.distancia,
           f.divergencias,f.recusas);
    return erro || !f.amostras;
}

int main(int argc, char **argv) {
    Fluxo probe={0};
    MANDAR(probe,"NEXO_MENU_V2_2026 menu=externo f10=on\n");
    assert(!probe.externo);
    MANDAR(probe,"tracing::game NEXO_MENU_V2_2026 menu=externo ");
    MANDAR(probe,"f10=off\n");
    assert(probe.externo);
    leitura();
    limites();
    puts("Fluxo OK");
    for (int i=1; i<argc; ++i) if (replay(argv[i])) return EXIT_FAILURE;
    return EXIT_SUCCESS;
}
