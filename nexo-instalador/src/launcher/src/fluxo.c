#include "fluxo.h"
#include <limits.h>
#include <string.h>

/* Números do log usam ponto mesmo com o Windows em português. O leitor
 * recusa expoentes e sinais, e limita o custo de uma entrada danificada. */
static int digito(char c) { return c >= '0' && c <= '9'; }

static int numero(const char *p, double *valor, const char **fim) {
    if (!p || !digito(*p)) return 0;
    double v = 0.0;
    unsigned n = 0;
    for (; digito(*p); ++p) {
        if (++n > 15) return 0;
        v = 10.0 * v + (*p - '0');
    }
    if (*p == '.') {
        double escala = 1;
        if (!digito(*++p)) return 0;
        n = 0;
        for (; digito(*p); ++p) {
            if (++n > 12) return 0;
            escala *= 10;
            v += (*p - '0') / escala;
        }
    }
    if (*p && *p != ' ' && *p != ';' && *p != '%' && *p != ',') return 0;
    if (fim) *fim = p;
    *valor = v;
    return 1;
}

static const char *apos(const char *texto, const char *chave) {
    const char *p = strstr(texto, chave);
    return p ? p + strlen(chave) : NULL;
}

static void contar(unsigned *n) { if (*n < UINT_MAX) ++*n; }

/* O motor publica o pico de intervalo e, na próxima linha, a média e
 * o número de desenhos. Vínculo por adjacência para nunca misturar janelas. */
static void amostra(Fluxo *f, const char *t, double quadros, double pico) {
    const char *p, *q;
    double fps, ms, desenhos, gpu;
    if (!numero(t, &fps, &p) || strncmp(p, " fps, ", 6) ||
        !numero(p + 6, &ms, &q) || strncmp(q, " ms/frame", 9) ||
        fps <= 0 || fps > 10000 || ms <= 0 || ms > 3600000 ||
        !(p = strstr(q, " draws/frame"))) {
        contar(&f->descartadas);
        return;
    }
    if (pico > f->picoGeral) f->picoGeral = pico;
    const char *ini = p;
    while (ini > q && digito(ini[-1])) --ini;
    if (ini == q || ini[-1] != ' ' || !numero(ini, &desenhos, NULL) || desenhos < 1000) {
        f->atividadeBaixa = 1;
        contar(&f->descartadas);
        return;
    }

    f->atividadeBaixa = 0;
    f->exigeMemoria = 1;
    contar(&f->amostras);
    f->fps = fps;
    f->ms = ms;
    double prep=0;
    const char *suffix=NULL;
    if(!numero(apos(t," ms/frame ("),&prep,&suffix)||strncmp(suffix," ms preparing",13)||prep>3600000)prep=0;
    f->preparo=prep;
    if(prep>f->picoPreparo)f->picoPreparo=prep;
    f->janelaMs = pico;
    if (pico > f->picoMs) f->picoMs = pico;
    if (pico >= 100) contar(&f->pausas);
    f->somaQuadros += quadros;
    f->somaTempo += ms * quadros;
    f->mediaFps = 1000 * f->somaQuadros / f->somaTempo;
    f->temGpu = numero(apos(p, "the card about "), &gpu, &q) &&
                !strncmp(q, "% busy", 6) && gpu <= 100;
    f->gpu = f->temGpu ? gpu : 0;
    if (f->gpu >= 95) contar(&f->altaGpu); else f->altaGpu = 0;
    if (f->recenteEspera) --f->recenteEspera;
    if (f->recenteRecusa) --f->recenteRecusa;
}

