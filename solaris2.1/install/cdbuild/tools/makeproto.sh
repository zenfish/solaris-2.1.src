#! /bin/sh
#
#       @(#)makeproto.sh 1.43 92/07/23 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#
# makecd.sh - makes a 5.0 install CDROM
#
# usage: makecd
#
# ISSUES:
#	(x) run on 4.X *AND* 5.X?	= yes
#
# PREREQUISITES:
#(_)	a 669 MB disk, ALREADY FORMATTED
#(_)	the config file setup for the disk (config/disk)
#(_)	the config file setup for the partitions (config/partitions)
#(_)	the source packages available from the path "PACKAGEDIR"
#
#
# INPUTS:
#	DIST		- parent directory of tools, files, config subdirs
#	PACKAGEDIR	- where the source packages are located
#
# DEBUG flags	- set or import these variables to a non-null value
# DEBUG_nonewfs	- do NOT perform the newfs of the partitions 
# DEBUG_noboot	- do NOT create the boot (and user) partitions
# DEBUG_nopkgs	- do NOT copy the packages to partition 0
# DEBUG_nopatches - do NOT copy patches to partition 0

#
# configuration
#
TMPNEEDED=14000		# Kbytes of ${TMPDIR} needed
export VERSION


Myname=$0
if [ $DIST"x" = "x" ]; then
	echo "${Myname}: DIST undefined, bailing out"
	exit 1
fi
if [ ${PACKAGEDIR}"x" = "x" ]; then
	echo "${Myname}: PACKAGEDIR undefined, bailing out"
	exit 1
fi
if [ ${VERSION}"x" = "x" ]; then
	echo "${Myname}: VERSION not set"
	exit 1
fi

MNT=${DIST}/mnt
export MNT
TOOLDIR=${DIST}/tools
export TOOLDIR
CONFIGDIR=${DIST}/config
export CONFIGDIR
if [ ${TMPDIR}"x" = "x" ] ; then
	# not set, use "our" temp
	TMPDIR=${DIST}/tmp
fi
export TMPDIR

######
# adios - print arg and call cleanup to exit
#
adios()
{
	echo ERROR
	echo $1 FAILED
	cleanup
}

######
# dotrap - invoked from signals, print msg and call cleanup to exit
#
dotrap()
{
	echo ERROR
	echo "${Myname}: dotrap invoked, exiting"
	echo $1 TRAP
	cleanup
}

########
# spit - use cpp to spit out a file with a single define processed
spit()
{
	cpp -P -undef -D$1=$1 $2 2> /dev/null | \
	sed -e '/^[ 	]*$/d'
}

########
# pkgspit - use $1.$2 as "ARCH=" to pickout the correct package from list $3
#	in directory $4
pkgspit()
{
	# go thru list of given packages, use cpp to toss comments, do ifdefs
	cpp -P -undef -D$1 -D$2 $3 2> /dev/null | \
	sed -e '/^[ 	]*$/d' | \
	while read ps_pkg junk ; do
		if [ -d $4/${ps_pkg} ]; then
			echo ${ps_pkg}
		fi
	done
}

#
# have some flags, etc. so that we can cleanup nicely on a signal
#
Clean_var_sadm=""	# the /var/sadm has been saved

##########
# cleanup - to unwind things in good order
#	note that if called within a loop, that you're in a subshell,
#	so the loop must check for its exit code.
cleanup()
{
	# XXX - not yet done

	if [ ${Clean_var_sadm}"x" != "x" ]; then
		if [ -d /var/sadm.orig ]; then
			rm -rf /var/sadm
			mv /var/sadm.orig /var/sadm
		fi
	fi

	# if "usr" still mounted, unmount it
	if ( mount | grep ${MNT}/cdrom > /dev/null ); then
		umount ${MNT}/cdrom
	fi
	# never hurts to unmount just ${MNT}
	cd ${TOOLDIR}/..
	umount ${MNT}

	exit 1
}

trap 'dotrap' 1 2 15

##########
# start:
#
# test for some critical directories
if [ ! -d ${TMPDIR} -o ! -d ${MNT} ]; then
	echo "ERROR: ${TMPDIR} and/or ${MNT} are not made"
	exit 1
