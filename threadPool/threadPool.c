#include "./threadPool.h"

threadpool_t *threadpool_create(int number_of_threads, int size_of_queue) {
  if(number_of_threads <= 0) {
    fprintf(stderr, "[server] Invalid number of threads... at least 1 !!\n");
    return NULL;
  }

  threadpool_t *thread_pool = calloc(1, sizeof(threadpool_t));
  if(!thread_pool) {
    fprintf(stderr, "[server] failed at calloc!!!\n");
    return NULL;
  }
  
  if(size_of_queue <= 0) {
    thread_pool->capacity = DEFAULT_SIZE_OF_THREADPOOL_QUEUE;
  } else {
    thread_pool->capacity = size_of_queue;
  }

  thread_pool->queue = malloc(sizeof(int) * (size_t)(thread_pool->capacity));
  if(!thread_pool->queue) {
    fprintf(stderr, "[server] error at malloc for queue..\n");
    free(thread_pool->queue);
    free(thread_pool);
    return NULL;
  }

  thread_pool->threads = malloc(sizeof(pthread_t) * (size_t)(number_of_threads));
  if(!thread_pool->threads) {
    fprintf(stderr, "[server] error at malloc for threads array..\n");
    free(thread_pool->queue);
    free(thread_pool->threads);
    free(thread_pool);
    return NULL;
  }

  pthread_mutex_init(&thread_pool->mutex, NULL);
  pthread_cond_init(&thread_pool->not_empty, NULL);
  pthread_cond_init(&thread_pool->not_full, NULL);


  for(int i = 0; i < number_of_threads; i++) {
    int rc = pthread_create(&thread_pool->threads[i], NULL, pool_worker, thread_pool);
    if(rc != 0) {
      fprintf(stderr, "pthread_create: %s\n", strerror(rc));
      if(i == 0) {
        pthread_mutex_destroy(&thread_pool->mutex);
        pthread_cond_destroy(&thread_pool->not_empty);
        pthread_cond_destroy(&thread_pool->not_full);
        free(thread_pool->queue);
        free(thread_pool->threads);
        free(thread_pool);
        return NULL;
      }

      break;
    }

    thread_pool->number_of_threads = i + 1;
  }

  return thread_pool;
} 


void threadpool_destroy(threadpool_t *pool) {
  if(!pool) {
    return;
  }
  
  pthread_mutex_lock(&pool->mutex);
  pool->shutdown = 1;
  pthread_cond_broadcast(&pool->not_empty);
  pthread_cond_broadcast(&pool->not_full);
  pthread_mutex_unlock(&pool->mutex);
  for(int i = 0; i < pool->number_of_threads; i++) {
    pthread_join(pool->threads[i], NULL);
  }

  while(pool->count > 0) {
    close(pool->queue[pool->head]);
    pool->head = (pool->head + 1) % pool->capacity;
    pool->count--;
  }

  pthread_mutex_destroy(&pool->mutex);
  pthread_cond_destroy(&pool->not_empty);
  pthread_cond_destroy(&pool->not_full);
  
  free(pool->queue);
  free(pool->threads);
  free(pool);
}


int threadpool_add(threadpool_t *pool, int client) {
  pthread_mutex_lock(&pool->mutex);
  
  while(pool->count == pool->capacity && !pool->shutdown) {
    pthread_cond_wait(&pool->not_full, &pool->mutex);
  }

  if(pool->shutdown) {
    pthread_mutex_unlock(&pool->mutex);
    close(client); //nu l am adaugat in coada deci cineva trebuie sa l inchida..
    return -1;
  }

  pool->queue[pool->tail] = client;
  pool->tail = ( pool->tail + 1 ) % pool->capacity;
  pool->count += 1;
  
  pthread_cond_signal(&pool->not_empty);
  pthread_mutex_unlock(&pool->mutex);
  return 0;
}

