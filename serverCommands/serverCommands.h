#ifndef SERVER_COMMANDS
#define SERVER_COMMANDS

#include <stdbool.h>
#define MAXIMUM_LEN_OF_A_LINE 1024
typedef enum {
  COMMAND_UNKNOWN, // comanda necunoscuta
  COMMAND_GET_SCHEDULE, //comanda cand trimite serverul programul la trenuripe acea zi la client; 1 argument
  COMMAND_GET_DEPARTURES, // primeste ca argument o ora si trimite la client plecarile din ora respectiva, un argument
  COMMAND_GET_ARRIVALS, // primeste ca argument o ora si trimite la client sosirile din ora respectia, un argument
  COMMAND_REPORT_DELAY, //cand zice clientull ca are trenul o intarziere de x minute, 2 argumente
  COMMAND_QUIT, // sa dea quit, 0 argumente
  COMMAND_REPORT_EARLY, //trenul cu tare ajunge cu x minute mai devreme
  COMMAND_MAN 
} CommandType;

typedef struct {
  CommandType commandType;
  char raw_line[MAXIMUM_LEN_OF_A_LINE];
  char argument1[256];
  char argument2[256];
//comenzile au 1, 2 sau 0 parametrii. daca clientl trimite parametrii gresit(gen 2 par in loc de unul) maybe o eroare ? 
//pot din prima nici sa nu apelez functia asta 
//pot avea si ceva comanda man sa trimit instructiuni cu comensile idk vad mai tarziu
  int arguments_count;
} Command;

bool command_is_valid(const char* raw_input_line, char arguments[][128], int* arguments_count, int* quit_called); //verific
//si returnez sa fie o comanda valida cu nr corect de argumente
bool hour_is_valid(const char* hour); // verific daca ora pe care o am ca parametru de la client e valida.
bool character_is_cif(const char character); //1, 2,... 9, 0 - true; altceva - false
#endif