fi
if [ ! -w ${TMPDIR} ]; then
	echo "ERROR: ${TMPDIR} is not writeable"
	exit 1
fi

PATH=${PATH}:/usr/ccs/lib:/usr/ucb	# for cpp, echo -n

# XXX figure out how much space needed for /var stuff too - 
#	like pkgspit all-installed, wc their pkgmaps, times 2
#	maybe TMPDIR and /var are same ?

free=`df -b ${TMPDIR} | ( read junk; read junk blocks ; echo $blocks )`

if [ $free -lt ${TMPNEEDED} ]; then
	echo "NOT ENOUGH tmp space in ${TMPDIR}"
	exit 1
fi

if [ ! -x ${TOOLDIR}/createarchtoc ] ; then
	echo "${TOOLDIR}/createarchtoc not found or not executable"
	exit 1
fi

rm -f ${TMPDIR}/makecd.*

#
# STEP 1: format/partition disk
#

if [ ! -f ${CONFIGDIR}/disk -o ! -r ${CONFIGDIR}/disk ]; then
	echo "${Myname}: nonexistant or unreadable file: ${CONFIGDIR}/disk"
	exit 1
fi

Dsk=`grep '^Dsk[	 ]*' ${CONFIGDIR}/disk | ( read a b junk; echo $b)`
Disk=`grep '^Disk[	 ]*' ${CONFIGDIR}/disk | ( read a b junk; echo $b)`
RDisk=`grep '^RDisk[	 ]*' ${CONFIGDIR}/disk | ( read a b junk; echo $b)`

# XXX - nicer to make a loop here, so the error msg would be exact
if [ ${Dsk}"x" = x -o ${Disk}"x" = x -o ${RDisk}"x" = x ]; then
	echo "${Myname}: ${CONFIGDIR}/disk file malformed?, info not there"
	exit 1
fi

#
# grep mount for any references to the disk, or mount point
#
mount | grep ${Disk} > ${TMPDIR}/makecd.tmpmnts.$$
if [ $? = 0 ]; then
	echo "$Myname: the disk \"${Disk}\"appears to be already mounted"
	echo ">>>>>>>"
	cat ${TMPDIR}/makecd.tmpmnts.$$
	echo ">>>>>>>"
	echo "    please unmount it and try again"
	exit 1
fi
mount | grep ${MNT} > ${TMPDIR}/makecd.tmpmnts.$$
if [ $? = 0 ]; then
	echo "$Myname: something appears to be already mounted on: ${MNT}"
	echo ">>>>>>>"
	cat ${TMPDIR}/makecd.tmpmnts.$$
	echo ">>>>>>>"
	echo "    please unmount it and try again"
	exit 1
fi
rm -f ${TMPDIR}/makecd.tmpmnts.$$

#
# parse the partitions file for valid entries and partition size info.
# also, figure out the *first* unique aarch for each bootable partition
# so we can use its pass thru the next while to load the "/usr" software

rm -f ${TMPDIR}/makecd.usr
> ${TMPDIR}/makecd.usr

while read Part type karch aarch size junk; do
	# skip comments, blank lines
	case ${Part} in
	\#*|"")
		continue
		;;
	[a-z]*|[0-9]*)
		;;
	*)
		echo "${Myname}: unknown entry \"${Part}\" in partitions file"
		exit 1
		;;
	esac

	# verify type field
	# if "boot", find last unique aarch line and save
	case ${type} in
	"install")
		;;
	"boot")
		if egrep -s ".*[	 ]${aarch}\$" ${TMPDIR}/makecd.usr ; then
			# this aarch already exists, leave it alone
			:
		else
			# new aarch, so add the line
			echo "${Part} ${karch} ${aarch}" >> ${TMPDIR}/makecd.usr ;
		fi
		;;
	*)
		echo "${Myname}: unknown type \"${type}\","
		echo "    in \"${Part}\" entry in partitions file"
		exit 1
		;;
	esac

