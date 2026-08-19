#!/bin/bash

# Version 1.3.1

#################### Script Configuration ####################
backups_dir="/var/www/html/backups"
logs_dir="/var/www/html/logs"
zip_dir="/var/www/html/files"
today=$(date +"%FT%T")
today1=$(date +"%F")

# Database Configuration
user="port1234"
password="db0587"
host="localhost"
db_name="PortALogic5"

job_number=$(yq -r .general.job_number /home/elemech/Documents/pal/config.yaml)

#################### Script Sequence ####################

cd $zip_dir

# remove old files
rm *.zip

# backup mysql database
/home/elemech/Documents/pal/crontab/backup_database.sh

# get backup name
station_id=$(mysql $db_name -u $user -p$password <<<"select StationID from LocalPLC")
station_id=$(echo ${station_id:10}) # Remove "StationID ""

backup_name="station_${station_id}_backup_${today}.zip"
workspace_name="${job_number} - Station ${station_id} - ${today1} - Backup"

# create code workspace file
# -e: enable interpretation of backslash escapes
echo -e "{\n\t\"folders\": [\n\t\t{\n\t\t\t\"path\": \".\"\n\t\t}\n\t],\n\t\"settings\": {}\n}" >"${workspace_name}.code-workspace"

# copy directories
cp -r $backups_dir .
cp -r $logs_dir .

# zip files
# -r: recursive for all folders and files in directory
# -j: removes paths to files, but nothing is organized then
zip -r $backup_name backups logs "${workspace_name}.code-workspace"

# clean up files
rm "${workspace_name}.code-workspace"
rm -r backups
rm -r logs

# set file permissions to allow download
chmod 777 $zip_dir

# print name for python to capture to give to client for download
echo $backup_name

# exit
exit 0
