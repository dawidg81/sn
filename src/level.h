#ifndef LEVEL_H
#define LEVEL_H

#include <pthread.h>
#include <stdint.h>

extern pthread_mutex_t level_lock;

struct Level {
    short sizeX, sizeY, sizeZ;
    uint8_t* blocks;
};

extern struct Level level;

void sendLevel(int socket, struct Level* level);

/*void new_level(int new_socket) {
    level.sizeX = 256;
    level.sizeY = 64;
    level.sizeZ = 256;

    int total = level.sizeX * level.sizeY * level.sizeZ;
    level.blocks = malloc(total);

    for (int i = 0; i < total; i++) {
        level.blocks[i] = 0;
    }

    sendLevel(new_socket, &level);
}*/

void level_init(void);
int save_level();
int load_level();

int level_set_block(struct Level* level, int x, int y, int z, uint8_t id);
uint8_t getBlock(struct Level* level, int x, int y, int z);

#endif