continue
# XXX begin NYD continue - for now, ignore partitioning
# XXX we ought to check and automatically size partitions
# du -s SUNW*, then du -s `pkgspit those pkgs that will be installed`
	# get partition info and check
	# validate $size for existance
	if [ ${size}"x" = "x" ]; then
		echo "${Myname}: null size for \"${Part}\" in partitions file"
		exit 1
	fi
# XXX - end NYD

done <  ${CONFIGDIR}/partitions
if [ $? -ne 0 ]; then exit 1; fi	# check for internal exits in loop

#
#for all partitions 
#        newfs the partitions
#
if [ ${DEBUG_nonewfs}"x" = "x" ]; then
while read Part type karch aarch junk ; do
	# allow comments, blank lines in partition file
	# already parsed for syntax above
	case ${Part} in
		\#*|"")
			continue;;
	esac

	echo "newfs \"${RDisk}${Part}\""
	echo y | newfs ${RDisk}${Part} > /dev/null
	if [ $? != 0 ]; then
		echo "$0: newfs of partition $Part failed"
		exit 1
	fi
    #tunefs -a 256 ${RDisk}${Part}
done <  ${CONFIGDIR}/partitions
if [ $? -ne 0 ]; then exit 1; fi	# check for internal exits in loop
else
	echo "DEBUG_nonewfs - NOT doing newfs on partitions"
fi

#---
#
#for each boot partition         <boot partitions>
#        mount on MNT
#         figure out aarch,
#         get correct path on part. 0 to install_usr,
#         symlink "/usr" to correct place on part. 0,
#        install files thereon           <list of files>
#                                        <the files, from packages>
#        remove any unwanted files       <list of files to toss>
#        create any symlinks             <list of symlinks>
#        install custom files thereon    <list of files>
#
#	if (this is the 1st partition for a particular aarch)
#		add those aarch packages
#		
#	copy this root to the 1st partition
#

