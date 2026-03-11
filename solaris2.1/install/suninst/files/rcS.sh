#!/sbin/sh
#
#       @(#)rcS.sh 1.53 92/08/28 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#
# the 5.1 install "rcS" file
# run by init(8) to create the environment for doing the installation
# replaces normal rcS
#
#* init starts
# *     mount tmpfs onto /tmp
# *     copy any needed files into /tmp...
# *     device reconfigure
# *     figure out root and usr
# *     mount usr
#

Network="no"
Preinstall="no"
DoDrvconfig="yes"
SINGLE_USER=0
#
# use shell to snarf the base device name so we can make slice 0's name
# now we (only) do OBP style names
# INPUT: $1 - the rootfs device name
# OUTPUT: spits out on stdout the short device name of the usr device
#
basedevof() {
	D=$1

	# if we had expr on root, this is what we would simply do
	# U=`expr $D : '\(.*\):.*'
	# echo "${U}:a"

	# but we don't have expr and would like to live without it
	# so we use set to separate at all ":"
	IFS=":"
	set -- ${D}
	# get everything up till last ":" into U
	U=$1
	shift ;
	while [ $# -gt 1 ] ; do
		U=${U}:$1
		shift ;
	done
	# now we got everything except the stuff after the last ":",
	# which we assume was just a partition letter

	echo "${U}:a"
}

#
# Use shell to figure out the path the the remote CD image is
# from the root path we're already using.
# INPUT: $1 - rootpath (like /xxx/yyy/zzz/export/exec/kvm/...)
# or machinename:blah
# OUTPUT: spits out /xxx/yyy/zzz on stdout
#
basepathof() {
	P=$1
	SAVIFS="${IFS}"
	IFS=":"
	set -- ${P}
	IFS="${SAVIFS}"
	while [ $# -gt 1 ]; do
		shift;
	done
	P=$1
	IFS="/"
	set -- ${P}
	IFS="${SAVIFS}"
	R=""
	while [ $# -ge 3 ] ; do
		if [ "$1" = "export" -a "$2" = "exec" -a "$3" = "kvm" ] ; then
			break;
		fi ;
		R="${R}/$1" ;
		shift ;
	done
	if [ ${R}"x" = "x" ]; then
		R="/"
	fi
	echo ${R}
}

#
# copydevices
#	Used to copy the /devices and /dev trees if this install rcS
# was invoked by a stub (to save time).
# INPUT: $1 - the portion of the FD=... bootargs after the FD= that is
#		the device path.
#	$2 - the args that is the major number
#	$3 - the args that is the minor number
#	$4 - a literal "X" to serve as a truncation indicator
# OUTPUT: if no errors, copies the /devices and /dev trees and returns 0;
#	if error, returns 1
#
copydevices() {
	# "X" is there to verify it wasn't truncated.
	if [ $# -ne 4 ] ; then
		return 1		# don't have name, maj, min, "X"
	fi
	if [ "$4" != "X" ] ; then
		return 1		# "X" is not "X"
	fi
	# we don't really care about the name, just major, minor numbers
	/sbin/mknod /tmp/disk b $2 $3
	if [ $? -ne 0 ]; then
		return 1		# mknod failed
	fi

	mount -F ufs /tmp/disk /a >/tmp/mount.out 2>&1
	if [ $? -ne 0 ]; then
		return 1		# mount failed
	fi

	echo "Loading device directories"
    #XXX ought to check for more errors?
	mkdir /tmp/devices
	mkdir /tmp/dev
	cd /a/devices
	find . -depth -print | cpio -pdm /tmp/devices 2> /tmp/cpio.out
	cd /a/dev
	find . -depth -print | cpio -pdm /tmp/dev 2> /tmp/cpio.out
	if [ -f /a/etc/.path_to_inst ]; then
		cat </a/etc/.path_to_inst >/tmp/root/etc/path_to_inst
	fi

	cd /
	umount /a
	return 0
}

################# main ###################

# Make sure that the libraries essential to this stage of booting can be found
LD_LIBRARY_PATH=/etc/lib; export LD_LIBRARY_PATH

# mount tempfs, for now it can't swap so we can't fill it too full
/sbin/mount -F tmpfs -m swap /tmp
# start accumulating mnttab entries - no writable files yet
Setmnt="${Setmnt}/tmp /tmp\n"

# * copy over any writeable (prototype) files to /tmp from "/root"
# NOTE: canonical paths are /tmp/root, but use cpio to do mkdir
# NOTE: send output to /tmp (not /dev/null) to avoid nfs bug on remote
#       ro mounted fs
( cd /tmp; /sbin/cpio -idm < /root.proto 2> /tmp/cpio.out )

########
# now we have *some* writeable config files
#
# create /etc/vfstab (/tmp/root/etc/vfstab)
echo "swap - /tmp tmpfs - no -" >> /etc/vfstab

#
# read bootargs for the boot device
# if fails - ignore and assume regular install
# if ok - see if preinstall bootargs set
#	and if possible, copy the /devices from the stub

# read prom for default boot dev
# looking for "FD=..."
if [ ! -c /dev/openprom ]; then
	/sbin/mknod /tmp/openprom c 38 0
	set -- `getbootargs /tmp/openprom 2> /tmp/.junk`
else
	set -- `getbootargs 2> /tmp/.junk`
fi
if [ $# -eq 0 ] ; then
	# getbootargs failed, just boot into regular install
	:
else
	while [ $# -gt 0 ] ; do
		case $1 in
		FD=*)
			Preinstall="yes"
			
			# at end of script, save root dev in /tmp/.preinstall
			# this is an unambiguous indication of stub boot

			From=`(IFS="="; set -- $1; echo "$2 $3 $4 $5" )`
			if [ ! "${From}" ]; then
				# must do regular drvconfig
				DoDrvconfig="yes";
			else
				# invoke a function to copy the old /devices
				copydevices ${From}
				# if it failed, punt
				if [ $? -ne 0 ] ; then
					DoDrvconfig="yes";
				else
					DoDrvconfig="no";
				fi
			fi

			break
			;;
		install)
			INSTALL_BOOT="yes"
			cat </dev/null >/tmp/.install_boot
			shift
			;;
		*)
			shift
			;;
		esac
	done
fi


if [ "${DoDrvconfig}" = "yes" ]; then
    # configure devfs in /tmp/dev and /tmp/devices
    echo "Configuring the /devices directory"
    cd /tmp
    mkdir devices
    /usr/sbin/drvconfig -r devices -p /tmp/root/etc/path_to_inst
    if [ $? -ne 0 ]; then
        /usr/sbin/drvconfig -r devices
    fi
    echo "Configuring the /dev directory"
    cd /
    mkdir /tmp/dev
    /usr/sbin/devlinks -r /tmp
    /usr/sbin/disks -r /tmp
    #/usr/sbin/ports -r /tmp
    #/usr/sbin/tapes -r /tmp
fi

# mount /tmp/dev and /tmp/devices on /dev and /devices
/sbin/mount -F lofs /tmp/devices /devices
Setmnt="${Setmnt}/tmp/devices /devices\n"
/sbin/mount -F lofs /tmp/dev /dev
Setmnt="${Setmnt}/tmp/dev /dev\n"

#
# figure out root and usr filesystems (ie local or remote)
#
Roottype=`echo "rootfs/s" | adb /kernel/unix /dev/kmem | \
	( read junk ; read junk ; read junk type; echo $type )`
Rootfs=`echo '256$w;rootfs+10/s' | adb /kernel/unix /dev/kmem | \
	( read junk ; read junk fs; echo $fs )`

case ${Roottype} in
	ufs|hsfs)            # we are on a ufs or hsfs (local machine)
		# get the name of the device for the user filesystem
		Usrfs=`basedevof ${Rootfs}`
		if [ -b /devices/${Usrfs} ] ; then
			Usrfs=/devices/${Usrfs}
			break
		else
			# "this never happens" :-)
			PATH=/usr/ucb:${PATH}
			echo "given Rootfs of \"${Rootfs}\""
			while [ ! -b ${Usrfs} ]; do
				echo "/devices/${Usrfs} does not exist"
				echo "starting shell, on exiting the shell, enter usr fs name"
				sh
				echo -n "enter usr fs (i.e. /dev/dsk/c0t6d0s0): "
				read Usrfs
			done
		fi
		# the slice 0 is type hsfs
		Usrtype=hsfs
		;;
	nfs)            # we are over the network (NFS)
		Network="yes"
		# set Usrfs=... from config file from server
		Usrtype=nfs
		;;
	*)              # fatal error - unknown filesystem
		# we cannot use it as-is - note all the fs specific changes
		while : ; do
			echo "Fatal Error! - unknown filesystem \"${Roottype}\""
			echo "going to stay in shell"
			sh
		done
		;;
