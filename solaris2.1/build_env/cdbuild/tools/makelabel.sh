#!/bin/sh
#
#       @(#)makelabel.sh 1.6 92/08/03 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#
# makelabel.sh - makes a Sun disk label (for the install CDROM)
#
# usage: makelabel disk_image_file sizes_file
#
# from <sys/dklabel.h>
## #define DKL_MAGIC       0xDABE  /* magic number */
## #define NDKMAP  8               /* # of logical partitions */
## 
## /*
##  * Format of a Sun disk label.
##  * Resides in cylinder 0, head 0, sector 0.
##  *
##  * sizeof (struct dk_label) should be 512 (sector size)
##  */
## struct dk_label {
## 	char		dkl_asciilabel[LEN_DKL_ASCII]; /* for compatibility */
## 	struct dk_vtoc	dkl_vtoc;	/* vtoc inclusions from AT&T SVr4 */
## 	unsigned short	dkl_write_reinstruct;	/* # sectors to skip, writes */
## 	unsigned short	dkl_read_reinstruct;	/* # sectors to skip, reads */
## 	char		dkl_pad[LEN_DKL_PAD]; /* unused part of 512 bytes */
## 	unsigned short	dkl_rpm;	/* rotations per minute */
## 	unsigned short	dkl_pcyl;	/* # physical cylinders */
## 	unsigned short	dkl_apc;	/* alternates per cylinder */
## 	unsigned short	dkl_obs1;	/* obsolete */
## 	unsigned short	dkl_obs2;	/* obsolete */
## 	unsigned short	dkl_intrlv;	/* interleave factor */
## 	unsigned short	dkl_ncyl;	/* # of data cylinders */
## 	unsigned short	dkl_acyl;	/* # of alternate cylinders */
## 	unsigned short	dkl_nhead;	/* # of heads in this partition */
## 	unsigned short	dkl_nsect;	/* # of 512 byte sectors per track */
## 	unsigned short	dkl_obs3;	/* obsolete */
## 	unsigned short	dkl_obs4;	/* obsolete */
## 	/* */
## 	struct dk_map 	dkl_map[NDKMAP]; /* logical partition headers */
## 	unsigned short	dkl_magic;	/* identifies this label format */
## 	unsigned short	dkl_cksum;	/* xor checksum of sector */
## };
## 

# INPUTS:
#	<disk_image_file> - input argument.  Name of file to put label in
#		1st 512 bytes.  Also gets size of 1st partition here.
#	<sizes_file> - input argument.  Name of file which has the partitions
#		sizes in it. (form: s0 0 373120)
# OUTPUT:
#	label in the first 512 bytes of <disk_image_file>
#

#################### constants ########################
NCYL=2048
NHEAD=1
NSECT=640
NALT=0
RPM=350

VTOC_VERSION=1
NPARTS=8

#################### start of script ########################
# get correct echo behavior
PATH=/usr/ucb:${PATH}

Myname=$0

