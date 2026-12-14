# TP de synthèse – Ensea in the Shell

**Binôme :** Calisto Moulin – Moatsembellh El Nemrawi

**Majeure Informatique – 2ᵉ année – ENSEA**

Réalisation d'un micro-shell, `enseash`, qui lance des commandes et affiche des informations sur leur exécution.

## Compilation

```bash
gcc -Wall -Wextra enseash.c -o enseash && ./enseash        # Q1
gcc -Wall -Wextra enseashq2.c -o enseashq2 && ./enseashq2  # Q2
gcc -Wall -Wextra enseashq3.c -o enseashq3 && ./enseashq3  # Q3
gcc -Wall -Wextra enseashq4.c -o enseashq4 && ./enseashq4  # Q4
gcc -Wall -Wextra enseashq5.c -o enseashq5 && ./enseashq5  # Q5
gcc -Wall -Wextra enseashq6.c -o enseashq6 && ./enseashq6  # Q6
gcc -Wall -Wextra enseashq7.c -o enseashq7 && ./enseashq7  # Q7
```

---

## Q1 – Message d'accueil et prompt (`enseash.c`)

Le programme affiche le message d'accueil et un prompt, lit ce que tape l'utilisateur et le réaffiche, jusqu'à `exit` ou Ctrl+D.

- `write(STDOUT_FILENO, ...)` affiche sur la sortie standard. `printf` est interdit : il passe par un buffer et se mélange mal avec `read`/`write`.
- `read(STDIN_FILENO, buf, BUFSIZE - 1)` lit la ligne tapée et renvoie le nombre d'octets lus (`0` = Ctrl+D). On garde une case pour le `\0`.
- Le `\n` final est remplacé par `\0` pour obtenir une chaîne C.

<img width="742" height="287" alt="Exécution de la Q1 : lecture et réaffichage, puis exit" src="https://github.com/user-attachments/assets/d2abbeb2-fcec-4bf6-8491-8e553779c6a4" />

---

## Q2 – Exécution d'une commande simple (`enseashq2.c`)

## Prérequis

