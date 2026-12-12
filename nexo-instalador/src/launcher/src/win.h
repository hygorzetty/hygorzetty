#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define COBJMACROS
#include <windows.h>
#include <stdio.h>
#include "nexo.h"
extern wchar_t home[PATHN],logs[PATHN],extraRoot[PATHN];
extern HANDLE child;
int initPaths(App *s);
int saveConfig(App *s);
void browse(App *s,HWND hwnd,int what);
int startSession(App *s,HWND hwnd);
void tickSession(App *s,unsigned interval);
void endSession(App *s);
void releaseSession(void);
void prepareMotor(App *s,HWND w);
void openLogs(HWND hwnd);
void showHelp(HWND hwnd,int engine);
int storePanel(App *s);
int verifySelf12(const wchar_t *expected);
int preflight12(App *s);
void selectMemory12(App *s,HWND w);
void report12(App *s,HWND w);
int migrate12(void);
int panelTool(App *s,HWND w,int i);
void applyLive(App *s,HWND w);
