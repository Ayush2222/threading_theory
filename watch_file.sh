#!/bin/bash

FILE_TO_WATCH="./modules/05_atomic/main.cpp"
COMMAND_TO_RUN="clear && ./run.sh tsan 05_atomic"

# -p prevents running the command before the first change
echo "$FILE_TO_WATCH" | entr -p bash -c "$COMMAND_TO_RUN"

