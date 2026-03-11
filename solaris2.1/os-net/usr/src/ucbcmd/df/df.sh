#!/sbin/sh
#
# ident	"@(#)df.sh	1.2	92/07/30 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
#
# Replace /usr/ucb/df
#

ARG=-k
count=1
num=$#

if [ $# -lt 1 ]
then
	/usr/sbin/df $ARG
        exit 0
fi

while [ "$count" -le "$num" ]
do
	flag=$1
	case $flag in
	'-a')
		ARG="$ARG -a"
		;;
	'-t')
		ARG="$ARG -F"
		shift
		ARG="$ARG $1"
		count=`expr $count + 1`
		;;
	'-i')
		ARG="$ARG -F ufs -o i"
		;;
	*)
		ARG="$ARG $flag"
                ;;
	esac
	if [ "$count" -lt "$num" ]
	then
		shift
	fi
	count=`expr $count + 1`
done
/usr/sbin/df $ARG
exit 0