esac

echo "${Rootfs} - / ${Roottype} - no ro" >> /etc/vfstab
# NOTE: the root filesystem will just *stay* read-only
Setmnt="${Setmnt}${Rootfs} /\n"

#
# Configure the software loopback driver - in any case
#
/sbin/ifconfig lo0 127.0.0.1 up

#
# Try to figure out the hostname
#
# XXX - If we figure out a good way to determine all of the attached
#       interfaces then plumb all of them.
/sbin/ifconfig le0 plumb >/dev/null 2>&1
/sbin/ifconfig ie0 plumb >/dev/null 2>&1
/sbin/ifconfig -ad auto-revarp -trailers up >/dev/null 2>&1
/sbin/hostconfig -p bootparams 2> /dev/null

# *     if (on the network) get info: nodename, interfaces, ...
if [ "${Network}" = "yes" ]; then
	# get the netmask (setup by setup_install_server)
	if [ -f /netmask ]; then
		/sbin/ifconfig -a netmask `cat /netmask` $2 >/dev/null 2>&1
	fi
	# bpgetfile returns $1 = server name, $2 = server IP addr, $3 = path
	set -- `/sbin/bpgetfile install`
	if [ $2"x" != "x" ]; then
		Usrfs=$2:$3
	else
		set -- `/sbin/bpgetfile`
		Usrfs=$2:`basepathof $3`
	fi
