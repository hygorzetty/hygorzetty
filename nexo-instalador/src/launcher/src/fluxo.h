#ifndef NEXO_FLUXO_H
#define NEXO_FLUXO_H

#include <stddef.h>

/* Um contexto por sessão. Inicializar com Fluxo f = {0}.
 * Use um único leitor por contexto e envie só dados novos do log de erros.
 * Nenhum ponteiro do chamador é guardado. */
typedef struct Fluxo {
    unsigned externo, amostras, pausas, descartadas, divergencias;
    double fps, ms, gpu, vram, orcamento, picoMs, esperaMs, distancia;
    double mediaFps, picoVram, janelaMs, picoGeral, preparo, picoPreparo;
    unsigned long long recusas;
    unsigned temGpu, temMemoria, atividadeBaixa;

    /* Estado dos relatórios do motor, inclusive os ainda incompletos. */
    double somaQuadros, somaTempo, nQuadros, maior, alvo, lod;
    unsigned exigeMemoria, altaGpu, folgaCurta, recenteEspera, recenteRecusa;
    size_t usados;
    unsigned truncada;
    char linha[4096];
} Fluxo;

/* fps e ms são da última janela válida do motor, sem multiplicadores.
 * gpu e distancia em %, vram e orcamento em MB, tempos em ms.
 * pausas conta janelas com intervalo >= 100 ms, não eventos individuais.
 * mediaFps é aproximada, pois os valores de ms do motor são arredondados.
 * recusas inclui novas tentativas do mesmo recurso. */
void fluxo_feed(Fluxo *f, const char *bytes, size_t n);
void fluxo_end(Fluxo *f);
const wchar_t *fluxo_dica(const Fluxo *f);

#endif
