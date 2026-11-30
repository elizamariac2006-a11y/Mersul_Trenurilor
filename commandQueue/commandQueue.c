#include "commandQueue.h"
#include <string.h>

void init_queue(CommandQueue* command_queue) {
  memset(command_queue, 0, sizeof(CommandQueue));;
  pthread_mutex_init(&command_queue->mutex, NULL);
  pthread_cond_init(&command_queue->not_empty_anymore, NULL);
  pthread_cond_init(&command_queue->not_full_anymore, NULL);
}

int push(CommandQueue* command_queue, const Command* new_command) {
  pthread_mutex_lock(&command_queue->mutex); //astept sa pot modifica
  while(command_queue->count == MAXIMUM_CAPACITY_OF_QUEUE) {
    pthread_cond_wait(&command_queue->not_full_anymore, &command_queue->mutex); 
//astept sa pot adauga in coada, pana atunci altii pot modifica cat astept eu
  }

  command_queue->commands[command_queue->tail] = *new_command;
  command_queue->tail = (command_queue->tail + 1) % MAXIMUM_CAPACITY_OF_QUEUE;
  command_queue->count += 1;
  
  pthread_cond_signal(&command_queue->not_empty_anymore); //atentionez in caz ca asteapta cineva ca, coada nu mai e goala si se poate extrage din ea.
  pthread_mutex_unlock(&command_queue->mutex);
}

void pop(CommandQueue* command_queue, Command* extracted_command) {
  pthread_mutex_lock(&command_queue->mutex); //astept sa pot modifica
  while(command_queue->count == 0) {
    pthread_cond_wait(&command_queue->not_empty_anymore, &command_queue->mutex);
  } //astept sa pot modifica coada si sa extrag->sterg din ea,pana atunci poate fi modifiicata de altii
  
  *extracted_command = command_queue->commands[command_queue->head];
  command_queue->head = (command_queue->head + 1) % MAXIMUM_CAPACITY_OF_QUEUE;
  command_queue->count--;
  
  pthread_cond_signal(&command_queue->not_full_anymore); //"atentionez" pe altii ca acum coada nu mai e full si se poate adauga daca vor.
  pthread_mutex_unlock(&command_queue->mutex);
} 

void destroy_queue(CommandQueue* command_queue) {
  pthread_mutex_destroy(&command_queue->mutex);
  pthread_cond_destroy(&command_queue->not_empty_anymore);
  pthread_cond_destroy(&command_queue->not_full_anymore);
}

