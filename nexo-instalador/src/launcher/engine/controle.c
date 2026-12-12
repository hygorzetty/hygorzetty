// SPDX-License-Identifier: GPL-3.0-or-later
// NEXO • controlador de distância. A ponte do motor fornece um intervalo
// por quadro do título, com relógio e amostra de memória externos.
#include <stdint.h>

static const volatile char nexo_id[] = "NEXO_LOD_V1_2026";

// O estado pertence ao chamador. A ABI exige escala em [0] e relatório
// em [10..12]. Nenhum endereço do jogo faz parte desta estrutura.
enum {
    PCT, ELAPSED, COUNT, LATE, HIGH, PEAK, WARM, SLOW, GOOD, HOLD,
    AVG, EVENT, MAX_PM, PROBE, BLOCKED, GAP
};

static uint32_t subtract_time(uint32_t value, uint32_t dt) {
    return dt < value ? value - dt : 0;
}

static void restart_window(uint32_t *a) {
    a[ELAPSED] = a[COUNT] = a[LATE] = a[HIGH] = a[PEAK] = 0;
}

static uint32_t change(uint32_t *a, uint32_t target, uint32_t why, uint32_t hold) {
    if (target != a[PCT]) a[EVENT] = why;
    a[HOLD] = hold;
    a[SLOW] = a[GOOD] = 0;
    return a[PCT] = target;
}

// reason: 1 = tempo, 2 = memória, 3 = recuperação ou reversão da tentativa.
static uint32_t evaluate(uint32_t *a) {
    const uint32_t period = a[ELAPSED];
    const uint32_t avg = period / a[COUNT];
    const uint32_t pct = a[PCT];
    const int pressure = a[HIGH] * 5 >= a[COUNT] * 4;
    const int late = avg > 35000 && a[LATE] * 5 >= a[COUNT] * 3;
    const int free_time = avg <= 33800 && a[LATE] * 5 <= a[COUNT];
    a[AVG] = avg;
    a[MAX_PM] = a[PEAK];
    restart_window(a);
    a[HOLD] = subtract_time(a[HOLD], period);

    // Uma amostra isolada não basta. A memória tem prioridade sobre o teste
    // de tempo e pode interromper até uma espera por recuperação.
    if (pressure) {
        a[PROBE] = a[BLOCKED] = a[GOOD] = a[SLOW] = 0;
        if (a[HOLD] > 1000000) a[HOLD] = 1000000;
        if (a[HOLD] == 0)
            return change(a, pct > 64 ? pct - 4 : 60, 2, 1000000);
        return pct;
    }

    if (a[HOLD]) return pct;
    if (a[PROBE]) {
        // O efeito é estimado na janela posterior à troca. Uma melhora
        // observada aqui pode ter outra causa, como mudança de cena.
        const uint32_t before = a[PROBE];
        a[PROBE] = 0;
        if (avg * 100 > before * 97) {
            a[BLOCKED] = before;
            if (a[MAX_PM] && a[MAX_PM] <= 870)
                return change(a, pct + 3, 3, 2500000);
        }
        a[HOLD] = 1000000;
        return pct;
    }

    if (free_time && a[MAX_PM] && a[MAX_PM] <= 870) {
        a[SLOW] = 0;
        a[GOOD] += period;
        if (a[GOOD] >= 2500000) {
            a[BLOCKED] = 0;
            return change(a, pct < 98 ? pct + 2 : 100, 3, 0);
        }
    } else {
        a[GOOD] = 0;
        if (!late || pct < 63) {
            a[SLOW] = 0;
            return pct;
        }
        // Não repetir um corte que não ajudou sob carga semelhante.
        if (a[BLOCKED] && avg * 5 >= a[BLOCKED] * 4 &&
            avg * 5 <= a[BLOCKED] * 6) {
            a[SLOW] = 0;
            return pct;
        }
        a[SLOW] += period;
        if (a[SLOW] >= 1500000) {
            a[BLOCKED] = 0;
            a[PROBE] = avg;
            return change(a, pct - 3, 1, 750000);
        }
    }
    return pct;
}

uint32_t victory020_step(uint32_t *a, uint32_t us, uint32_t draws,
                         uint32_t permille, uint32_t flags) {
    if (!a) return 100;
    if ((flags & 2) || a[PCT] < 60 || a[PCT] > 100) {
        unsigned i;
        for (i = 0; i < 16; ++i) a[i] = 0;
        a[WARM] = 2000000;
        a[PCT] = 100;
        // A leitura volátil preserva a identificação no binário final.
        if (nexo_id[0] != 'N' || (flags & 2)) return 100;
    }
    a[EVENT] = 0;
    // Compilação provável, foco ausente, cenas leves, pausas e relógio
    // inválido não são votos por uma distância menor.
    if ((flags & 1) || draws < 1000 || us < 1000 || us >= 100000) {
        if (us < 1000 || us >= 100000 || draws < 1000 || a[GAP] + us >= 250000) {
            restart_window(a);
            // Uma pausa invalida a comparação. Não retestar a mesma carga
            // logo depois, mesmo se outra pausa interromper a partida.
            if (a[PROBE]) a[BLOCKED] = a[PROBE];
            a[GAP] = a[PROBE] = a[SLOW] = a[GOOD] = 0;
            if (a[WARM] < 500000) a[WARM] = 500000;
        } else {
            a[GAP] += us;
        }
        return a[PCT];
    }
    a[GAP] = 0;
    if (a[WARM]) {
        a[WARM] = subtract_time(a[WARM], us);
        return a[PCT];
    }
    a[ELAPSED] += us;
    ++a[COUNT];
    if (us > 35000) ++a[LATE];
    if (permille >= 950) ++a[HIGH];
    if (permille > a[PEAK]) a[PEAK] = permille;
    return a[ELAPSED] >= 500000 ? evaluate(a) : a[PCT];
}
