#!/bin/bash
#################### Script Configuration ####################

script_version="1.50.4"

# Devices Used (true/false)
matrix_display_used=$(yq -r .mo_lvk204_25.used /home/elemech/Documents/pal/config.yaml)
kiosk_app_used=$(yq -r .general.node_app_used /home/elemech/Documents/pal/config.yaml)
google_chrome_used=true

# Software Used
watchdog_used=true
softdog_used=false
wait_for_network_used=false # only works on Ubuntu 18.04+

# Database Configuration
user="port1234"
password="db0587"
host="localhost"
db_name="PortALogic5"

# Other
startup_delay=0 # seconds
matrix_display_vid_pid="1b3d:0157"
root_password="EleMech0587"

# Cache / Config Directories
directories=(
    "/home/elemech/.cache/chromium"
    "/home/elemech/.config/chromium"
)

# Logging
today=$(date +"%FT%T")
logfile=/var/www/html/logs/startup/${today}_startup.log
exec 3>&1 4>&2
trap 'exec 2>&4 1>&3' 0 1 2 3
exec 1>${logfile} 2>&1

#################### Script Sequence ####################

echo "$(date +"%FT%T") - script version: $script_version"

########## Hardware checks

# Matrix Orbital
if [ "$matrix_display_used" = true ]; then
	echo "$(date +"%FT%T") - wait for Matrix display"
	while true; do
		lsusb | grep $matrix_display_vid_pid &>/dev/null
		if [ $? -eq 0 ]; then
			break
		else
			sleep 1
		fi
	done

	#echo "$(date +"%FT%T") - sleep for 40 seconds because of garbage on display"
	#sleep 40
fi

########## Software Checks

# MySQL
echo "$(date +"%FT%T") - wait for MySQL (mariadb)"
counter=0
while true; do
	UP=$(pgrep mariadb | wc -l)
	if [ $counter -gt 60 ]; then # 1 minute
		echo "$(date +"%FT%T") - mariadb has not started in one minute, restart the service"
		echo $root_password | sudo -S service mariadb restart
		counter=0
	elif [ "$UP" -ne 1 ]; then
		sleep 1
		((counter++))
	else
		counter=0
		while true; do
			result=$(mysql $db_name -u $user -p$password <<<"select count(*) as cnt from information_schema.tables")
			result=$(echo ${result:4})   # Remove "cnt "
			if [ $counter -gt 60 ]; then # 1 minute
				echo "$(date +"%FT%T") - cannot query mariadb in one minute, restart the service"
				echo $root_password | sudo -S service mariadb restart
				counter=0
			elif [ $result -gt 0 ]; then
				echo "$(date +"%FT%T") - mariadb is running and can be queried"
				break
			else
				sleep 1
				((counter++))
			fi
		done
		break
	fi
done

# Network
if [ "$wait_for_network_used" = true ]; then
	echo "$(date +"%FT%T") - wait for network"
	while true; do
		ip route | grep "linkdown"
		if [ $? -eq 0 ]; then
			sleep 1
		else
			echo "$(date +"%FT%T") - network is up"
			break
		fi
	done
fi

# apache2
if [ "$kiosk_app_used" = true ]; then
	echo "$(date +"%FT%T") - wait for apache2"
	counter=0
	while true; do
		UP=$(pgrep apache2 | wc -l)
		if [ $counter -gt 60 ]; then # 1 minute
			echo "$(date +"%FT%T") - apache2 has not started in one minute, restart the service"
			echo $root_password | sudo -S service apache2 restart
			counter=0
		elif [ "$UP" -gt 0 ]; then
			echo "$(date +"%FT%T") - apache2 is running"
			break
		else
			sleep 1
			((counter++))
		fi
	done
fi

########## Startup

# Startup Delay
if (($startup_delay > 0)); then
	echo "$(date +"%FT%T") - sleep for $startup_delay seconds"
	sleep $startup_delay
fi

# create watchdog
if [ "$watchdog_used" = true ]; then
	echo "$(date +"%FT%T") - create watchdog"
	echo $root_password | sudo -S modprobe iTCO_wdt

	# for AMD CPU's
	echo $root_password | sudo -S modprobe acquirewdt
	echo $root_password | sudo -S modprobe advantechwdt
elif [ "$softdog_used" = true ]; then
	echo "$(date +"%FT%T") - create softdog"
	echo $root_password | sudo -S modprobe softdog
