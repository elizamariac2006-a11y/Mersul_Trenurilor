#ifndef THREADPOOL_H
#define THREADPOOL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <pthread.h>
#include "../serverCommands/serverCommands.h"
#include <stdbool.h>

#define DEFAULT_SIZE_OF_THREADPOOL_QUEUE 64;



typedef struct {
  int* queue;
  int head;
  int tail;
  int count;
  int capacity;
  
  pthread_t* threads;
  int number_of_threads;

  pthread_mutex_t mutex; //protejeaza coada;
  pthread_cond_t not_empty; //conditie sa nu fie empty coada ca sa pot extrage
  pthread_cond_t not_full; //conditie sa nu fie full coada ca sa pot adauga

  int shutdown; // indicator ca se sterge
} threadpool_t;

void handle_client(int client);
void *pool_worker(void *arg);
threadpool_t *threadpool_create(int number_of_threads, int size_of_queue);
int threadpool_add(threadpool_t *pool, int client);
void threadpool_destroy(threadpool_t *pool);
int pool_write_all(int client, const char* p, size_t n);
int send_message_with_header(int client, const char* status, const char* message);

#endif