if [ ${DEBUG_noboot}"x" = "x" ]; then
while read Part type karch aarch junk ; do
	# allow comments, blank lines in partition file
	# already parsed for syntax above
	case ${Part} in
	\#*|"")
		continue
		;;
	esac

	# no bootee - no rootee
	case ${type} in
	"boot")
		;;
	*)
		continue
		;;
	esac

	echo
	echo "### Building ${karch} on partition ${Part} ###"
    echo

	# WARNING: if you changed Apath, change the symlinks below
	Apath="export/exec/${aarch}.${VERSION}"

	mount -F ufs ${Disk}${Part} ${MNT}	|| \
		adios "mount of ${Disk}${Part} on ${MNT}"
	USRmount="mount -F ufs ${Disk}s0 ${MNT}/cdrom"
	ROOTfsck="fsck -F ufs ${RDisk}${Part}"
	USRfsck="fsck -F ufs ${RDisk}s0"

    # go ahead and remove lost+found dir now
    rmdir ${MNT}/lost+found 2> /dev/null

	#
	# make minimum amount of dirs and symlinks - the rest
	# should be done via ../config/root_cmds
	#
	mkdir ${MNT}/cdrom
	ln -s ./cdrom/${Apath} ${MNT}/usr
	mkdir ${MNT}/kvm
	mkdir -p ${MNT}/cdrom/${Apath}/lib
	${USRmount}					|| \
			adios "mount of ${Disk} partitions ${Part} on ${MNT}"

    # go ahead and remove slice 0 lost+found dir now
    rmdir ${MNT}/lost+found 2> /dev/null

	# if the "/usr" path doesn't already exist, create it
	# otherwise - some previous partition has made it for you
	if [ ! -d ${MNT}/cdrom/${Apath} ] ; then
		mkdir -p ${MNT}/cdrom/${Apath}
	fi

	# WARNING: if you changed Apath, change these symlinks
	# put /usr/kvm stuff on root partition
	if [ ! -h ${MNT}/cdrom/${Apath}/kvm ] ; then
		ln -s ../../../../kvm ${MNT}/cdrom/${Apath}/kvm
	fi
	# (so cd /usr/lib/../../usr... does the right thing)
	if [ ! -h ${MNT}/cdrom/${Apath}/../usr ] ; then
		ln -s ../../../usr ${MNT}/cdrom/${Apath}/../usr
	fi
	# so /usr/var goes to /var (which goes to /tmp/var)
	if [ ! -h ${MNT}/cdrom/${Apath}/../var ] ; then
		ln -s ../../../var ${MNT}/cdrom/${Apath}/../var
	fi

	# opt is now a symlink into install_usr
	ln -s ./cdrom/${Apath}/opt ${MNT}/opt
	if [ ! -d ${MNT}/cdrom/${Apath}/opt ] ; then
		mkdir -p ${MNT}/cdrom/${Apath}/opt
	fi

	PWD=`pwd`
	cd ${MNT}
	# hand craft the install log/status file structure

	trap '' 1 2 15				# XXX-TRAP disable traps here
	mv /var/sadm /var/sadm.orig
	mkdir -p /var/sadm/install/admin
	mkdir -p /var/sadm/pkg
	mkdir -p /var/sadm/install/logs
	touch /var/sadm/install/contents
	Clean_var_sadm="moved"
	trap 'dotrap' 1 2 15			# XXX-TRAP re-enable traps here

	echo "Install root packages"
	# run pkgadd with a custom admin file
	# have to custom hack basedir for each package.
	pkgspit ${aarch} ${karch} ${CONFIGDIR}/root_pkgs ${PACKAGEDIR} | \
	while read pkg ; do
		# GRRR. pkg tools.  why isn't basedir appended to BASEDIR?
		bn=` grep BASEDIR ${PACKAGEDIR}/${pkg}/pkginfo | \
		    sed 's+^.*=\(.*\)+\1+' `
		cp -p ${CONFIGDIR}/admin /var/sadm/install/admin 
		chown root /var/sadm/install/admin/admin 
		chgrp sys /var/sadm/install/admin/admin
		echo "basedir=${MNT}/${bn}" >> /var/sadm/install/admin/admin
		# allow cdrom sw to replace existing os distribution files
		if [ ${pkg} = "SUNWcdrom" ]; then
			(echo "/^conflict/"; echo "s/nochange/nocheck/"; \
			 echo "w"; echo "w"; echo "q" ) | \
			 ed -s /var/sadm/install/admin/admin >/dev/null
		fi
		echo "    ${pkg}		basedir=${MNT}/${bn}"
		pkgadd -n -a admin -d ${PACKAGEDIR} ${pkg} 1>/dev/null 2>&1
		rc=$?
		if [ $rc -ne 0 ]; then
			exit 1
		fi
	done
	#
	rc=$?
	if [ $rc -ne 0 ]; then
		adios "root pkgadd of karch=${karch}"
	fi

	# if this partition is listed in the "usr" temp file, add "usr" software
	if grep "^${Part}[ 	].*" ${TMPDIR}/makecd.usr > /dev/null ; then

		echo
		echo "Install usr packages"
		# use this pass to install the optional software packages
		pkgspit ${aarch} ${karch} ${CONFIGDIR}/usr_pkgs ${PACKAGEDIR} | \
		while read pkg ; do
			# dumb pkg tools. why isn't basedir appended to BASEDIR?
			bn=` grep BASEDIR ${PACKAGEDIR}/${pkg}/pkginfo | \
			    sed 's+^.*=\(.*\)+\1+' `
			cp -p ${CONFIGDIR}/admin /var/sadm/install/admin 
			chown root /var/sadm/install/admin/admin 
			chgrp sys /var/sadm/install/admin/admin
			echo "basedir=${MNT}/${bn}" >> /var/sadm/install/admin/admin
		    echo "    ${pkg}		basedir=${MNT}/${bn}"
			pkgadd -n -a admin -d ${PACKAGEDIR} ${pkg} 1>/dev/null 2>&1
			rc=$?
			if [ $rc -ne 0 ]; then
				exit 1
			fi
		done
		rc=$?
		if [ $rc -ne 0 ]; then
			adios "usr pkgadd, aarch=${aarch}, karch=${karch}"
		fi
	fi

	trap '' 1 2 15				# XXX-TRAP disable traps here
	rm -rf /var/sadm
	mv /var/sadm.orig /var/sadm
	Clean_var_sadm=""
	trap 'dotrap' 1 2 15			# XXX-TRAP re-enable traps here

    echo
	echo "running \"./usr/sbin/installboot ./usr/lib/fs/ufs/bootblk ${RDisk}${Part}\""
	(cd ${MNT}; ./usr/sbin/installboot ./usr/lib/fs/ufs/bootblk ${RDisk}${Part})
	if [ $? -ne 0 ] ; then 
		adios "installboot onto ${RDisk}${Part}"
	fi

	#
	##### invoke the script to modify the root (&usr)
	#
	KARCH=${karch} 
	AARCH=${aarch} 
	export KARCH AARCH
	echo "running root_cmds"
	${CONFIGDIR}/root_cmds || adios "root_cmds on part. ${Part}"

	# if this partition is listed in the "usr" temp file
	if grep "^${Part}[ 	].*" ${TMPDIR}/makecd.usr > /dev/null ; then
        # make sure install /mnt exists.
        # The install pkg has been installed by now, so /usr/sadm/install
        # does exist, but not the mount pt. Make /usr/sadm/install/mnt and
        # /cdrom the same mnt pt.
        echo "ln /usr/sadm/install/mnt"
        ln -s /cdrom ${MNT}/usr/sadm/install/mnt
	fi

	# save off the files that will to to root's "/usr/lib", etc.
	echo "saving files listed in root.copy, Part is ${Part}."
	spit ${karch} ${CONFIGDIR}/root.copy | \
	while read file temp dest ; do
		case ${file} in
		"d")	# if mkdir of temp dir, do that
			rm -rf ${TMPDIR}/${temp}
			mkdir -p ${TMPDIR}/${temp}
			;;
		"l")	# if link, skip now
			;;
		*)	# else just copy to temp
			cp -p ${MNT}/${file} ${TMPDIR}/${temp}
			;;
		esac
	done

	cd ${PWD}
	umount ${MNT}/cdrom || adios "umount of /cdrom from ${Part}"

	# fill in shared libs in root's "/usr/lib", et. al.
	echo "copying saved files listed in root.copy, Part is ${Part}."
	spit ${karch} ${CONFIGDIR}/root.copy | \
	while read file temp dest ; do
		case ${file} in
		"d")	# if dir already exists, skip it
			if [ ! -d ${MNT}/${temp} ] ; then
				mkdir -p ${MNT}/${temp} 
			fi
			;;
		"l")	# do links
			ln ${MNT}/${temp} ${MNT}/${dest}
			;;
		*)	# else just copy FROM temp TO dest
			cp -p ${TMPDIR}/${temp} ${MNT}/${dest} 
			;;
		esac
	done

	#for each boot partition         <boot partitions>
	#        copy the boot partition to part. 0
	echo "cpio-ing root (Part ${Part}) to tmp"
	(cd ${MNT}; find . -depth -print | cpio -ocB > ${TMPDIR}/cpio.out) 2> /dev/null
	${USRmount}	|| \
		adios "2nd mount of ${Disk} partitions 0 on ${MNT}/cdrom"

	echo "cpio-ing saved root to /cdrom/export/exec/kvm/${aarch}.${karch}.${VERSION}"
	mkdir -p ${MNT}/cdrom/export/exec/kvm/${aarch}.${karch}.${VERSION}
	( cd ${MNT}/cdrom/export/exec/kvm/${aarch}.${karch}.${VERSION} ; \
	    cpio -idmBuc < ${TMPDIR}/cpio.out ) 2> /dev/null
	rm ${TMPDIR}/cpio.out

	umount ${MNT}/cdrom
	umount ${MNT}
	echo "fsck root (${Part})"
	${ROOTfsck} < /dev/null > /dev/null	|| adios "ROOT fsck: ${ROOTfsck}"

