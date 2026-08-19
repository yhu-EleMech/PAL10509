#! /bin/bash
#################### Script Configuration ####################

script_version="1.10"
debug=false

# IP Addresses
elemech_server="remote.elemechinc.com"
elemech_server_ip="50.194.82.82"
openvpn_server_ip="10.10.0.1"

google_compute_engine="cloud.portalogic.info"
google_openvpn_server_ip="10.2.0.1"

aws_ec2="vpn.portalogic.com"
aws_ec2_openvpn_server_ip="10.12.0.1"

modem_gateway="10.0.0.1"

# Other
modem_gateway_used=false
google_compute_engine_used=false
aws_ec2_used=true
ping_timeout=750 # milliseconds
root_password="EleMech0587"
wait_for_network_used=true # only works on Ubuntu 18.04 or higher

# Logging
today=$(date +"%FT%T")
logfile=/var/www/html/logs/vpn/${today}_vpn_start.log
exec 3>&1 4>&2
trap 'exec 2>&4 1>&3' 0 1 2 3
exec 1>${logfile} 2>&1

#################### Script Sequence ####################

echo "$(date +"%FT%T") - script version: $script_version"

########## Hardware checks

# Network
if [ "$wait_for_network_used" = true ]; then
	echo "$(date +"%y-%m-%d %H:%M:%S") - wait for network"
	while true; do
		ip route | grep "linkdown"
		if [ $? -eq 0 ]; then
			sleep 1
		else
			break
		fi
	done
fi

########## Startup

# add correct routes to network
if [ "$modem_gateway_used" = true ]; then
	echo "$(date +"%FT%T") - add correct routes to network"
	echo $root_password | sudo -S route add 8.8.8.8 gw $modem_gateway
	echo $root_password | sudo -S route add 8.8.4.4 gw $modem_gateway
	echo $root_password | sudo -S route add $elemech_server gw $modem_gateway
	echo $root_password | sudo -S route add $elemech_server_ip gw $modem_gateway
fi

# ping OpenVPN server
if [ "$google_compute_engine_used" = true ]; then
	echo "$(date +"%FT%T") - ping public IP of OpenVPN Server: $google_compute_engine"
elif [ "$aws_ec2_used" = true ]; then
	echo "$(date +"%FT%T") - ping public IP of OpenVPN Server: $aws_ec2"
else
	echo "$(date +"%FT%T") - ping public IP of OpenVPN Server: $elemech_server"
fi
while true; do
	# ping once with timeout
	if [ "$google_compute_engine_used" = true ]; then
		fping -c1 -t${ping_timeout} $google_compute_engine 2>/dev/null 1>/dev/null
	elif [ "$aws_ec2_used" = true ]; then
		fping -c1 -t${ping_timeout} $aws_ec2 2>/dev/null 1>/dev/null
	else
		fping -c1 -t${ping_timeout} $elemech_server 2>/dev/null 1>/dev/null
	fi
	if [ "$?" = 0 ]; then
		if [ "$google_compute_engine_used" = true ]; then
			echo "$(date +"%FT%T") - successfully pinged $google_compute_engine"
			echo ""
		elif [ "$aws_ec2_used" = true ]; then
			echo "$(date +"%FT%T") - successfully pinged $aws_ec2"
			echo ""
		else
			echo "$(date +"%FT%T") - successfully pinged $elemech_server"
		fi
		break
	else
		if [ "$debug" = true ]; then # prevent continously building log file
			if [ "$google_compute_engine_used" = true ]; then
				echo "$(date +"%FT%T") - ping $google_compute_engine failed; try again in 1 minute"
			elif [ "$aws_ec2_used" = true ]; then
				echo "$(date +"%FT%T") - ping $aws_ec2 failed; try again in 1 minute"
			else
				echo "$(date +"%FT%T") - ping $elemech_server failed; try again in 1 minute"
			fi
		fi
		sleep 60
	fi
done

# create OpenVPN tap adapters
#echo "$(date +"%FT%T") - create OpenVPN tap adapter(s)"
#openvpn --mktun --dev tap0
#openvpn --mktun --dev tap1	# needed for second tunnel

