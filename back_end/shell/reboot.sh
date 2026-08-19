#!/bin/bash

sync

pkill gnome-terminal

pkill chrome

sync

sleep 1

echo b > /proc/sysrq-trigger

exit 0