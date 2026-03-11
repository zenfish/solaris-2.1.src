#!/bin/sh
#
# @(#)installboot.sh 1.2 91/05/17 SMI
#

Usage="Usage: `basename $0` bootblk raw-device"

away() {
	echo $2
	exit $1
}

test $# -ne 2 && away 1 "$Usage"

BOOTBLK=$1
DEVICE=$2
test ! -f $BOOTBLK && away 1 "$BOOTBLK: File not found"
test ! -c $DEVICE && away 1 "$DEVICE: Not a character device"
test ! -w $DEVICE && away 1 "$DEVICE: Not writeable"
test ! -r $DEVICE && away 1 "$DEVICE: Not readable"

dd if=$DEVICE of=/tmp/label$$ bs=1b count=1 2>/dev/null
cat /tmp/label$$ $BOOTBLK | dd of=$DEVICE bs=1b count=16 conv=sync 2>/dev/null
rm -f /tmp/label$$
exit 0
