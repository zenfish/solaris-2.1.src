#!/bin/sh
#
#       @(#)createarchtoc.sh 1.7 92/05/29 SMI
#
#       Copyright (c) 1991, Sun Microsystems, Inc.  All Rights Reserved.
#       Sun considers its source code as an unpublished, proprietary
#       trade secret, and it is available only under strict license
#       provisions.  This copyright notice is placed here only to protect
#       Sun in the event the source is deemed a published work.  Dissassembly,
#       decompilation, or other means of reducing the object code to human
#       readable form is prohibited by the license agreement under which
#       this code is provided to the user or company in possession of this
#       copy.
#
#       RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
#       Government is subject to restrictions as set forth in subparagraph
#       (c)(1)(ii) of the Rights in Technical Data and Computer Software
#       clause at DFARS 52.227-7013 and in similar clauses in the FAR and
#       NASA FAR Supplement.
#
# createarchtoc - create the archinfo files on a 5.X install CD
#
# INPUTS:
#	MNT	- environment variable, path to place to create archinfo
#	CONFIGDIR - environment variable, path where config files are located.
#	VERSION - environment variable, os version
#	PACKAGEDIR - environment variable, where the packages are
#

if [ ${MNT}"x" = "x" ]; then
	echo "$0: MNT undefined, bailing out"
	exit 1
fi
if [ ${CONFIGDIR}"x" = "x" ]; then
	echo "$0: CONFIGDIR undefined, bailing out"
	exit 1
fi
if [ ${VERSION}"x" = "x" ]; then
	echo "$0: VERSION undefined, bailing out"
	exit 1
fi
if [ ${PACKAGEDIR}"x" = "x" ]; then
	echo "$0: PACKAGEDIR undefined, bailing out"
	exit 1
fi

Infodir="archinfo"


trap "echo Signal received. Exiting; cleanup 1" 1 2 3 15


# rootlines(aarch , karch) - create ROOT lines in archinfo files
#
# given: karch
# given: aarch
# given: all the packages via $PACKAGEDIR
#
# needs: ROOT=<pkg>,<size>,(<arch>)<version> lines
#	for each root package associated with this arch
# pkg - from PACKAGEDIR dir
# size - method 1: du -s of PACKAGEDIR/pkg (reloc is not all that goes on disk!)
#		- not totally accurate.
#	method 2: as each =root pkg is put on in makeproto, df MNT
#		and subtract from previous free total, save in
#		tmp/ROOT_SIZES/pkg, read now.
#		- complex
# for now - use method 1
#

rootlines() {

aarch="$1"
karch="$2"

Arch="${aarch}.${karch}"

for p in `(cd ${PACKAGEDIR}; echo SUNW* )` ; do
	if ( egrep -s SUNW_PKGTYPE=root ${PACKAGEDIR}/$p/pkginfo ) ; then
		# a root package - does it apply to me
		if ( egrep -s "^ARCH=${Arch}\$|^ARCH=${aarch}\$" ${PACKAGEDIR}/$p/pkginfo ) ; then
			# yes, already have name
			# XXX size is a bear to get!
			# Method 1
			size=`du -s ${PACKAGEDIR}/$p | ( read sz nm ; echo $sz ) `
			size=`expr '(' $size + 1 ')' / 2`
			# Method 2
			# size=`cat ${TMPDIR}/ROOT_SIZES/$p`
			# get the arch
			arch=`grep ARCH= ${PACKAGEDIR}/$p/pkginfo`
			arch=`expr $arch : 'ARCH=\(.*\)'`
			# get the version
			vers=`grep VERSION= ${PACKAGEDIR}/$p/pkginfo`
			vers=`expr $vers : 'VERSION=\(.*\)'`
			# now spit out the line
			echo "ROOT=${p},${size},(${arch})${vers}"
		fi
	fi
done
}

#
# archinfo directory contains files of the name:
#	<aarch>.<karch>.<os>_<version>
#  of the format: 
#	OS=<os>   i.e. Solaris
#	VERSION=<version>  i.e. 2.0
#	INST_ARCH=<aarch>
#	IMP_ARCH=<karch>
#	ROOT=<pkg>,<size>,(<arch>)<version> lines
#
mkdir ${MNT}/${Infodir}

#
# read config/partitions file to get architectures
while read Part type karch aarch size junk; do
        # skip comments, blank lines (assume already parsed in makecd.sh)
        case ${Part} in
        \#*|"")
                continue
                ;;
        esac

        # for each "boot" entry, create an archinfo file for it
        case ${type} in
        "boot")
		# create the filename
		Afn="${aarch}.${karch}.${VERSION}"
		rm -f ${MNT}/${Infodir}/${Afn}

		# create (some of the lines XXX)
        VNAME=`expr ${VERSION} : '\([a-zA-Z0-9]*\)_.*'`
        VNUM=` expr ${VERSION} : '[a-zA-Z0-9]*_\(.*\)'`
		echo "OS=${VNAME}" > ${MNT}/${Infodir}/${Afn}
		echo "VERSION=${VNUM}" >> ${MNT}/${Infodir}/${Afn}
		echo "INST_ARCH=${aarch}" >> ${MNT}/${Infodir}/${Afn}
		echo "IMP_ARCH=${karch}" >> ${MNT}/${Infodir}/${Afn}
		rootlines ${aarch} ${karch} >> ${MNT}/${Infodir}/${Afn}

		echo "  made /${Infodir}/${Afn}"
                ;;
        esac
 

done <  ${CONFIGDIR}/partitions
if [ $? -ne 0 ]; then exit 1; fi        # check for internal exits in loop

exit 0
