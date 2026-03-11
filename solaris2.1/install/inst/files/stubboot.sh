#!/sbin/sh
#
#       @(#)stubboot.sh 1.7 92/07/17 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#
# This script finds Solaris installation media on either a local CD or from
# an install server on the net.  If media is found, the string BOOT_STRING
# is set with the device to boot from as well as the preinstall root
# device argument

PATH=${PATH}:/usr/sbin/install.d

found()
{
	# find the "from device" if possible
	# this works on both a normally booted system & on a preinstall system
	# with a CDROM style root (note: df output will differ)
	if [ "${Rootfs}" ]; then
		device=/tmp/devices/${Rootfs}
		devname=${Rootfs}
	else
		device=`df / | ( read junk; read disk junk ; echo $disk )`
		line=`ls -l $device`
		longname=`set -- ${line}; while test $# -ne 1 ; do shift ; \
			done; echo ${1}`
		devname=`expr $longname : '.*devices\(.*\)'`
	fi
	if [ ! -b "${device}" ] ; then
		# could not find it, punt
		fdargs=""
	else
		mm=`ls -lL ${device} | \
			(read mod nl own grp maj min junk;echo "${maj}${min}")`
		major=`expr ${mm} : '\(.*\),.*'`
		minor=`expr ${mm} : '.*,\(.*\)'`
		fdargs="${devname}=${major}=${minor}=X"
	fi

	# cookie for prototype preinstall
	echo "${devname}" >/.preinstall

	echo ${msg}

	BOOT_STRING="${bootfrom} - FD=${fdargs}"
}

bootfrom=`findcd`
if [ "${bootfrom}" ]; then
	msg="Installing from local CD-ROM"
	found
else
	echo "no local boot CD, checking net..."

	# Configure the software loopback driver
	#/sbin/ifconfig lo0 127.0.0.1 up
	/sbin/ifconfig -ad auto-revarp -trailers up >/dev/null 2>&1
	/sbin/hostconfig -p bootparams 2> /dev/null
 
	set -- `/sbin/bpgetfile`
	if [ ! "$1" ]; then
		BOOT_STRING=""
	else
		msg="Found install server $1:$3"
		case `uname -m` in
		sun4c|sun4m|sun4d|sun4e)
			bootfrom="net"
			;;
		sun4)
			# XXX - HACK 4/3XX have le(), rest of sun4 have ie()
			# XXX and hostid is not standard part of 5.X
			if [ -c /dev/le ] ; then
				bootfrom="le()"
			else
				bootfrom="ie()"
			fi
			;;
		# XXX new archs
		esac
		found
	fi
fi
