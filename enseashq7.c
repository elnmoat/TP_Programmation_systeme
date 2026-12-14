#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <stdio.h>
#include <time.h>
#include <fcntl.h>

#define PROMPT "\nBienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT2 "enseash % "
#define PROMPT_EXIT "enseash [exit:%d|%ldms] %%"// On utilise %ld car duree_ms est de type long
#define PROMPT_SIGN "enseash [sign:%d|%ldms] %% "
#define ERROR_MSG "Command not found\n"
#define BUFSIZE 128
#define EXIT_CMD "exit"
#define FINAL_PROMPT "\nBye bye...\n"
#define MILLE 1000
#define UN_MILLION 1000000
#define MAX_ARGS 32

int main(void){
    char buf[BUFSIZE];
    char prompt_buf[BUFSIZE];
    char *argv[MAX_ARGS];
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

        int i = 0;
        int j = 0;
        while(buf[j] != '\0' && i < MAX_ARGS - 1){ // découpe buf en arguments dans argv tout en protégeant la taille max
            while(buf[j] == ' '){ // saute les espaces
                j++;
            }
            if(buf[j] == '\0'){ // fin de la chaine dans le buffer
                break;
            }
            argv[i++] = &buf[j]; // stocke l'adresse du début de l'argument dans argv[i], puis incrémente i
            while(buf[j] != '\0' && buf[j] != ' '){ // avance jusqu'à la fin de l'argument
                j++;
            }
            if(buf[j] != '\0'){ // si on s'est arrêté sur un espace
                buf[j] = '\0'; // remplace l'espace par '\0' pour terminer l'argument courant
                j++; // avance j pour passer au caractère suivant
            }
        }
        argv[i] = NULL; // On termine le tableau d'arguments argv par NULL

        if(argv[0] == NULL){
            continue;
        }
        if(strncmp(argv[0], EXIT_CMD, strlen(EXIT_CMD)+1) == 0){ //si l'utilisateur tape exactement'exit'(on compare le \0 en faisant +1), on quitte le shell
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
            int k = 0;
            while(argv[k] != NULL){ // parcourt argv pour chercher les redirections '<' et '>'
                if(strncmp(argv[k], ">", 2) == 0 && argv[k + 1] != NULL){ // redirection de stdout vers un fichier
                    int fd = open(argv[k + 1], O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH); // ouvre ou crée le fichier en écriture seule et écrase s'il existe
                    if(fd < 0){
                        perror("open"); // affiche un message d'erreur si open échoue
                        exit(EXIT_FAILURE); // on quitte le processus enfant en le tuant
                    }
                    dup2(fd, STDOUT_FILENO); // copie fd sur STDOUT_FILENO (ferme STDOUT_FILENO avant)
                    close(fd); // ferme le descripteur fd

                    int m = k;
                    while(argv[m + 2] != NULL){ // décale les arguments pour retirer '>' et le nom du fichier
                        argv[m] = argv[m + 2];
                        m++;
                    }
                    argv[m] = NULL; // On termine le tableau d'arguments argv par NULL
                    continue;
                } else if(strncmp(argv[k], "<", 2) == 0 && argv[k + 1] != NULL){ // redirection de stdin depuis un fichier
                    int fd = open(argv[k + 1], O_RDONLY); // ouvre le fichier en lecture seule
                    if(fd < 0){
                        perror("open"); // affiche un message d'erreur si open échoue
                        exit(EXIT_FAILURE); // on quitte le processus enfant en le tuant
                    }
                    dup2(fd, STDIN_FILENO); // copie fd sur STDIN_FILENO (ferme STDIN_FILENO avant)
                    close(fd); // ferme le descripteur fd

                    int m = k;
                    while(argv[m + 2] != NULL){ // décale les arguments pour retirer '<' et le nom du fichier
                        argv[m] = argv[m + 2];
                        m++;
                    }
                    argv[m] = NULL; // On termine le tableau d'arguments argv par NULL
                    continue;
                }
                k++; // passe à l'argument suivant
            }

            execvp(argv[0], argv); // le programme à chercher s'apelle argv[0], avec ses arguments dans argv
            write(STDOUT_FILENO, ERROR_MSG, strlen(ERROR_MSG)); // si execvp échoue, on affiche un message d'erreur
            exit(EXIT_FAILURE); // on quitte le processus enfant en le tuant
        }

    }
    write(STDOUT_FILENO, FINAL_PROMPT, strlen(FINAL_PROMPT)); //on affiche le prompt de fin
    return 0;
}
// Taper gcc -Wall -Wextra enseashq7.c -o enseashq7 && ./enseashq7 pour compiler et exécuter le code
