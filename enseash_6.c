#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <stdio.h>
#include <time.h>

/*messages and sizes used in the program */
#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\n Pour quitter, tapez 'exit'.\n"
#define BYE_MESSAGE "Bye Bye, Come again next time  ...\n"
#define PROMPT "enseash"
#define ERROR_MSG_OF_PROCESS_CREATION "error during the fork function\n"
#define ERROR_MSG_OF_UNKNOWN_COMMAND "command not found\n"
#define END_CHAR '\0'
#define EXIT_COMMAND "exit"
#define MAX_MESSAGE_SIZE 1024
#define MAX_COMMAND_SIZE 512
#define MIN_COMMAND_SIZE 1
#define NO_COMMAND_SINCE_START -1
#define PROMPT_WITH_EXIT_CODE "%s [exit:%d|%ldms] %% "
#define PROMPT_WITH_EXIT_BY_SIGNAL "%s [sign:%d|%ldms] %% "
#define CHAR_AT_START "%s %% "
#define FACTOR_S_TO_MS 1000
#define FACTOR_MS_TO_NS 1000000
#define SEPARATORS " \t"
#define MAX_ARGS 50



/*this function uses the write syscall to display a null-terminated string in the standard output*/
void write_string(const char *message){
    write(STDOUT_FILENO, message, strnlen(message, MAX_MESSAGE_SIZE));
}

int is_an_exit_command(const char *command){
    return strncmp(command, EXIT_COMMAND, sizeof(EXIT_COMMAND));
}

/*This function read the command typed by the user on the keyboard and return the number of bytes read*/
ssize_t read_command(char *command) {
    ssize_t bytes_read = read(STDIN_FILENO, command, MAX_COMMAND_SIZE - 1);
    
    if (bytes_read < MIN_COMMAND_SIZE) {
        return bytes_read;
    }   
    
    /* Replace the final '\n' (sent by the Enter key) by the end of string. */
    if (command[bytes_read - 1] == '\n') {
        command[bytes_read - 1] = END_CHAR;
    } else {
        command[bytes_read] = END_CHAR;
    }

    return bytes_read;
}

/*this fucntion take the start and end time of the process and compute the duration*/
long process_delay (struct timespec start, struct timespec end){

    return (end.tv_sec - start.tv_sec)*FACTOR_S_TO_MS + (end.tv_nsec - start.tv_nsec)/FACTOR_MS_TO_NS;
}

/*This function execute the comand typed by the user and returns an error if the command is not found*/
int execute_command( char *args[], long *duration_ms){
    pid_t pid;

    struct timespec start;
    struct timespec end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    pid = fork();

    if (pid == -1)
    {
        /*if the fork function don't work, the process ends*/
        write_string(ERROR_MSG_OF_PROCESS_CREATION);
        exit(EXIT_FAILURE);
    }
    
    if (pid == 0)
    {
        /*The child executes the command*/
        execvp(args[0], args);

        /*if the commmand doesn't exist, the process return an error message */
        write_string(ERROR_MSG_OF_UNKNOWN_COMMAND);
        exit(EXIT_FAILURE);
    }

    /*The parent waits until the child ends*/
    int status;
    wait(&status);
    clock_gettime(CLOCK_MONOTONIC, &end);

    *duration_ms = process_delay(start, end);

    return status;
}


/*this function build and display the new prompt with the exit status of the previous command*/
void display_prompt(int status, long delay){
    char prompt[MAX_COMMAND_SIZE];

    /* snprintf build the new prompt with the received status and put the result in prompt */
    if (status == NO_COMMAND_SINCE_START || delay == NO_COMMAND_SINCE_START) {
        snprintf(prompt, MAX_COMMAND_SIZE, CHAR_AT_START, PROMPT);
    } else if (WIFEXITED(status)) { /*verify if the process ended normally*/
        snprintf(prompt, MAX_COMMAND_SIZE, PROMPT_WITH_EXIT_CODE, PROMPT, WEXITSTATUS(status), delay);
    } else if (WIFSIGNALED(status)) { /*verify if the process ended because of an external signal*/
        snprintf(prompt, MAX_COMMAND_SIZE, PROMPT_WITH_EXIT_BY_SIGNAL, PROMPT, WTERMSIG(status), delay);
    } else {
        snprintf(prompt, MAX_COMMAND_SIZE, CHAR_AT_START, PROMPT);
    }
    write_string(prompt);
}

/*This function split the command and fill a table of differents tokens of the command and return the number of token*/
int split_command(char *command, char *args[]) {
    int count = 0;
    char *word = strtok(command, SEPARATORS);

    while (word != NULL && count < MAX_ARGS) {
        args[count] = word;
        count++;
        word = strtok(NULL, SEPARATORS);
    }
    args[count] = NULL;
    return count;
}



int main (void){ 
    char command[MAX_COMMAND_SIZE];
    ssize_t bytes_read;
    int last_status = NO_COMMAND_SINCE_START;
    long delay = NO_COMMAND_SINCE_START;
    char *argv[MAX_ARGS+1];
    int argc;

    write_string(WELCOME_MESSAGE);

    while (1)
    {
        display_prompt(last_status, delay);       
        bytes_read = read_command(command);

        /*we verify that the function returns a positive number*/ 
        if (bytes_read < MIN_COMMAND_SIZE)  break;

        /*if the user just type enter, we go to another cycle of prompting*/
        if (command[0] == END_CHAR)   continue; 

        argc = split_command(command, argv);
        if (argc == 0)  continue;    

        if (!is_an_exit_command(argv[0]))
        {   
            write_string(BYE_MESSAGE);
            return 0;
        }
        
        last_status = execute_command(argv, &delay);   
    }
    
    write_string(BYE_MESSAGE);
    return 0;
}