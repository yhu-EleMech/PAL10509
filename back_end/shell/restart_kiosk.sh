#!/bin/bash

# close all chrome instances
killall -w -r chrome

# clear chrome user
rm -r /home/elemech/.config/google-chrome/Default/*
rm -r /home/elemech/.cache/google-chrome/Default/*

# restart chrome
echo EleMech0587 | sudo -S su elemech -c "nohup google-chrome --kiosk http://localhost/index.html &"

exit 0
