// SPDX-License-Identifier: GPL-3.0-or-later
/* Em setup12, para usar o leitor e o gravador de perfis reais:
 * cc -std=c11 -O2 -Wall -Wextra -Werror -DNEXO_PROFILE_INTEROP -Ilauncher/src \
 *    test_profile.c profile.c launcher/src/{painel,model,controles}.c -o /tmp/ntest
 * Sem NEXO_PROFILE_INTEROP, os testes isolados usam só test_profile.c e profile.c. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "profile.h"
#include <assert.h>
#include <stdio.h>

#define H L"[larp-settings]\nformat=larp-settings\nversion=1\n"
#define M H L"[menu]\n"
#define C L"card_budget = default"
#define S L"stream_budget = 2688"
#define N(a) (sizeof(a)/sizeof((a)[0]))
static wchar_t card[32], stream[32];
static void check(const wchar_t *in,const wchar_t *out) {
    wchar_t a[1024]=L"untouched",b[1024];
    size_t n=wcslen(out);
    assert(n+1<N(a));
    assert(!patchProfile(in,L"2688",a,n));
    assert(!wcscmp(a,L"untouched"));
    assert(patchProfile(in,L"2688",a,n+1));
    assert(!wcscmp(a,out));
    assert(readBudgets(a,card,stream));
    assert(!wcscmp(card,L"default") && !wcscmp(stream,L"2688"));
    assert(patchProfile(a,L"2688",b,N(b)));
    assert(!wcscmp(a,b));
}
#ifdef NEXO_PROFILE_INTEROP
#include "painel.h"
static Panel before,after;
static wchar_t body[INI_CAP],patched[INI_CAP],menu[INI_CAP];
static void put(const wchar_t *key, const wchar_t *value) {
    assert(opSet(&before,opIndex(key),value));
}
static void roundtrip(const wchar_t *variant) {
    opDefault(&before);
    opPreset(&before,0);
    put(L"card_budget",L"4096");
    put(L"stream_budget",L"2000");
    put(L"language",L"pt-BR");
    put(L"fov_first_on_foot",L"95");
    put(L"move_up",L"W, Up");
    put(L"ds_triggers",L"1");
    assert(opPerformance(&before));
    assert(opWrite(&before,WHOLE,NULL,body,INI_CAP));
    assert(readBudgets(body,card,stream));
    assert(!wcscmp(card,L"4096") && !wcscmp(stream,L"2000"));
    assert(patchProfile(body,variant,patched,INI_CAP));
    opDefault(&after);
    int skips=-1;
    assert(opRead(&after,patched,WHOLE,&skips)>0 && skips==0);
    put(L"card_budget",L"default");
    put(L"stream_budget",variant);
    for (int i=0;i<optionCount;i++) assert(!wcscmp(before.value[i],after.value[i]));
    assert(!wcscmp(before.mapa,after.mapa) && before.preset==after.preset);
    assert(!wcscmp(before.modeOld,after.modeOld) && !wcscmp(before.texOld,after.texOld));
    assert(opWrite(&after,MENUFILE,NULL,menu,INI_CAP));
    assert(!wcsstr(menu,L"card_budget"));
    if (!wcscmp(variant,L"default")) assert(!wcsstr(menu,L"stream_budget"));
    else {
        wchar_t expected[64];
        assert(swprintf(expected,64,L"stream_budget = %ls\r\n",variant)>0);
        assert(wcsstr(menu,expected));
    }
}
#endif
int main(void) {
    check(M L"stream_budget=2000\ncard_budget=4096",M L"stream_budget=2688\ncard_budget=default");
    check(M L"card_budget=6144  # teste\nstream_budget=3000\n",M L"card_budget=default  # teste\nstream_budget=2688\n");
    check(M L"stream_budget=3072\n",M C L"\nstream_budget=2688\n");
    check(M L"card_budget=8192\n",M S L"\ncard_budget=default\n");
    check(H L"[settings]\nresolution=1280x720",H L"[settings]\nresolution=1280x720\n[menu]\n" C L"\n" S);
    check(H L"[menu]", M C L"\n" S);
    check(H L"[menu] # valores\r\n[controls]\nmenu=Esc\n", H L"[menu] # valores\r\n" C L"\r\n" S L"\r\n[controls]\nmenu=Esc\n");
    check(L"\ufeff" H L"[ MENu ] ; cartão\r\n Card_Budget\t=\t\"12288\" ; a\r\nstreAm_budget=\"6000\"#b\n[controls]\njump=Mouse5",
          L"\ufeff" H L"[ MENu ] ; cartão\r\n Card_Budget\t=\t\"default\" ; a\r\nstreAm_budget=\"2688\"#b\n[controls]\njump=Mouse5");
    check(M L"; card_budget=6144\n#stream_budget = 2000\nstyle=new",M C L"\n" S L"\n; card_budget=6144\n#stream_budget = 2000\nstyle=new");
    assert(readBudgets(H L"[nexo]\nadaptive=020",card,stream));
    assert(!wcscmp(card,L"default") && !wcscmp(stream,L"default"));
    wchar_t out[256];
    assert(!patchProfile(M,L"5000",out,N(out)));
    assert(!patchProfile(M,L"2688\ncard_budget=4096",out,N(out)));
    assert(!patchProfile(M,L"2688",NULL,0));
    assert(!patchProfile(M,NULL,out,N(out)));
    static const wchar_t *const bad[]={
        NULL,L"",L"[menu]\ncard_budget=4096",H,
        L"[larp-settings]\nversion=1\n[menu]",L"[larp-settings]\nformat=larp-settings\nversion=2\n[menu]",
        H L"version=1\n[menu]",H L"[settings]\ncard_budget=4096",M L"[menu]",M L"[men",
        M L"[nexo]\rstream_budget=2688",M L"stream_budget=4096",M L"card_budget=4096MB",
        M L"card_budget=\"4096",M L"stream_budget=2000\nSTREAM_budget=2000", M L"=x",
        M L"card_budget=",M L"card_budget==default", M L"foo\n", M L"card_budget=4096\nCARD_BUDGET=default",
        M L"[controls]\nmove_up=W\nMove_Up=R", M L"stream_budget = 999999999999999999999999999999999"
    };
    for (size_t i=0;i<N(bad);i++) {
        assert(!readBudgets(bad[i],card,stream));
        assert(!patchProfile(bad[i],L"2688",out,N(out)));
    }
    puts("Perfil OK. Leitura, migração, preservação de texto, repetição e entradas inválidas.");
#ifdef NEXO_PROFILE_INTEROP
    roundtrip(L"2688");
    roundtrip(L"3072");
    roundtrip(L"default");
    printf("Painel OK. %d linhas verificadas em cada variante A, B e C.\n",optionCount);
#endif
    return 0;
}
