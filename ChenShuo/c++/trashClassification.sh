#!/bin/bash
export LD_LIBRARY_PATH=/opt/MVS/lib/aarch64/:$LD_LIBRARY_PATH
xhost +
export GDK_BACKEND=x11
export DISPLAY=:0
sudo chmod 666 /dev/ttyUSB0
./exe/main
# sudo shutdown -h now
