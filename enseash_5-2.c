#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <sys/wait.h>

#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT "enseash % "
/* In a snprintf format, "%%" prints a literal '%' */
#define PROMPT_WITH_EXIT_CODE "enseash [exit:%d|%ldms] %% "
#define PROMPT_WITH_SIGNAL "enseash [sign:%d|%ldms] %% "
#define EXIT_COMMAND "exit"
#define GOODBYE_MESSAGE "Bye bye...\n"
#define NEW_LINE "\n"
#define MAX_MESSAGE_SIZE 1024
#define MAX_COMMAND_SIZE 512
#define MAX_PROMPT_SIZE 64
#define ERROR_MSG_OF_PROCESS_CREATION "error during the fork function\n"
#define ERROR_MSG_OF_UNKNOWN_COMMAND "command not found\n"
#define ERROR_MSG_OF_CLOCK "error during the clock_gettime function\n"
#define END_CHAR '\0'
#define NO_COMMAND_RUN_YET -1
#define MS_PER_SECOND 1000L
#define NS_PER_MS 1000000L

/* Displays a null-terminated string on the given file descriptor using the write syscall */
void write_to(int fd, const char *message){
    write(fd, message, strnlen(message, MAX_MESSAGE_SIZE));
}

/* Displays a null-terminated string on the standard output */
void write_string(const char *message){
    write_to(STDOUT_FILENO, message);
}

/* Displays the prompt. After a command, it shows how that command ended
   (exit code or signal) and how long it ran, in milliseconds.
   snprintf only formats into a buffer: the output itself still goes through write */
void display_prompt(int last_status, long elapsed_ms){
    char prompt[MAX_PROMPT_SIZE];

    if (last_status == NO_COMMAND_RUN_YET) {
        write_string(PROMPT);
        return;
    }
    if (WIFEXITED(last_status)) {
        snprintf(prompt, MAX_PROMPT_SIZE, PROMPT_WITH_EXIT_CODE,
                 WEXITSTATUS(last_status), elapsed_ms);
    } else if (WIFSIGNALED(last_status)) {
        snprintf(prompt, MAX_PROMPT_SIZE, PROMPT_WITH_SIGNAL,
                 WTERMSIG(last_status), elapsed_ms);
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

/* Returns the time elapsed between start and end, in milliseconds.
   A timespec holds whole seconds (tv_sec) plus nanoseconds (tv_nsec) */
long elapsed_milliseconds(const struct timespec *start, const struct timespec *end){
    return (end->tv_sec - start->tv_sec) * MS_PER_SECOND
         + (end->tv_nsec - start->tv_nsec) / NS_PER_MS;
}

/* Executes the command in a child process, waits for it and returns the
   status filled in by wait (exit code or signal).
   The execution time is stored in *elapsed_ms.
   CLOCK_MONOTONIC is used because it never jumps back or forward
   when the system date is changed, unlike CLOCK_REALTIME */
int execute_command(const char *command, long *elapsed_ms){
    int status;
    struct timespec start, end;

    if (clock_gettime(CLOCK_MONOTONIC, &start) == -1) {
        write_to(STDERR_FILENO, ERROR_MSG_OF_CLOCK);
        return NO_COMMAND_RUN_YET;
    }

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

    /* The parent waits until the child ends, then stops the timer */
    wait(&status);

    if (clock_gettime(CLOCK_MONOTONIC, &end) == -1) {
        write_to(STDERR_FILENO, ERROR_MSG_OF_CLOCK);
        return NO_COMMAND_RUN_YET;
    }
    *elapsed_ms = elapsed_milliseconds(&start, &end);
    return status;
}

int main(void){
    char command[MAX_COMMAND_SIZE];
    ssize_t bytes_read;
    int last_status = NO_COMMAND_RUN_YET;
    long elapsed_ms = 0;

    write_string(WELCOME_MESSAGE);
    while (1) {
        display_prompt(last_status, elapsed_ms);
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
        last_status = execute_command(command, &elapsed_ms);
    }

    write_string(GOODBYE_MESSAGE);
    return EXIT_SUCCESS;
}
