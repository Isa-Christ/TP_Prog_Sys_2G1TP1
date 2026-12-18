# TP de programmation système : mini-shell ENSEASH

## Objectif

Ce TP consiste à réaliser progressivement un mini-shell Unix en langage C.
Chaque fichier `enseash_N.c` représente une étape supplémentaire du projet.

Les principaux appels système utilisés sont `write`, `read`, `fork`, `execlp`, `execvp`, `wait`, `open` et `dup2`.

## Organisation

| Fichier | Fonction |
|---|---|
| `enseash_1.c` | Affiche le message d'accueil et l'invite |
| `enseash_2.c` | Lit une commande et l'exécute dans un processus fils |
| `enseash_3.c` | Ajoute la commande `exit` |
| `enseash_4.c` | Affiche le code de retour ou le signal de la commande précédente |
| `enseash_5.c` | Affiche aussi la durée d'exécution |
| `enseash_6.c` | Permet d'utiliser une commande avec plusieurs arguments |
| `enseash_7.c` | Ajoute les redirections d'entrée `<` et de sortie `>` |

Les programmes peuvent être compilés et exécutés avec les commandes suivantes :

```sh
gcc -Wall -Wextra enseash_N.c -o enseash_N
./enseash_N
```

Il faut remplacer `N` par le numéro de la partie à tester, de 1 à 7.

## Partie 1 : message d'accueil

Le premier programme affiche le message de bienvenue et l'invite `enseash % `.
L'affichage est réalisé avec l'appel système `write`.

## Partie 2 : exécution d'une commande

Le shell lit la commande saisie avec `read`, puis utilise `fork` pour créer un processus fils.
Le fils exécute la commande avec `execlp`, tandis que le père attend sa terminaison avec `wait`.

Si la commande n'existe pas, le fils affiche `command not found`.

Exemple :

```text
enseash % cfdsjlf
command not found
```

## Partie 3 : quitter le shell

Lorsque l'utilisateur saisit `exit`, le programme affiche `Bye Bye, Come again later ...` et se termine.
La terminaison par `Ctrl+D` affiche également ce message.

## Partie 4 : code de retour et signal

Après chaque commande, l'invite indique son état de terminaison :

```text
enseash [exit:0] %
enseash [sign:9] %
```

Les fonctions `WIFEXITED`, `WEXITSTATUS`, `WIFSIGNALED` et `WTERMSIG` permettent respectivement de distinguer une terminaison normale d'une terminaison par signal et d'obtenir sa valeur.

## Partie 5 : temps d'exécution

Cette version mesure la durée de chaque commande avec `clock_gettime(CLOCK_MONOTONIC)`. On calcule la différence de temps entre le alncement du processus fils et son arrêt et on convertit le résultat en millisecondes.

Le résultat est affiché en millisecondes dans l'invite :

```text
enseash [exit:0|25ms] %
enseash [sign:9|3ms] %
```

## Partie 6 : arguments

La ligne saisie est découpée en mots avec `strtok`.
La commande et ses arguments sont placés dans un tableau `argv`, puis exécutés avec `execvp`.

Exemple :

```text
enseash % ls -l
enseash [exit:0|2ms] %
```

## Partie 7 : redirections

Cette version recherche les opérateurs `<` et `>` dans la ligne de commande.

- `< fichier` redirige l'entrée standard ;
- `> fichier` redirige la sortie standard.

Dans le processus fils, les fichiers sont ouverts avec `open`, puis associés aux flux avec `dup2`.
Les erreurs sont écrites sur `STDERR_FILENO`.

Exemples :

```text
wc -l < texte.txt
ls -l > resultat.txt
```

Une syntaxe comme `wc -l <` ou `ls -l >` est considérée comme invalide et retourne un message d'erreur à l'utilisateur car le fichier d'écriture ou de lecture n'est pas spécifiée.

## Limites

Le shell ne gère pas les pipes, les redirections `>>`, les expressions logiques, l'historique des commandes ou l'expansion des variables.
Les fichiers 1 à 6 permettent déjà de tester les commandes simples, les arguments, le code de retour, le signal et la durée d'exécution.

## Documentation

- [man 2 write](https://man7.org/linux/man-pages/man2/write.2.html)
- [man 2 read](https://man7.org/linux/man-pages/man2/read.2.html)
- [man 2 fork](https://man7.org/linux/man-pages/man2/fork.2.html)
- [man 2 wait](https://man7.org/linux/man-pages/man2/wait.2.html)
- [man 3 execlp](https://man7.org/linux/man-pages/man3/execl.3.html)
- [man 3 execvp](https://man7.org/linux/man-pages/man3/exec.3.html)
- [man 3 strtok](https://man7.org/linux/man-pages/man3/strtok.3.html)
- [man 2 clock_gettime](https://man7.org/linux/man-pages/man2/clock_gettime.2.html)
- [man 2 open](https://man7.org/linux/man-pages/man2/open.2.html)
- [man 2 dup2](https://man7.org/linux/man-pages/man2/dup.2.html)
- [Documentation POSIX](https://pubs.opengroup.org/onlinepubs/9799919799/)

## Conclusion

Ce TP a permis de mettre en pratique `fork`, `exec`, `wait`, `read`, `write`, la gestion des signaux et des codes de retour, ainsi que les principales étapes de la création d'un shell.
