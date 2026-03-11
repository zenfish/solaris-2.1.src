#!/sbin/sh
#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)valdrive.sh	1.4	92/07/14 SMI"       /* SVr4.0 1.5 */

################################################################################
#	Module Name: valdrive.sh
#	
#	Inputs:
#		$1 - group
#		$2 - type
#		$3 - device
#	
#	Description: Verify a valid device was entered.
################################################################################
device=`devattr $3 alias`
if [ $1 ] 
then
	list=`listdgrp $1`

	for x in `getdev type=$2 $list`
	do
		if [ "x$device" = "x$x" ]
		then
			exit 0
		fi
	done
	exit 1

elif [ "`getdev type=$2 $device`" = "$device" ]
then
	exit 0

else
	exit 1
fi
