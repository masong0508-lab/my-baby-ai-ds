#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "toy_match.h"
static Game ready(void){
 Game g={0};g.rng=0x12345678u;g.days=3;g.dollars=8;g.favors=2;
 g.unlocked=255;g.hunger=35;g.mood=75;g.energy=75;g.chaos=12;g.corruption=2;
 return g;
}
static void watch(ToyMatch *m){
 unsigned count=0,n=toy_match_length(m);
 assert(m->phase==MATCH_SHOW);
 for(unsigned i=0;i<n;i++){
  assert(toy_match_cue(m)==m->notes[i]);
  unsigned ticks=0;
  while(m->phase==MATCH_SHOW&&ticks++<60u)toy_match_tick(m);
  assert(ticks==36u&&m->phase==MATCH_GAP&&toy_match_cue(m)==-1);
  ticks=0;
  while(m->phase==MATCH_GAP&&ticks++<60u)toy_match_tick(m);
  assert(ticks==12u);
  count++;
 }
 assert(count==n&&m->phase==MATCH_INPUT&&m->index==0u&&toy_match_cue(m)==-1);
}
int main(void){
 ToyMatch m,other;
 Game g=ready(),before=g;
 assert(toy_match_start(&g,&m,1u));
 assert(toy_match_start(&g,&other,1u));
 assert(!memcmp(&m,&other,sizeof(m))&&!memcmp(&g,&before,sizeof(g)));
 assert(toy_match_pick(&g,&m,0)==MATCH_IGNORED);
 for(unsigned round=0;round<MATCH_ROUNDS;round++){
  assert(toy_match_length(&m)==round+2u);
  watch(&m);
  assert(toy_match_pick(&g,&m,-1)==MATCH_IGNORED);
  assert(toy_match_pick(&g,&m,4)==MATCH_IGNORED);
  for(unsigned j=0;j<round+2u;j++){
   int result=toy_match_pick(&g,&m,m.notes[j]);
   if(j<round+1u)assert(result==MATCH_CORRECT);
   else assert(result==(round==3u?MATCH_SUCCESS:MATCH_ROUND));
  }
  if(round<3u)assert(!memcmp(&g,&before,sizeof(g)));
 }
 assert(m.phase==MATCH_WON&&m.round==4u);
 assert(g.mood==84&&g.energy==69&&g.hunger==39&&g.chaos==8);
 assert(g.rng!=before.rng);
 before.mood=g.mood;before.energy=g.energy;before.hunger=g.hunger;before.chaos=g.chaos;before.rng=g.rng;
 assert(!memcmp(&g,&before,sizeof(g)));
 assert(toy_match_pick(&g,&m,0)==MATCH_IGNORED&&!toy_match_tick(&m));
 assert(!memcmp(&g,&before,sizeof(g)));
 g=ready();before=g;
 assert(toy_match_start(&g,&m,7u));watch(&m);
 uint8_t notes[MATCH_MAX_NOTES];memcpy(notes,m.notes,sizeof(notes));
 assert(toy_match_pick(&g,&m,(m.notes[0]+1)%4)==MATCH_MISS);
 assert(m.misses==1u&&m.round==0&&!memcmp(notes,m.notes,sizeof(notes)));
 watch(&m);assert(toy_match_pick(&g,&m,(m.notes[0]+1)%4)==MATCH_FAILURE);
 assert(m.phase==MATCH_LOST&&!memcmp(&g,&before,sizeof(g)));
 for(unsigned seed=0;seed<512u;seed++){
  assert(toy_match_start(&g,&m,seed));
  for(unsigned round=0;round<4u;round++){
   unsigned n=toy_match_length(&m);
   for(unsigned j=0;j<n;j++){
    assert(m.notes[j]<4u);if(j)assert(m.notes[j]!=m.notes[j-1]);
   }
   watch(&m);
   for(unsigned j=0;j<n;j++)toy_match_pick(&g,&m,m.notes[j]);
  }
  g=ready();
 }
 g=ready();g.hunger=70;before=g;
 assert(!toy_match_start(&g,&m,0u)&&m.phase==MATCH_IDLE&&!memcmp(&g,&before,sizeof(g)));
 g=ready();g.energy=24;assert(!toy_match_start(&g,&m,0u));
 g=ready();g.chaos=75;assert(!toy_match_start(&g,&m,0u));
 g=ready();g.mood=99;g.chaos=1;assert(toy_match_start(&g,&m,1u));
 for(unsigned round=0;round<4u;round++){watch(&m);unsigned n=toy_match_length(&m);for(unsigned j=0;j<n;j++)toy_match_pick(&g,&m,m.notes[j]);}
 assert(g.mood==100&&g.chaos==0);
 puts("PASS: Toy Match sequences, exact timing, retries, 512 seeds, care limits, one-time reward and unchanged economy");
 return 0;
}
