// SPDX-License-Identifier: GPL-3.0-or-later
#undef NDEBUG
#include <assert.h>
#include "../src/session.c"

typedef struct {
    HANDLE reader;
    App app;
    unsigned polls, empty;
} Reader;

static void observe(Reader *r,unsigned interval){
    DWORD got=0;
    assert(consume(&r->app,r->reader,pollBlocks(interval),&got));
    ++r->polls;
    if(!got)++r->empty;
}

static ULONGLONG stampSeconds(const char *line,size_t length){
    unsigned y,m,d,h,minute,second;
    char iso[20]={0};
    if(length<20)return 0;
    memcpy(iso,line,19);
    if(sscanf(iso,"%4u-%2u-%2uT%2u:%2u:%2u",&y,&m,&d,&h,&minute,&second)!=6)return 0;
    SYSTEMTIME st={.wYear=(WORD)y,.wMonth=(WORD)m,.wDay=(WORD)d,.wHour=(WORD)h,
                   .wMinute=(WORD)minute,.wSecond=(WORD)second};
    FILETIME t;
    return SystemTimeToFileTime(&st,&t)?filetime14(t)/10000000:0;
}

static void replay(const wchar_t *path){
    FILE *src=_wfopen(path,L"rb");
    assert(src && !fseek(src,0,SEEK_END));
    long size=ftell(src);
    assert(size>0 && size<=64*1024*1024);
    char *bytes=malloc((size_t)size);assert(bytes);
    rewind(src);assert(fread(bytes,1,(size_t)size,src)==(size_t)size);fclose(src);
    wchar_t tempdir[MAX_PATH],tmp[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,tempdir)>0 && GetTempFileNameW(tempdir,L"nxp",0,tmp));
    HANDLE writer=CreateFileW(tmp,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,TRUNCATE_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    assert(writer!=INVALID_HANDLE_VALUE);
    Reader *both=calloc(2,sizeof(*both));assert(both);
    for(unsigned i=0;i<2;i++){
        both[i].reader=CreateFileW(tmp,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
        assert(both[i].reader!=INVALID_HANDLE_VALUE);
    }
    ULONGLONG start=0,elapsed=0;
    for(size_t pos=0;pos<(size_t)size;){
        char *end=memchr(bytes+pos,'\n',(size_t)size-pos);
        size_t len=end?(size_t)(end-(bytes+pos))+1:(size_t)size-pos;
        ULONGLONG at=stampSeconds(bytes+pos,len);
        if(!start && at)start=at;
        while(at>start && elapsed<at-start){
            ++elapsed;
            observe(&both[0],FOREGROUND_POLL_MS);
            if(elapsed%(HIDDEN_POLL_MS/1000)==0)observe(&both[1],HIDDEN_POLL_MS);
        }
        DWORD n;
        assert(WriteFile(writer,bytes+pos,(DWORD)len,&n,NULL) && n==len);
        pos+=len;
    }
    CloseHandle(writer);
    for(unsigned i=0;i<2;i++){
        assert(consume(&both[i].app,both[i].reader,1064,NULL));
        LARGE_INTEGER offset,zero={0};
        assert(SetFilePointerEx(both[i].reader,zero,&offset,FILE_CURRENT) && offset.QuadPart==size);
        fluxo_end(&both[i].app.flow);
        CloseHandle(both[i].reader);
    }
    assert(both[0].app.flow.amostras>0);
    assert(!memcmp(&both[0].app.flow,&both[1].app.flow,sizeof(Fluxo)));
    assert(both[0].app.seq==both[1].app.seq && !memcmp(both[0].app.series,both[1].app.series,sizeof(both[0].app.series)));
    assert(both[1].polls<both[0].polls);
    printf("Replay bytes=%ld windows=%u periodicPolls=%u->%u empty=%u->%u peak=%.1f ms\n",
           size,both[0].app.seq,both[0].polls,both[1].polls,both[0].empty,both[1].empty,both[0].app.flow.picoMs);
    free(bytes);free(both);assert(DeleteFileW(tmp));
}

int wmain(int argc,wchar_t **argv){
    assert(argc>=2);
    assert(pollInterval(0,0)==1000 && pollInterval(0,1)==1000);
    assert(pollInterval(1,0)==5000 && pollInterval(1,1)==1000);
    assert(5*pollBlocks(1000)==pollBlocks(5000));
    for(int i=1;i<argc;i++)replay(argv[i]);
    return 0;
}
