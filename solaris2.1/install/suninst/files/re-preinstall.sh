#!/bin/sh
#
#       @(#)re-preinstall.sh 1.11 92/09/24 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#
# This script makes a stub image on a disk partition, given a cdrom image.
#
# Usage : see usage function below

PATH=/usr/ucb:/usr/bin:/usr/sbin:/sbin
export PATH

DEFAULT_CDROM_DEV=/dev/dsk/c0t6d0s0
MEG=14

# relative to /usr
ADM_LIB=./lib/libadm.so.1
TMP_MNT=/tmp/mnt.$$

myname=`basename $0`

usage () {
	echo `gettext "Usage: ${myname} [-m <cdrom mount pnt>] [-k <karch>] <target slice>"`
	echo
 	gettext "<cdrom mount pnt> - path to slice 0 of cdrom"; echo
	gettext "The cdrom should already be mounted"; echo
	gettext "Default: /cdrom"; echo
	echo
 	gettext "<karch> - The kernel architecture of the stub that you wish to create"; echo
	gettext "Default: The kernel architecture of the current machine"; echo
	echo
	gettext "<target slice>	- The slice on which the stub will be installed"; echo
	echo

    exit 1
}

#
# get_diskinfo
#
# Purpose : to set a lot of environment variables with disk information
# 
# Arguments :
#	$1 = disk device (c0t2d0)
#
#
get_diskinfo() {
	g_part=`basename $1`
	g_disk=/dev/rdsk/"`expr ${g_part} : '\(c[0-9]*.*d[0-9]*\)[.]*'`"s2

	TMP_VTOC=/tmp/vtoc.$$
	prtvtoc  ${g_disk} > ${TMP_VTOC}
	eval `awk 'BEGIN { tot = 1 } 
		$3 == "bytes/sector" 	{ bytes_p_sec = $2 } 
		$3 == "sectors/track"	{ sec_p_track = $2 } 
		$3 == "tracks/cylinder"	{ track_p_cyl = $2 } 
		$3 == "sectors/cylinder" { sec_p_cyl  = $2 } 
		$4 == "cylinders"	{ cyls	      = $2 } 
		# round down, just to be sure we do not over estimate
	END { 
		mbytes_p_disk= ((bytes_p_sec * sec_p_track) / 1048576) * \
					track_p_cyl * cyls;

		# be accurate in the mbytes_p_cyl, but integerize
		# mbytes_p_disk after this
		printf("mbytes_p_cyl=%f;export  mbytes_p_cyl;", \
							mbytes_p_disk/cyls);
		mbytes_p_disk=int(mbytes_p_disk);
	     	printf("mbytes_p_disk=%d;export mbytes_p_disk;", mbytes_p_disk);
		printf("bytes_p_sec=%d;  export bytes_p_sec;", 	bytes_p_sec);
		printf("track_p_cyl=%d;  export track_p_cyl;", 	track_p_cyl);
		printf("sec_p_cyl=%d;    export sec_p_cyl;", 	sec_p_cyl);
		printf("sec_p_track=%d;  export sec_p_track;",	sec_p_track);
		printf("cyls=%d;	 export cyls",  	cyls);

	}' ${TMP_VTOC}`

	rm -f ${TMP_VTOC}
}

partition_size () {
	p_part=`basename $1`
	p_part_num=`expr ${p_part} : 'c[0-9]*.*d[0-9]*s\([0-9]*\)'`
	p_disk=/dev/rdsk/"`expr ${p_part} : '\(c[0-9]*.*d[0-9]*\)s[0-9]*'`"s2

	get_diskinfo ${p_part}
	prtvtoc -h ${p_disk} |
	awk '$1 == '${p_part_num}' {print int(($5 * bytes_p_sec)/1048576)}' \
			bytes_p_sec=${bytes_p_sec}

}

stamp_unix () {
	ascii=`echo "JumpStart 1.0"`

	Cmds=/tmp/adb.cmds.$$		# temp file for adb commands
	File="${TMP_MNT}/kernel/unix"

	offset=`strings -o ${File} | grep "SunOS Release" | \
					(read junk junk1; echo ${junk})`
	
	rm -f ${Cmds}
	
	# awk used to create adb commands for patching the string above
	
cat << ZZZ > ${Cmds}.awk
{ ptr = 1;
len = length( \$0 );
if (len > 124) len=124
while ( ptr < ( len + 3) ) {
	bytes = substr( \$0, ptr, 4 );
    while (length(bytes) < 4)
        bytes=bytes " "
	printf("0t%d?W '%s'\n", ptr - 1 + ${offset}, bytes );
	ptr = ptr + 4;
}
printf(".+4?w 0a00\n");
printf("\$q\n");
}
ZZZ

	echo '? m 0 100000 0' > ${Cmds}
	echo "${ascii}" | awk -f ${Cmds}.awk - >> ${Cmds}

	rm ${Cmds}.awk 
	cat ${Cmds} | adb -w ${File} >/dev/null
}

