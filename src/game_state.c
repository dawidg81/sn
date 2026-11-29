#include <pthread.h>
#include "player.h"

Player players[128];
pthread_mutex_t players_lock = PTHREAD_MUTEX_INITIALIZER;
