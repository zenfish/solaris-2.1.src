#!/bin/sh
#
#       @(#)makeimage.sh 1.10 92/07/13 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#
# makeimage.sh - makes the image that goes onto the CDROM
#
# usage: makeimage
#
# INPUTS:
#	DIST		- parent directory of tools, files, config subdirs,
#				as environment variable
#	<outfilename>	- name of file to use as output filename (and input	base)
#	VERSION		- name of the version, as environment variable
#
# USES:
#	${DIST}/EXPORTED - where to find the ufs slice 0 filesystem
#	${DIST}/bootparts - where to find the ufs boot images as files
#	${DIST}/tools/makelabel - program/script to make a label
#

########### CONSTANTS ##########
NHEAD=1				# heads per cylinder
NSECT=640			# sectors per track
CD_BLOCKS_PER_CYL=640		# number of blocks per cylinder

####################### functions ########################

# return decimal number, the size of a file
# wc -c isn't smart enuff to just do a stat
# wc -c $1 | ( read sz name; echo $sz )
sizeof() {
	if [ -f /etc/vfstab ] ; then
		# on a 5.X machine
		/bin/ls -lL $1 | ( read p l o g sz junk ; echo $sz )
	else
		# on a 4.X machine
		/bin/ls -lL $1 | ( read p l o sz junk ; echo $sz )
	fi
}

############ start of script ############
Myname=$0

if [ $# -ne 1 ]; then
	echo "usage: makeimage <outfilename>"
	exit 1
fi
Outfile=$1

if [ ${DIST}"x" = "x" ] ; then
	echo "${Myname}: DIST is not defined"
	exit 1
fi
if [ ! -x ${DIST}/tools/makelabel ] ; then
	echo "${Myname}: ${DIST}/tools/makelabel: not found or not executable"
	exit 1
fi
if [ ${VERSION}"x" = "x" ] ; then
	echo "${Myname}: VERSION is not defined"
	exit 1
fi
BOOTPARTS="${DIST}/bootparts"
if [ ! -d ${BOOTPARTS} ] ; then
	echo "${Myname}: ${BOOTPARTS} directory does not exit"
	exit 1
fi
TMPDIR="${DIST}/tmp"
if [ ! -d ${TMPDIR} ] ; then
	echo "${Myname}: ${TMPDIR} directory does not exit"
	exit 1
fi
if [ ! -w ${TMPDIR} ] ; then
	echo "${Myname}: ${TMPDIR} directory not writable"
	exit 1
fi

if [ ! -s ${Outfile} ] ; then
	echo "${Myname}: \"${Outfile}\" does not exist or is zero length"
	exit 1
fi

# step 1:
# pad the slice 0 image out to module CD_BLOCKS_PER_CYL.
# figure out how much pad to create
size=` sizeof ${Outfile} `
nblks=`expr '(' $size + 511 ')' / 512 ` 
ncyl=`expr '(' $nblks + ${CD_BLOCKS_PER_CYL} - 1 ')' / ${CD_BLOCKS_PER_CYL}` 
ncdblks=`expr $ncyl \* ${CD_BLOCKS_PER_CYL}` 

# append pad
topad=`expr $ncdblks - $nblks ` 
dd if=/dev/zero bs=1b count=${topad} >> ${Outfile} 

# save that number/size of slice 0
echo "s0 0 $ncdblks" > ${TMPDIR}/parts 

# step 2:
# for each CONFIG/partitions matched with BOOTPARTS/s#
#	append to image
#	figure out pad to make modulo CD_BLOCKS_PER_CYL
#	append pad
#	save start, # blocks
parts_to_do=` ( cd ${BOOTPARTS}; echo s[1-7] ) `
start=${ncyl}
for part in ${parts_to_do}
do
	dd if=${BOOTPARTS}/${part} bs=8k >> ${Outfile} || {
		echo "${Myname}: copy of bootpart \"${part}\" failed" ;
		exit 1
	}

	size=` sizeof ${BOOTPARTS}/${part} `
	nblks=`expr '(' $size + 511 ')' / 512 ` 

	ncyl=`expr '(' $nblks + ${CD_BLOCKS_PER_CYL} - 1 ')' / ${CD_BLOCKS_PER_CYL}` 
	ncdblks=`expr $ncyl \* ${CD_BLOCKS_PER_CYL}` 

	# append pad
	topad=`expr $ncdblks - $nblks ` 
	dd if=/dev/zero bs=1b count=${topad} >> ${Outfile} 

	# save that number/size
	echo "${part} ${start} $ncdblks" >> ${TMPDIR}/parts 

	start=`expr ${start} + ${ncyl}`
done

# step 3:
# create the label
#
if [ ! -x ${DIST}/tools/makelabel ] ; then
	echo "${Myname}: ${DIST}/tools/makelabel: not found or not executable"
	exit 1
fi

${DIST}/tools/makelabel ${Outfile} ${TMPDIR}/parts || {
	echo "${Myname}: label of ${Outfile} failed" ;
	# XXX rm ${TMPDIR}/parts
	exit 1
}

rm ${TMPDIR}/parts
exit 0
