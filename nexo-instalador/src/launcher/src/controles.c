// SPDX-License-Identifier: GPL-3.0-or-later
// Conversão independente entre eventos da janela do NEXO e a sintaxe de
// controls.ini da PLAY 020.1. Este módulo não recebe eventos globais.
#include "controles.h"
#include <stdio.h>

#define CNT(a) (sizeof(a) / sizeof((a)[0]))

typedef struct {
    const wchar_t *name, *alias, *other, *classic, *modern;
} Acao;

/* Nomes de interoperabilidade na ordem das linhas BINDING de controles.inc.
 * Alguns nomes antigos descrevem o botão em vez da ação no jogo atual. */
static const Acao acoes[] = {
    {L"move_up", L"moveup", NULL, L"W", L"W"},
    {L"move_down", L"movedown", NULL, L"S", L"S"},
    {L"move_left", L"moveleft", NULL, L"A", L"A"},
    {L"move_right", L"moveright", NULL, L"D", L"D"},
    {L"sprint", L"a", NULL, L"Space", L"Shift"},
    {L"jump", L"x", NULL, L"B", L"Space"},
    {L"reload", L"b", NULL, L"Ctrl", L"R"},
    {L"enter_vehicle", L"y", NULL, L"F, E", L"F"},
    {L"interact", NULL, NULL, L"none", L"E"},
    {L"weapon_wheel", L"lb", NULL, L"Tab", L"Tab"},
    {L"cover", L"rb", NULL, L"Q, Mouse3", L"Q"},
    {L"crouch", L"ls", NULL, L"Shift", L"Ctrl"},
    {L"look_behind", L"rs", NULL, L"C", L"C"},
    {L"focus", NULL, NULL, L"CapsLock", L"CapsLock"},
    {L"menu", L"start", NULL, L"Esc", L"Esc"},
    {L"view", L"back", L"select", L"V, M", L"V"},
    {L"dpad_up", L"dpadup", NULL, L"Up, T", L"Up"},
    {L"dpad_down", L"dpaddown", NULL, L"Down", L"Down"},
    {L"dpad_left", L"dpadleft", NULL, L"Left", L"Left"},
    {L"dpad_right", L"dpadright", NULL, L"Right", L"Right"},
    {L"shoot_key", L"rt", NULL, L"X", L"X"},
    {L"aim_key", L"lt", NULL, L"Z", L"Z"},
    {L"handbrake", NULL, NULL, L"Space", L"Space"},
    {L"right_stick_mouse", L"rightstickmouse", NULL, L"Alt", L"Alt"},
    {L"right_stick_up", L"rightstickup", NULL, L"I", L"I"},
    {L"right_stick_down", L"rightstickdown", NULL, L"K", L"K"},
    {L"right_stick_left", L"rightstickleft", NULL, L"J", L"J"},
    {L"right_stick_right", L"rightstickright", NULL, L"L", L"L"},
    {L"walk", NULL, NULL, L"G", L"none"},
    {L"horn", NULL, NULL, L"G", L"none"},
    {L"radio_wheel", NULL, NULL, L"Q", L"none"},
    {L"headlights", NULL, NULL, L"H", L"none"},
    {L"left_stick_drag", NULL, NULL, L"Mouse4", L"none"},
    {L"right_stick_drag", NULL, NULL, L"R, Mouse5", L"none"},
    {L"flight_throttle_up", L"flightthrottleup", NULL, L"W, NumAdd", L"none"},
    {L"flight_throttle_down", L"flightthrottledown", NULL, L"S, NumSubtract", L"none"},
    {L"flight_yaw_left", L"flightyawleft", NULL, L"A, Num7", L"none"},
    {L"flight_yaw_right", L"flightyawright", NULL, L"D, Num9", L"none"},
    {L"flight_pitch_down", L"flightpitchdown", NULL, L"Num8, I", L"none"},
    {L"flight_pitch_up", L"flightpitchup", NULL, L"Num5, K", L"none"},
    {L"flight_roll_left", L"flightrollleft", NULL, L"Num4, J", L"none"},
    {L"flight_roll_right", L"flightrollright", NULL, L"Num6, L", L"none"},
    {L"flight_fire", L"flightfire", NULL, L"Space, Num0", L"none"},
    {L"flight_gear", L"flightgear", NULL, L"G", L"none"},
};
_Static_assert(CNT(acoes) == CONTROLE_ACOES, "Quantidade de teclas incorreta");

