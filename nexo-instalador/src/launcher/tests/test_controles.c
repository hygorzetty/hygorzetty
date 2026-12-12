// SPDX-License-Identifier: GPL-3.0-or-later
#include <stdio.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include "../src/controles.h"
#include "../src/painel.h"

static const Option rows[]={
#include "../src/controles.inc"
};
#define EQ(a,b) (wcscmp((a),(b))==0)
#define TAM(a) (sizeof(a)/sizeof((a)[0]))

static void valor(const wchar_t *key,const wchar_t *v,const wchar_t *esperado){
    wchar_t out[128]=L"anterior";
    if(esperado){
        assert(controleValor(key,v,out) && EQ(out,esperado));
        assert(controleValor(key,out,out) && EQ(out,esperado));
    }else assert(!controleValor(key,v,out) && EQ(out,L"anterior"));
}

static void opcoes(void){
    assert(TAM(rows)==CONTROLE_OPCOES+CONTROLE_ACOES);
    for(size_t i=0;i<TAM(rows);i++){
        const Option *o=rows+i;
        assert(o->file==(i<7?CONTROL:BINDING));
        assert(wcslen(o->label)<=30 && wcslen(o->tip)<=80);
        assert(controleCanonico(o->key) && EQ(controleCanonico(o->key),o->key));
        for(size_t j=0;j<i;j++)assert(!EQ(rows[j].key,o->key));
        if(i>=7)continue;
        const wchar_t *v=o->values,*caption=o->captions;
        int n=0;
        for(;;){
            size_t len=wcscspn(v,L"|"),des=wcscspn(caption,L"|");
            assert(len && len<128 && des);
            wchar_t opt[128];
            wmemcpy(opt,v,len);opt[len]=0;
            valor(o->key,opt,opt);
            n++;
            assert(!!v[len]==!!caption[des]);
            if(!v[len])break;
            v+=len+1;caption+=des+1;
        }
        if(i==2)assert(n==13);
    }
    valor(L"profile",L"default",L"modern");
    valor(L"profile",L"Classic  ",L"classic");
    valor(L"profile",L"personalizado",NULL);
    valor(L"enabled",L"YES",L"1");
    valor(L"enabled",L"ON",L"1");
    valor(L"wheel_invert",L"No",L"0");
    valor(L"invert_y",L"   True",L"1");
    valor(L"vehicle_auto_center",L"PC",L"auto");
    valor(L"vehicle_auto_center",L"DELAY",L"auto");
    valor(L"keyboard_driving",L"off",L"0");
    valor(L"enabled",L"auto",NULL);
    valor(L"sensitivity",L"0,25",L"0.25");
    valor(L"sensitivity",L"0002.605",L"2.61");
    valor(L"mouse_sensitivity",L".05",L"0.05");
    valor(L"sensitivity",L"10",L"10.00");
    valor(L"sensitivity",L"0.049",NULL);
    valor(L"sensitivity",L"10.0001",NULL);
    valor(L"sensitivity",L"9999999999",NULL);
    valor(L"sensitivity",L"0",NULL);
    valor(L"sensitivity",L"NaN",NULL);
    valor(L"sensitivity",L"inf",NULL);
    valor(L"sensitivity",L"1,5.0",NULL);
    valor(L"sensitivity",L"1\nprofile=modern",NULL);
    valor(NULL,L"1",NULL);valor(L"profile",NULL,NULL);
    valor(L"unknown",L"yes",NULL);
    assert(!controleValor(L"profile",L"classic",NULL));
}

