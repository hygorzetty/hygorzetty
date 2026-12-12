#ifndef NEXO_H
#define NEXO_H
#include <stddef.h>
#include <wchar.h>
#include "fluxo.h"
#include "painel.h"
#define LEN(a) (sizeof(a)/sizeof((a)[0]))
#define PATHN 1024
#define WW 988
#define HH 648
typedef struct {int res, fps, fg, stream, lod;} Config;
enum {TAB_HOME=1, TAB_GRAPH, TAB_STATS, PICK_GAME, PICK_ENGINE, START, LOGS, LOADLOG, HELP, ENGINEINFO, RESET, MEMORY_PICK, DIAGNOSE, PROFILE=20, SET=50};
enum {RES,FPS,FG,STREAM,LOD,ROWS};
typedef struct { int id,x,y,w,h; } Hit;
typedef struct {
    Config c;
    Panel panel;
    int category,page,binding,ready11,queued,waiting,applied,modeActive;
    int tab,hover,focus,down,count;
    Hit hit[64];
    int installed,gameOK,extra,running,history,session,issued,logerror,portable;
    unsigned code,seconds;
    wchar_t title[PATHN],root[PATHN],last[120],note[200];
    Fluxo flow;
    double series[60];
    unsigned seq;
} App;
extern const Config presets[3];
extern const int limits[ROWS];
extern const wchar_t *const choices[ROWS][4];
int getoptN(const Config *c,int row);
int setoptN(Config *c,int row,int val);
int profile(const Config *c);
int command(wchar_t *cmd,size_t cap,const wchar_t *exe,const wchar_t *title,const Config *c);
int isGame(const wchar_t *s);
int manifestMatches(const char *s, const char *hash, int extra);
const wchar_t *fgMode(int v);
void draw(App *s);
int hitAt(const App *s,int x,int y);
// Coordenadas de desenho em unidades lógicas. Cores 0xRRGGBB.
void box(int x,int y,int w,int h,int r,unsigned color);
void stroke(int x,int y,int x2,int y2,int weight,unsigned color);
void txt(int x,int y,int w,int h,int size,int weight,int align,unsigned color,const wchar_t *s);
void hero(void);
#endif
