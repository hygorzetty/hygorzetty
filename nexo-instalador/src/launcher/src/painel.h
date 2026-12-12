#pragma once
#include <wchar.h>
#include <stddef.h>
#define OP_MAX 208
#define OP_LEN 128
#define CAT_MAX 13
#define PG_SIZE 7
#define INI_CAP 64000
enum {SETTING=1, MENUFILE, CONTROL, BINDING, LOCAL, TOOL};
enum {WHOLE=10,EXCHANGE,LIVE};
enum {CAT=200,PREVIOUS=240,NEXT,RESETCAT,APPLY,RESETITEM,QUICK,CHOOSE=300,MINUS=600,PLUS=900,RESETONE=1200};
typedef struct {
    int file;
    const wchar_t *group,*key,*label,*values,*captions,*tip;
} Option;
typedef struct {
    wchar_t value[OP_MAX][OP_LEN];
    wchar_t mapa[OP_LEN],modeOld[OP_LEN],texOld[OP_LEN];
    int preset;
} Panel;
extern const Option options[];
extern const int optionCount;
extern const wchar_t *const categories[CAT_MAX];
int same(const wchar_t *a,const wchar_t *b);
int nth(const wchar_t *s,int n,wchar_t *v);
int optCount(int idx);
int opIndex(const wchar_t *key);
int opPick(const Panel *p,int i);
int opSet(Panel *p,int i,const wchar_t *value);
int opValue(Panel *p,int i,int index);
int opPage(int category,int page,int out[PG_SIZE]);
int opPrevNext(Panel *p,int i,int delta);
int opReset(Panel *p,int i);
void opDefault(Panel *p);
void opPreset(Panel *p,int preset);
int opPerformance(Panel *p);
const wchar_t *opGet(const Panel *p,const wchar_t *key);
int opRead(Panel *p,wchar_t *text,int kind,int *rejected);
int opWrite(const Panel *p,int kind,const Panel *previous,wchar_t *text,size_t cap);
int opLabel(const Panel *p,int i,wchar_t *label);
int opAdvice(Panel *p,unsigned mem,int fg,int wide,int rdna4);
int opLaunch(wchar_t *line,size_t cap,const wchar_t *engine,const wchar_t *title);