static void perfis(void){
    wchar_t b[44][128],ant[44][128];
    controlePerfil(0,b);
    assert(controleIdentificar(b)==0);
    for(int i=0;i<44;i++)valor(rows[i+7].key,b[i],b[i]);
    assert(EQ(b[0],L"W") && EQ(b[4],L"Space") && EQ(b[5],L"B") && EQ(b[7],L"F, E"));
    assert(EQ(b[10],L"Q, Mouse3") && EQ(b[33],L"R, Mouse5") && EQ(b[43],L"G"));
    assert(EQ(b[38],L"Num8, I") && EQ(b[42],L"Space, Num0"));
    wcscpy(b[0],L"NumPad1, Mouse4");assert(controleIdentificar(b)==2);
    for(int i=0;i<44;i++)wcscpy(ant[i],b[i]);
    controlePerfil(2,b);controlePerfil(-1,b);controlePerfil(42,b);
    for(int i=0;i<44;i++)assert(EQ(ant[i],b[i]));
    controlePerfil(1,b);
    assert(controleIdentificar(b)==1);
    assert(EQ(b[4],L"Shift") && EQ(b[5],L"Space") && EQ(b[8],L"E"));
    for(int i=0;i<44;i++)valor(rows[i+7].key,b[i],b[i]);
    for(int i=28;i<44;i++)assert(EQ(b[i],L"none"));
    assert(EQ(controleCanonico(L"SeLeCt"),L"view") && EQ(controleCanonico(L"LS"),L"crouch"));
    assert(EQ(controleCanonico(L"flightthrottleup"),L"flight_throttle_up"));
    assert(!controleCanonico(NULL) && !controleCanonico(L"INVALID"));
    assert(controleIdentificar(NULL)==2);
    controlePerfil(1,NULL);
}

static void teclas(void){
    wchar_t b[128]=L"Z",val[128];
    assert(!controleKey(0x1b,0,b) && EQ(b,L"Z"));
    assert(!controleKey(0x79,0,b) && EQ(b,L"Z"));
    assert(controleKey(0x2e,0,b) && EQ(b,L"none"));
    assert(controleKey(0xA1,0,b) && EQ(b,L"Shift"));
    assert(controleKey(0xA2,0,b) && EQ(b,L"Ctrl"));
    assert(controleKey(0xA5,0,b) && EQ(b,L"Alt"));
    assert(controleKey('S',1,b) && EQ(b,L"S"));
    assert(controleKey(0x05,0,b) && EQ(b,L"Mouse4"));
    assert(controleKey(0x06,0,b) && EQ(b,L"Mouse5"));
    assert(!controleKey(0x01,0,NULL));
    for(unsigned vk=0;vk<=260;vk++){
        int allowed=vk && vk!=0x1b && vk!=0x79 && vk<255;
        assert(controleKey(vk,0,b)==allowed);
        if(allowed)assert(controleNormalizar(b,val) && EQ(val,b));
    }
    valor(L"move_up",L"arrow_UP,  w, leftctrl",L"Up, W, LCtrl");
    valor(L"moveup",L"UNBOUND",L"none");
    valor(L"left_stick_drag",L"xbutton1",L"Mouse4");
    valor(L"right_stick_drag",L"R,  Mouse5",L"R, Mouse5");
    valor(L"RIGHTSTICKMOUSE",L"0x12",L"Alt");
    valor(L"enter_vehicle",L"0x46,0x45",L"F, E");
    valor(L"view",L"NUMPAD1, PgUp, Dot, Num-",L"Num1, PageUp, Period, NumSubtract");
    valor(L"menu",L"Escape",L"Esc");
    const wchar_t *bad[]={NULL,L"",L" ",L"W, ",L"X,,Y",L",X",L"Z,none",L"F10",L"0x79",L"F13",
        L"AA",L"0xGG",L"0x",L"0x00",L"0x100",L"Ctrl+S",L"W;foo",L"\r",L"T\nprofile=classic",L"W,无"};
    for(size_t i=0;i<TAM(bad);i++)assert(!controleValid(bad[i]));
    wchar_t longo[257];wmemset(longo,L'A',256);longo[256]=0;
    assert(!controleValid(longo));
    wcscpy(longo,L"Num-"); for(int i=0;i<15;i++)wcscat(longo,L",Num-");
    assert(!controleValid(longo)); /* A forma normalizada ultrapassaria o limite. */
}

int main(void){
    opcoes();perfis();teclas();
    puts("Controles OK. Sete ajustes, 44 ações, três perfis e eventos de teclado e mouse.");
    return 0;
}
