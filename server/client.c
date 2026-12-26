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
#include <stdbool.h>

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

static int read_all_message(int server, char* message, size_t maximum_chars) {
  size_t read_chars = 0;
  while(read_chars < maximum_chars) {
    ssize_t current_read = recv(server, message + read_chars, maximum_chars - read_chars, 0);
    if(current_read < 0) {
      if(errno == EINTR) {
        continue;    
      }
      perror("[client] error at recv !!!");
      return -1;
    }

    if(current_read == 0) {
      return 0; //s a terminat conexiunea
    }

    read_chars += (size_t)current_read;
  }

  return 1;
}

//returneaza cate linii are mesajul
//daca am in header OK 5 - ret 5
static ssize_t read_header(int server, char* message, size_t maximum_chars) {
  size_t index = 0;
  while(index < maximum_chars - 1) {
    char character;
    ssize_t read = recv(server, &character, 1, 0);
    if(read < 0) {
      if(errno == EINTR) {
        continue;
      }
      perror("[client] error at recv (for header)!!!");
      return -1;
    } 
    
    if(read == 0) {
      if(index == 0) {
        return 0;
      }
      return (ssize_t)(index);
    }

    message[index] = character;
    index++;
    if(character == '\n') {
      break;
    }
  }  

  message[index] = '\0';
  return (ssize_t)(index);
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

    char header[64];
    ssize_t header_r = read_header(sd, header, sizeof(header));
    if(header_r < 0) {
      printf("[client] server disconnected\n");
      break;
    }
      
    size_t message_len = 0;
    bool is_error = true;
    
    if(sscanf(header, "OK %zu", &message_len) == 1) {
      is_error = false;
    } else if(sscanf(header, "ERROR %zu", &message_len) == 1) {
      is_error = true;
    } else {
      printf("[server] %s", header);
      continue;
    }

    if(message_len > 0) {
      char* message = malloc(message_len + 1);
      if(!message) {
        fprintf(stderr, "[client] error at malloc !!!");
        break;
      }
 
      if(read_all_message(sd, message, message_len) <= 0) { 
        free(message);
        printf("[client] server disconnected\n");
        break;
      }     
      message[message_len] = '\0';
      if(is_error) {
        printf("[server] ERROR %s\n", message);
      } else {
        printf("[server] OK %s\n", message);
      }
      free(message);
    } else {
      if(is_error) {
        printf("[server] ERROR\n");
      } else {
        printf("[server] OK\n");
      }
    }


    if(strcmp(message_sent, "QUIT\n") == 0) {
      break;
    }

  }
  close(sd);
  printf("bye bye\n");
  return 0;
}



