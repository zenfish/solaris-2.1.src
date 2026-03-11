#! /bin/sh
#
#       @(#)S01cdinit.sh 1.4 92/07/13 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#

#
#*****	S30sysid.net
#
# invoke sysidnet, which gets hostname & if on net, IP address
#

/usr/sbin/sysidnet

#***** S69inet
# 
# Set configurable parameters.
#
ndd -set /dev/tcp tcp_old_urp_interpretation 1

#*****	S71rpc

echo "starting rpc services:\c"
echo " rpcbind\c"
/usr/sbin/rpcbind > /dev/console 2>&1

# Configure NIS or NIS+
echo " sysidnis\c"
/usr/sbin/sysidnis > /dev/console 2>&1

# /var/nis/$hostname will never exist at this point
# 
if [ -f /var/nis/NIS_COLD_START ]; then
        echo " keyserv\c"
        /usr/sbin/keyserv > /dev/console 2>&1
fi

domain=`domainname`
if [ X$domain != X -a -d /var/yp/binding/$domain ]
then
	echo " ypbind\c"
    YPDIR=/usr/lib/netsvc/yp
	$YPDIR/ypbind -broadcast > /dev/null 2>&1
fi

echo " done."

#*****	S71sysid.sys
#
# invoke sysidsys, which completes configuration of various system attributes.
#

/usr/sbin/sysidsys

#***** S72inetsvc
# 
# This is third phase of TCP/IP startup/configuration.  This script
# runs after the NIS/NIS+ startup script.  We run things here that may
# depend on NIS/NIS+ maps.
#

# 
# Re-set the netmask and broadcast addr for all IP interfaces.  This
# ifconfig is run here, after NIS has been started, so that "netmask
# +" will find the netmask if it lives in a NIS map.
#

/usr/sbin/ifconfig -au netmask + broadcast + > /dev/null

#
# Add a static route for multicast packets out our default interface.
# The default interface is the interface that corrsponds to the node name.
#
#echo "Setting default interface for multicast: \c"
#/usr/sbin/route add "224.0.0.0" "`uname -n`" 0

#
# Run inetd in "standalone" mode (-s flag) so that it doesn't have
# to submit to the will of SAF.
#
/usr/sbin/inetd -s

#*****  S73nfs.client

#
# Start processes required for client NFS
#

#/usr/lib/nfs/statd > /dev/console 2>&1
#/usr/lib/nfs/lockd > /dev/console 2>&1

# Start the automounter.
# Use the NIS auto.master and/or /etc/auto.master if present
# If there are no master files it quietly exits.
#/usr/lib/nfs/automount > /dev/console 2>&1
