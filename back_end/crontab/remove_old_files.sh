#!/bin/bash
# Version 1.01

# delete any files older than 30 days
find /var/www/html/cards/csv -mtime +30 -type f -delete
find /var/www/html/cards/pdf -mtime +30 -type f -delete
find /var/www/html/backups/mysql -mtime +30 -type f -delete
find /var/www/html/logs -mtime +30 -type f -delete
find /var/www/html/logs/general -mtime +30 -type f -delete
find /var/www/html/logs/startup -mtime +30 -type f -delete
find /var/www/html/logs/vpn -mtime +30 -type f -delete
find /var/www/html/logs/app -mtime +30 -type f -delete
find /var/www/html/reports -mtime +30 -type f -delete

# make sure temporary logs do not grow too big
#find /tmp -size +100M -delete

exit 0
