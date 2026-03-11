#!/sbin/sh
#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)getclass.sh	1.4	92/07/22 SMI"
#	       /* SVr4.0 1.3 */
# getclass.sh : Get only the classes linked to the printer
# to use for default values.

if [ "$lp_default" = "none" ]
then
	echo none;
	exit;
fi
if grep "^$lp_default$" /etc/lp/classes/* > /tmp/class.$$;
then
	if [ "`ls /etc/lp/classes/* | wc -l`" = "      1 " ]
	then
		ls /etc/lp/classes;
	else
		cat /tmp/class.$$ | sed 's/\/etc\/lp\/classes\///gp' |
        	cut -f1 -d":" | tail -1f;
	fi
else
	echo none;
fi;
rm -f /tmp/class.$$
