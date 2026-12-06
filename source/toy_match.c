#include "toy_match.h"
#include <string.h>
static uint32_t advance(uint32_t seed){
 if(!seed)seed=0xA17u;
 seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
 return seed;
}
static int allowed(const Game *g){
 return g&&g->hunger<70u&&g->energy>=25u&&g->chaos<75u;
}
static uint8_t bounded(int n){return (uint8_t)(n<0?0:n>100?100:n);}
static unsigned cue_ticks(const ToyMatch *m){
 return m->mode==MATCH_MODE_SPRINT?24u:m->mode==MATCH_MODE_REVERSE?42u:36u;
}
static unsigned gap_ticks(const ToyMatch *m){
 return m->mode==MATCH_MODE_SPRINT?10u:m->mode==MATCH_MODE_REVERSE?14u:12u;
}
unsigned toy_match_length(const ToyMatch *m){
 unsigned round=m&&m->round<MATCH_ROUNDS?m->round:MATCH_ROUNDS-1u;
 return round+(m&&m->mode==MATCH_MODE_SPRINT?3u:2u);
}
static void show(ToyMatch *m){m->index=0;m->phase=MATCH_SHOW;m->ticks=(uint16_t)cue_ticks(m);}
static void new_round(ToyMatch *m){
 unsigned n=toy_match_length(m);
 /* Echo extends the remembered prefix; other modes generate a fresh
  * sequence each round. Keep the original Classic RNG trajectory. */
 unsigned start=m->mode==MATCH_MODE_ECHO&&m->round?n-1u:0u;
 for(unsigned i=start;i<n;i++){
  m->seed=advance(m->seed);
  unsigned toy=i?(m->notes[i-1u]+1u+(m->seed%3u))%4u:m->seed%4u;
  m->notes[i]=(uint8_t)toy;
 }
 show(m);
}
int toy_match_start_mode(const Game *g,ToyMatch *m,uint32_t seed,unsigned mode){
 if(!m)return 0;
 memset(m,0,sizeof(*m));
 if(!allowed(g)||mode>=MATCH_MODE_COUNT)return 0;
 m->mode=(uint8_t)mode;
 m->seed=seed^g->rng^(g->days*0x9e3779b9u);
 new_round(m);return 1;
}
int toy_match_start(const Game *g,ToyMatch *m,uint32_t seed){
 return toy_match_start_mode(g,m,seed,MATCH_MODE_CLASSIC);
}
int toy_match_cue(const ToyMatch *m){
 return m&&m->phase==MATCH_SHOW&&m->index<toy_match_length(m)?m->notes[m->index]:-1;
}
int toy_match_tick(ToyMatch *m){
 if(!m||(m->phase!=MATCH_SHOW&&m->phase!=MATCH_GAP))return 0;
 if(m->ticks&&--m->ticks)return 0;
 if(m->phase==MATCH_SHOW){m->phase=MATCH_GAP;m->ticks=(uint16_t)gap_ticks(m);}
 else if(++m->index<toy_match_length(m)){m->phase=MATCH_SHOW;m->ticks=(uint16_t)cue_ticks(m);}
 else{m->phase=MATCH_INPUT;m->index=0;}
 return 1;
}
int toy_match_pick(Game *g,ToyMatch *m,int toy){
 if(!g||!m||m->phase!=MATCH_INPUT||toy<0||toy>=4||
    m->index>=toy_match_length(m))return MATCH_IGNORED;
 /* The demonstrated order is unchanged; only Reverse expects it back-to-front. */
 unsigned expected=m->mode==MATCH_MODE_REVERSE?toy_match_length(m)-1u-m->index:m->index;
 if(toy!=m->notes[expected]){
  if(++m->misses>=2u){m->phase=MATCH_LOST;return MATCH_FAILURE;}
  show(m);return MATCH_MISS;
 }
 if(++m->index<toy_match_length(m))return MATCH_CORRECT;
 if(++m->round<MATCH_ROUNDS){new_round(m);return MATCH_ROUND;}
 if(!allowed(g)){m->phase=MATCH_LOST;return MATCH_FAILURE;}
 m->phase=MATCH_WON;
 g->mood=bounded((int)g->mood+9);g->chaos=bounded((int)g->chaos-4);
 g->energy=bounded((int)g->energy-6);g->hunger=bounded((int)g->hunger+4);
 g->rng=advance(g->rng);
 return MATCH_SUCCESS;
}