# start the OpenVPN service
# all .conf files in /etc/openvpn are started
# systemctl status openvpn@aws_client.service
# systemctl status openvpn@client.service
# systemctl status openvpn@server.service
echo "$(date +"%FT%T") - start the OpenVPN service"
systemctl start openvpn

# delay for the OpenVPN service
echo "$(date +"%FT%T") - 10 second delay for OpenVPN service"
sleep 10

# try to ping the OpenVPN server within 2 hours
echo "$(date +"%FT%T") - try to ping the OpenVPN server within 2 hours"
counter=0
while true; do
	# ping once with timeout
	if [ "$google_compute_engine_used" = true ]; then
		fping -c1 -t${ping_timeout} $google_openvpn_server_ip 2>/dev/null 1>/dev/null
	elif [ "$aws_ec2_used" = true ]; then
		fping -c1 -t${ping_timeout} $aws_ec2_openvpn_server_ip 2>/dev/null 1>/dev/null
	else
		fping -c1 -t${ping_timeout} $openvpn_server_ip 2>/dev/null 1>/dev/null
	fi

	if [ "$?" = 0 ]; then
		if [ "$google_compute_engine_used" = true ]; then
			echo "$(date +"%FT%T") - successfully pinged $google_openvpn_server_ip"
		elif [ "$aws_ec2_used" = true ]; then
			echo "$(date +"%FT%T") - successfully pinged $aws_ec2_openvpn_server_ip"
		else
			echo "$(date +"%FT%T") - successfully pinged $openvpn_server_ip"
		fi
		break
	elif [ $counter -gt 120 ]; then # 2 hours
		if [ "$google_compute_engine_used" = true ]; then
			echo "$(date +"%FT%T") - could not ping Google Compute Engine OpenVPN server ($google_openvpn_server_ip) in 2 hours"
		elif [ "$aws_ec2_used" = true ]; then
			echo "$(date +"%FT%T") - could not ping Google Compute Engine OpenVPN server ($aws_ec2_openvpn_server_ip) in 2 hours"
		else
			echo "$(date +"%FT%T") - could not ping OpenVPN server ($openvpn_server_ip) in 2 hours"
		fi
		echo "$(date +"%FT%T") - stop the OpenVPN service"
		systemctl stop openvpn
		echo "$(date +"%FT%T") - script failed: -1"
		exit -1
	else
		if [ "$google_compute_engine_used" = true ]; then
			echo "$(date +"%FT%T") - ping $google_openvpn_server_ip failed; try again in 1 minute"
		elif [ "$aws_ec2_used" = true ]; then
			echo "$(date +"%FT%T") - ping $aws_ec2_openvpn_server_ip failed; try again in 1 minute"
		else
			echo "$(date +"%FT%T") - ping $openvpn_server_ip failed; try again in 1 minute"
		fi
		sleep 60
		((counter++))
	fi
done

# delay for bridge to be created if it exists
# sleep 15

# create, add to bridge, and configure OpenVPN tap adapter
# if [[ $(brctl show br0) ]]; then
# 	echo "$(date +"%FT%T") - bridge already exists, add tap0 to it and set promiscuous mode"
# 	echo $root_password | sudo -S brctl addif br0 tap0
# 	echo $root_password | sudo -S ifconfig tap0 0.0.0.0 promisc up
# else
# 	echo "$(date +"%FT%T") - create bridge then add tap0 to it and set promiscuous mode"
# 	echo $root_password | sudo -S brctl addbr br0
# 	echo $root_password | sudo -S brctl addif br0 eth0
# 	echo $root_password | sudo -S brctl addif br0 tap0
# 	echo $root_password | sudo -S ifconfig tap0 0.0.0.0 promisc up
# fi
# NOTE: brctl addbr br0 && brctl addif br0 enp3s0 && brctl addif br0 tap0 && ifconfig tap0 0.0.0.0 promisc up

echo "$(date +"%FT%T") - script finished"
exit 0