void *pool_worker(void *arg) {
  threadpool_t *pool = arg;
  
  while(1) {
    pthread_mutex_lock(&pool->mutex);
    
    while(pool->count == 0 && !pool->shutdown) {
      pthread_cond_wait(&pool->not_empty, &pool->mutex); //astept sa nu mai fie goala coada
    }
    
    if(pool->shutdown && pool->count == 0) {
      pthread_mutex_unlock(&pool->mutex);
      break;
    }
    
    int client = pool->queue[pool->head];
    pool->head = ( pool->head + 1 ) % pool->capacity;
    pool->count--;

    pthread_cond_signal(&pool->not_full); //atentionez ca se poate adauga in coada iar
    pthread_mutex_unlock(&pool->mutex);

    handle_client(client);
  } 

  return NULL;
}

int send_message_with_header(int client, const char* status, const char* message) {
  size_t message_len = strlen(message);
  char header[64];
  
  int header_len = snprintf(header, sizeof(header), "%s %zu\n", status, message_len);
  if(header_len < 0 || (size_t)(header_len) >= sizeof(header)) {
    return -1;
  }

  if(pool_write_all(client, header, (size_t)(header_len)) < 0) {
    return -1;
  }
  if(message_len > 0 && pool_write_all(client, message, message_len) < 0) {
    return -1;
  }

  return 0;
}

void handle_client(int client) {
  char received_message[1024];
  char line[1024];
  size_t line_len = 0;
  
  while(1) {
    ssize_t number = read(client, received_message, sizeof(received_message));
    if(number == 0) {
      break; //nu mai primim mesaje, s a inchis conexiunea
    }

    if(number < 0) {
      if(errno == EINTR) {
        continue;
      }
      perror("[server::worker] error at read() !!!\n");
      break;
    }

    for(ssize_t i = 0; i < number; i++) {
      char character = received_message[i];
      if(character == '\n') {

        line[line_len] = '\0';
        int quit_called = 0;
        char arguments[3][128] = {{0}};
        int arguments_count = 0;
        
        bool valid =  command_is_valid(line, arguments, &arguments_count, &quit_called);
        if(!valid) {

          if( send_message_with_header(client, "ERROR", "The given line is invalid... please call MAN command to read the availabe commands..\n") < 0 ) {
            close(client);
            return;
          }

        } else {
          if(arguments_count == 2 && !hour_is_valid(arguments[1])) {

            if( send_message_with_header(client, "ERROR", "The given HOUR is invalid... please call MAN command to read the valid format for it..\n") < 0 ) {
              close(client);
              return;
            }

          } else if(strcmp(arguments[0], "MAN") == 0) {
            const char* man_message = 
              "Welcome!\n"
              "Available commands:\n"
              " - GET SCHEDULE: train schedule for the current day\n"
              " - GET_DEPARTURES <hh:mm>: trains departing from hh:mm\n"
              " - GET_ARRIVALS <hh:mm>: trains arrivinf from hh:mm\n"
              " - REPORT_DELAY <id> <min>: report a delay\n"
              " - QUIT: close the connection\n"
              " - MAN: see command instructions.\n";

              if( send_message_with_header(client, "ERROR", man_message) < 0) {
                close(client);
                return;
              }

          }else {

            char ok_message[1024];
            snprintf(ok_message, sizeof(ok_message), "OK Command '%s' recognised\n", arguments[0]);
            if( send_message_with_header(client, "OK", ok_message) < 0 ) {
              close(client);
              return;
            }
          
            if(quit_called) {
              close(client);
              return;
            }
          }
        }
        line_len = 0;
      } else {
        if(line_len < (sizeof(line) - 1)) {
          line[line_len] = character;
          line_len++;
        } else {
          line_len = 0;
          send_message_with_header(client, "ERROR", "LINE TOO LONG....\n");
          break;
        }
      }
    }
  }
  
  close(client);
}

int pool_write_all(int client, const char* p, size_t n) {
  while(n > 0) {
    ssize_t written = write(client, p, n);
    if(written < 0) {
      if(errno == EINTR) {
        continue;
      }
      return -1;
    }
    p += written;
    n -= (size_t)(written);
  }

  return 0;
}


