#ifndef MBAI_TOY_MATCH_H
#define MBAI_TOY_MATCH_H
#include "game.h"
enum { MATCH_IDLE, MATCH_SHOW, MATCH_GAP, MATCH_INPUT, MATCH_WON, MATCH_LOST };
enum { MATCH_IGNORED, MATCH_CORRECT, MATCH_ROUND, MATCH_MISS, MATCH_SUCCESS, MATCH_FAILURE };
#define MATCH_ROUNDS 4u
#define MATCH_MAX_NOTES 6u
enum { MATCH_MODE_CLASSIC, MATCH_MODE_ECHO, MATCH_MODE_REVERSE, MATCH_MODE_SPRINT, MATCH_MODE_COUNT };
typedef struct {
 uint32_t seed;
 uint16_t ticks;
 uint8_t phase,round,misses,index,notes[MATCH_MAX_NOTES],mode;
} ToyMatch;
int toy_match_start(const Game *g,ToyMatch *m,uint32_t seed);
/* Restart a transient run in the chosen mode; no Game mutation. */
int toy_match_start_mode(const Game *g,ToyMatch *m,uint32_t seed,unsigned mode);
unsigned toy_match_length(const ToyMatch *m);
int toy_match_cue(const ToyMatch *m);
int toy_match_tick(ToyMatch *m);
int toy_match_pick(Game *g,ToyMatch *m,int toy);
#endif
