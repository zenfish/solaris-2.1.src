#!/sbin/sh
#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)valdisk.sh	1.4	92/07/14 SMI"       /* SVr4.0 1.3 */

################################################################################
#	Module Name: valdisk.sh
#	
#	Inputs:
#		$1 - group
#		$2 - device
#	
#	Description: Verify that a valid disk was entered.
################################################################################
device=`devattr $2 alias`
if [ $1 ] 
then
	list=`listdgrp $1`

	for x in `getdev type=disk $list 2>/dev/null`
	do
		if [ "x$device" = "x$x" ]
		then
			break
		fi
	done
	if [ "x$device" != "x$x" ]
	then
		exit 1
	fi
fi

if [ "`getdev type=disk $device`" = "$device" ]
then
	root=`getdev -a type=dpart mountpt=/`
	usr=`getdev -a type=dpart mountpt=/usr`

	IFS=" 	,"
	reserved=no
	for dpart in `devattr $device dpartlist 2>/dev/null`
	do
		if [ $dpart = $usr ] || [ $dpart = $root ] 
		then
			reserved=yes
			break
		fi
		bdev=`devattr $dpart bdevice 2>/dev/null`
		if [ $? -eq 0 ]
		then
			/sbin/mount | grep ${bdev} > /dev/null 2>&1
			if [ $? -eq 0 ]
			then
				reserved=yes
				break
			fi
		fi
	done
	[ "$reserved" = no ] && exit 0
fi

exit 1
