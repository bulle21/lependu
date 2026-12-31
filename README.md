# Le pendu en langage C

![Le jeu du pendu](demo.gif)

ecrit avec ncurses


compilation : 
make

Choisit dans un dictionnaire le mot à chercher et adapte la difficulte en adaptant le nombre d'essais en fonction de la longueur du mot à trouver

lancement : 
lependu
ou lependu dico.txt
ou lependu prenoms.txt
ou lependu villes.txt
ou lependu pays.txt

## Version avec raylib

![Le pendu avec raylib](raylib/demo.gif)

Le même jeu dans une fenêtre, dans le dossier `raylib` : quatre thèmes (dictionnaire, pays, villes, prénoms), un clavier à la souris, et un bonhomme qui se dessine à chaque erreur.

```
cd raylib
make
./pendu-raylib
```

Il faut la bibliothèque raylib, cherchée dans `/usr/local`. Sinon : `make RAYLIB=/autre/dossier`.