if [ $# -ne 2 ]; then
	echo "usage: makelabel disk_image_file"
	exit 1
fi
File=$1			# name of disk image file
Sizes=$2		# name of disk partitions sizes file

if [ ! -s ${File} ]; then
	echo "${Myname}: file \"${File}\" does not exist or is zero length"
	exit 1
fi
if [ ! -w ${File} ]; then
	echo "${Myname}: file \"${File}\" is not writeable"
	exit 1
fi
if [ ! -s ${Sizes} ]; then
	echo "${Myname}: file \"${Sizes}\" does not exist or is zero length"
	exit 1
fi
if [ ${VERSION}"x" = "x" ]; then
	echo "${Myname}: \"VERSION\" not set"
	exit 1
fi

Cmds=/tmp/makelabel.$$		# temp file for adb commands

# step 1:
# write 512 bytes worth of zeros into the file.
# do with a command file and adb.  save execs of expr by doing 4 at a wack.
# NOTE: not needed with Rockridge, but was needed for ufs stuff - leave in!

echo "0?W 0" > ${Cmds}		# create/truncate commands file
echo "4?W 0" >> ${Cmds}
echo "8?W 0" >> ${Cmds}
echo "c?W 0" >> ${Cmds}
ptr=16
while [ $ptr -lt 512 ] ; do
	echo "0t${ptr}?W 0" >> ${Cmds}
	echo "0t${ptr}+4?W 0" >> ${Cmds}
	echo "0t${ptr}+8?W 0" >> ${Cmds}
	echo "0t${ptr}+c?W 0" >> ${Cmds}
	ptr=`expr ${ptr} + 16`
done
echo '$q' >> ${Cmds}

cat ${Cmds} | adb -w ${File}

# step 2:
# create ascii part of label
# this is kind of tricky with adb - we have to feed it 4 bytes at a time.
ascii=`echo "CD-ROM Disc for SunOS ${VERSION} Installation"`

rm ${Cmds}

# awk used to create disk label string script for adb

cat << ZZZ > ${Cmds}.awk
{ ptr = 1;
len = length( \$0 );
if (len > 124) len=124
while ( ptr < ( len + 3) ) {
	bytes = substr( \$0, ptr, 4 );
    while (length(bytes) < 4)
        bytes=bytes " "
	printf("0t%d?W '%s'\n", ptr-1, bytes );
	ptr = ptr + 4;
}
printf("\$q\n");
}
ZZZ
echo "${ascii}" | awk -f ${Cmds}.awk - > ${Cmds}


rm ${Cmds}.awk 
cat ${Cmds} | adb -w ${File}

# step 3:
# create binary part of label with our friend adb
# first create a cmd file

echo  "80?W 0t${VTOC_VERSION}" > ${Cmds}	# vtoc version
echo  "8C?w 0t${NPARTS}" >> ${Cmds}		# vtoc # of partitions
# create a vtoc entry for each partition,  "." is now 0x8E
echo ".+2?w 0t4" >> ${Cmds}			# slice 0 vtoc tag (/usr)
echo ".+2?w 0t16" >> ${Cmds}			# slice 0 vtoc flag (RO)
pn=0
# set the tag & flags for each root slice
while read part start nblks ; do
	if [ ${pn} -ge ${NPARTS} ]; then
		continue
	fi
	if [ ${pn} -eq 0 ]; then
		pn=`expr $pn + 1`
		continue
	fi
	if [ ${nblks} -eq 0 ]; then
		echo ".+2?w 0t0" >> ${Cmds}	# slice n vtoc tag (unused)
	else
		echo ".+2?w 0t2" >> ${Cmds}	# slice n vtoc tag (/)
	fi
	echo ".+2?w 0t16" >> ${Cmds}		# slice n vtoc flag (RO)
	pn=`expr $pn + 1`
done < ${Sizes}

echo  "BC?W 600DDEEE"	>> ${Cmds}		# vtoc sane

# 512-((NDKMAP*8)+(14*2)) is 420, or 0x1A4

echo "1A4?w 0t${RPM}" >> ${Cmds}		# rotations per minute
echo ".+2?w 0t${NCYL}" >> ${Cmds}		# # physical cylinders
echo ".+2?w 0t0" >> ${Cmds}			# alternates per cylinder
echo ".+2?w 0t0" >> ${Cmds}			# obsolete
echo ".+2?w 0t0" >> ${Cmds}			# obsolete
echo ".+2?w 0t1" >> ${Cmds}			# interleave factor
echo ".+2?w 0t${NCYL}" >> ${Cmds}		# # of data cylinders
echo ".+2?w 0t0" >> ${Cmds}			# # of alternate cylinders
echo ".+2?w 0t${NHEAD}" >> ${Cmds}		# # of heads in this partition
echo ".+2?w 0t${NSECT}" >> ${Cmds}		# # of 512 byte sects per track
echo ".+2?w 0t0" >> ${Cmds}			# obsolete
echo ".+2?w 0t0" >> ${Cmds}			# obsolete

# logical partitions, 8 pairs of longs, one per partition
#	starting cylinder
#	number of blocks

# read the partitions file, and create an entry for each partition
# "." is now (should be) 0x1bc
while read part start nblks ; do
	# find the number
	pn=`expr $part : '.*\([0-7]\)' `
	if [ $pn"x" = "x" ] ; then
		echo "${Myname}: error reading partitions file \"${Sizes}\""
		exit 1
	fi
	offset=`expr $pn \* 8`
	echo "1bc+0t${offset}?W 0t${start}" >> ${Cmds}
	echo "1bc+0t${offset}+4?W 0t${nblks}" >> ${Cmds}
done < ${Sizes}
if [ $? -ne 0 ] ; then
	rm ${Cmds}
	exit 1
fi

echo "0t512-4?w dabe" >> ${Cmds}		# identifies this as a disk label
echo '$q' >> ${Cmds}

# run adb to make the label
cat ${Cmds} | adb -w ${File}

# step 4:
# now figure out checksum, using csh's math (only thing with XOR)
# have to prepend #!/bin/csh or shell freaks.
rm -f ${Cmds}
cat << ZZZ > ${Cmds}
#!/bin/csh
set sum = 0
while 1
set x = \$<
if ( \${x}"X" == "X" ) break
@ sum = \$sum ^ \$x
end
echo \$sum
ZZZ

chmod +x ${Cmds}

SUM=`dd if=${File} bs=1b count=1 | od -vd | \
	( while read addr one two three four five six seven eight ; do \
	  echo $one ; echo $two ; echo $three; echo $four ; \
	  echo $five ; echo $six ; echo $seven ; echo $eight ; done ) | \
	csh -f ${Cmds} `

echo "label sum: $SUM"

# write the checksum into the label
# NOTE: even thought this is "w" for two bytes, Adb does the write to 4 bytes.
# this is ok, as long as the File is > 512 bytes (and it ought to be!).
# (adb will just add the two bytes to the end of a 512 byte file).

echo "0t512-2?w 0t${SUM}" | adb -w ${File}

rm -f ${Cmds}

exit 0
