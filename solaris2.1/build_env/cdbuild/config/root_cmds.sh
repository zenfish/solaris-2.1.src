#!/bin/sh
#
#       @(#)root_cmds.sh 1.55 92/08/28 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#
#	root_cmds - the customization of the root (and usr) boot partitions
# invoked by makecd.sh after the packages have been loaded.
# when we run, the usr is still mounted
#
# INPUTS:
# MNT		- path to root of the root filesystem
# CONFIGDIR	- path to config files
# AARCH		- application arch
# KARCH		- kernel arch
# TMPDIR	- where temp files go
#

Myname=$0
if [ $MNT"x" = "x" ]; then
        echo "${Myname}: MNT undefined, bailing out"
        exit 1
fi
if [ $AARCH"x" = "x" ]; then
        echo "${Myname}: AARCH undefined, bailing out"
        exit 1
fi
if [ $KARCH"x" = "x" ]; then
        echo "${Myname}: KARCH undefined, bailing out"
        exit 1
fi
if [ $CONFIGDIR"x" = "x" ]; then
        echo "${Myname}: CONFIGDIR undefined, bailing out"
        exit 1
fi
if [ $TMPDIR"x" = "x" ]; then
        echo "${Myname}: TMPDIR undefined, bailing out"
        exit 1
fi

# do any needed hacks
HACKS="${CONFIGDIR}/../hacks"
${HACKS}/root_hacks

#############################################################################
# files/dirs that are to be removed from "root"
#
# none for now

#############################################################################
# root.proto is where the prototypes of writeable files live on
# the root partition.  All of /var is moved there - it eventually
# goes to /tmp/root/var.

mkdir -p ${MNT}/root.proto/root
mv ${MNT}/var ${MNT}/root.proto/root/var
ln -s ../tmp/root/var ${MNT}/var

# clean out unneeded files from: ${MNT}/root.proto/root/var
rm -rf ${MNT}/root.proto/root/var/spool/cron
rm -rf ${MNT}/root.proto/root/var/cron
rm -rf ${MNT}/root.proto/root/var/spool/uucp
rm -rf ${MNT}/root.proto/root/var/uucp
rm -rf ${MNT}/root.proto/root/var/mail
rm -rf ${MNT}/root.proto/root/var/news
rm -rf ${MNT}/root.proto/root/var/preserve
rm -rf ${MNT}/root.proto/root/var/spool/mqueue
rm -rf ${MNT}/root.proto/root/var/adm/aculog
rm -rf ${MNT}/root.proto/root/var/adm/log
rm -rf ${MNT}/root.proto/root/var/adm/lastlog
rm -rf ${MNT}/root.proto/root/var/adm/passwd
rm -rf ${MNT}/root.proto/root/var/adm/wtmp
rm -rf ${MNT}/root.proto/root/var/adm/wtmpx
rm -rf ${MNT}/root.proto/root/var/adm/spellhist
rm -rf ${MNT}/root.proto/root/var/yp/Makefile

# fix modes & groups
chown bin ${MNT}/root.proto/root/var/yp/aliases
chgrp bin ${MNT}/root.proto/root/var/yp/aliases
chmod 644 ${MNT}/root.proto/root/var/yp/aliases

#############################################################################
# modify in place any files in the root
#
##### passwd ##### - change root shell to /sbin/suninstall
# XXX - nicer to edit, but for now...
echo "root:x:0:1:0000-Admin(0000):/tmp/root:/sbin/suninstall" > ${TMPDIR}/passwd
grep -v "^root:" ${MNT}/etc/passwd >> ${TMPDIR}/passwd
mv ${TMPDIR}/passwd ${MNT}/etc/passwd 

#############################################################################
# make these files/dirs from scratch
mkdir -p ${MNT}/tmp/kernel	# dummy for boot time, also in root.proto
mkdir -p ${MNT}/root.proto/kernel	# for runtime

#############################################################################
# symlinks to be made in "root"
# any real prototype files must be moved to root.proto/<canonical_name>,
# then the symlink made to /tmp/<canonical_name>
# keep alphabetic.

mkdir -p ${MNT}/root.proto/root/etc
chgrp sys ${MNT}/root.proto/root/etc
chmod 775 ${MNT}/root.proto/root/etc
mkdir -p ${MNT}/root.proto/root/etc/default
chgrp sys ${MNT}/root.proto/root/etc/default
chmod 775 ${MNT}/root.proto/root/etc/default

###/etc/admin.pid - May not be needed beyond alpha-5
#ln -s /tmp/root/etc/admin.pid ${MNT}/etc/admin.pid
#touch ${MNT}/root.proto/root/etc/admin.pid

##### etc/bootparams - for servers #####
ln -s /tmp/root/etc/bootparams ${MNT}/etc/bootparams

