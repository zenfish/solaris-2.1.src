#!/bin/sh
#
# Copyright 1990, 1991 Sun Microsystems, Inc.  All Rights Reserved.
#
#
#ident	"@(#)firewall.sh	1.2	92/07/14 SMI"
#
# Makes the local machine a firewall
#
# Assumption: this is run at the high level of security. Other
# ASET tasks are making sure that there is no + in /etc/hosts.equiv
# and no /.rhosts files.
# 
# This script does 2 things:
#
# 1) Turn the kernel variable 'ip_forwarding' off, thereby ensuring
#    that the firewall will not pass on IP packets.
#
# 2) Ensure in.routed is started with -q flag. This prevents routing info
#    from being visible.  This could be done by editing /etc/rc.local.
#    But it could be error-prone. What we will do is:
#
#    - Move /usr/etc/in.routed to /usr/etc/in.routed.asetoriginal
#    - Create a script in the name of /usr/etc/in.routed that turns around
#      and calls /usr/etc/in.routed.asetoriginal with -q flag.

ADB="/bin/adb"
ROUTED="/usr/sbin/in.routed"

echo
echo "*** Begin Firewall Task ***"

if [ -f /unix ]
then
   KERNEL="/unix"
else
   if [ -f /stand/unix ]
   then
      KERNEL="/stand/unix"
   else
      echo "Could not find unix!"
      exit 1
   fi
fi

if [ "$PREV_ASETSECLEVEL" = "high" -a "$DOWNGRADE" = "true" ]
then
   $ASETDIR/tasks/firewall.restore
   exit $?
fi

if [ "$ASETSECLEVEL" != "high" ]
then
   echo
   echo "Task skipped for security levels other than high."
   exit 0
fi

#if [ "$PREV_ASETSECLEVEL" = "high" ]
#then
#   echo
#   echo "Task already executed."
#   exit 0
#fi

if [ $UID -ne 0 ]
then
   echo
   echo "You are not authorized to convert the machine to be a firewall."
   exit 1
fi

# old value of ip_forwarding
oldvalue=`echo "ipforwarding?X" | $ADB $KERNEL | $AWK -F: '{ print $2 }'`
# get rid of white spaces
oldvalue=`echo $oldvalue`
if [ "$oldvalue" = "ffffffff" ]
then
   oldvalue=-1
fi
case $oldvalue in
   0 | 1 | -1)
      # valid value
      ;;
   *)
      echo
      echo "Invalid old ipforwarding value $oldvalue! Task skipped!"
      exit 1
      ;;
esac

done_already=false
if [ "$oldvalue" = "-1" ]
then
   echo
   echo "IP forwarding already disabled."
   done_already=true
else
   echo "ipforwarding?W -1" | $ADB -w $KERNEL > /dev/null
   if [ $? -ne 0 ]
   then
      echo
      echo "Could not change ipforwarding field in $KERNEL."
      exit 1
   fi
   echo
   echo "Disabled IP forwarding. Reboot the system to reload the kernel."
fi

if [ -f ${ROUTED}.asetoriginal ]
then
   echo
   echo "ROUTED daemon already configured to be opaque."
else
   $MV $ROUTED ${ROUTED}.asetoriginal
   if [ $? -ne 0 ]
   then
      echo
      echo "Could not rename ${ROUTED}."
      exit 1
   fi
   echo
   echo "#!/bin/sh" > ${ROUTED}
   if [ $? -ne 0 ]
   then
      echo
      echo "Could not create new ${ROUTED} script."
      exit 1
   fi
   echo "${ROUTED}.asetoriginal -q \$*" >> ${ROUTED}
   /bin/chmod 0755 ${ROUTED}
   if [ $? -ne 0 ]
   then
      echo
      echo "Could not chmod new ${ROUTED} script."
      exit 1
   fi
   echo
   echo "Renamed ${ROUTED} to ${ROUTED}.asetorignal;"
   echo "Installed new ${ROUTED} script."
fi

if [ "$done_already" != "true" ]
then
   echo $oldvalue > ${ASETDIR}/archives/ipforwarding.arch
fi

echo
echo "*** End Firewall Task ***"
