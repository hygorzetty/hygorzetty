// SPDX-License-Identifier: GPL-3.0-or-later
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>
extern uint32_t victory020_step(uint32_t *, uint32_t, uint32_t, uint32_t, uint32_t);

typedef struct {
    uint32_t left, ctx[16], right;
    unsigned time_down, mem_down, up, minimum;
} Run;
static unsigned calls;

static void init(Run *r) {
    memset(r, 0, sizeof(*r));
    r->left = 173;
    r->right = 293;
    r->minimum = 100;
    assert(victory020_step(r->ctx,0,0,0,2)==100);
}

static uint32_t frames(Run *r, unsigned number, uint32_t dt, uint32_t pm, uint32_t draws, uint32_t flags) {
    while(number--) {
        unsigned prev = r->ctx[0];
        unsigned val = victory020_step(r->ctx, dt, draws, pm, flags);
        ++calls;
        assert(r->left == 173 && r->right == 293);
        assert(val == r->ctx[0] && val >= 60 && val <= 100);
        if (val < r->minimum) r->minimum = val;
        if (!(flags & 2)) {
            assert((prev == val) == (r->ctx[11] == 0));
            if (val != prev) {
                assert(r->ctx[10] >= 1000 && r->ctx[10] < 100000);
                assert(draws >= 1000 && dt >= 1000 && dt < 100000 && !(flags&1));
                switch(r->ctx[11]) {
                case 1: ++r->time_down; assert(prev == val+3); break;
                case 2: ++r->mem_down; assert(prev>val && prev<=val+4 && r->ctx[12]>=950); break;
                case 3: ++r->up; assert(prev<val && val<=prev+3 && r->ctx[12] && r->ctx[12]<=870); break;
                default: abort();
                }
            }
        } else assert(val==100 && r->ctx[11]==0);
    }
    return r->ctx[0];
}

static uint32_t rnd(void) {
    static uint32_t z=185542;
    z^=z<<13; z^=z>>17; z^=z<<5; return z;
}

int main(void) {
    Run r;
    uint32_t scale[16] = {0};
    unsigned i;
    assert(victory020_step(NULL,0,0,0,0)==100);
    assert(victory020_step(scale,25000,5000,800,0)==100);
    init(&r);
    assert(frames(&r,400,25000,800,4700,0)==100);
    assert(frames(&r,500,33333,790,4700,0)==100 && r.time_down==0);
    printf("25 and 33.333 ms: %u%% throughout\n",r.minimum);
    assert(frames(&r,1,88000,980,7000,0)==100);
    assert(frames(&r,120,25000,800,4700,0)==100);
    assert(frames(&r,1,1505800,1000,5000,0)==100);
    assert(frames(&r,250,46000,1000,5000,1)==100);
    assert(frames(&r,250,48000,1000,999,0)==100);
    assert(frames(&r,200,49000,800,4000,0)==100);
    assert(r.time_down == 1 && r.up == 1 && r.minimum == 97);
    printf("49 ms unchanged: %u trial, %u%% -> %u%%\n",r.time_down,r.minimum,r.ctx[0]);
    init(&r);
    for (i=0; i<300 && r.ctx[0]==100; ++i) frames(&r,1,44000,820,4500,0);
    assert(r.ctx[0]==97);
    assert(frames(&r,70,33000,800,5000,0)==97);
    assert(frames(&r,200,33000,800,5000,0)==100);
    printf("44 to 33 ms: minimum %u%%, recovered to %u%%\n",r.minimum,r.ctx[0]);
    init(&r);
    for (i=0; i<300 && r.ctx[0]==100; ++i) frames(&r,1,44000,820,4500,0);
    assert(r.ctx[0]==97);
    for (i=0; i<10; ++i) {
        assert(frames(&r,1,175000,820,4500,0)==97);
        assert(frames(&r,70,44000,820,4500,0)==97);
    }
    assert(r.time_down==1);
    init(&r);
    assert(frames(&r,600,25000,960,4500,0)==60);
    assert(r.mem_down==10 && r.time_down==0);
    assert(frames(&r,400,25000,890,4500,0)==60);
    assert(frames(&r,400,25000,0,4500,0)==60);
    assert(frames(&r,2600,33333,800,4500,0)==100);
    printf("96%% budget: %u%%. Recovered to %u%% at 30 FPS via %u increases\n",r.minimum,r.ctx[0],r.up);
    init(&r);
    for (i=0;i<500;++i) frames(&r,1,25000,i%20==1?1000:820,5000,0);
    assert(r.minimum == 100);
    init(&r);
    assert(frames(&r,100,25000,800,5100,0)==100);
    assert(frames(&r,100,25000,0,5100,0)==100);
    assert(frames(&r,1,UINT32_MAX,UINT32_MAX,UINT32_MAX,0)==100);
    for (i=0;i<200000;++i) {
        unsigned dt=1000+rnd()%99000;
        unsigned mode=rnd()%700;
        frames(&r,1,mode==28?UINT32_MAX:dt,rnd()%1150,mode==42?0:4300,mode<=1?2:(mode<=7?1:0));
    }
    init(&r);
    for (i=0; i<120000; ++i)
        frames(&r,1,1000,0,1000,0);
    assert(r.minimum==100);
    printf("OK: %u calls incl. 200000 deterministic random inputs\n",calls);
}
