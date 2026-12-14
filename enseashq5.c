#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <stdio.h>
#include <time.h>

#define PROMPT "\n Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'. \n"
#define PROMPT2 "enseash % "
#define PROMPT_EXIT "enseash [exit:%d|%ldms] %% "// On utilise %ld car duree_ms est de type long
#define PROMPT_SIGN "enseash [sign:%d|%ldms] %% "
#define ERROR_MSG "Command not found\n"
#define BUFSIZE 128
#define EXIT_CMD "exit"
#define FINAL_PROMPT "\nBye bye...\n"
#define MILLE 1000
#define UN_MILLION 1000000

int main(void){
    char buf[BUFSIZE];
    char prompt_buf[BUFSIZE];
    pid_t pid;
    pid_t w_pid = 0;
    int status = 0;
    long duree_ms = 0;

    write(STDOUT_FILENO, PROMPT, strlen(PROMPT)); 

    while(1){
        if(w_pid <= 0){ // aucune commande n'a encore été exécutée
            write(STDOUT_FILENO, PROMPT2, strlen(PROMPT2)); 

        } else if (WIFEXITED(status)) {// Cas code renvoyé
            snprintf(prompt_buf, BUFSIZE, PROMPT_EXIT, WEXITSTATUS(status), duree_ms);//On remplace d dans PROMPT_EXIT par ce que renvoie WEXISTATUS(status) et on range le résultat dans prompt_buf
            write(STDOUT_FILENO, prompt_buf, strlen(prompt_buf)); //On affiche le résultat dans la console

        } else if (WIFSIGNALED(status)) {// Cas signal renvoyé

            snprintf(prompt_buf, BUFSIZE, PROMPT_SIGN, WTERMSIG(status), duree_ms);
            write(STDOUT_FILENO, prompt_buf, strlen(prompt_buf));
        }

        ssize_t n = read(STDIN_FILENO, buf, BUFSIZE-1); // lit la commande tapée sur l'entrée standard et renvoie le nombre d'octets lus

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
        // Gestion de l'horloge
        struct timespec start, end;
        clock_gettime(CLOCK_MONOTONIC, &start);
        pid = fork();
        
        if(pid != 0){
            w_pid = wait(&status);
            clock_gettime(CLOCK_MONOTONIC, &end);
            duree_ms = (end.tv_sec - start.tv_sec) * MILLE //tv_sec donne les sec puis on convertis en ms
            + (end.tv_nsec - start.tv_nsec) / UN_MILLION; //tv_nsec donne les ns puis on convertis en ms
        } else {

            execlp(buf, buf, (char *)NULL); // le programme à chercher s'apelle buf, son nom est aussi buf
            write(STDOUT_FILENO, ERROR_MSG, strlen(ERROR_MSG)); // si execlp échoue, on affiche un message d'erreur
            exit(EXIT_FAILURE); // on quitte le processus enfant en le tuant
        }

    }
    write(STDOUT_FILENO, FINAL_PROMPT, strlen(FINAL_PROMPT)); //on affiche le prompt de fin
    return 0;
}
// Taper gcc -Wall -Wextra enseashq5.c -o enseashq5 && ./enseashq5 pour compiler et exécuter le code