fi


# *     mount (ro) the usr (really the cdrom)
/sbin/mount -F ${Usrtype} -m -o ro ${Usrfs} /cdrom >/dev/null 2>&1
if [ $? -ne 0 ]; then
	echo "hsfs mount failed, trying ufs..."
	/sbin/mount -F ufs -m -o ro ${Usrfs} /cdrom
fi
Setmnt="${Setmnt}${Usrfs} /cdrom\n"

echo "${Usrfs} - /cdrom ${Roottype} - no -" >> /etc/vfstab

echo "/proc - /proc proc - no -" >> /etc/vfstab
/sbin/mount -F proc -m proc /proc
Setmnt="${Setmnt}/proc /proc\n"

echo "${Setmnt}" | /usr/sbin/setmnt

##########

# finally, we have rm. clean up from original cpio
rm /tmp/cpio.out

# Reset the library path now that we are past the critical stage.
LD_LIBRARY_PATH=/usr/lib; export LD_LIBRARY_PATH

#
# Now we have root and usr mounted, and a writable /tmp
# with prototype files/links, but no "real" on disk swap.
#

# Load the keymap for the attached keyboard.
/usr/bin/loadkeys -e

# save the name of the root device in /tmp/.preinstall
if [ "$Preinstall" = "yes" -a "$From" ]; then
	FromDisk=`echo ${From} | ( read d n junk ; echo $d )`
	if [ -b /devices/${FromDisk} ]; then
		lsline=`ls -l /dev/dsk | grep ${FromDisk}`
		if [ "${lsline}" ]; then
			shortname=`( set -- ${lsline} ;
				while [ $# -gt 3 ]; do
					shift;
				done
			if [ "$2" = "->" ]; then echo "$1";
			    else echo "" ; fi )`
			if [ -b /dev/dsk/${shortname} ]; then
				echo /dev/dsk/${shortname} > \
				/tmp/.preinstall
			fi
		fi
	fi
fi

if [ "$Preinstall" = "yes" -o "$INSTALL_BOOT" = "yes" ]; then
	# Search for profile directory
	/sbin/profind
fi

###########################################################################
# now we exit rcS, and the rc files bring the system further
# on up (ie networking comes up...)
###########################################################################

exit 0

#
