#include "../serverCommands/serverCommands.h"
#include "../threadPool/threadPool.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdint.h>

#define NUMBER_OF_WORKERS 5
#define QSIZE 64

static volatile sig_atomic_t g_stop = 0;

static void handle_stop(int sig) {
  (void)sig;
  g_stop = 1;
}

int main(int argc, char* argv[]) {
  if(argc != 2) {
    printf("[server] Example on how to start the server..: \" ./server/server <port> \"\n");
    return 1;
  }
  
  int port = atoi(argv[1]);

  if (port <= 0 || port > 65535) {
    printf("[server] invalid port number.. try again...");
    return 1;
  }
  
  struct sockaddr_in server;
  int sd, on;
  on = 1;
  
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

  sigset_t stop_set, old_set;
  sigemptyset(&stop_set);
  sigaddset(&stop_set, SIGINT);
  sigaddset(&stop_set, SIGTERM);

  int rc = pthread_sigmask(SIG_BLOCK, &stop_set, &old_set);
  if(rc != 0) {
    fprintf(stderr, "pthread_sigmask: %s\n", strerror(rc)); 
    return 1;
  }
  
  signal(SIGPIPE, SIG_IGN);
  threadpool_t *pool = threadpool_create(NUMBER_OF_WORKERS, QSIZE);
  if(!pool) {
    return 1;
  }

  struct sigaction sa;
  memset(&sa, 0, sizeof(sa));
  sa.sa_handler = handle_stop;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  if(sigaction(SIGINT, &sa, NULL) < 0 || sigaction(SIGTERM, &sa, NULL) < 0 ) {
    perror("sigaction");
    return 1;
  }

  rc = pthread_sigmask(SIG_SETMASK, &old_set, NULL);
  if(rc != 0) {
     fprintf(stderr, "pthread_sigmask: %s\n", strerror(rc));
     return 1;
  }
  
  printf("[server] listening on port %d...\n", port);

  while(!g_stop) {
    struct sockaddr_in client;
    socklen_t len = sizeof(client);
    int cl = accept(sd, (struct sockaddr *)&client, &len);
    if(cl < 0) {
      if(errno != EINTR) {
        perror("accept");
      }

      continue;
    }

    if(threadpool_add(pool, cl) < 0) {
      fprintf(stderr, "[server] Pool shutting down, rejecting client..\n");
      break;
    }
  }

  fprintf(stderr, "\n\nShutting down: no new clients, waiting for the workers to stop their processes..\n\n");
  close(sd);
  threadpool_destroy(pool);
  return 0; 
}
