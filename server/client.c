#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdint.h>

#define MAXIMUM_LEN_OF_A_LINE 1024

//trimit la server mesaj
int write_message(int server, const char* message, size_t message_len) {
  while(message_len > 0) {
    ssize_t b_sent = send(server, message, message_len, 0);
    if(b_sent < 0) {
      if(errno == EINTR) {
        continue;
      }
      perror("[client] error at sent !!!");
      return -1;
    }
    message += b_sent;
    message_len -= (size_t)(b_sent);
  }  
  return 0;
}

//prrimesc de la server mesaj 
//retrunez ce a trimis serverul in message(pointer) si dau return la dimensiuneea mesajului
ssize_t read_message(int server, char* message, size_t maximum_len) {
  size_t i;
  i = 0;
  while(i < maximum_len - 1) {
    char character;
    ssize_t r = recv(server, &character, 1, 0);

    if (r < 0) {
      if(errno == EINTR) {
        continue;
      }
      perror("[client] error at recv !!!");
      return -1;
    }

    if(r == 0) {
      if(i == 0) {
        return 0;
      }
      break;
    }
    
    message[i] = character;
    i++;
    if(character == '\n') {
      break;
    }
  }
  message[i] = '\0';
  return (ssize_t)(i);
}

int main(int argc, char* argv[]) {
  if(argc != 3) {
    fprintf(stderr, "Example on how to call the client..: ./client <server ip> <port> \n");
    return 1;
  }
  
  const char* ip = argv[1];
  int port = atoi(argv[2]);
  if(port <= 0 || port > 65535) {
    fprintf(stderr, "[client] port is invalid..\n");
    return 1;
  }

  int sd = socket(AF_INET, SOCK_STREAM, 0);
  if(sd < 0) {
    perror("[client] error at socket !!!");
    return 1;
  }
  
  struct sockaddr_in server;
  memset(&server, 0, sizeof(server));
  server.sin_family = AF_INET;
  server.sin_port = htons((uint16_t)(port));

  if(inet_pton(AF_INET, ip, &server.sin_addr) != 1) {
    fprintf(stderr, "[client] error at inet_pton !!!");
    close(sd);
    return 1;
  }
  if(connect(sd, (struct sockaddr*)&server, sizeof(server)) < 0) {
    perror("[client] error at connect !!!");
    close(sd);
    return 1;
  }

  printf("[client] connected to ip %s port %d\n", ip, port);

  char message_got[MAXIMUM_LEN_OF_A_LINE];
  char message_sent[MAXIMUM_LEN_OF_A_LINE];
  
  while(1) {
    printf("Command: ");
    fflush(stdout);
  
    if(!fgets(message_sent, sizeof(message_sent), stdin))   {
      printf("[client] error at readig the command from the terminal...\n");
      break;
    }
    size_t len = strlen(message_sent);
    if(len == 1 && message_sent[0] == '\n') {
      continue;
    }
  
    if(message_sent[len - 1] != '\n') {
      if(len < sizeof(message_sent) - 1) {
        message_sent[len] = '\n';
        len++;
        message_sent[len] = '\0';
      }
    }
  
    if(write_message(sd, message_sent, len) < 0) {
      break;
    }

    ssize_t nr = read_message(sd, message_got, sizeof(message_got));
    if(nr <= 0) {
      printf("[client] server disconnected\n");
      break;
    }

    printf("[server] %s", message_got); 
    len = strlen(message_got);
    if(message_got[len - 1] != '\n') {
      printf("\n");
    }

    if(strcmp(message_sent, "QUIT\n") == 0) {
      break;
    }

  }
  close(sd);
  printf("bye bye\n");
  return 0;
}
