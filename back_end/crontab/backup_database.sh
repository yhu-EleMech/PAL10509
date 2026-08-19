#!/bin/bash

# Database credentials
user="port1234"
password="db0587"
host="localhost"
db_name="PortALogic5"
 
# Other options
backup_path="/var/www/html/backups/mysql"
date=$(date +"%y-%m-%d")

# Dump database into SQL file
mysqldump --routines --user=$user --password=$password --host=$host $db_name > $backup_path/$db_name_$date.sql

# Set File Permissions
chmod 777 $backup_path/$db_name_$date.sql

# Delete files older than 30 days
find $backup_path/* -mtime +30 -exec rm {} \;

exit 0
