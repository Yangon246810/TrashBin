#!/bin/bash

for node in display_node classify_node; do
    pids=$(ps aux | grep $node | grep -v grep | awk '{print $2}')
    if [ -n "$pids" ]; then
        echo "Killing $node (PIDs: $pids)"
        kill -9 $pids
    else
        echo "$node is not running."
    fi
done