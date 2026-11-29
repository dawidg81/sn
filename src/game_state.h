#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <pthread.h>
#include "player.h"

extern Player players[128];
extern pthread_mutex_t players_lock;

#endif