typedef struct { unsigned vk; const wchar_t *name; } Tecla;
static const Tecla teclas[] = {
    {0x01,L"Mouse1"},{0x02,L"Mouse2"},{0x04,L"Mouse3"},{0x05,L"Mouse4"},{0x06,L"Mouse5"},
    {0x08,L"Backspace"},{0x09,L"Tab"},{0x0D,L"Enter"},{0x10,L"Shift"},{0x11,L"Ctrl"},
    {0x12,L"Alt"},{0x14,L"CapsLock"},{0x1B,L"Esc"},{0x20,L"Space"},{0x21,L"PageUp"},
    {0x22,L"PageDown"},{0x23,L"End"},{0x24,L"Home"},{0x25,L"Left"},{0x26,L"Up"},
    {0x27,L"Right"},{0x28,L"Down"},{0x2D,L"Insert"},{0x2E,L"Delete"},
    {0x6A,L"NumMultiply"},{0x6B,L"NumAdd"},{0x6D,L"NumSubtract"},{0x6E,L"NumDecimal"},
    {0x6F,L"NumDivide"},{0xA0,L"LShift"},{0xA1,L"RShift"},{0xA2,L"LCtrl"},{0xA3,L"RCtrl"},
    {0xA4,L"LAlt"},{0xA5,L"RAlt"},{0xBA,L"Semicolon"},{0xBB,L"Equals"},{0xBC,L"Comma"},
    {0xBD,L"Minus"},{0xBE,L"Period"},{0xBF,L"Slash"},{0xC0,L"Grave"},
    {0xDB,L"LBracket"},{0xDC,L"Backslash"},{0xDD,L"RBracket"},{0xDE,L"Quote"}
};
static const Tecla aliases[] = {
    {1,L"LMB"},{1,L"LeftMouse"},{2,L"RMB"},{2,L"RightMouse"},{4,L"MMB"},
    {5,L"XButton1"},{6,L"XButton2"},{8,L"Back"},{0x0D,L"Return"},{0x11,L"Control"},
    {0x12,L"Menu"},{0x14,L"Caps"},{0x1B,L"Escape"},{0x20,L"Spacebar"},
    {0x21,L"PgUp"},{0x22,L"PgDn"},{0x25,L"Arrow_Left"},{0x26,L"Arrow_Up"},
    {0x27,L"Arrow_Right"},{0x28,L"Arrow_Down"},{0x2D,L"Ins"},{0x2E,L"Del"},
    {0x6A,L"NumPadMultiply"},{0x6A,L"Num*"},{0x6B,L"NumPadAdd"},{0x6B,L"NumPlus"},
    {0x6B,L"Num+"},{0x6D,L"NumPadSubtract"},{0x6D,L"NumMinus"},{0x6D,L"Num-"},
    {0x6E,L"NumPadDecimal"},{0x6E,L"Num."},{0x6F,L"NumPadDivide"},{0x6F,L"Num/"},
    {0xA0,L"Left_Shift"},{0xA0,L"LeftShift"},{0xA1,L"Right_Shift"},{0xA1,L"RightShift"},
    {0xA2,L"LControl"},{0xA2,L"Left_Ctrl"},{0xA2,L"LeftCtrl"},{0xA3,L"RControl"},
    {0xA3,L"Right_Ctrl"},{0xA3,L"RightCtrl"},{0xA4,L"LMenu"},{0xA4,L"Left_Alt"},
    {0xA4,L"LeftAlt"},{0xA5,L"RMenu"},{0xA5,L"Right_Alt"},{0xA5,L"RightAlt"},
    {0xBB,L"Plus"},{0xBB,L"="},{0xBD,L"-"},{0xBE,L"."},{0xBE,L"Dot"},{0xBF,L"/"},
    {0xC0,L"Tilde"},{0xC0,L"\x60"},{0xDB,L"["},{0xDC,L"\\"},{0xDD,L"]"},{0xDE,L"'"}
};
static wchar_t upper(wchar_t v) {return v>=L'a'&&v<=L'z' ? (wchar_t)(v-32) : v;}
static int igual(const wchar_t *a,const wchar_t *b) {
    if(!a || !b) return 0;
    while (*a && upper(*a)==upper(*b)) { a++; b++; }
    return !*a && !*b;
}
static int digito(wchar_t v) {return v>=L'0' && v<=L'9';}
static int espaco(wchar_t v) {return v==L' ' || v==L'\t';}
static int texto(const wchar_t *input,wchar_t *tmp) {
    if(!input) return 0;
    size_t n=0;
    while(input[n]) {
        if (n>=CONTROLE_TEXTO-1 || (input[n]<32 && input[n]!=9) || input[n]>126) return 0;
        n++;
    }
    while(n && espaco(*input)) { input++; n--; }
    while(n && espaco(input[n-1])) n--;
    if(!n) return 0;
    wmemcpy(tmp,input,n);
    tmp[n]=0;
    return 1;
}
static int codigo(const wchar_t *s) {
    size_t n=wcslen(s);
    if(!n) return 0;
    wchar_t c=upper(*s);
    if(n==1 && (digito(c) || (c>=L'A' && c<=L'Z'))) return (int)c;
    if(n>2 && n<=4 && c==L'0' && upper(s[1])==L'X') {
        int x=0;
        for(size_t k=2;k<n;k++){
            wchar_t v=upper(s[k]);
            if(digito(v)) x=x*16+(int)(v-L'0');
            else if(v>=L'A' && v<=L'F') x=x*16+(int)(v-L'A')+10;
            else return 0;
        }
        return x;
    }
    if(c==L'F' && n==2 && s[1]>L'0' && digito(s[1])) return (int)(s[1]-L'0')+0x6F;
    if(c==L'F' && n==3 && s[1]==L'1' && s[2]>=L'0' && s[2]<=L'2') return (int)(s[2]-L'0')+0x79;
    if((n==4 || n==7) && digito(s[n-1])){
        wchar_t prefix[7];
        wmemcpy(prefix,s,n-1);
        prefix[n-1]=0;
        if(igual(prefix,L"Num")||igual(prefix,L"NumPad"))return 0x60+(int)(s[n-1]-L'0');
    }
    for(size_t i=0;i<CNT(teclas);i++) if(igual(s,teclas[i].name))return (int)teclas[i].vk;
    for(size_t i=0;i<CNT(aliases);i++) if(igual(s,aliases[i].name))return (int)aliases[i].vk;
    return 0;
}
static int nome(unsigned vk, wchar_t *out) {
    if(!out || !vk || vk==0x79 || vk>=0xFF) return 0;
    if((vk>='A'&&vk<='Z') || (vk>='0'&&vk<='9')){out[0]=(wchar_t)vk;out[1]=0;return 1;}
    if(vk>=0x60 && vk<=0x69)return swprintf(out,16,L"Num%u",vk-0x60)>0;
    if(vk>=0x70 && vk<=0x7B)return swprintf(out,16,L"F%u",vk-0x6F)>0;
    for(size_t i=0;i<CNT(teclas);i++) if(teclas[i].vk==vk){wcscpy(out,teclas[i].name);return 1;}
    return swprintf(out,16,L"0x%02X",vk)>0;
}
int controleKey(unsigned vk,unsigned modifiers,wchar_t *out) {
    // O motor aceita teclas alternativas, nunca modificadores em conjunto.
    (void)modifiers;
    if(!out || vk==0x1B) return 0;
    if(vk==0x2E){wcscpy(out,L"none");return 1;}
    if(vk>=0xA0 && vk<=0xA5)vk=0x10+(vk-0xA0)/2;
    return nome(vk,out);
}
int controleNormalizar(const wchar_t *bind,wchar_t *out){
    wchar_t tmp[CONTROLE_TEXTO], result[CONTROLE_TEXTO];
    if(!out || !texto(bind,tmp))return 0;
    if(igual(tmp,L"none") || igual(tmp,L"unbound")) { wcscpy(out,L"none");return 1; }
    size_t usados=0;
    for(wchar_t *p=tmp;;){
        wchar_t *next=wcschr(p,L',');
        if(next)*next++=0;
        while(espaco(*p))p++;
        size_t n=wcslen(p);
        while(n && espaco(p[n-1]))p[--n]=0;
        wchar_t key[16];
        if(!nome((unsigned)codigo(p),key))return 0;
        n=wcslen(key);
        if(usados+(usados?2:0)+n>=CONTROLE_TEXTO)return 0;
        if(usados){result[usados++]=L','; result[usados++]=L' ';}
        wmemcpy(result+usados,key,n+1);usados+=n;
        if(!next)break;
        p=next;
    }
    wcscpy(out,result);return 1;
}
int controleValid(const wchar_t *bind){
    wchar_t tmp[CONTROLE_TEXTO];return controleNormalizar(bind,tmp);
}
const wchar_t *controleCanonico(const wchar_t *key){
    static const wchar_t *const opts[]={
        L"profile",L"enabled",L"sensitivity",L"invert_y",L"wheel_invert",L"vehicle_auto_center",L"keyboard_driving"
    };
    if(igual(key,L"mouse_sensitivity"))return L"sensitivity";
    for(size_t i=0;i<CNT(opts);i++)if(igual(key,opts[i]))return opts[i];
    for(size_t i=0;i<CNT(acoes);i++){
        const Acao *a=acoes+i;
        if(igual(key,a->name)||igual(key,a->alias)||igual(key,a->other))return a->name;
    }
    return NULL;
}
static int sensibilidade(const wchar_t *s,wchar_t *out) {
    // Centésimos independentes do separador decimal configurado no Windows.
    unsigned base=0,fracao=0,casas=0,temNumero=0,arredonda=0;
    while(digito(*s)) {
        base=base*10+(unsigned)(*s++-L'0');
        if(base>10)return 0;
        temNumero=1;
    }
    if(*s==L'.'||*s==L','){
        s++;
        while(digito(*s)){
            unsigned d=(unsigned)(*s++-L'0');
            if(casas<2)fracao=fracao*10+d;
            else if(casas==2)arredonda=d>=5;
            if(base==10 && d)return 0;
            casas++;temNumero=1;
        }
    }
    if(!temNumero||*s)return 0;
    if(casas==1)fracao*=10;
    unsigned total=base*100+fracao;
    if(total<5 || total>1000)return 0;
    total+=arredonda;
    return swprintf(out,CONTROLE_TEXTO,L"%u.%02u",total/100,total%100)>0;
}
int controleValor(const wchar_t *key,const wchar_t *input,wchar_t *out) {
    const wchar_t *k=controleCanonico(key);
    wchar_t tmp[CONTROLE_TEXTO];
    if(!out || !k || !texto(input,tmp))return 0;
    const wchar_t *v=NULL;
    if(igual(k,L"profile")){
        if(igual(tmp,L"classic"))v=L"classic";
        else if(igual(tmp,L"modern")||igual(tmp,L"default"))v=L"modern";
        else if(igual(tmp,L"custom"))v=L"custom";
    }else if(igual(k,L"sensitivity"))return sensibilidade(tmp,out);
    else if(igual(k,L"enabled")||igual(k,L"invert_y")||igual(k,L"wheel_invert")||
            igual(k,L"keyboard_driving")||igual(k,L"vehicle_auto_center")){
        if(igual(tmp,L"1")||igual(tmp,L"on")||igual(tmp,L"true")||igual(tmp,L"yes"))v=L"1";
        else if(igual(tmp,L"0")||igual(tmp,L"off")||igual(tmp,L"false")||igual(tmp,L"no"))v=L"0";
        else if(igual(k,L"vehicle_auto_center")&&(igual(tmp,L"auto")||igual(tmp,L"pc")||igual(tmp,L"delay")))v=L"auto";
    }else return controleNormalizar(tmp,out);
    if(!v)return 0;
    wcscpy(out,v);return 1;
}
void controlePerfil(int profile,wchar_t bindings[44][128]){
    if(!bindings || (profile!=0 && profile!=1))return;
    for(size_t i=0;i<CNT(acoes);i++)wcscpy(bindings[i],profile?acoes[i].modern:acoes[i].classic);
}
int controleIdentificar(wchar_t bindings[44][128]){
    int classic=1,modern=1;
    if(!bindings)return 2;
    for(size_t i=0;i<CNT(acoes);i++){
        wchar_t normalized[CONTROLE_TEXTO];
        if(!controleNormalizar(bindings[i],normalized))return 2;
        if(!igual(acoes[i].classic,normalized))classic=0;
        if(!igual(acoes[i].modern,normalized))modern=0;
        if(!classic&&!modern)return 2;
    }
    return classic?0:1;
}
