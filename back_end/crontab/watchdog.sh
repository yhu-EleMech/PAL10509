#!/bin/bash
# Version 1.00

# create watchdog
modprobe iTCO_wdt

# feed watchdog; will reboot automatically after about 33 seconds on Hamsing (default)
while true; do
    touch /dev/watchdog
    sleep 10
done

exit 1