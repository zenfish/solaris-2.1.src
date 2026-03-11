#!/bin/sh
#
#       @(#)setup_install_server.sh 1.5 92/08/21 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#
# Used to copy all or part of the install CD onto a system to set it up as
# a long term install server with the install media available on local disk.
#
# use -b flag to set up a root-only boot server; slice 0 obtained elsewhere.
# with -b, the specified root karchs will be copied or the karch of the server
# if no karch is specified

# make sure path is ok
PATH=/usr/bin:/usr/etc:/usr/sbin:${PATH}

# hardcode for speed, size of root slice (in K)
ROOT_SIZE=11000
# size of slice 0 (in K)
CD_SIZE=190000

myname=$0
kvmpath=export/exec/kvm

usage()
{
	echo "Usage: $myname [-b] <destination directory> [<kernel arch>]*"
	exit 1
}

check_target()
{
	if [ ! -d $1 ]; then
		mkdir -p $1
		if [ $? -ne 0 ]; then
			echo "Error: unable to create $1"
			exit 1
		fi
	fi
	# check to see if target is a local filesystem
	# because we cannot export it otherwise.
	dfout=`df ${Opts_df} $1 | ( read junk; read where junk; echo $where )`
	if [ ! -b ${dfout} ] ; then
		echo "${dfout} is not a local filesystem, cannot export $1 for install clients"
		exit 1
	fi
	diskavail=`df ${Opts_df} $1 | \
			( read junk; read j1 j2 j3 size j5; echo $size )`
}

check_arch()
{
	dir_name=`/bin/ls -d ${CDROM}/${kvmpath}/*.$1.* 2>/dev/null`
	if [ ! "${dir_name}" ]; then
		echo "The $1 architecture is not supported on this CD-ROM"
		exit 1
	fi

	#diskneeded=`du ${Opts_du} ${dir_name} | ( read size name; echo $size )`
	diskneeded=${ROOT_SIZE}
	totspace=`expr $totspace + $diskneeded`

	vers=${dir_name}
	VERSION=`expr ${vers} : ".*/${kvmpath}/[a-zA-Z0-9]*\.[a-zA-Z0-9]*\.\(.*\)"`
}

get_netmask()
{
	HEX_MASK=`/sbin/ifconfig -a 2>/dev/null | \
		while read ifname flags ; do
			read inet ipaddr netmask mask broadcast broadaddr
			if [ "${ifname}" = "lo0:" ]; then
				continue;
			fi
			echo ${mask}
			break
		done`

	f1=`expr $HEX_MASK : '\(..\)......'`
	f2=`expr $HEX_MASK : '..\(..\)....'`
	f3=`expr $HEX_MASK : '....\(..\)..'`
	f4=`expr $HEX_MASK : '......\(..\)'`

	F1=`echo "$f1=d" | adb`
	F2=`echo "$f2=d" | adb`
	F3=`echo "$f3=d" | adb`
	F4=`echo "$f4=d" | adb`

	tmp="$F1.$F2.${F3}.${F4}"
	NET_MASK=`echo $tmp | sed 's/ //g'`
}

install_arch()
{
	echo "Copying $1 root hierarchy..."
	mkdir -p ${target}/${kvmpath}
	old_dir=`pwd`
	cd ${CDROM}/${kvmpath}
	archpath=`ls -d *.$1.*`
	if [ -f /etc/vfstab ]; then
		find *.$1.* -depth -print | \
			cpio -pdm ${target}/$kvmpath >/dev/null 2>&1
	else
		# cpio on 4.1.x has an obscure bug with symlinks on
		# hsfs media.  Use bar instead.
		bar cf - *.$1.* | (cd ${target}/$kvmpath; bar xfBp -)
	fi
	if [ $? -ne 0 ]; then
		echo "Error: copy of $1 root filesystem failed"
		exit 1
	fi
	echo $NET_MASK > ${target}/${kvmpath}/${archpath}/netmask
	cd ${old_dir}
}

#################################################################
# MAIN
#

totspace=0

if [ -f /etc/vfstab ]; then
    Opts_df="-k"
    Opts_du="-ks"
else
    Opts_df=""
    Opts_du="-s"
fi                  

#
# Get path to hierarchy
# must maintain the hierarchy structure and RUN THIS COMMAND FROM THE HIERARCHY
#
# (1) find the path of the hierarchy.
# it may be absolute path
# it may be some relative path
# it may be given in PATH
case ${myname} in
/*)     # absolute path, or found via $PATH (shells turn into abs path)
	CDROM=`dirname ${myname}`
	myname=`expr ${myname} : '.*/\(.*\)' `
	;;

../*)   # relative path from "../", so we do a bit of clean up
	CDROM=`pwd`/`dirname ${myname}`
	CDROM=`(cd ${CDROM} ; pwd )`
	myname=`expr ${myname} : '.*/\(.*\)' `
	;;

./*)    # relative path from "./", toss the "./"
	longname=`dirname ${myname}`
	CDROM=`pwd`/` expr ${longname} : '\.\/\(.*\)' `
	# get rid of any strange appendages, like "/" or dot-dots
	CDROM=`(cd ${CDROM} ; pwd )`
	myname=`expr ${myname} : '.*/\(.*\)' `
	;;

*)      # name found via "." in $PATH
	CDROM=`pwd`
	;; 
esac


# Check the arguments

if [ $# -lt 1 ]; then
	usage
fi

if [ $1 = "-b" ]; then
	boot_server=1
	shift
else
	boot_server=0
fi

if [ $# -lt 1 ]; then
	usage
fi

check_target $1
target=$1
shift

if [ $boot_server -eq 1 ]; then
	# only copy basic root hierarchy & misc. reqd. files
	if [ $# -eq 0 ]; then
		check_arch `uname -m`
	else
		for arch do
			check_arch $arch
		done
	fi

	if [ $totspace -gt $diskavail ]; then
		echo "not enough space"
		exit 1
	fi

	get_netmask

	# install the root hierarchies
	if [ $# -eq 0 ]; then
		install_arch `uname -m`
	else
		for arch do
			install_arch $arch
		done
	fi

	# copy inetboot, add_install_client & rm_install_client

	AARCH=`expr ${vers} : ".*/${kvmpath}/\(.*\)\.[a-zA-Z0-9]*\.${VERSION}"`

	Inetboot=${CDROM}/export/exec/${AARCH}.${VERSION}/lib/fs/nfs/inetboot*

	mkdir -p ${target}/export/exec/${AARCH}.${VERSION}/lib/fs/nfs
	cp -pr ${Inetboot} ${target}/export/exec/${AARCH}.${VERSION}/lib/fs/nfs

	cp -p add_install_client rm_install_client ${target}
else
	# copy the whole CD to disk
	if [ $# -ge 1 ]; then
		usage
	fi
	if [ $CD_SIZE -gt $diskavail ]; then
		echo "not enough space"
		exit 1
	fi
	echo "Copying the CD image to disk..."
	if [ -f /etc/vfstab ]; then
		find . -depth -print | cpio -pdm ${target} >/dev/null 2>&1
	else
		# cpio on 4.1.x has an obscure bug with symlinks on
		# hsfs media.  Use bar instead.
		bar cf - . | (cd ${target}; bar xfBp -)
	fi
	if [ $? -ne 0 ]; then
		echo "Error: copy failed"
		exit 1
	fi
fi

echo "Install Server setup complete"

exit 0
