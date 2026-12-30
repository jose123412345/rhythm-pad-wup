// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef RHYTHM_RANKING_H
#define RHYTHM_RANKING_H
#include <stdint.h>
#define RANK_LIMIT 10
#define RANK_MAGIC 0x52485031u
typedef struct { uint64_t duration; uint32_t date, clock, id, reserved; } RankEntry;
typedef struct { uint32_t magic, count, next_id, reserved; RankEntry entries[RANK_LIMIT]; } Ranking;
static inline void ranking_init(Ranking *r) {
    *r = (Ranking){.magic=RANK_MAGIC,.next_id=1};
}
static inline int ranking_valid(const Ranking *r) {
    if(r->magic!=RANK_MAGIC||r->count>RANK_LIMIT||!r->next_id)return 0;
    for(unsigned i=0;i<r->count;i++){
        const RankEntry *e=&r->entries[i];
        if(!e->id||e->id>=r->next_id||!e->duration)return 0;
        if(i&&r->entries[i-1].duration<e->duration)return 0;
        for(unsigned j=0;j<i;j++)if(r->entries[j].id==e->id)return 0;
    }
    return 1;
}
static inline uint32_t ranking_begin(Ranking *r) { return r->next_id++; }
// A resumed stopwatch replaces its earlier entry, rather than duplicating a session.
static inline int ranking_upsert(Ranking *r, RankEntry e) {
    if(!e.id||!e.duration)return 0;
    for(unsigned i=0;i<r->count;i++)if(r->entries[i].id==e.id){
        for(unsigned j=i+1;j<r->count;j++)r->entries[j-1]=r->entries[j];
        r->count--; break;
    }
    unsigned pos=0;
    while(pos<r->count&&(r->entries[pos].duration>e.duration||
        (r->entries[pos].duration==e.duration&&r->entries[pos].id<e.id)))pos++;
    if(pos>=RANK_LIMIT)return 0;
    if(r->count<RANK_LIMIT)r->count++;
    for(unsigned j=r->count-1;j>pos;j--)r->entries[j]=r->entries[j-1];
    r->entries[pos]=e;
    return 1;
}
#endif