Les tests utilisent la commande `fortune` (affichage d'une citation aléatoire), qui n'est pas installée par défaut. Sur Ubuntu/Debian :

```bash
sudo apt install fortune
```

Boucle *read – eval – print* : le shell lit une commande sans argument, l'exécute, puis réaffiche le prompt `enseash % `.

1. `read` lit la commande. S'il renvoie `0` ou moins (Ctrl+D ou erreur), le shell se termine.
2. Si la commande est exactement `exit` (`strncmp` avec `strlen(EXIT_CMD) + 1` pour comparer aussi le `\0`), le shell se termine.
3. Sinon, `fork()` crée un fils :
   - **fils** (`pid == 0`) : `execlp(buf, buf, NULL)` remplace son code par la commande, cherchée dans le `PATH`. Si `execlp` échoue, il affiche `Command not found` et fait `exit(EXIT_FAILURE)`, sinon deux shells tourneraient en parallèle ;
   - **père** : `wait(&status)` attend la fin du fils avant de réafficher le prompt.

**Pourquoi un `fork` ?** `execlp` remplace le processus qui l'appelle. Sans `fork`, le shell serait remplacé par la commande et disparaîtrait après la première exécution.

<img width="937" height="327" alt="Exécution de la Q2 : date, fortune et commande inconnue" src="https://github.com/user-attachments/assets/5d6338ba-5de8-4326-89ee-2d892e4caada" />

---

## Q3 – Sortie du shell avec `exit` ou Ctrl+D (`enseashq3.c`)

Le shell se termine proprement avec la commande `exit` ou avec Ctrl+D, et affiche `Bye bye...`.

- **Ctrl+D** : le terminal signale la fin de fichier, `read` renvoie `0` et on sort de la boucle.
- **`exit`** : détecté avec `strncmp` **avant** le `fork`. Ce n'est pas un programme du `PATH` mais une commande interne au shell : si on la lançait dans un fils, elle ne terminerait que le fils, pas le shell.
- Les deux cas sortent de la boucle avec `break` et passent par le même `write` qui affiche `FINAL_PROMPT` (`"\nBye bye...\n"`).

<img width="772" height="271" alt="Exécution de la Q3 : sortie avec exit et avec Ctrl+D" src="https://github.com/user-attachments/assets/0a1f1889-5624-4c50-9104-324b01107089" />

---

## Q4 – Code de retour ou signal de la commande (`enseashq4.c`)

Le prompt affiche comment s'est terminée la commande précédente : `enseash [exit:0] %` ou `enseash [sign:9] %`.

- `wait(&status)` remplit `status` avec les informations de terminaison du fils.
- `WIFEXITED(status)` est vrai si le fils s'est terminé normalement (`exit` ou `return`) ; `WEXITSTATUS(status)` donne alors son code de sortie (`0` = succès).
- `WIFSIGNALED(status)` est vrai si le fils a été tué par un signal ; `WTERMSIG(status)` donne alors le numéro du signal (`9` pour `SIGKILL`).
- Au début de chaque tour de boucle, le prompt est construit avec `snprintf` à partir du `status` de la commande précédente, puis affiché avec `write`. Dans le format, `%%` produit le caractère `%`. Au tout premier tour, aucune commande n'a encore été lancée, et le prompt reste `enseash % `.

**Test du signal : le script `selfkill`**

Les commandes habituelles (`date`, `fortune`, `foo`…) se terminent toujours normalement, avec `exit` ou `return`. Elles ne testent donc que la branche `WIFEXITED`. Pour vérifier l'affichage `[sign:N]` (branche `WIFSIGNALED`), il faut un processus **tué par un signal**, et aucune commande standard ne fait ça toute seule. Nous avons donc écrit un petit script shell :

```bash
printf '#!/bin/sh\nkill -9 $$\n' > selfkill && chmod +x selfkill
```

- `printf` est ici la commande **bash** (pas la fonction C) : elle écrit le script dans le fichier `selfkill`. `chmod +x` le rend exécutable.
- `#!/bin/sh` (*shebang*) indique au noyau d'exécuter le fichier avec l'interpréteur `/bin/sh`.
- `$$` contient le PID du processus qui exécute le script : `kill -9 $$` lui envoie donc le signal 9, **SIGKILL**.
- Comme `exec` remplace le code du fils **sans changer son PID**, le processus tué est bien le fils créé par notre `fork`. Notre `wait(&status)` récupère alors « tué par le signal 9 ».

On le lance dans enseash avec `./selfkill`. Le `./` est nécessaire, car le dossier courant n'est pas dans le `PATH`.

Autres méthodes possibles : lancer `yes` puis faire `kill -9 $(pgrep -x yes)` depuis un **second terminal**, ce qui donne le même résultat avec deux terminaux. Ctrl+C ne convient pas : il envoie SIGINT à tous les processus au premier plan, donc aussi à notre shell, qui serait tué en même temps.

**Tests réalisés :**

| Commande tapée | Comment le fils se termine | Prompt suivant |
|---|---|---|
| `date` | normalement, code 0 | `enseash [exit:0] %` |
| `foo` | `execlp` échoue, le fils fait `exit(EXIT_FAILURE)` | `enseash [exit:1] %` |
| `./selfkill` (script qui s'envoie `kill -9`) | tué par le signal 9 (`SIGKILL`) | `enseash [sign:9] %` |


<img width="681" height="326" alt="Capture d&#39;écran 2026-12-14 085750" src="https://github.com/user-attachments/assets/2eb99d42-eba4-41b0-bd41-d069d83ce725" />

---

## Q5 – Temps d'exécution de la commande (`enseashq5.c`)

Le prompt affiche aussi le temps d'exécution de la commande précédente : `enseash [exit:0|10ms] %` ou `enseash [sign:9|5ms] %`.

- `clock_gettime(CLOCK_MONOTONIC, &start)` est appelé juste **avant** le `fork`, et `clock_gettime(CLOCK_MONOTONIC, &end)` juste **après** le `wait`. La mesure englobe donc la création du fils, l'exécution de la commande et sa terminaison.
- `CLOCK_MONOTONIC` est une horloge qui ne recule jamais, même si l'heure du système change : c'est celle qu'il faut pour mesurer une durée.
- Une `struct timespec` contient des secondes (`tv_sec`) et des nanosecondes (`tv_nsec`). La durée en millisecondes vaut :
  `(end.tv_sec - start.tv_sec) * 1000 + (end.tv_nsec - start.tv_nsec) / 1000000`
- La durée est ajoutée au prompt avec `snprintf` (`%ld`, car c'est un `long`).

**Test de la mesure du temps : le script `slow`**

Pour vérifier que le temps affiché est juste, il faut une commande dont on **connaît la durée**. `sleep 2` conviendrait, mais notre shell ne gère pas encore les arguments (c'est la Q6) : il chercherait un programme nommé littéralement `sleep 2`. Nous avons donc écrit un script sans argument qui fait le `sleep 2` à notre place :

```bash
printf '#!/bin/sh\nsleep 2\n' > slow && chmod +x slow
```

- Le fichier `slow` contient `#!/bin/sh` puis `sleep 2` : il est exécuté par `/bin/sh`, qui sait passer l'argument `2` à la commande `sleep`.
- Le processus reste endormi 2 secondes, puis se termine normalement : le prompt doit afficher environ `[exit:0|2000ms]`.

Résultat obtenu : `enseash [exit:0|2006ms] %`. Les quelques millisecondes en plus correspondent au `fork`, à l'`exec` et au lancement de `/bin/sh`.

À partir de la Q6, ce script ne sera plus nécessaire : on pourra taper directement `sleep 2` dans enseash.

**Tests réalisés :**

| Commande | Prompt suivant |
|---|---|
| `date` | `enseash [exit:0\|4ms] %` |
| `foo` (inconnue) | `enseash [exit:1\|51ms] %` |
| `./selfkill` | `enseash [sign:9\|1ms] %` |
| `./slow` (script qui fait `sleep 2`) | `enseash [exit:0\|2006ms] %` : la mesure correspond bien aux 2 secondes |

`foo` prend plus de temps que `date` : comme la commande n'existe pas, `execlp` doit parcourir tous les dossiers du `PATH` avant d'échouer. Sous WSL, le `PATH` contient aussi des dossiers Windows, plus lents à parcourir.


<img width="742" height="346" alt="Capture d&#39;écran 2026-12-14 093615" src="https://github.com/user-attachments/assets/0fbd452c-e9f9-4d04-96fb-2852e0ea5a9e" />

---

## Q6 – Commandes avec arguments (`enseashq6.c`)

Le shell accepte maintenant des commandes avec arguments, par exemple `hostname -i` ou `ls -l enseashq6`.

**Découpage de la ligne.** La ligne tapée est découpée en mots séparés par des espaces, et rangée dans un tableau `argv` terminé par `NULL` :

```
"ls -l enseashq6"   →   argv = {"ls", "-l", "enseashq6", NULL}
```

Le découpage est fait à la main, en parcourant `buf` caractère par caractère :
- on saute les espaces ;
- au début de chaque mot, on range **son adresse** dans `argv[i]` : aucune copie, les pointeurs désignent directement des cases de `buf` ;
- à la fin du mot, on remplace l'espace qui suit par `\0`, ce qui termine la chaîne de cet argument ;
- la boucle s'arrête à la fin de la ligne, ou quand `argv` est plein (`MAX_ARGS - 1`, pour garder une case pour le `NULL` final).

**Exécution avec `execvp`.** On remplace `execlp(buf, buf, NULL)` par `execvp(argv[0], argv)` :
- le `v` signifie que les arguments sont passés dans un **tableau** terminé par `NULL` (au lieu d'une liste avec `execlp`) ;
- le `p` signifie que `argv[0]` est cherché dans le `PATH` ;
- le tableau `argv` devient l'`argv` reçu par le `main` du programme lancé.

**Tests réalisés :**

| Commande | Résultat |
|---|---|
| `hostname -i` | adresse IP, `[exit:0\|2ms]` |
| `fortune -s` | citation courte, `[exit:0\|14ms]` |
| `ls -l enseashq6` | détail du fichier (deux arguments), `[exit:0\|3ms]` |
| `sleep 5` | `[exit:0\|5004ms]` : les arguments permettent maintenant de tester la mesure du temps sans script |

<img width="767" height="391" alt="Capture d&#39;écran 2026-12-14 113616" src="https://github.com/user-attachments/assets/9720c8f2-c0d5-4a89-b22b-592315bc5e40" />

---

## Q7 – Redirections vers stdin et stdout avec `<` et `>` (`enseashq7.c`)

Le shell gère maintenant les redirections :
- `commande > fichier` : la sortie de la commande est écrite dans `fichier` au lieu de l'écran ;
- `commande < fichier` : la commande lit `fichier` au lieu du clavier ;
- les deux peuvent être combinées : `sort < filelist.txt > sorted.txt`.

**Fonctionnement.** Les redirections sont préparées **dans le fils**, entre le `fork` et l'`execvp`. Si le shell les faisait lui-même, c'est sa propre sortie qui partirait dans le fichier, prompt compris.

Le fils parcourt `argv` à la recherche de `>` ou `<` :

1. **Ouverture du fichier** avec `open` :
   - pour `>` : `open(fichier, O_WRONLY | O_CREAT | O_TRUNC, droits)`, c'est-à-dire en écriture seule, en créant le fichier s'il n'existe pas et en écrasant son contenu s'il existe ;
   - pour `<` : `open(fichier, O_RDONLY)`, en lecture seule. Si le fichier n'existe pas, `perror` affiche l'erreur et le fils se termine avec `exit(EXIT_FAILURE)`.
2. **Redirection** avec `dup2(fd, STDOUT_FILENO)` (pour `>`) ou `dup2(fd, STDIN_FILENO)` (pour `<`). Le descripteur 1 (sortie standard) ou 0 (entrée standard) désigne alors le fichier ouvert. La commande lancée ensuite écrit ou lit donc dans le fichier **sans le savoir** : elle utilise ses descripteurs 0 et 1 comme d'habitude.
3. **Fermeture** de `fd` avec `close`, puisque le fichier reste accessible par le descripteur 0 ou 1.
4. **Nettoyage de `argv`** : on retire `>` ou `<` et le nom du fichier, en décalant les arguments suivants. La commande ne reçoit que ses vrais arguments.

Le message `Command not found` est écrit sur la sortie d'erreur (`STDERR_FILENO`, descripteur 2) : sinon, avec `commande_inconnue > fichier`, il serait écrit dans le fichier au lieu de s'afficher.

**Tests réalisés :**

| Commande | Résultat |
|---|---|
| `ls > filelist.txt` | rien ne s'affiche : la liste est écrite dans `filelist.txt` |
| `wc -l < filelist.txt` | `19` : `wc` lit le fichier comme si c'était le clavier |
| `sort < filelist.txt > sorted.txt` | les deux redirections dans la même commande |
| `cat sorted.txt` | la liste triée |

**Remarque :** `filelist.txt` apparaît dans sa propre liste. Le fils ouvre (et donc crée) le fichier **avant** de lancer `ls`, qui le voit alors dans le dossier. Bash se comporte de la même façon.

<img width="775" height="712" alt="Capture d&#39;écran 2026-12-14 115955" src="https://github.com/user-attachments/assets/5e057990-107c-4c0d-a636-e47ad8adf800" />
