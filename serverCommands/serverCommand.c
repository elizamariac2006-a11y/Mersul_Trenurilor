#include "./serverCommands.h"
#include <string.h>
#include <sys/types.h>

bool command_is_valid(const char* raw_input_line, char arguments[][128], int* arguments_count, int* quit_called) {
  char copy_of_raw_input_line[MAXIMUM_LEN_OF_A_LINE];
  strncpy(copy_of_raw_input_line, raw_input_line, MAXIMUM_LEN_OF_A_LINE - 1); 
  copy_of_raw_input_line[MAXIMUM_LEN_OF_A_LINE - 1] = '\0';
  int words_count = 0;

  if(quit_called) {
    *quit_called = 0;
  }
   
  ssize_t length = strlen(copy_of_raw_input_line);
  while(length > 0 && (copy_of_raw_input_line[length - 1] == '\n' || copy_of_raw_input_line[length - 1] == '\r')) {
    length--;
    copy_of_raw_input_line[length] = '\0';
  }

  char *save = NULL;
  char* p = strtok_r(copy_of_raw_input_line, " \t", &save);
  while(p != NULL && words_count < 3) {
    strncpy(arguments[words_count], p, 127);
    arguments[words_count][127] = '\0';
    words_count++;
    p = strtok_r(NULL, " \t", &save);
  }
  *arguments_count = words_count;
  
  if (words_count == 0) {
    return false;
  }

  if(strcmp(arguments[0], "QUIT") == 0) {
    if (quit_called != NULL) {
      *quit_called = 1;
    }
  }
   
  if(strcmp(arguments[0], "QUIT") == 0 || strcmp(arguments[0], "MAN") == 0 || strcmp(arguments[0], "GET_SCHEDULE") == 0) {
    if(words_count != 1) {
        return false;
      }
      return true;
  }

  if(strcmp(arguments[0], "GET_DEPARTURES") == 0 ||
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
