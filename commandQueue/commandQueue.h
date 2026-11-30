#ifndef COMMAND_QUEUE_H
#define COMMAND_QUEUE_H

#include "../serverCommands/serverCommands.h"
#include <pthread.h>

#define MAXIMUM_CAPACITY_OF_QUEUE 128

typedef struct {
  Command commands[MAXIMUM_CAPACITY_OF_QUEUE];
  int head;
  int tail;
  int count;
  pthread_mutex_t mutex; //semafor pentru CommandQueue. Doua thread-uri nu pot modificaa in acelasi timp ca dupa se corup datele(overwrite)
  pthread_cond_t not_empty_anymore; //"atentioneaza" ca acum pot fi luate comenzi din coada
  pthread_cond_t not_full_anymore; //"atentioneaza" ca acum se pot adaugat comenzi in coada
} CommandQueue;

void init_queue(CommandQueue* command_queue);
void destroy_queue(CommandQueue* command_queue);
int push(CommandQueue* command_queue, const Command* new_command);
void pop(CommandQueue* command_queue, Command* extracted_command);

#endif
