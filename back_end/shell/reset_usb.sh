#!/bin/bash

if [ $1 -eq 0 ]; then	# reset with bus-port
	cd /sys/bus/usb/drivers/usb
	echo $1 > unbind
	sleep 3
	echo $1 > bind
elif [ $1 -eq 1 ]; then	# reset with vid:pid
	usb_modeswitch -R -v 0x${2} -p 0x${3}
	sleep 60	# second reset required after delay for recovery
	usb_modeswitch -R -v 0x${2} -p 0x${3}
fi

exit 0
