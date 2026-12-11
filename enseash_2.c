#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/wait.h>

#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\n Pour quitter, tapez 'exit'.\n"
#define PROMPT "enseash % "
#define MAX_MESSAGE_SIZE 1024
#define MAX_COMMAND_SIZE 512
#define MIN_COMMAND_SIZE 1
#define ERROR_MSG_OF_PROCESS_CREATION "error during the fork function \n"
#define ERROR_MSG_OF_UNKNOWN_COMMAND "command not found \n"
#define END_CHAR '\0'

/*this function uses the write syscall to display a null-terminated string in the standard output*/
void write_string(const char *message){
    write(STDOUT_FILENO, message, strnlen(message, MAX_MESSAGE_SIZE));
}

/*This function read the command typed by the user on the keyboard and return the number of bytes read*/
ssize_t read_command(char *command) {
    ssize_t bytes_read = read(STDIN_FILENO, command, MAX_COMMAND_SIZE - 1);
    if (bytes_read <= 0) {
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

/*This function execute the comand typed by the user and returns an error if the command is not found*/
void execute_command(const char *command){
    pid_t pid;
    pid = fork();

    if (pid == -1)
    {
        write_string(ERROR_MSG_OF_PROCESS_CREATION);
    }
    
    if (pid == 0)
    {
        /*The child executes the command*/
        execlp(command, command, NULL);

        write_string(ERROR_MSG_OF_UNKNOWN_COMMAND);
        exit(EXIT_FAILURE);
    }

    /*The parent waits until the child ends*/
    int status;
    wait(&status);
}

int main (void){ 
    char command[MAX_COMMAND_SIZE];

    write_string(WELCOME_MESSAGE);
    ssize_t bytes_read;
    while (1)
    {
        write_string(PROMPT);       
        bytes_read = read_command(command);
        if (bytes_read < MIN_COMMAND_SIZE)    
        {
            break;
        }
        if (command[0] == END_CHAR)    
        {
            continue;
        } 
        execute_command(command);   
    }
    

    return 0;
}