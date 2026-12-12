// SPDX-License-Identifier: GPL-3.0-or-later
#include "profile.h"
#include <wctype.h>

/* O núcleo usa [menu] no perfil WHOLE. Regravar o documento inteiro pelo
 * serializador descartaria comentários, espaçamento e atributos desconhecidos.
 * A migração registra as posições exatas dos dois valores e só os substitui. */
typedef struct { const wchar_t *at; size_t len; } Span;
typedef struct {
    Span card, stream;
    const wchar_t *afterMenu, *eol, *end;
} Profile;
static Span trimmed(const wchar_t *a, const wchar_t *b) {
    while (a < b && iswspace(*a)) ++a;
    while (a < b && iswspace(b[-1])) --b;
    return (Span){a, (size_t)(b-a)};
}
static int sameSpan(Span a, Span b) {
    if (a.len != b.len) return 0;
    for (size_t i=0; i<a.len; ++i) if (towlower(a.at[i])!=towlower(b.at[i])) return 0;
    return 1;
}
static int match(Span s, const wchar_t *key) {
    return sameSpan(s, (Span){key, wcslen(key)});
}
static int validBudget(Span s, int card) {
    /* Valores aceitos por src/catalogo.inc, inclusive os perfis anteriores. */
    if (match(s,L"default")) return 1;
    if (card) return match(s,L"4096") || match(s,L"6144") || match(s,L"8192")
                    || match(s,L"10240") || match(s,L"12288");
    return match(s,L"2000") || match(s,L"2688") || match(s,L"3000") || match(s,L"3072")
           || match(s,L"4000") || match(s,L"5000") || match(s,L"6000");
}
static int parseProfile(const wchar_t *s, Profile *p) {
    static const wchar_t *const sections[] = {L"larp-settings",L"settings",L"menu",L"controls",L"nexo"};
    enum { META=0, MENU=2 };
    int section=-1, format=0, version=0;
    unsigned seen=0;
    Span keys[256]; /* A maior seção do núcleo 1.1 possui 114 chaves. */
    size_t count=0;
    if (!s) return 0;
    *p=(Profile){0};
    if (*s==0xfeff) ++s;
    while (*s) {
        const wchar_t *line=s, *end=line+wcscspn(line,L"\n");
        s=end+(*end!=0);
        const wchar_t *eol= *end && end>line && end[-1]==L'\r' ? L"\r\n" : L"\n";
        if (!p->eol && *end) p->eol=eol;
        if (eol[0]==L'\r') --end;
        if (wmemchr(line,L'\r',(size_t)(end-line))) return 0;
        const wchar_t *stop=line+wcscspn(line,L";#\n");
        Span body=trimmed(line,stop<end?stop:end);
        if (!body.len) continue;
        if (body.at[0]==L'[') {
            if (body.len<3 || body.at[body.len-1]!=L']') return 0;
            Span tag=trimmed(body.at+1,body.at+body.len-1);
            section=-1;
            for (size_t i=0;i<sizeof sections/sizeof sections[0];i++)
                if (match(tag,sections[i])) section=(int)i;
            if (section<0 || (seen & (1u<<section))) return 0;
            seen|=1u<<section;
            count=0;
            if (section==MENU) {
                p->afterMenu=s;
                if (s[-1]==L'\n') p->eol=eol;
            }
            continue;
        }
        const wchar_t *eq=wmemchr(body.at,L'=',body.len);
        if (section<0 || !eq || count>=sizeof keys/sizeof keys[0]) return 0;
        Span k=trimmed(body.at,eq), v=trimmed(eq+1,body.at+body.len);
        if (!k.len || k.len>100 || !v.len) return 0;
        if (v.at[0]==L'"' || v.at[v.len-1]==L'"') {
            if (v.len<3 || v.at[0]!=L'"' || v.at[v.len-1]!=L'"') return 0;
            ++v.at;
            v.len-=2;
        }
        if (v.len>=128) return 0;
        for (size_t j=0;j<count;j++) if (sameSpan(k,keys[j])) return 0;
        keys[count++]=k;
        int card=match(k,L"card_budget");
        if (card || match(k,L"stream_budget")) {
            if (section!=MENU || !validBudget(v,card)) return 0;
            if (card) p->card=v; else p->stream=v;
        } else if (section==META) {
            if (match(k,L"format")) format=match(v,L"larp-settings");
            if (match(k,L"version")) version=match(v,L"1");
        }
    }
    p->end=s;
    if (!p->eol) p->eol=L"\r\n";
    return format && version && (seen & ~(1u<<META));
}
static void copyBudget(wchar_t *dst, Span s) {
    if (!s.at || match(s,L"default")) wcscpy(dst,L"default");
    else { wmemcpy(dst,s.at,s.len); dst[s.len]=0; }
}
int readBudgets(const wchar_t *input, wchar_t card[32], wchar_t stream[32]) {
    Profile p;
    if (!card || !stream || card==stream || !parseProfile(input,&p)) return 0;
    copyBudget(card,p.card);
    copyBudget(stream,p.stream);
    return 1;
}
int patchProfile(const wchar_t *input, const wchar_t *stream, wchar_t *output, size_t capacity) {
    Profile p;
    if (!output || output==input || !stream ||
        (wcscmp(stream,L"2688") && wcscmp(stream,L"3072") && wcscmp(stream,L"default")) ||
        !parseProfile(input,&p)) return 0;
    typedef struct { Span old; const wchar_t *value; } Edit;
    Edit edits[3];
    size_t n=0;
    /* Colocar chaves ausentes após o cabeçalho, mantendo a terminação do
     * arquivo, mesmo se a última linha não terminar com uma quebra. */
    wchar_t add[96]={0};
    if (!p.card.at || !p.stream.at) {
        const wchar_t *at=p.afterMenu ? p.afterMenu : p.end;
        int newline=at[-1]==L'\n';
        if (!newline) wcscat(add,p.eol);
        if (!p.afterMenu) { wcscat(add,L"[menu]"); wcscat(add,p.eol); }
        if (!p.card.at) wcscat(add,L"card_budget = default");
        if (!p.stream.at) {
            if (!p.card.at) wcscat(add,p.eol);
            wcscat(add,L"stream_budget = ");
            wcscat(add,stream);
        }
        if (newline) wcscat(add,p.eol);
        edits[n++]=(Edit){{at,0},add};
    }
    if (p.card.at) edits[n++]=(Edit){p.card,L"default"};
    if (p.stream.at) edits[n++]=(Edit){p.stream,stream};
    if (n==2 && edits[0].old.at>edits[1].old.at) {
        Edit tmp=edits[0]; edits[0]=edits[1]; edits[1]=tmp;
    }
    size_t needed=(size_t)(p.end-input)+1;
    for (size_t i=0;i<n;i++) needed=needed-edits[i].old.len+wcslen(edits[i].value);
    if (capacity<needed) return 0;
    for (size_t i=0;i<n;i++) {
        Span s=edits[i].old;
        size_t prefix=(size_t)(s.at-input);
        wmemcpy(output,input,prefix);
        output+=prefix;
        wcscpy(output,edits[i].value);
        output+=wcslen(edits[i].value);
        input=s.at+s.len;
    }
    wcscpy(output,input);
    return 1;
}
