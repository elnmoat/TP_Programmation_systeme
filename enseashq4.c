#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <stdio.h>

#define PROMPT "\nBienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT2 "enseash % "
#define PROMPT3 "Le processus fils a été tué par le code : %d\n"
#define PROMPT4 "Le processus fils a été tué par le signal : %d\n"
#define ERROR_MSG "Command not found\n"
#define BUFSIZE 128
#define EXIT_CMD "exit"
#define FINAL_PROMPT "\nBye bye...\n"

int main(void){
    char buf[BUFSIZE];
    pid_t pid;
    int status;

    write(STDOUT_FILENO, PROMPT, strlen(PROMPT)); 

    while(1){
        write(STDOUT_FILENO, PROMPT2, strlen(PROMPT2)); 
        ssize_t n = read(STDIN_FILENO, buf, BUFSIZE-1); 

        if(n <= 0){ //si l'utilisateur tape Ctrl+D, on quitte le shell
            break;
        }
        buf[n] = '\0'; // on ajoute le caractère de fin de chaine 
        
        if(buf[n - 1] == '\n'){ // on remplace le '\n' par un '\0'
            buf[n - 1] = '\0';
        }
        if(strncmp(buf, EXIT_CMD, strlen(EXIT_CMD)+1) == 0){ //si l'utilisateur tape exactement'exit'(on compare le \0 en faisant +1), on quitte le shell
            break; 
        }
        pid = fork();
        
        if(pid != 0){ // Si le processus est le parent
            wait(&status); // Le père (le shell) attend l'entrée d'une commande
            if (WIFEXITED(status)) { // le fils s'est terminé normalement ?
            int code = WEXITSTATUS(status); // récupère le code de sortie du fils
            snprintf(buf, BUFSIZE, PROMPT3, code); // Prends PROMPT3 et remplace %d par le code de sortie du fils et range dans buf
            write(STDOUT_FILENO, buf, strlen(buf));// affiche le message buf
            } 
            else if (WIFSIGNALED(status)) { // le fils a été tué par un signal ?
            int sig = WTERMSIG(status); // récupère le numéro du signal
            snprintf(buf, BUFSIZE, PROMPT4, sig);// Prends PROMPT4 et remplace %d par le numéro du signal et range dans buf
            write(STDOUT_FILENO, buf, strlen(buf));// affiche le message buf
            }
        } else { // Si le processus est l'enfant
            execlp(buf, buf, (char *)NULL); // le programme à chercher s'apelle buf, son nom est aussi buf 
            write(STDOUT_FILENO, ERROR_MSG, strlen(ERROR_MSG)); // si execlp échoue, on affiche un message d'erreur
            exit(EXIT_FAILURE); // on quitte le processus enfant en le tuant
        }
    }
    write(STDOUT_FILENO, FINAL_PROMPT, strlen(FINAL_PROMPT)); //on affiche le prompt de fin
    return 0;
}