static void receber(Fluxo *f) {
    char *s = f->linha;
    if(strstr(s,"NEXO_MENU_V2_2026 menu=externo f10=off")) f->externo=1;
    const char *t, *p, *q;
    double a, b;
    double quadros = f->nQuadros;
    unsigned memoria = f->exigeMemoria;
    f->nQuadros = 0;
    f->exigeMemoria = 0;

    if ((t = apos(s, "larp_gpu::host:"))) {
        while (*t == ' ') ++t;
        if ((p = apos(t, "times between presents over "))) {
            if (numero(p, &a, &q) && a > 0 && a <= 10000000 &&
                !strncmp(q, " frames:", 8) &&
                numero(apos(q, ", longest "), &b, &q) && *q == ';' && b <= 3600000) {
                f->nQuadros = a;
                f->maior = b;
            }
        } else if (quadros > 0 && strstr(t, " fps, ")) {
            amostra(f, t, quadros, f->maior);
        } else if (memoria && (p = apos(t, "the card's own in use "))) {
            if (numero(p, &a, &q) && numero(apos(q, " MB of a budget of "), &b, &q)
                && !strncmp(q, " MB", 3) && b > 0 && b <= 10000000 && a <= 10000000) {
                f->vram = a;
                f->orcamento = b;
                if (a > f->picoVram) f->picoVram = a;
                f->temMemoria = 1;
                if (a >= b * 0.95) contar(&f->folgaCurta); else f->folgaCurta = 0;
            }
        }
    } else if ((p = apos(s, "waited for its pipeline in play ms="))) {
        if (numero(p, &a, NULL) && a <= 3600000) {
            if (a > f->esperaMs) f->esperaMs = a;
            if (a >= 100) f->recenteEspera = 4;
        }
    } else if ((p = apos(s, "larp_gpu::pager: streamed memory: "))) {
        /* O aviso complementar repete o total com outro formato. Só o
         * relatório numérico periódico entra na soma. */
        if (numero(p, &a, &q) && (!strncmp(q, " refusals of ", 13) ||
            (a == 1 && !strncmp(q, " refusal of ", 12))) &&
            strstr(q, "for the title's budget") && a > 0) {
            unsigned long long novas = (unsigned long long)a;
            if (novas <= ULLONG_MAX - f->recusas) f->recusas += novas;
            f->recenteRecusa = 6;
        }
    } else if ((p = apos(s, "PLAY020 target percent="))) {
        f->alvo = 0;
        if (numero(p, &a, &q) && a >= 60 && a <= 100 &&
            numero(apos(q, " lod="), &b, NULL) && b > 0 && b <= 4) {
            f->alvo = a;
            f->lod = b;
        }
    } else if (strstr(s, "PLAY020 restore lod=") || strstr(s, "PLAY020 manual lod=")) {
        f->distancia = f->alvo = 0;
    } else if ((p = apos(s, "PLAY020 check ok="))) {
        if (!strncmp(p, "false", 5)) {
            contar(&f->divergencias);
            f->distancia = 0;
        } else if (!strncmp(p, "true ", 5) && f->alvo > 0 &&
                   numero(apos(p, " requested="), &a, &q) &&
                   numero(apos(q, " seen="), &b, NULL) &&
                   a == f->lod && b == f->lod) {
            f->distancia = f->alvo;
        }
        f->alvo = 0;
    }
}

static void fecharLinha(Fluxo *f) {
    if (f->truncada) {
        contar(&f->descartadas);
        f->nQuadros = f->alvo = 0; f->exigeMemoria = 0;
    } else {
        if (f->usados && f->linha[f->usados - 1] == '\r') --f->usados;
        f->linha[f->usados] = 0;
        receber(f);
    }
    f->truncada = 0;
    f->usados = 0;
}

void fluxo_feed(Fluxo *f, const char *bytes, size_t n) {
    if (!f || !bytes) return;
    for (size_t i = 0; i < n; ++i) {
        char b = bytes[i];
        if (b == '\n') fecharLinha(f);
        else if (!b || f->usados >= sizeof f->linha - 1) f->truncada = 1;
        else if (!f->truncada) f->linha[f->usados++] = b;
    }
}

void fluxo_end(Fluxo *f) {
    if (!f) return;
    if (f->usados || f->truncada) fecharLinha(f);
    f->nQuadros = f->alvo = 0; f->exigeMemoria = 0;
    f->recenteEspera = f->recenteRecusa = 0;
    f->atividadeBaixa = 0;
}

const wchar_t *fluxo_dica(const Fluxo *f) {
    if (!f || !f->amostras) return L"Sem amostras de jogo suficientes.";
    if (f->atividadeBaixa) return L"Poucos objetos em cena. Mostrando a última leitura válida.";
    if (f->divergencias) return L"A distância divergiu do pedido. Confira a distância manual em Ajustes.";
    if (f->folgaCurta >= 2) return L"Memória da placa perto do limite. Evite ampliar o streaming.";
    if (f->recenteEspera) return L"O motor registrou uma espera longa por um pipeline gráfico.";
    if (f->recenteRecusa) return L"O limite de streaming impediu carregamentos recentes.";
    if (f->preparo>=10 && f->fps<30 && f->temGpu && f->gpu<90)
        return L"Preparação acima de 10 ms com menos de 30 FPS. Veja o diagnóstico.";
    if (f->picoPreparo>=10 && !f->recenteRecusa && f->recusas)
        return L"Houve preparação acima de 10 ms e recusas. Confira o diagnóstico.";
    if (f->altaGpu >= 3) return L"Uso alto da GPU nas últimas amostras. Confira o diagnóstico.";
    if (f->janelaMs >= 100) return L"Houve um intervalo longo. Consulte o registro da sessão.";
    if (f->esperaMs >= 100) return L"Houve espera por pipeline na sessão. Preserve o cache.";
    if (f->recusas) return L"Houve recusas de streaming. Confira se faltaram detalhes na cena.";
    if (f->distancia > 0 && f->distancia <= 60) return L"A distância de detalhes atingiu o mínimo automático.";
    return L"Compare tempo por quadro e pausas no mesmo trecho do jogo.";
}