#=============================== MAIN ======================================

TEXTDOMAIN=install

case `uname -r` in
5.*)	;;	#good
*)		echo `gettext "${myname} can only be run on a SunOS 5.x system"`
		exit 1;;
esac

# Parse the command line options. All options must be by a seperated
# by a space
#
while [ "$1"x != "x" ]; do
    case $1 in
    -m)	cdrom_mnt_pt="$2";
        if [ ! "$cdrom_mnt_pt" ]; then
            usage
        fi
        shift 2;;
    -k)	karch="$2";
        if [ ! "$karch" ]; then
            usage
        fi
        shift 2;;
    -*)	# -anything else is an unknown argument
        usage
        ;;
    *)	# if dev already defined, error
        if [ "$stub_part" ]; then
            usage
        fi
        stub_part=`basename $1`
        shift 1
        ;;
    esac
done

if [ -z "$stub_part" ]; then
    usage
fi
if [ -z "$cdrom_mnt_pt" ]; then
	cdrom_mnt_pt="/cdrom"
fi
if [ -z "$karch" ]; then
	karch=`uname -m`
fi

# check out cdrom mount pt
if [ ! -d ${cdrom_mnt_pt} ]; then
	echo `gettext "${myname}: ${cdrom_mnt_pt} does not exist"`
	exit 1
fi

if [ ! -f ${cdrom_mnt_pt}/.cdtoc ]; then
	echo `gettext "${myname}: ${cdrom_mnt_pt} is not the first partition of a Solaris installation CD-ROM"`
	exit 1
fi

OS_NAME=`grep PRODDIR ${cdrom_mnt_pt}/.cdtoc | sed 's/PRODDIR=//'`
cdrom_root_loc="${cdrom_mnt_pt}/export/exec/kvm/*.${karch}.*${OS_NAME}"
cdrom_usr_loc="${cdrom_mnt_pt}/export/exec/*${OS_NAME}"

if [ ! -b /dev/dsk/${stub_part} ]; then
	echo `gettext "${myname}: ${stub_part} does not exist"`
	exit 1
fi

# check out the future stub partition
if mount | grep /dev/dsk/${stub_part} >/dev/null 2>&1; then
	# its mounted, we want to newfs it, so complain
	echo `gettext "${myname}: /dev/dsk/${stub_part} is mounted, please unmount it"`
	exit 1
fi

# now we have the partitions ready, check the size, the run
if [ `partition_size ${stub_part}` -lt ${MEG} ]; then
	# its too small
	echo `gettext "${myname}: ${stub_part} is less than ${MEG} Megabytes, please reformat it"`
	exit 1
fi

# go for it
echo `gettext "making filesystem on /dev/rdsk/${stub_part}..."`
if [ "${MAKESTUB_FS_SIZE}" ]; then
	# make stub fs a specific # of sectors
	echo y | (newfs -s ${MAKESTUB_FS_SIZE} /dev/rdsk/${stub_part} \
		>/tmp/newfs.out.$$ 2>&1)
else
	echo y | (newfs /dev/rdsk/${stub_part} >/tmp/newfs.out.$$ 2>&1)
fi
if [ $? -ne 0 ]; then 
	echo -n `gettext "${myname}: newfs /dev/rdsk/${stub_part} failed: "`
	cat /tmp/newfs.out.$$
	exit 1
fi
rm -f /tmp/newfs.out.$$

mkdir ${TMP_MNT}

echo `gettext "mounting /dev/dsk/${stub_part}..."`
mount /dev/dsk/${stub_part} ${TMP_MNT}
if [ $? -ne 0 ]; then 
	echo `gettext "${myname}: mount /dev/dsk/${stub_part} ${TMP_MNT} failed"`
	exit 1
fi


echo `gettext "copying "${karch}" root filesystem of ${OS_NAME}..."`
(	cd ${cdrom_root_loc}

	find . -depth -print | cpio -pdm ${TMP_MNT}
	
	cd ${cdrom_usr_loc}
)

gettext "making boot block..."; echo
/usr/sbin/installboot /usr/lib/fs/ufs/bootblk /dev/rdsk/${stub_part}

(cd ${TMP_MNT}/sbin; cp rcS.stub rcS)

stamp_unix	# replace kernel string with one for 

umount ${TMP_MNT}

rmdir ${TMP_MNT}

gettext "stub complete"; echo
