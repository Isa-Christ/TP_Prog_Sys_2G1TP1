# TP de programmation système : mini-shell ENSEASH

## Informations

- **Projet :** TP_Prog_Sys_2G1TP1
- **Objectif :** réaliser progressivement un mini-shell Unix nommé `enseash`
- **Langage :** C
- **Fonctions principales étudiées :** `write`, `read`, `fork`, `execlp`, `wait`, `exit`

## Organisation du projet

| Fichier | Fonction réalisée |
|---|---|
| `enseash_1.c` | Affichage du message de bienvenue et de l'invite |
| `enseash_2.c` | Lecture d'une commande, création d'un processus fils et attente du fils |
| `enseash_3.c` | Ajout de la commande `exit` et de l'affichage du message de fin |
| `enseash_1`, `enseash_2`, `enseash_3` | Executables correspondants |

## Partie 1 : affichage du message d'accueil

### Travail réalisé

Le programme affiche successivement :

```text
Bienvenue dans le Shell ENSEA.
 Pour quitter, tapez 'exit'.
enseash %
```

L'affichage est effectue avec l'appel systeme `write`, et non avec `printf`. La fonction `write_string` utilise `strnlen` pour determiner la longueur maximale de la chaine puis ecrit cette longueur sur la sortie standard (`STDOUT_FILENO`).

### Appels systeme utilises

- `write(STDOUT_FILENO, message, length)` : affiche un message sur le terminal.
- `strnlen(message, MAX_MESSAGE_SIZE)` : calcule la longueur de la chaine sans dépasser la taille maximale autorisee.

### Compilation et execution

```sh
gcc -Wall -Wextra enseash_1.c -o enseash_1
./enseash_1
```

Ce premier programme ne boucle pas encore : il affiche l'accueil et l'invite, puis se termine.

## Partie 2 : execution d'une commande simple

### Travail realise

Dans cette etape, le programme devient interactif.

1. Il affiche le message de bienvenue.
2. Il affiche l'invite `enseash % `.
3. Il lit une commande saisie au clavier.
4. Il supprime le caractere `\n` final.
5. Il crée un nouveau processus avec `fork`.
6. Le processus fils execute la commande avec `execlp`.
7. Le processus parent attend la fin du fils avec `wait`.
8. Le shell revient a l'invite pour la commande suivante.

### Lecture de la commande

La fonction `read_command` utilise l'appel systeme `read` sur `STDIN_FILENO`. Elle ecrit au maximum `MAX_COMMAND_SIZE - 1` caracteres dans le tableau `command`, puis ajoute le caractere de fin de chaine `'\0'`.

Si la saisie se termine par une touche Entrée, le caractère `'\n'` est remplacé par `'\0'`.

### Création et execution du processus

`fork` crée une copie du processus shell :

- si le resultat vaut `-1`, la création du processus a echoue ;
- si le resultat vaut `0`, nous sommes dans le processus fils ;
- sinon, nous sommes dans le processus parent.

Le fils lance la commande avec :

```c
execlp(command, command, NULL);
```

`execlp` recherche automatiquement l'executable dans les répertoires indiqués par la variable d'environnement `PATH`. Si elle échoue, le fils affiche `command not found` puis retourne avec le code d'échec `EXIT_FAILURE`.

Le parent appelle `wait(&status)` afin d'attendre la terminaison du processus fils avant d'afficher de nouveau l'invite.

### Exemples

```text
enseash % date
...
enseash % ls
...
enseash % commandeinconnue
command not found
enseash % 
```

Une saisie vide ne lance aucun processus : elle affiche simplement une nouvelle invite.

### Compilation et execution

```sh
gcc -Wall -Wextra enseash_2.c -o enseash_2
./enseash_2
```

La saisie est interrompue par EOF avec `Ctrl+D`.

## Partie 3 : sortie propre du shell

### Travail réalisé

La troisième version ajoute la reconnaissance de la commande `exit`.

Si l'utilisateur saisit exactement `exit`, le shell affiche :

```text
Bye Bye ...
```

Puis il retourne de la fonction `main` avec le code de retour `0`.

Le même message est également affiché lorsque la saisie se termine avec EOF (`Ctrl+D`) ou lorsqu'une entrée vide est reçue en fin de flux.

### Exemples

```text
enseash % exit
Bye Bye ...
```

```text
enseash % 
Bye Bye ...
```

### Compilation et execution

```sh
gcc -Wall -Wextra enseash_3.c -o enseash_3
./enseash_3
```

## Comparaison des trois étapes

| Etape | Boucle principale | Lecture | Fork / exec | Sortie |
|---|---|---|---|---|
| 1 | Non | Non | Non | Fin automatique |
| 2 | Oui | Oui | Oui | EOF |
| 3 | Oui | Oui | Oui | `exit` ou EOF |

## Limites actuelles

- Une commande ne prend pas encore en charge les arguments séparés par des espaces.
- Les caractères tels que `<`, `>`, `|`, `&&` ou `;` ne sont pas interprétés.
- Aucun historique de commandes n'est implemente.
- Le code d'état du processus fils n'est pas encore affiche dans l'invite.
- Les noms de fonctions, de constantes et les commentaires peuvent être améliorés dans une éventuelle version suivante.

## Conclusion

Ce TP met en oeuvre les mécanismes de base d'un shell Unix :

- communication avec le terminal grâce aux appels système `read` et `write` ;
- création de processus grâce à `fork` ;
- remplacement du programme du processus fils grâce à `execlp` ;
- synchronisation du parent avec l'enfant grâce à `wait` ;
- gestion d'une boucle interactive et sortie propre avec `exit` ou EOF.