##### /etc/defaultdomain #####
rm -f ${MNT}/etc/defaultdomain
ln -s /tmp/root/etc/defaultdomain ${MNT}/etc/defaultdomain

##### /etc/defaultrouter #####
rm -f ${MNT}/etc/defaultrouter
ln -s /tmp/root/etc/defaultrouter ${MNT}/etc/defaultrouter

##### etc/device.tab - make "writeable" #####
mv ${MNT}/etc/device.tab ${MNT}/root.proto/root/etc/device.tab
ln -s /tmp/root/etc/device.tab ${MNT}/etc/device.tab

##### etc/dgroup.tab - make "writeable" #####
mv ${MNT}/etc/dgroup.tab ${MNT}/root.proto/root/etc/dgroup.tab
ln -s /tmp/root/etc/dgroup.tab ${MNT}/etc/dgroup.tab

##### etc/ethers - for servers #####
ln -s /tmp/root/etc/ethers ${MNT}/etc/ethers

##### etc/format.dat - make "writeable" #####
mv ${MNT}/etc/format.dat ${MNT}/root.proto/root/etc/format.dat
ln -s /tmp/root/etc/format.dat ${MNT}/etc/format.dat

##### etc/hostname.* #####
ln -s /tmp/root/etc/hostname.le0 ${MNT}/etc/hostname.le0
ln -s /tmp/root/etc/hostname.ie0 ${MNT}/etc/hostname.ie0

##### etc/hosts #####
mkdir -p ${MNT}/root.proto/root/etc/inet
chgrp sys ${MNT}/root.proto/root/etc/inet
chmod 755 ${MNT}/root.proto/root/etc/inet
mv ${MNT}/etc/inet/hosts ${MNT}/root.proto/root/etc/inet/hosts
ln -s /tmp/root/etc/inet/hosts ${MNT}/etc/inet/hosts
# /etc/hosts is already -> ./inet/hosts
ln -s ./inet/hosts ${MNT}/root.proto/root/etc/hosts

##### /etc/instance #####
rm -f ${MNT}/etc/instance
ln -s /tmp/root/etc/instance ${MNT}/etc/instance

##### /etc/mnttab #####
rm ${MNT}/etc/mnttab
ln -s /tmp/root/etc/mnttab ${MNT}/etc/mnttab
# but we need a dummy!
touch ${MNT}/root.proto/root/etc/mnttab
chgrp root ${MNT}/root.proto/root/etc/mnttab
chmod 666 ${MNT}/root.proto/root/etc/mnttab

##### /etc/net/tic*/hosts #####
rm -f ${MNT}/etc/net/ticots/hosts
ln -s /tmp/root/etc/net/ticots/hosts ${MNT}/etc/net/ticots/hosts
rm -f ${MNT}/etc/net/ticlts/hosts
ln -s /tmp/root/etc/net/ticlts/hosts ${MNT}/etc/net/ticlts/hosts
rm -f ${MNT}/etc/net/ticotsord/hosts
ln -s /tmp/root/etc/net/ticotsord/hosts ${MNT}/etc/net/ticotsord/hosts

mkdir -p ${MNT}/root.proto/root/etc/net/ticots
mkdir -p ${MNT}/root.proto/root/etc/net/ticlts
mkdir -p ${MNT}/root.proto/root/etc/net/ticotsord
touch ${MNT}/root.proto/root/etc/net/ticots/hosts
touch ${MNT}/root.proto/root/etc/net/ticlts/hosts
touch ${MNT}/root.proto/root/etc/net/ticotsord/hosts

chgrp sys ${MNT}/root.proto/root/etc/net
chmod 755 ${MNT}/root.proto/root/etc/net
chgrp sys ${MNT}/root.proto/root/etc/net/ticlts
chmod 755 ${MNT}/root.proto/root/etc/net/ticlts
chgrp sys ${MNT}/root.proto/root/etc/net/ticots
chmod 755 ${MNT}/root.proto/root/etc/net/ticots
chgrp sys ${MNT}/root.proto/root/etc/net/ticotsord
chmod 755 ${MNT}/root.proto/root/etc/net/ticotsord
chgrp sys ${MNT}/root.proto/root/etc/net/ticlts/hosts
chmod 644 ${MNT}/root.proto/root/etc/net/ticlts/hosts
chgrp sys ${MNT}/root.proto/root/etc/net/ticots/hosts
chmod 644 ${MNT}/root.proto/root/etc/net/ticots/hosts
chgrp sys ${MNT}/root.proto/root/etc/net/ticotsord/hosts
chmod 644 ${MNT}/root.proto/root/etc/net/ticotsord/hosts

