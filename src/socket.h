#ifndef SOCKET_H
#define SOCKET_H

int setup_server_socket(int port);
int accept_client(int server_fd);

#endif
