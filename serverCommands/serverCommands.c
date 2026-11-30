#include "serverCommands.h"
#include <string.h>
#include <stdio.h>

const char* get_command_name(CommandType commandType) {
  switch (commandType) {
    case COMMAND_UNKNOWN: {
      return "UNKNOWN";
    }
    case COMMAND_GET_SCHEDULE: {
      return "GET_SCHEDULE";
    }
    case COMMAND_GET_DEPARTURES: {
      return "GET_DEPARTURES";
    }
    case COMMAND_GET_ARRIVALS: {
      return "GET_ARRIVALS";
    }
    case COMMAND_REPORT_DELAY: {
      return "REPORT_DELAY";
    }
    case COMMAND_QUIT: {
      return "QUIT";
    }
    case COMMAND_UPDATE_ETA: {
      return "UPDATE_ETA";
    }
    default: {
      return "UNKNOWN";
    }
  }
}


void transform_raw_command(const char* raw_command, Command* transformed_command) {
  memset(transformed_command, 0, sizeof(Command));
  strncpy(transformed_command->raw_line, raw_command, MAXIMUM_LEN_OF_A_LINE - 1);
  char copy_of_raw_command[MAXIMUM_LEN_OF_A_LINE];
  strncpy(copy_of_raw_command, raw_command, MAXIMUM_LEN_OF_A_LINE - 1);
  copy_of_raw_command[MAXIMUM_LEN_OF_A_LINE - 1] = '\0';
  
  size_t length = strlen(copy_of_raw_command);
  while(length > 0 && ( copy_of_raw_command[length - 1] == '\n' || copy_of_raw_command[length - 1] == '\r' )) {
     length--;
     copy_of_raw_command[length] = '\0';
   }  

   char* arguments[3] = {NULL};
   int arguments_count = 0;
   char* argument = strtok(copy_of_raw_command, " \t");
   
//separ linia raw venita de la client in cuvinte ca sa salvez comanda
//care dupa se va evalua in server si va face o actiune
   while(argument != NULL && arguments_count < 3) {
     arguments[arguments_count] = argument;
     arguments_count++;
     argument = strtok(NULL, " \t");
   }

   if(arguments_count == 0) {
     transformed_command->commandType = COMMAND_UNKNOWN;
   }
   
   if( strcmp(arguments[0], "GET_SCHEDULE") == 0 ) {
     transformed_command->commandType = COMMAND_GET_SCHEDULE;
   } else if( strcmp(arguments[0], "GET_DEPARTURES") == 0 ) {
     transformed_command->commandType = COMMAND_GET_DEPARTURES;
   } else if( strcmp(arguments[0], "GET_ARRIVALS") == 0 ) {
     transformed_command->commandType = COMMAND_GET_ARRIVALS;
   } else if( strcmp(arguments[0], "REPORT_DELAY") == 0 ) {
     transformed_command->commandType = COMMAND_REPORT_DELAY;
   } else if( strcmp(arguments[0], "QUIT") == 0 ) {
     transformed_command->commandType = COMMAND_QUIT;
   } else if( strcmp(arguments[0], "UPDATE_ETA") == 0 ) {
     transformed_command->commandType = COMMAND_UPDATE_ETA;
   } else {
     transformed_command->commandType = COMMAND_UNKNOWN;      
   }

   if(arguments_count >= 2) {
     strncpy(transformed_command->argument1, arguments[1], sizeof(transformed_command->argument1) - 1);
   }
   if(arguments_count >= 3) {
     strncpy(transformed_command->argument2, arguments[1], sizeof(transformed_command->argument1) - 1);
   }
}