##### etc/netmasks #####
#ln -s ./inet/netmasks ${MNT}/etc/netmasks
mv ${MNT}/etc/inet/netmasks ${MNT}/root.proto/root/etc/inet/netmasks
ln -s /tmp/root/etc/inet/netmasks ${MNT}/etc/inet/netmasks
ln -s ./inet/netmasks ${MNT}/root.proto/root/etc/netmasks

##### /etc/nodename #####
rm -f ${MNT}/etc/nodename
ln -s /tmp/root/etc/nodename ${MNT}/etc/nodename

##### /etc/passwd #####
# SNAG has assured me that they need to write to /etc/passwd, but will not 
# copy this file to the running system - only the root password
mv ${MNT}/etc/passwd ${MNT}/root.proto/root/etc/passwd
ln -s /tmp/root/etc/passwd ${MNT}/etc/passwd 

##### /etc/path_to_inst #####
#rm -f ${MNT}/etc/path_to_inst
#ln -s /tmp/root/etc/path_to_inst ${MNT}/etc/path_to_inst

##### etc/shadow - for the sysidtool passwd setting ? XXX #####
# need both the writable prototype and a dummy before tmpfs mounted.
mv ${MNT}/etc/shadow ${MNT}/root.proto/root/etc/shadow
ln -s /tmp/root/etc/shadow ${MNT}/etc/shadow 

##### /etc/.sysIDtool.state #####
rm -f ${MNT}/etc/.sysIDtool.state
ln -s /tmp/root/etc/.sysIDtool.state ${MNT}/etc/.sysIDtool.state

##### /etc/default/locale #####
rm -f ${MNT}/etc/default/locale
ln -s /tmp/root/etc/default/locale ${MNT}/etc/default/locale

##### etc/nsswitch.conf - for sysidtool #####
mv ${MNT}/etc/nsswitch.conf ${MNT}/root.proto/root/etc/nsswitch.conf
ln -s /tmp/root/etc/nsswitch.conf ${MNT}/etc/nsswitch.conf

##### /etc/TIMEZONE #####
# move the file we got from packages to /tmp/root and /root.proto
if [ ! -f ${MNT}/etc/TIMEZONE ] ; then
	echo "WARNING : ${Myname}: no /etc/TIMEZONE file"
else
	mv ${MNT}/etc/TIMEZONE ${MNT}/root.proto/root/etc/TIMEZONE
	ln -s /tmp/root/etc/TIMEZONE ${MNT}/etc/TIMEZONE
        # make a copy in /tmp/root/etc to prevent init from complaining
        mkdir -p ${MNT}/tmp/root/etc
        cp ${MNT}/root.proto/root/etc/TIMEZONE ${MNT}/tmp/root/etc
fi

##### /etc/vfstab #####
rm ${MNT}/etc/vfstab
ln -s /tmp/root/etc/vfstab ${MNT}/etc/vfstab
# we need a dummy!
touch ${MNT}/root.proto/root/etc/vfstab
chgrp sys ${MNT}/root.proto/root/etc/vfstab
chmod 664 ${MNT}/root.proto/root/etc/vfstab

##### temp files for mount #####
# needed for any mount without -m (like /proc and suninstall)
ln -s /tmp/root/etc/.mnt.lock ${MNT}/etc/.mnt.lock
ln -s /tmp/root/etc/mnttab.temp ${MNT}/etc/mnttab.temp

##### /etc/initpipe #####
if [ ! -p ${MNT}/etc/initpipe ] ; then
	echo "making ${MNT}/etc/initpipe"
	rm -f ${MNT}/etc/initpipe
	mknod ${MNT}/etc/initpipe p
	chmod 0600 ${MNT}/etc/initpipe
fi

#
# final step, "find" everything in root.proto and create a cpio archive
#
( cd ${MNT}/root.proto ; find . -depth -print | cpio -o > ${TMPDIR}/proto ) 2> /dev/null
rm -rf ${MNT}/root.proto
mv ${TMPDIR}/proto ${MNT}/root.proto

##### /a (for suninstall) #####
rm -rf ${MNT}/a
mkdir ${MNT}/a

# /usr/tmp was -> ../var/tmp, now ../../../../tmp
rm ${MNT}/usr/tmp
ln -s ../../../../tmp ${MNT}/usr/tmp

#
# Clean out rc scripts we don't need when running off of cd
# improves performance and eliminates errors
#

# clean /etc/rc1.d
echo "removing ${MNT}/etc/rc1.d/S01MOUNTFSYS"
rm -f ${MNT}/etc/rc1.d/S01MOUNTFSYS

# clean /etc/rc2.d
echo "removing ${MNT}/etc/rc2.d/S*"
for i in ${MNT}/etc/rc2.d/S*
do
    if [ "$i" != "${MNT}/etc/rc2.d/S01cdinit" ]; then
        rm -f $i
    fi
done
#
# done cleaning out rc scripts
#

exit 0
