#include <unistd.h>
#include <string.h>

#define PROMPT "$ ./enseash\nBienvenue dans le Shell ENSEA.\n Pour quitter, tapez 'exit'.\n> "
#define PROMPT2 "\nenseash%\n"
#define BUFSIZE 128

int main(void){
    char buf[BUFSIZE];
    while(1){
        write(STDOUT_FILENO, PROMPT, strlen(PROMPT)); //ecrit le message d'accueil
        ssize_t n = read(STDIN_FILENO, buf, BUFSIZE-1); //lit l'entier correspondant à la taille de l'entrée utilisateur
        
        if (buf[n - 1] == '\n') {
            buf[n - 1] = '\0';
        }
        if(n <= 0 || strcmp(buf, "exit") == 0 ) { //si l'utilisateur tape Ctrl+D ou 'exit', on quitte le shell
            break;
        }
        buf[n] = '\0';

        write(STDOUT_FILENO, buf, strlen(buf)); //on affiche ce que l'utilisateur a écrit
    }
    write(STDOUT_FILENO, PROMPT2, strlen(PROMPT2)); //on affiche le prompt de fin
    return 0;
}

// Taper gcc -Wall -Wextra enseash.c -o enseash && ./enseash pour compiler et exécuter le code
