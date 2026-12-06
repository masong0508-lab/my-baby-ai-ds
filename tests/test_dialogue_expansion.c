#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "dialogue.h"

static Game healthy(void){
 Game g={0};g.days=3;g.rng=0x12345678u;g.dollars=8;g.hunger=25;
 g.energy=85;g.mood=80;g.chaos=12;g.corruption=2;g.unlocked=255;
 return g;
}
static uint32_t advance(uint32_t x){
 if(!x)x=0xBADA551u;
 x^=x<<13;x^=x>>17;x^=x<<5;return x;
}
static void check_line(const char *s){
 assert(s&&strlen(s)>10u&&strlen(s)<=36u);
 for(unsigned j=0;s[j];j++)assert(s[j]>=32&&s[j]<=126);
}
static void check_variants(void){
 const char *seen[96];unsigned total=0;
 for(int intent=0;intent<6;intent++){
  Game g=healthy();
  g.hunger=(uint8_t)(intent==1?99:10);g.energy=(uint8_t)(intent==2?1:76);
  g.mood=(uint8_t)(intent==3?98:50);g.corruption=(uint8_t)(intent==4?98:3);
  g.chaos=(uint8_t)(intent==5?99:2);
  assert(dialogue_intent(&g,CHAT)==intent);
  unsigned start=total;
  for(unsigned i=0;i<4096u;i++){
   Game before=g;before.rng=advance(before.rng);
   const char *line=dialogue_reply(&g,CHAT);check_line(line);
   assert(!memcmp(&g,&before,sizeof(g)));
   unsigned j=start;while(j<total&&strcmp(line,seen[j]))j++;
   if(j==total){
    assert(total<96u&&total-start<16u);
    for(unsigned k=0;k<start;k++)assert(strcmp(line,seen[k]));
    seen[total++]=line;
   }
  }
  if(total-start!=16u)fprintf(stderr,"Intent %d has %u distinct replies; expected 16\n",intent,total-start);
  assert(total-start==16u);
 }
 assert(total==96u);
}
static void check_activity_memories(void){
 static const char *const keywords[]={"LULLABY","PEEKABOO","TOY MATCH","ECHO","REVERSE","SPRINT"};
 static const char fallback[]="FALLBACK";
 const char *seen[12];unsigned n=0;
 for(unsigned i=0;i<6u;i++)for(unsigned variant=0;variant<2u;variant++){
  /* Appended event IDs preserve the original six numeric values. */
  DialogueEvent event=(DialogueEvent)(7u+i);
  Game g=healthy();g.rng=variant<<16;Game before=g;
  DialogueMemory m;dialogue_memory_reset(&m,g.days);
  assert(dialogue_contextual_reply(&m,&g,CHAT,fallback)==fallback);
  dialogue_memory_event(&m,event,g.days);
  assert(m.count==1u&&m.recent[0].kind==7u+i);
  const char *line=dialogue_contextual_reply(&m,&g,CHAT,fallback);
  check_line(line);assert(strstr(line,keywords[i]));
  for(unsigned k=0;k<n;k++)assert(strcmp(line,seen[k]));
  seen[n++]=line;
  assert(dialogue_contextual_reply(&m,&g,CHAT,fallback)==fallback);
  dialogue_memory_event(&m,event,g.days);
  assert(m.count==1u);
  /* Current urgent needs defer, not invent or consume, an activity memory. */
  g.hunger=80;
  assert(dialogue_contextual_reply(&m,&g,CHAT,fallback)==fallback);
  g=before;assert(strstr(dialogue_contextual_reply(&m,&g,CHAT,fallback),keywords[i]));
  assert(!memcmp(&g,&before,sizeof(g)));
  dialogue_memory_event(&m,event,g.days);
  g.days++;assert(dialogue_contextual_reply(&m,&g,CHAT,fallback)==fallback&&m.count==0u);
 }
 assert(n==12u);
}
int main(void){
 check_variants();check_activity_memories();
 puts("PASS: 96 care lines reachable with unchanged RNG progression; 12 distinct activity memories, need priority, deduplication and day reset");
 return 0;
}
