#!/bin/bash

#Definisci il percorso e il comando
PERCORSO="/home/ertoto/RTAssig"  # Cambia con il tuo percorso
COMANDO="source install/local_setup.sh"

gnome-terminal --working-directory="$PERCORSO" -- bash -c "$COMANDO; exec bash"