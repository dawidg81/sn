#ifndef PLAYER_H
#define PLAYER_H

#include <stdint.h>

typedef struct {
    char* username;
    char* verification_key;
    int8_t id;
    int sock;
    int spawned;  /* should be 1 once level is sent and player is visible to others */
    int is_op; /* 1 = op, 0 = not op */
    float x, y, z, yaw, pitch;
} Player;

int read_id(char* buffer, char* username, char* verification_key);
int init_player(char* buffer, Player* player);

/*void recv_block(char* buffer, Player* new_player) {
    uint16_t x = read_u16_be((const uint8_t*)buffer, 0);
    uint16_t y = read_u16_be((const uint8_t*)buffer, 2);
    uint16_t z = read_u16_be((const uint8_t*)buffer, 4);

    uint8_t mode = buffer[6];
    uint8_t block_id = buffer[7];

    if (mode == 0x01) {
        level_set_block(&level, x, y, z, block_id);
    } else {
        level_set_block(&level, x, y, z, 0);
    }
}*/

int recv_block(char* buffer, uint16_t* x, uint16_t* y, uint16_t* z, uint8_t* block);
void recv_pos_ort(char* buffer, Player* player);
void recv_message(char* buffer, Player* player, char* out_message);

/* FILE I/O */

int is_whitelisted(Player* player);
int is_admin(Player* player);
int is_banned(Player* player);

int edit_file_line(char* filename, char* linestr, uint8_t mode);

#endif
