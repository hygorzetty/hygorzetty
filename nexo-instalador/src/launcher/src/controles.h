// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NEXO_CONTROLES_H
#define NEXO_CONTROLES_H
#include <wchar.h>
enum { CONTROLE_OPCOES = 7, CONTROLE_ACOES = 44, CONTROLE_TEXTO = 128 };
/* Todos os buffers de saída abaixo têm espaço para 128 wchar_t.
 * Um retorno zero sinaliza recusa sem alterar o valor de saída. */
int controleKey(unsigned vk, unsigned modifiers, wchar_t *out);
int controleValid(const wchar_t *bind);
int controleNormalizar(const wchar_t *bind, wchar_t *out);
int controleValor(const wchar_t *key, const wchar_t *input, wchar_t *normalized);
/* O perfil 2 mantém as atribuições. Os dois primeiros substituem todas. */
void controlePerfil(int profile, wchar_t bindings[44][128]);
/* Reconhece também os nomes antigos usados em controls.ini. */
const wchar_t *controleCanonico(const wchar_t *key);
int controleIdentificar(wchar_t bindings[44][128]); /* 0 clássico, 1 moderno, 2 outro */
#endif