done < ${CONFIGDIR}/partitions
if [ $? -ne 0 ]; then exit 1; fi	# check for internal exits in loop
else
	echo "DEBUG_noboot - NOT doing boot partitions"
fi

######
# now mount the cdrom image and leave it mounted for the rest of the work

mount -F ufs ${Disk}s0 ${MNT}	|| adios "final mount of ${Disk}s0 on ${MNT}"

#---
#for all packages                <list of packages>
#        install on part. a              <list of packages>
#                                        <the packages>
#create  archinfo
#

if [ ${DEBUG_nopkgs}"x" = "x" ]; then
#
echo
echo "Copying packages from ${PACKAGEDIR}. This takes a long time..."
date
PWD=`pwd`
mkdir ${MNT}/${VERSION} 2> /dev/null

cd ${PACKAGEDIR}
# don't put SUNWcdrom pkg on cd (B opt on cpio no good for -p)
find . -depth -print | cpio -pdm ${MNT}/${VERSION}
if [ $? -ne 0 ] ; then
	adios "copy of packages failed"
fi
rm -rf ${MNT}/${VERSION}/SUNWcdrom ${MNT}/${VERSION}/lost+found
chmod 444 ${MNT}/${VERSION}/*/reloc.Z 2> /dev/null
# go ahead and remove slice 0 lost+found dir now
rmdir ${MNT}/lost+found 2> /dev/null
cd ${PWD}
echo "done copying packages."
date

echo "creating archinfo"
${TOOLDIR}/createarchtoc || adios "createarchtoc failed"

#
echo "copying Copyright file"
cp ${CONFIGDIR}/Copyright ${MNT}
#
else
	echo "DEBUG_nopkgs - NOT copying packages nor creating TOCs"
fi

#### Dot Files #####
echo "copying dot files to CDROM..."
cp ${DIST}/dot.files/cdtoc      ${MNT}/.cdtoc
cp ${DIST}/dot.files/order      ${MNT}/${VERSION}/.order
# create default locale dir
mkdir ${MNT}/${VERSION}/locale
chmod 555 ${MNT}/${VERSION}/locale
mkdir ${MNT}/${VERSION}/locale/C
chmod 555 ${MNT}/${VERSION}/locale/C
cp ${DIST}/dot.files/clustertoc ${MNT}/${VERSION}/locale/C/.clustertoc
cp ${DIST}/dot.files/packagetoc ${MNT}/${VERSION}/locale/C/.packagetoc
chmod 444 ${MNT}/.cdtoc ${MNT}/${VERSION}/.order ${MNT}/${VERSION}/locale/C/.clustertoc ${MNT}/${VERSION}/locale/C/.packagetoc
ln -s ./locale/C/.clustertoc ${MNT}/${VERSION}/.clustertoc
ln -s ./locale/C/.packagetoc ${MNT}/${VERSION}/.packagetoc

################# patches ####################
if [ ${DEBUG_nopatches}"x" = "x" ]; then
#
echo "copying patches to CDROM ..."
while read source dest mode owner group junk ; do
	# allow comments, blank lines in patch_list file
	case ${source} in
	\#*|"")
		continue
		;;
	esac
	if [ ${source}"x" = "x" -o ${dest}"x" = "x" ] ; then
		echo "${Myname}: error reading patch_list: source \"${source}\", dest \"${dest}\""
		exit 1
	fi
	cp ${DIST}/patches/${source} ${MNT}/${dest} || \
		adios "copy of patch \"${source}\" failed"
	# chown, chmod fields too?
	if [ ${mode}"x" != "x" ] ; then
		chmod ${mode} ${MNT}/${dest}
	fi
	if [ ${owner}"x" != "x" ] ; then
		chmod ${owner} ${MNT}/${dest}
	fi
	if [ ${group}"x" != "x" ] ; then
		chmod ${group} ${MNT}/${dest}
	fi

done < ${CONFIGDIR}/patch_list
if [ $? -ne 0 ]; then exit 1; fi	# check for internal exits in loop

else
	echo "DEBUG_nopatches - NOT copying patches"
fi

####
# unmount and check
umount ${MNT}	|| adios "final unmount of ${Disk} partition 0"
echo "fsck usr (s0)"
${USRfsck} > /dev/null	|| adios "final fsck of ${Disk} partition 0"

###
# voila' - a CDimage prototype on a 669 disk in ufs format
####

echo "done with CD prototype"
exit 0
