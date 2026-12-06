#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "toy_match.h"
static Game ready(void){
 Game g={0};g.rng=0x12345678u;g.days=3;g.dollars=8;g.favors=2;
 g.unlocked=255;g.hunger=35;g.mood=75;g.energy=75;g.chaos=12;g.corruption=2;
 return g;
}
static void watch(ToyMatch *m,unsigned length,unsigned show,unsigned gap){
 assert(m->phase==MATCH_SHOW&&toy_match_length(m)==length);
 for(unsigned i=0;i<length;i++){
  assert(toy_match_cue(m)==m->notes[i]);
  for(unsigned k=1;k<show;k++)assert(!toy_match_tick(m));
  assert(toy_match_tick(m)&&m->phase==MATCH_GAP&&toy_match_cue(m)==-1);
  for(unsigned k=1;k<gap;k++)assert(!toy_match_tick(m));
  assert(toy_match_tick(m));
 }
 assert(m->phase==MATCH_INPUT&&m->index==0u&&toy_match_cue(m)==-1);
}
int main(void){
 static const unsigned show[]={36,36,42,24},gap[]={12,12,14,10};
 unsigned completed=0;
 for(unsigned mode=0;mode<MATCH_MODE_COUNT;mode++)for(unsigned seed=0;seed<512u;seed++){
  Game g=ready(),before=g;ToyMatch m,copy;
  assert(toy_match_start_mode(&g,&m,seed,mode));
  assert(toy_match_start_mode(&g,&copy,seed,mode));
  assert(!memcmp(&copy,&m,sizeof(m))&&m.mode==mode);
  uint8_t old[MATCH_MAX_NOTES]={0};
  for(unsigned round=0;round<MATCH_ROUNDS;round++){
   unsigned n=round+(mode==MATCH_MODE_SPRINT?3u:2u);
   assert(toy_match_length(&m)==n);
   for(unsigned j=0;j<n;j++){
    assert(m.notes[j]<4u);
    if(j)assert(m.notes[j]!=m.notes[j-1u]);
    if(mode==MATCH_MODE_ECHO&&round&&j<n-1u)assert(m.notes[j]==old[j]);
   }
   memcpy(old,m.notes,sizeof(old));
   watch(&m,n,show[mode],gap[mode]);
   if(round==1u){
    unsigned first=mode==MATCH_MODE_REVERSE?n-1u:0u;
    assert(toy_match_pick(&g,&m,(m.notes[first]+1)%4)==MATCH_MISS);
    assert(m.misses==1u&&!memcmp(old,m.notes,sizeof(old)));
    watch(&m,n,show[mode],gap[mode]);
   }
   for(unsigned j=0;j<n;j++){
    unsigned index=mode==MATCH_MODE_REVERSE?n-1u-j:j;
    int event=toy_match_pick(&g,&m,m.notes[index]);
    assert(event==(j+1u<n?MATCH_CORRECT:round+1u<MATCH_ROUNDS?MATCH_ROUND:MATCH_SUCCESS));
   }
   if(round+1u<MATCH_ROUNDS)assert(!memcmp(&g,&before,sizeof(g)));
  }
  assert(m.phase==MATCH_WON&&m.round==4u&&toy_match_length(&m)==(mode==MATCH_MODE_SPRINT?6u:5u));
  assert(g.mood==84u&&g.energy==69u&&g.hunger==39u&&g.chaos==8u&&g.rng!=before.rng);
  before.mood=g.mood;before.energy=g.energy;before.hunger=g.hunger;before.chaos=g.chaos;before.rng=g.rng;
  assert(!memcmp(&g,&before,sizeof(g)));
  assert(toy_match_pick(&g,&m,0)==MATCH_IGNORED&&!toy_match_tick(&m));
  assert(!memcmp(&g,&before,sizeof(g)));completed++;
 }
 Game g=ready(),before=g;ToyMatch m;
 assert(!toy_match_start_mode(&g,&m,1u,MATCH_MODE_COUNT)&&m.phase==MATCH_IDLE);
 assert(!memcmp(&g,&before,sizeof(g)));
 assert(toy_match_start(&g,&m,1u)&&m.mode==MATCH_MODE_CLASSIC);
 for(unsigned mode=0;mode<MATCH_MODE_COUNT;mode++){
  unsigned n=mode==MATCH_MODE_SPRINT?3u:2u;
  assert(toy_match_start_mode(&g,&m,10u,mode));
  watch(&m,n,show[mode],gap[mode]);
  unsigned first=mode==MATCH_MODE_REVERSE?n-1u:0u;
  int wrong=(m.notes[first]+1)%4;
  assert(toy_match_pick(&g,&m,wrong)==MATCH_MISS);
  watch(&m,n,show[mode],gap[mode]);
  assert(toy_match_pick(&g,&m,wrong)==MATCH_FAILURE&&m.phase==MATCH_LOST);
  assert(!memcmp(&g,&before,sizeof(g)));
  g.hunger=70u;assert(!toy_match_start_mode(&g,&m,0u,mode));g=before;
 }
 puts("PASS: four Toy Match modes; 2048 complete seeded runs, exact timing, cumulative patterns, reverse order, repeat-on-miss, no economy or save mutation");
 return 0;
}
