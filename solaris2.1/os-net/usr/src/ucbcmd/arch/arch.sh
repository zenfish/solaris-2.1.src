#!/sbin/sh
#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#       Copyright(c) 1988, Sun Microsystems, Inc.
#       All Rights Reserved

#ident	"@(#)arch.sh	1.2	90/11/01 SMI"	/* SVr4.0 1.2	*/

#! /usr/bin/sh
# This shell script offers compatibility with the SunOS
# command arch. It invokes the uname routine with the -m
# option to retreive the same information.

USAGE="Usage: $0 [ -k | archname ]"
UNAME=/usr/bin/uname
 
case $# in
0)	OP=major;;
1)	case $1 in
	-k)     OP=minor;;
	sun*)   OP=compat;;
	*)      echo $USAGE;
                exit 1;;
        esac;;
*)      echo $USAGE;
        exit 1;;
esac

MINOR=`$UNAME -m`

case $MINOR in
sun4*)  MAJOR=sun4;;
*)      MAJOR=unknown;;
esac

case $OP in
major)  echo $MAJOR;;
minor)  echo $MINOR;;
compat) [ $1 = $MAJOR ] ; exit ;;
esac

exit 0

