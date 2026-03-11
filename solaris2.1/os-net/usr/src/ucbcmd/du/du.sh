#!/sbin/sh
#
# ident	"@(#)du.sh	1.1	92/03/05 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
#
# Replace /usr/ucb/du
#

ARG=-k
count=1
num=$#

if [ $# -lt 1 ]
then
	/usr/bin/du $ARG
        exit 0
fi

while [ "$count" -le "$num" ]
do
	flag=$1
	ARG="$ARG $flag"
	shift
	count=`expr $count + 1`
done
/usr/bin/du $ARG
exit 0
