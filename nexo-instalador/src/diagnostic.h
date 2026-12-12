// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NEXO_DIAGNOSTIC_H
#define NEXO_DIAGNOSTIC_H
#include <stdio.h>
#include <wchar.h>

/* A partir da posição atual em errLog aberto com "rb". Não fecha o arquivo.
 * O diagnóstico termina em CRLF. Reserve 4096 caracteres largos. Retorna 0
 * em erro de E/S, argumentos inválidos ou saída sem espaço. */
int sessionDiagnostics(FILE *errLog, wchar_t *report, size_t capacity);
#endif
