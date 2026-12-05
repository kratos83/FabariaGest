#!/bin/sh
# Raccoglie i testi dai soli sorgenti del repository (le cartelle di compilazione restano fuori).
# initdb e utility sono programmi a parte, che non caricano le traduzioni.

sorgenti=$(git ls-files '*.cpp' '*.h' '*.ui' '*.qml' | grep -vE '^(initdb|utility)/')

echo "Creo traduzione fabaria della lingua italiana"
lupdate $sorgenti -locations relative -ts fabaria/language/Italian.ts
echo "Creo traduzione fabaria della lingua inglese"
lupdate $sorgenti -locations relative -ts fabaria/language/English.ts
