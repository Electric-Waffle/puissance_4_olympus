#!/bin/bash

# Compilation du projet
gcc -o jeu_puissance_4 puissance_4.c -lSDL2 -lSDL2_image -lSDL2_ttf -lSDL2_mixer -lm

# Vérification de la réussite
if [ $? -eq 0 ]; then
    clear
    echo "Compilation réussie. Exécution du programme..."
    ./jeu_puissance_4
else
    echo "Erreur de compilation."
fi