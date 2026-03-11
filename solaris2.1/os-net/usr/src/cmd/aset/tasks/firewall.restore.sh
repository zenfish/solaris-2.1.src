#!/bin/sh
#
# Copyright 1990, 1991 Sun Microsystems, Inc.  All Rights Reserved.
#
#
#ident	"@(#)firewall.restore.sh	1.2	92/07/14 SMI"
#
# This reverses the effect of firewall.task, which is assumed to have been
# run at least once.

CAT=/bin/cat
MV=/bin/mv
ADB=/bin/adb
ROUTED="/usr/sbin/in.routed"

arch=${ASETDIR}/archives/ipforwarding.arch
myname=`expr $0 : ".*/\(.*\)" \| $0`

fail()
{
   echo
   echo "$myname failed:"
   echo $*
   exit 1
}

echo
echo "Beginning $myname..."

if [ -f /unix ]
then
   KERNEL="/unix"
else
   if [ -f /stand/unix ]
   then
      KERNEL="/stand/unix"
   else
      fail "Could not find unix!"
   fi
fi

if [ "$ASETDIR" = "" ]
then
   fail "ASETDIR variable undefined."
fi

if [ $UID -ne 0 ]
then
   fail "Permission denied."
fi

if [ ! -s $arch ]
then
   fail "$arch not found."
fi

if [ ! -s ${ROUTED}.asetoriginal ]
then
   fail "${ROUTED}.asetoriginal not found."
fi

oldvalue=`$CAT ${ASETDIR}/archives/ipforwarding.arch`
case $oldvalue in
   -1 | 1 | 0)
      ;;
   *)
      fail "Invalid value in $arch.";;
esac

echo "ipforwarding?W $oldvalue" | $ADB -w $KERNEL > /dev/null
if [ $? -ne 0 ]
then
   fail "Could not restore old ipforwarding value."
fi

echo
echo "Restored ipforwarding to previous value - $oldvalue."

$MV ${ROUTED}.asetoriginal $ROUTED
if [ $? -ne 0 ]
then
   fail "Could not restore ${ROUTED}."
fi

echo
echo "Restored ${ROUTED}."

echo
echo "$myname completed."
