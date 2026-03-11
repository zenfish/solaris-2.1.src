#!/sbin/sh
#
#       @(#)rcS.stub.sh 1.12 92/09/03 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#
# 5.1 stub "rcS" file
# run by init(8) to figure where to really boot from to do the install
# replaces normal rcS
#
#* init starts
# *     mount tmpfs onto /tmp
# *     copy any needed files into /tmp...
# *     device reconfigure
# *     figure out where to boot from
# *     reboot
#

# Make sure that the libraries essential to this stage of booting can be found
LD_LIBRARY_PATH=/etc/lib; export LD_LIBRARY_PATH

# mount tempfs, for now it can't swap so we can't fill it too full
# we need tmpfs since root is still mounted ro and we don't know what
# to remount yet
/sbin/mount -F tmpfs -m swap /tmp

# * copy over any writeable (prototype) files to /tmp from "/root"
# NOTE: canonical paths are /tmp/root, but use cpio to do mkdir
# NOTE: send output to /tmp (not /dev/null) to avoid nfs bug on remote
#       ro mounted fs
( cd /tmp; /sbin/cpio -idm < /root.proto 2> /tmp/cpio.out )

#need this in vfstab? 
Rootfs=`echo '256$w;rootfs+10/s' | adb /kernel/unix /dev/kmem | \
    ( read junk ; read junk fs; echo $fs )`
export Rootfs
echo "/tmp/devices${Rootfs} - / ufs - no -" >> /etc/vfstab 

########
# now we have writeable config files

# configure devfs in /tmp/devices and copy to /devices

echo "Configuring the /devices directory"
cd /tmp
mkdir devices
/usr/sbin/drvconfig -r devices -p /tmp/path_to_inst
if [ $? -ne 0 ]; then
	/usr/sbin/drvconfig -r devices
fi

/etc/fsck -F ufs -o p /tmp/devices/${Rootfs} >/dev/null
 
mount -m -o remount / 
if [ -f /tmp/path_to_inst ]; then
	cat </tmp/path_to_inst >/etc/.path_to_inst
fi
cd devices
find . -depth -print | cpio -pdm /devices 2> /tmp/cpio.out

echo "Configuring the /dev directory"
cd /
/usr/sbin/devlinks
/usr/sbin/disks

#/sbin/mount -F lofs /tmp/devices /devices
#/sbin/mount -F lofs /tmp/dev /dev

/sbin/ifconfig le0 plumb >/dev/null 2>&1
/sbin/ifconfig ie0 plumb >/dev/null 2>&1
 
. /sbin/stubboot
 
if [ "${BOOT_STRING}" ]; then 
	reboot "${BOOT_STRING}"
else 
	echo
	echo "No network boot server. Unable to install the system."
	echo "See installation instructions."
	echo
	sync;sync
	/sbin/uadmin 2 0  # force it down 
fi
