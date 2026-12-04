#ifndef SERVER_H
#define SERVER_H

#include <stdint.h>

void send_server_identification(int socket, char name[], char motd[], uint8_t op);
void send_disconnect(int socket, char message[]);
void send_block(int socket, short x, short y, short z, uint8_t block_id);
void send_spawn(int socket, int8_t pid, char name[64], float x, float y, float z, uint8_t yaw, uint8_t pitch);
void send_despawn(int socket, int8_t pid);
void send_pos_ort(int socket, int8_t pid, float x, float y, float z, uint8_t yaw, uint8_t pitch);
void send_message(int socket, const char* msg);

#endif
