#!/bin/bash

PERCORSO="/home/ertoto/RTAssig"
COMANDO="source install/local_setup.sh"

gnome-terminal --working-directory="$PERCORSO" -- bash -c "$COMANDO; exec bash"