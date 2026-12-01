#include "../serverCommands/serverCommands.h"
#include "../commandQueue/commandQueue.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <stdbool.h>

typedef struct {
  struct sockaddr_in client_fd;
  CommandQueue* command_queue;
} clientQueue;

bool command_is_valid(const char* raw_input_line, char arguments[][128], int* arguments_count) {
  char copy_of_raw_input_line[MAXIMUM_LEN_OF_A_LINE];
  strncpy(copy_of_raw_input_line, raw_input_line, MAXIMUM_LEN_OF_A_LINE - 1); 
  copy_of_raw_input_line[MAXIMUM_LEN_OF_A_LINE - 1] = '\0';
  int words_count = 0;

  ssize_t length = strlen(copy_of_raw_input_line);
  while(length > 0 && (copy_of_raw_input_line[length - 1] == '\n' || copy_of_raw_input_line[length - 1] == '\r')) {
    length--;
    copy_of_raw_input_line[length] == '\0';
  }

  char* p = strtok(copy_of_raw_input_line, " \t");
  while(p != NULL && words_count < 3) {
    strncpy(arguments[words_count], p, 127);
    arguments[words_count][127] = '\0';
    words_count++;
    p = strtok(NULL, " \t");
  }
  *arguments_count = words_count;
  
  if(strcmp(arguments[0], "QUIT") == 0 || strcmp(arguments[0], "MAN") == 0) {
    if(words_count != 0) {
        return false;
      }
      return true;
  }

  if(strcmp(arguments[0], "GET_SCHEDULE") == 0 || strcmp(arguments[0], "GET_DEPARTURES") == 0 ||
     strcmp(arguments[0], "GET_ARRIVALS") == 0) {
    if(words_count != 2) {
        return false;
      }
      return true;
  }

  if(strcmp(arguments[0], "REPORT_EARLY") == 0 || strcmp(arguments[0], "REPORT_DELAY") == 0) {
    if(words_count != 3) {
        return false;
      }
      return true;
  }
 
  return false;
}

int main(int argc, char* argv[]) {
//  char arguments[3][128] = {{0}};
//  int arguments_count = 0;
//  bool a = command_is_valid("GET_SCHEDULE 11:00 aaabbbb ccc", arguments, &arguments_count);
//
//  if(arguments_count < 0) {
//    printf("The command given is empty..\n");
//  }
//  
//  printf("Type of command: %s\n", arguments[0]);
//  printf("Arguments: ");
//  for(int i = 1; i < arguments_count; i++) {
//    printf("%s ", arguments[i]);
//  }
//
  if(argc != 2) {
    printf("[server] Example on how to start the server..: \" ./server/server <port> \"\n");
    return 1;
  }

  int port = atoi(argv[1]);
  struct sockaddr_in server;
  struct sockaddr_in client;
  int sd, on = 1;
  
  sd = socket(AF_INET, SOCK_STREAM, 0);
  if(sd < 0) {
    perror("[server] error at socket() !!!");
    return 1;
  }

  if(setsockopt(sd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on)) == -1) {
    perror("[server] error at setsockopt() !!!");
    return 1;
  } 
  
  memset(&server, 0, sizeof(server));
  server.sin_family = AF_INET;
  server.sin_addr.s_addr = INADDR_ANY;
  server.sin_port = htons((uint16_t)port);

  if(bind(sd, (struct sockaddr*) &server, sizeof(server)) == -1) {
    perror("[server] error at bind() !!!");
    return 1;
  }
  
  if(listen(sd, 16) < 0) {
    perror("[server] error at listen() !!!");
    return 1;
  }

  printf("[server] listening...");

  close(sd);
  return 0; 
}
