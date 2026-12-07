# TP de synthèse – Ensea in the Shell

**Binôme :** Calisto Moulin – Moatsembellh El Nemrawi

**Majeure Informatique – 2ᵉ année – ENSEA**

## Objectif

Réaliser un micro-shell, `enseash`, qui lance des commandes et affiche des informations sur leur exécution.

## Organisation du dépôt

| Fichier | Question |
|---|---|
| `enseash.c` | Q1 – message d'accueil, prompt et lecture de l'entrée |
| `enseashq2.c` | Q2 – exécution d'une commande simple (boucle REPL) |

## Compilation et exécution

```bash
gcc -Wall -Wextra enseash.c -o enseash && ./enseash        # Q1
gcc -Wall -Wextra enseashq2.c -o enseashq2 && ./enseashq2  # Q2
```

---

## Q1 – Message d'accueil et prompt

**Ce qui est fait :** le programme affiche le message d'accueil et un prompt, lit ce que tape l'utilisateur et le réaffiche. Il s'arrête quand l'utilisateur tape `exit` ou Ctrl+D.

**Appels système utilisés :**
- `write(STDOUT_FILENO, buf, len)` : écrit `len` octets sur la sortie standard (descripteur 1). Il remplace `printf`, interdit dans le TP, car `printf` passe par un buffer et se mélange mal avec `read`/`write` ;
- `read(STDIN_FILENO, buf, BUFSIZE - 1)` : lit la ligne tapée au clavier (descripteur 0) et renvoie le nombre d'octets lus. On lit au plus `BUFSIZE - 1` octets pour garder une place pour le `\0`.

**Fonctionnement :**
1. dans une boucle `while (1)`, le message d'accueil et le prompt sont affichés avec `write` ;
2. `read` attend que l'utilisateur appuie sur Entrée ;
3. le `\n` final est remplacé par `\0` pour obtenir une chaîne C ;
4. si `read` renvoie `0` (Ctrl+D) ou si la chaîne vaut `"exit"`, on sort de la boucle ;
5. sinon, le texte saisi est réaffiché avec `write`.

Les messages (`PROMPT`, `PROMPT2`) et la taille du buffer (`BUFSIZE`) sont définis par des `#define`, pour éviter les valeurs « magiques ».

**Exemple :**
```
$ ./enseash
Bienvenue dans le Shell ENSEA.
 Pour quitter, tapez 'exit'.
> hello
hello$ ./enseash
Bienvenue dans le Shell ENSEA.
 Pour quitter, tapez 'exit'.
> exit

enseash%
```
<img width="683" height="110" alt="Capture d&#39;écran 2026-12-07 111216" src="https://github.com/user-attachments/assets/834bb433-e720-49ed-be84-d9dffb55dea7" />

---

## Q2 – Exécution d'une commande simple (REPL)

**Ce qui est fait :** boucle *read – eval – print*. Le shell lit une commande sans argument, l'exécute, puis réaffiche le prompt `enseash % ` en attendant la commande suivante.

**Appels système utilisés :**
- `write` : affichage du message d'accueil (une seule fois, avant la boucle), du prompt et des messages d'erreur ;
- `read` : lecture de la commande. Il renvoie le nombre d'octets lus, `0` en fin de fichier (Ctrl+D) et `-1` en cas d'erreur ;
- `fork()` : crée un processus fils, copie du shell. Il renvoie `0` dans le fils et le PID du fils dans le père ;
- `execlp(buf, buf, (char *)NULL)` : remplace le code du fils par le programme demandé, recherché dans le `PATH` (le `p` de `execlp`). Le premier argument est le programme à chercher, le second devient son `argv[0]`, et `NULL` termine la liste des arguments ;
- `wait(&status)` : le père attend la fin du fils ;
- `exit(EXIT_FAILURE)` : termine le fils si `execlp` a échoué.

**Fonctionnement :**
1. le message d'accueil est affiché une seule fois, puis la boucle affiche le prompt `enseash % ` ;
2. `read` lit la commande. Si `read` renvoie `0` ou moins (Ctrl+D ou erreur), on quitte le shell ;
3. on termine la chaîne par `\0` et on remplace le `\n` final par `\0` ;
4. si la commande est exactement `exit`, on quitte le shell. La comparaison se fait avec `strncmp(buf, EXIT_CMD, strlen(EXIT_CMD) + 1)` : le `+ 1` inclut le `\0` dans la comparaison, pour que `exitx` ne soit pas pris pour `exit` ;
5. sinon, `fork()` crée un fils :
   - **dans le fils** (`pid == 0`) : `execlp` remplace le fils par la commande (par exemple `/usr/bin/date`). Si `execlp` revient, c'est qu'il a échoué : le fils affiche `Command not found` et se termine avec `exit(EXIT_FAILURE)`. Sans cet `exit`, le fils continuerait la boucle et deux shells liraient le clavier en même temps ;
   - **dans le père** : `wait(&status)` bloque jusqu'à la fin du fils. Le prompt ne revient qu'une fois la commande terminée, et le fils ne reste pas à l'état zombie.

**Pourquoi un `fork` ?** `execlp` remplace le code du processus qui l'appelle. Sans `fork`, le shell lui-même serait remplacé par la commande et disparaîtrait après la première exécution. Le fils devient la commande, pendant que le père (le shell) continue.

**Exemple :**
```
Bienvenue dans le Shell ENSEA.
Pour quitter, tapez 'exit'.
enseash % date
Mon Dec  7 11:06:17 CET 2026
enseash % fortune
Today is what happened to yesterday.
enseash % foo
Command not found
enseash % exit
```
<img width="687" height="262" alt="Capture d&#39;écran 2026-12-07 111419" src="https://github.com/user-attachments/assets/f9217d20-5c3a-4fbd-87f8-2a0e88d70829" />
