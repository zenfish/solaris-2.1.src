#!/sbin/sh
#
#       @(#)setup_cd.sh 1.3 92/07/13 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#
# runs cmds and scripts that aren't normally run when booting
# from the cd.  This configures the rest of the dev directory and starts
# useful deamons that might be needed during disaster recovery.
#

echo "Configuring the /dev directory"
/usr/sbin/ports
/usr/sbin/tapes

# stolen from S69inet rc script
# 
# Configure a default router, if there is one.  An empty
# /etc/defaultrouter file means that any default router added by the
# kernel during diskless boot is deleted.
#
if [ -f /etc/defaultrouter ]; then
	defroute="`cat /etc/defaultrouter`"
	if [ -n "$defroute" ]; then
		/usr/sbin/route -f add default $defroute 1
	else
		/usr/sbin/route -f
	fi
fi

#
# Run routed/router discovery only if we don't already have a default
# route installed.
#
if [ -z "$defroute" ]; then
	#
	# No default route was setup by "route" command above - check the
	# kernel routing table for any other default route.
	#
	defroute="`netstat -rn | grep default`"
fi

if [ -z "$defroute" ]; then
	#
	# Determine how many active interfaces there are.
	#
        numifs=`netstat -rn | grep '[ 	]U[ 	]' | grep -v \^224.0.0.0 |wc -l` 
	if [ $numifs -gt 1 -o -f /etc/gateways ]; then
		# Machine is a router: run routed and advertise ourselves as
		# a router using router discovery.
		echo "machine is a router."
		if [ -f /usr/sbin/in.routed ]; then
			/usr/sbin/in.routed -s
		fi
		if [ -f /usr/sbin/in.rdisc ]; then
			/usr/sbin/in.rdisc -r
		fi
	else
		# Machine is a host: if router discovery finds a router then
		# we rely on router discovery. If there are not routers
		# advertising themselves through router discovery
		# run routed in space-saving mode.
		if [ -f /usr/sbin/in.rdisc ] && /usr/sbin/in.rdisc -s; then
			echo "starting router discovery."
		elif [  -f /usr/sbin/in.routed ]; then
			/usr/sbin/in.routed -q -S;
			echo "starting routing daemon."
		fi
	fi
fi

# stolen from S72inetsvc rc script
#
# Add a static route for multicast packets out our default interface.
# The default interface is the interface that corrsponds to the node name.
#
echo "Setting default interface for multicast: \c"
/usr/sbin/route add "224.0.0.0" "`uname -n`" 0

# stolen from s73nfs.client

/usr/lib/nfs/statd > /dev/console 2>&1
/usr/lib/nfs/lockd > /dev/console 2>&1
# Start the automounter.
# Use the NIS auto.master and/or /etc/auto.master if present
# If there are no master files it quietly exits.
if [ -x /usr/lib/nfs/automount ]; then
     /usr/lib/nfs/automount > /dev/console 2>&1
fi

exit 0

