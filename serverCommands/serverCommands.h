#ifndef SERVER_COMMANDS
#define SERVER_COMMANDS


#define MAXIMUM_LEN_OF_A_LINE 1024
typedef enum {
  COMMAND_UNKNOWN, // comanda necunoscuta
  COMMAND_GET_SCHEDULE, //comanda cand trimite serverul programul la trenuripe acea zi la client
  COMMAND_GET_DEPARTURES, // primeste ca argument o ora si trimite la client plecarile din ora respectiva
  COMMAND_GET_ARRIVALS, // primeste ca argument o ora si trimite la client sosirile din ora respectia
  COMMAND_REPORT_DELAY, //cand zice clientull ca are trenul o intarziere de x minute
  COMMAND_QUIT, // sa dea quit 
  COMMAND_UPDATE_ETA //ora estimata la care ajunge un tren dat (clientul trimite trenul gen cum e ir1234 sau re2222)
} CommandType;

typedef struct {
  CommandType commandType;
  char raw_line[MAXIMUM_LEN_OF_A_LINE];
  char argument1[256];
  char argument2[256];
//comenzile au 1, 2 sau 0 parametrii. daca clientl trimite parametrii gresit(gen 2 par in loc de unul) maybe o eroare ? 
//pot avea si ceva comanda man sa trimit instructiuni cu comensile idk vad mai tarziu
  char arguments_count;
} Command;

const char* get_command_name(CommandType commandType);
void transform_raw_command(const char* raw_command, Command* transformed_command);

#endif
