#!/bin/bash
# Version 1.8.1
#################### Script Configuration ####################
now=$(date +"%y-%m-%d")	# get current date
now_excel=$(date +"%D %H:%M")	# get current date & time in excel format

# MySQL
user="port1234"
password="db0587"
host="localhost"
db_name="PortALogic5"

# Files
file_dir="/var/www/html/logs/general"
file="$file_dir/logging_$now.csv"	# backup name and directory
netplan_config="/etc/netplan/01-network-manager-all.yaml"

#################### Script Sequence ####################

# get CPU temperatures
core_0_temp=$(sensors -fj | jq -r '."coretemp-isa-0000"."Core 0"."temp2_input"')
core_1_temp=$(sensors -fj | jq -r '."coretemp-isa-0000"."Core 1"."temp3_input"')
core_2_temp=$(sensors -fj | jq -r '."coretemp-isa-0000"."Core 2"."temp4_input"')
core_3_temp=$(sensors -fj | jq -r '."coretemp-isa-0000"."Core 3"."temp5_input"')

temp_status="CPU 1: $core_0_temp F, CPU 2: $core_1_temp F, CPU 3: $core_2_temp F, CPU 4: $core_3_temp F"

# get mysql status and ping controller
contr_connected=0
/etc/init.d/mysql status | grep "stopped\|dead\|failed"
if [ $? -eq 0 ]; then
	mysql_status="MySQL is not running"
	contr_status="Controller (${contr_ip_address}) not pinged"
else
	mysql_status="MySQL is running"
	
	# a. ping controller
	contr_ip_address=$(mysql $db_name -u $user -p$password<<<"select ControllerIpAddress from LocalPLC")
	contr_ip_address=$(echo ${contr_ip_address:20})	# Remove "ControllerIpAddress "	
	
	fping -c1 -t300 $contr_ip_address 2>/dev/null 1>/dev/null	# ping once with 300ms timeout
	if [ "$?" = 0 ]; then
		contr_status="Controller (${contr_ip_address}) connected"
		contr_connected=1
	else
		contr_status="Controller (${contr_ip_address}) not connected"
	fi
fi

# ping gateway
gateway_ip_address=$(/sbin/ip route | awk '/default/ { print $3 }')
if [ -n "$gateway_ip_address" ]; then
	fping -c1 -t300 $gateway_ip_address 2>/dev/null 1>/dev/null	# ping once with 300ms timeout
	if [ "$?" = 0 ]; then
		gateway_status="Gateway (${gateway_ip_address}) connected"
	else
		gateway_status="Gateway (${gateway_ip_address}) not connected"
	fi
else
	gateway_status="Gateway not found"
fi

# get total average CPU usage for the past minute
avg_cpu_use=$(uptime)
## split response
IFS=',' read -ra avg_cpu_use_arr <<< "$avg_cpu_use"
## find cpu usage
avg_cpu_use=""
for i in "${avg_cpu_use_arr[@]}"; do :
	if [[ $i == *"load average"* ]]; then
		avg_cpu_use=$i
		break		
	fi
done
## create response
avg_cpu_use=$(echo ${avg_cpu_use:16})	# Remove "  load average: "
if [[ -z "${avg_cpu_use// }" ]]; then
	avg_cpu_use="CPU: N/A%%"
	exit -1
else
	avg_cpu_use="CPU: ${avg_cpu_use}%%"
fi

# get RAM usage
ram_use=$(free -m)
## split response by new lines
IFS=$'\n' read -rd '' -a ram_use_arr <<< "$ram_use"
## remove extra spaces
ram_use="${ram_use_arr[1]}"
ram_use=$(echo "$ram_use" | tr -s " ")
## split response by spaces
IFS=' ' read -ra ram_use_arr <<< "$ram_use"
## get variables
total_ram="${ram_use_arr[1]}"
ram_use="${ram_use_arr[2]}"
## create response
ram_use="RAM: ${ram_use}/${total_ram} MB"

# get uptime
up_time=$(uptime -p)

# add line to log file
printf "$now_excel" >> "$file"
printf ", " >> "$file"
printf "$temp_status" >> "$file"
printf ", " >> "$file"
printf "$avg_cpu_use" >> "$file"
printf ", " >> "$file"
printf "$ram_use" >> "$file"
printf ", " >> "$file"
printf "$mysql_status" >> "$file"
printf ", " >> "$file"
printf "$contr_status" >> "$file"
printf ", " >> "$file"
printf "$gateway_status" >> "$file"
printf ", " >> "$file"
printf "$up_time" >> "$file"

printf "\n" >> "$file"

exit 0
