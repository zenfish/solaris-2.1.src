#!/sbin/sh
#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)rc0.sh	1.12	92/07/14 SMI"	SVr4.0 1.15.4.1

#	"Run Commands" for init states 0, 5 and 6.
#
#	These state transitions are nearly identical. The only difference
#	being the final call to uadmin:
#
#	state	flag		uadmin	action
#	-----------------------------------------------------------------
#	0	off | firm*	2 0	Enter the firmware monitor
#	5	ask		2 2	Reboot interactive (boot -a)
#	6	reboot | boot	2 1	Reboot
#
#	Flag is an optional argument to specify if the final action of this
#	script. If flag is not specified, no action is taken and the next
#	action in inittab will be taken (which is identically mapped by
#	default).
#

echo 'The system is coming down.  Please wait.'

# make sure /usr is mounted before proceeding since init scripts
# and this shell depend on things on /usr file system
/sbin/mount /usr > /dev/null 2>&1

#	The following segment is for historical purposes.
#	There should be nothing in /etc/shutdown.d.
if [ -d /etc/shutdown.d ]
then
	for f in /etc/shutdown.d/*
	{
		if [ -s $f ]
		then
			/sbin/sh ${f}
		fi
	}
fi
#	End of historical section

if [ -d /etc/rc0.d ]
then
	for f in /etc/rc0.d/K*
	{
		if [ -s ${f} ]
		then
			case ${f} in
				*.sh)	.	 ${f} ;;	# source it
				*)	/sbin/sh ${f} stop ;;	# sub shell
			esac
		fi
	}

#	system cleanup functions ONLY (things that end fast!)	

	for f in /etc/rc0.d/S*
	{
		if [ -s ${f} ]
		then
			case ${f} in
				*.sh)	.	 ${f} ;;	# source it
				*)	/sbin/sh ${f} start ;;	# sub shell
			esac
		fi
	}
fi

trap "" 15

# kill all processes, first gently, then with prejudice.
/usr/sbin/killall
/usr/bin/sleep 5
/usr/sbin/killall 9
/sbin/sync; /sbin/sync; /sbin/sync

# unmount file systems. /usr, /usr/kvm and /var are not unmounted by umountall
# because they are mounted by bcheckrc (for single user mode) rather than
# mountall.
# If this is changed, mountall, umountall and bcheckrc should also change.
/sbin/umountall
/sbin/umount /var >/dev/null 2>&1
/sbin/umount /usr/kvm >/dev/null 2>&1
/sbin/umount /usr >/dev/null 2>&1

echo 'The system is down.'

# Bring the machine down as the user has requested.
case "$1" in
	off | firm*)	/sbin/uadmin 2 0
			;;
	boot | reboot)	/sbin/uadmin 2 1
			;;
	ask | inte*)	/sbin/uadmin 2 2
			;;
esac

