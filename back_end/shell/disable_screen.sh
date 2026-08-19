#!/bin/bash

while true; do
    echo 10-0038 | sudo tee /sys/bus/i2c/drivers/pm2203b_i2c/unbind
    sleep 1
done
