#include <assert.h>
#include <stdio.h>
/* Exercise the production private selector, without test-only hooks. */
#include "../source/conversation.c"
static unsigned recent_distance(const ConversationSession *session,unsigned id){
 unsigned distance;
 for(distance=1;distance<=CONVERSATION_HISTORY;distance++){
  unsigned slot=(session->history_cursor+CONVERSATION_HISTORY-distance)%
                CONVERSATION_HISTORY;
  if(session->history[slot]==id)return distance;
 }
 return 0;
}
static uint32_t rng=0x37ac5192u;
static uint32_t next(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
int main(void){
 unsigned fixtures=0;
 for(unsigned topic=0;topic<CONVERSATION_TOPIC_COUNT;topic++)
 for(unsigned trial=0;trial<2048u;trial++){
  ConversationSession s;unsigned first=topic*REPLIES_PER_TOPIC;
  uint8_t actual[REPLIES_PER_TOPIC];
  conversation_session_reset(&s,1u,trial+1u);
  s.history_cursor=(uint8_t)(trial%CONVERSATION_HISTORY);
  for(unsigned i=0;i<CONVERSATION_HISTORY;i++){
   unsigned n=next()%14u;
   s.history[i]=(uint16_t)(n<9u?first+n:n==9u?UINT16_MAX:next()%conversation_catalog_count());
  }
  if(trial==0)for(unsigned i=0;i<CONVERSATION_HISTORY;i++)s.history[i]=(uint16_t)first;
  recent_distances(&s,first,actual);
  for(unsigned i=0;i<REPLIES_PER_TOPIC;i++)assert(actual[i]==recent_distance(&s,first+i));
  fixtures++;
 }
 printf("PASS: %u conversation histories, %u original candidate distances matched\n",
        fixtures,fixtures*REPLIES_PER_TOPIC);
 return 0;
}
