#!/sbin/sh
#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)getdeffs.sh	1.3	92/07/14 SMI"       /* SVr4.0 1.1 */
echo "ALL"
while read fsys dummy  fsname dummy
do
	case $fsys in
	'#'* | '')
		continue
	esac
	case $fsname in
	'-')
		continue
	esac

	echo "${fsname}"
done < /etc/vfstab 
