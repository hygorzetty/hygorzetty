// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NEXO_SETUP_PROFILE_H
#define NEXO_SETUP_PROFILE_H
#include <stddef.h>
#include <wchar.h>

/* opcoes11.ini do NEXO 1.1, lido como texto sem NUL interno.
 * O chamador mantém a codificação original ao gravar. Use buffers separados.
 * Sucesso = 1. Se uma chave não existir, readBudgets retorna "default".
 * A capacidade de saída inclui o NUL. wcslen(input) + 96 é suficiente. */
int readBudgets(const wchar_t *input, wchar_t card[32], wchar_t stream[32]);
int patchProfile(const wchar_t *input, const wchar_t *stream, wchar_t *output, size_t capacity);
#endif
