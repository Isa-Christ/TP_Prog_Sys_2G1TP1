#include <stdio.h>
#include <unistd.h>
#include <string.h>

#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\n Pour quitter, tapez 'exit'.\n"
#define PROMPT "enseash %"
#define LEN_MAX 256

/*this function uses the write syscall to display a null-terminated string in the standard output*/
void write_string(const char *message){
    write(STDOUT_FILENO, message, strnlen(message, LEN_MAX));
}


int main (void){ 
    write_string(WELCOME_MESSAGE);
    write_string(PROMPT);
    return 0;
}