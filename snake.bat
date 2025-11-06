@echo off
title DJ Snake - Lancement
color 0A

:: Compilation et exécution en une ligne
gcc snake.c -o snake.exe -lncurses && snake.exe

pause