fi

# Run main code
echo "$(date +"%FT%T") - start linux-kiosk-admin in pm2"
echo $root_password | sudo -S pm2 start /home/elemech/Documents/admin/pm2.json -u root

echo "$(date +"%FT%T") - start portalogic REST in pm2"
echo $root_password | sudo -S pm2 start /home/elemech/Documents/pal/rest/pm2.json -u root

echo "$(date +"%FT%T") - start portalogic C++ in pm2"
echo $root_password | sudo -S pm2 start /home/elemech/Documents/pal/pm2.json -u root

echo "$(date +"%FT%T") - pm2 save"
echo $root_password | sudo -S pm2 save

# Start OpenKiosk
# Note: to find saved preferences file: in openkiosk admin panel --> Help --> Troubleshooting Information --> open directory --> prefs.js --> copy lines to /home/elemech/Documents/openkiosk/openkiosk.cfg for remote update
# /home/elemech/.mdg/openkiosk/7h6b6iib.default-default-1/prefs.js
if [ "$kiosk_app_used" = true ]; then
	#echo "$(date +"%FT%T") - start touchscreen driver"
	#echo $root_password | sudo -S systemctl start eGTouchD

	# make sure update popups do not show
	echo "$(date +"%FT%T") - kill update notifier popup"
	pkill update-notifier

	# check if webservice is up
	echo "$(date +"%FT%T") - check if webservice is up"
	url="http://localhost:8080/check_alive"
	while true; do
		status=$(curl --silent --get --connect-timeout 5 --output /dev/null --write-out "%{http_code}" ${url})
		if [ $status -ne 200 ]; then
			echo "$(date +"%FT%T") - webservice is not up yet"
			sleep 1
		else
			echo "$(date +"%FT%T") - webservice is up"
			break
		fi
	done

	# check if pal website is up
	echo "$(date +"%FT%T") - check if pal website is up"
	while true; do
		if curl -I "http://localhost/pal/index.html" 2>&1 | grep -w "200"; then
			echo "$(date +"%FT%T") - pal website is up"
			break
		else
			echo "$(date +"%FT%T") - pal website is not up yet"
			sleep 1
		fi
	done

	# move mouse to bottom corner of screen
	echo "$(date +"%FT%T") - automatically hide mouse after a delay"
	nohup unclutter --timeout 1 &

	# start Web App
	if [ "$google_chrome_used" = true ]; then
		echo "$(date +"%FT%T") - clear Chrome cache and config"

		# New Pi Process, Eliminates Removal Errors
		# Loop through each directory
		for dir in "${directories[@]}"; do
			# Check if directory exists
			if [ -d "$dir" ]; then
				# Remove directory
				echo "$root_password" | sudo -S rm -r "$dir"
				echo "Directory $dir removed successfully."
			else
				echo "Directory $dir does not exist. Skipping removal."
			fi
		done

		# John Custom
		# Wait for pm2 processes to be started and online
		echo "$(date +"%FT%T") - Waiting for pm2 Processes to be done"
		while true; do
			if sudo pm2 list | grep -q 'online'; then
				 break
			fi
			sleep 1
		done

		# Start Chromium Browser
		while true; do
			echo "$(date +"%FT%T") - Pm2 done, start Chromium Browser in Kiosk mode"
			nohup chromium-browser --no-restore-session --kiosk --no-sandbox --noerrdialogs --disable-infobars --incognito --disable-pinch --disable-features=OverscrollHistoryNavigation "http://localhost/pal" &

			echo "$(date +"%FT%T") - sleep 60 seconds"
			sleep 60

			echo "$(date +"%FT%T") - check if chromium is running"
			if pgrep -f "chromium-browser" >/dev/null; then
				echo "$(date +"%FT%T") - chrome is running"
				break
			else
				echo "$(date +"%FT%T") - chrome is not running, kill and try again"
				echo $root_password | sudo -S pkill -f chromium-browser
			fi
		done
	else
		# clear OpenKiosk cache
		echo "$(date +"%FT%T") - clear OpenKiosk cache"
		echo $root_password | sudo -S rm -r /home/elemech/.mdg/openkiosk
		echo $root_password | sudo -S rm -r /home/elemech/.cache/mdg

		echo "$(date +"%FT%T") - start OpenKiosk"
		nohup OpenKiosk &
	fi
fi

echo "$(date +"%FT%T") - startup finished"
exit 0
