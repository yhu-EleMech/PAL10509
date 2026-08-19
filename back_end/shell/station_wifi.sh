#!/bin/bash
#################### Script Configuration ####################

script_version="1.02"

# Database Configuration
user="port1234"
password="db0587"
host="localhost"
db_name="PortALogic5"

# Hardware
WiFi_device_name="wlp1s0"

# Logging
today=$(date +"%FT%T")
logfile=/var/www/html/logs/startup/${today}_wifi_startup.log
exec 3>&1 4>&2
trap 'exec 2>&4 1>&3' 0 1 2 3
exec 1>${logfile} 2>&1

# Other
root_password="EleMech0587"

#################### Script Sequence ####################

echo "$(date +"%FT%T") - script version: $script_version"

########## Software Checks

# MySQL
echo "$(date +"%FT%T") - wait for MySQL"
while true; do
	/etc/init.d/mysql status | grep "stopped\|dead\|failed"
	if [ $? -eq 0 ]; then
		sleep 1
	else
		while true; do
			result=$(mysql $db_name -u $user -p$password<<<"show tables")
			if [ $? -eq 0 ]; then
				break
			else
				sleep 1
			fi
		done
		break
	fi
done

# Network Bridge
echo "$(date +"%FT%T") - wait for bridge"
while true; do
	ip a s br0 | grep "br0"
	if [ $? -eq 0 ]; then
		break
	else
		sleep 1
	fi
done

# WiFi
echo "$(date +"%FT%T") - wait for WiFi hardware ($WiFi_device_name)"
while true; do
	ip a s $WiFi_device_name | grep "$WiFi_device_name"
	if [ $? -eq 0 ]; then
		break
	else
		sleep 1
	fi
done

########## Startup

echo "$(date +"%FT%T") - get variables from database"
while true; do
	q_res=$(mysql $db_name -u $user -p$password<<<"select Val from StationWiFi")
	if [ $? -eq 0 ]; then
		q_res=$(echo ${q_res:4})	# Remove "Val "	
		break
	else
		sleep 1
	fi
done

echo "$(date +"%FT%T") - put query result into array"
IFS=' ' read -r -a q_res_arr <<< "$q_res"
 
echo "$(date +"%FT%T") - set variables"
WiFi_enable=${q_res_arr[0]}
WiFi_network_name=${q_res_arr[1]}
WiFi_network_password=${q_res_arr[2]}
WiFi_enable_bridge=${q_res_arr[3]}
WiFi_ap_gateway=${q_res_arr[4]}
echo "$(date +"%FT%T") - configuration: ${q_res_arr[*]}"

# create network
if [ $WiFi_enable = 1 ]; then
	if [ $WiFi_enable_bridge = 1 ]; then
		echo "$(date +"%FT%T") - create WiFi bridge"
		echo $root_password | sudo -S nohup create_ap -m bridge $WiFi_device_name br0 $WiFi_network_name $WiFi_network_password &
	else
		echo "$(date +"%FT%T") - create WiFi access point"
		echo $root_password | sudo -S nohup create_ap -n $WiFi_device_name $WiFi_network_name $WiFi_network_password -g $WiFi_ap_gateway &
	fi
else
	echo "$(date +"%FT%T") - station WiFi is disabled"
	exit 1
fi

echo "$(date +"%FT%T") - station WiFi startup finished"
exit 0