// SPDX-License-Identifier: GPL-3.0-or-later
#include "../clock.h"
#include "../ranking.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    Clock c={.previous=0xfffffff0u}; assert(clock_update(&c,0x10)==32);
    Timer t={.preset=60}; timer_reset(&t); timer_toggle(&t,100);
    assert(timer_tick(&t,100+10*SECOND)==0); assert(t.remaining==50*SECOND);
    timer_toggle(&t,100+10*SECOND); assert(!t.running);
    timer_toggle(&t,100+80*SECOND); assert(timer_tick(&t,100+130*SECOND)==1);
    assert(t.expired && t.remaining==0); assert(timer_tick(&t,100+131*SECOND)==0);
    timer_toggle(&t,100+140*SECOND); assert(t.running && t.remaining==60*SECOND);
    timer_reset(&t); timer_adjust(&t,-10000); assert(t.preset==1);
    timer_adjust(&t,10000); assert(t.preset==MAX_SECONDS);
    Metro m={.bpm=137,.meter=4}; metro_start(&m,5);
    assert(metro_tick(&m,5)==0); assert(metro_tick(&m,6)==-1);
    for(uint64_t n=1;n<10000;n++){
        uint64_t at=5+(n*60*SECOND+136)/137;
        assert(metro_tick(&m,at-1)==-1);
        assert(metro_tick(&m,at)==(int)(n%4));
    }
    metro_bpm(&m,500,700); assert(m.bpm==300); assert(metro_tick(&m,700)==0);
    assert(metro_tick(&m,700+2*SECOND)==2);
    metro_stop(&m); assert(metro_tick(&m,1234567)==-1);
    Stopwatch s={0};
    assert(stopwatch_elapsed(&s,0)==0);
    stopwatch_toggle(&s,3*SECOND);
    assert(stopwatch_elapsed(&s,13*SECOND)==10*SECOND);
    stopwatch_toggle(&s,13*SECOND);
    assert(stopwatch_elapsed(&s,20*SECOND)==10*SECOND);
    stopwatch_toggle(&s,20*SECOND);
    assert(stopwatch_elapsed(&s,21*SECOND)==11*SECOND);
    stopwatch_reset(&s);
    assert(!s.running && stopwatch_elapsed(&s,30*SECOND)==0);
    Ranking r; ranking_init(&r); assert(ranking_valid(&r));
    uint32_t ids[12];
    for(unsigned j=0;j<12;j++){
        ids[j]=ranking_begin(&r);
        assert(ranking_upsert(&r,(RankEntry){.id=ids[j],.duration=(j+1)*SECOND,.date=20261230,.clock=225301}));
    }
    assert(r.count==10&&ranking_valid(&r));
    assert(r.entries[0].duration==12*SECOND&&r.entries[9].duration==3*SECOND);
    assert(ranking_upsert(&r,(RankEntry){.id=ids[3],.duration=20*SECOND,.date=20261230,.clock=225900}));
    assert(r.count==10&&r.entries[0].id==ids[3]&&r.entries[0].duration==20*SECOND);
    assert(ranking_valid(&r));
    uint32_t id=ranking_begin(&r);
    assert(!ranking_upsert(&r,(RankEntry){.id=id,.duration=SECOND}));
    assert(r.count==10&&ranking_valid(&r));
    puts("timer, stopwatch, ranking, wrap, bounds, beat precision: OK");
}
