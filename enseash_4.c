#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/wait.h>

#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT "enseash % "
/* In a snprintf format, "%%" prints a literal '%' */
#define PROMPT_WITH_EXIT_CODE "enseash [exit:%d] %% "
#define PROMPT_WITH_SIGNAL "enseash [sign:%d] %% "
#define EXIT_COMMAND "exit"
#define GOODBYE_MESSAGE "Bye bye...\n"
#define NEW_LINE "\n"
#define MAX_MESSAGE_SIZE 1024
#define MAX_COMMAND_SIZE 512
#define MAX_PROMPT_SIZE 64
#define ERROR_MSG_OF_PROCESS_CREATION "error during the fork function\n"
#define ERROR_MSG_OF_UNKNOWN_COMMAND "command not found\n"
#define END_CHAR '\0'
#define NO_COMMAND_RUN_YET -1

/* Displays a null-terminated string on the given file descriptor using the write syscall */
void write_to(int fd, const char *message){
    write(fd, message, strnlen(message, MAX_MESSAGE_SIZE));
}

/* Displays a null-terminated string on the standard output */
void write_string(const char *message){
    write_to(STDOUT_FILENO, message);
}

/* Displays the prompt. After a command, it shows how that command ended:
   its exit code if it returned normally, or the signal that killed it.
   snprintf only formats into a buffer: the output itself still goes through write */
void display_prompt(int last_status){
    char prompt[MAX_PROMPT_SIZE];

    if (last_status == NO_COMMAND_RUN_YET) {
        write_string(PROMPT);
        return;
    }
    if (WIFEXITED(last_status)) {
        snprintf(prompt, MAX_PROMPT_SIZE, PROMPT_WITH_EXIT_CODE, WEXITSTATUS(last_status));
    } else if (WIFSIGNALED(last_status)) {
        snprintf(prompt, MAX_PROMPT_SIZE, PROMPT_WITH_SIGNAL, WTERMSIG(last_status));
    } else {
        strncpy(prompt, PROMPT, MAX_PROMPT_SIZE);
    }
    write_string(prompt);
}

/* Reads the command typed by the user and returns the number of bytes read
   (0 means end of file, i.e. <ctrl>+d on an empty line) */
ssize_t read_command(char *command) {
    ssize_t bytes_read = read(STDIN_FILENO, command, MAX_COMMAND_SIZE - 1);
    if (bytes_read <= 0) {
        return bytes_read;
    }
    /* Replace the final '\n' (sent by the Enter key) by the end of string */
    if (command[bytes_read - 1] == '\n') {
        command[bytes_read - 1] = END_CHAR;
    } else {
        command[bytes_read] = END_CHAR;
    }
    return bytes_read;
}

/* Returns 1 if the command is exactly "exit", 0 otherwise.
   sizeof includes the final '\0', so "exitfoo" is not taken as "exit" */
int is_exit_command(const char *command){
    return strncmp(command, EXIT_COMMAND, sizeof(EXIT_COMMAND)) == 0;
}

/* Executes the command in a child process, waits for it
   and returns the status filled in by wait (exit code or signal) */
int execute_command(const char *command){
    int status;
    pid_t pid = fork();

    if (pid == -1) {
        write_to(STDERR_FILENO, ERROR_MSG_OF_PROCESS_CREATION);
        return NO_COMMAND_RUN_YET;
    }

    if (pid == 0) {
        /* The child executes the command; execlp only returns on failure */
        execlp(command, command, (char *)NULL);
        write_to(STDERR_FILENO, ERROR_MSG_OF_UNKNOWN_COMMAND);
        exit(EXIT_FAILURE);
    }

    /* The parent waits until the child ends */
    wait(&status);
    return status;
}

int main(void){
    char command[MAX_COMMAND_SIZE];
    ssize_t bytes_read;
    int last_status = NO_COMMAND_RUN_YET;

    write_string(WELCOME_MESSAGE);
    while (1) {
        display_prompt(last_status);
        bytes_read = read_command(command);

        if (bytes_read <= 0) {
            /* <ctrl>+d: the terminal did not echo a newline, so we add one */
            write_string(NEW_LINE);
            break;
        }
        if (command[0] == END_CHAR) {
            continue;
        }
        if (is_exit_command(command)) {
            break;
        }
        last_status = execute_command(command);
    }

    write_string(GOODBYE_MESSAGE);
    return EXIT_SUCCESS;
}
