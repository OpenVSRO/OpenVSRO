#!/bin/bash
# The answer of the SQL Server Browser: every instance is at TCP port 1433 (see net.sh).
# Request: 0x04 and the name of the instance; answer: 0x05, the length (2 bytes), the text.
export LC_ALL=C
name=$(timeout 1 head -c 64 | tr -cd 'A-Za-z0-9_$#-')
text="ServerName;DOCKER;InstanceName;${name:-MSSQLSERVER};IsClustered;No;Version;10.0.0.0;tcp;1433;;"
size=$(printf '%02x%02x' $((${#text} & 255)) $((${#text} >> 8)))
printf "\\x05\\x${size:0:2}\\x${size:2:2}%s" "$text"
