#!/bin/sh
#
#       @(#)root_hacks.sh 1.5 92/07/13 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#
# modify this script to perform any special hacks for the root fs
# called by config/root_cmds
#
# MNT       - path to root of the root filesystem
#
 
Myname=$0
if [ $MNT"x" = "x" ]; then
        echo "${Myname}: MNT undefined, bailing out"
        exit 1
fi

echo "Installing root HACKS"

if ( egrep -s '^rpc:[ 	][ 	]*nisplus[ 	]*nis[ 	]files[ 	]*$' ${MNT}/etc/nsswitch.conf ) ; then
	echo "${MNT}/etc/nsswitch.conf already hacked for rpc"
else
	( echo "/rpc:" ; echo "c" ; echo "rpc: nisplus nis files"; echo "." ; echo "w" ; echo "w" ; echo "q" ) | ed -s ${MNT}/etc/nsswitch.conf > /dev/null
	echo "changed rpc lines in ${MNT}/etc/nsswitch.conf"
	
fi

# make it so root can rlogin into CD os
if grep '^CONSOLE' ${MNT}/etc/default/login > /dev/null ; then
    # found it, so root only on console - use ed to disable
    echo "disabling root only on console in ${MNT}/etc/default/login"
    ( echo "/^CONSOLE/" ; echo "s/^/#/" ; echo "w"; echo "w"; echo "q" ) | \
        ed -s ${MNT}/etc/default/login >/dev/null
fi

echo "root HACKS end"
