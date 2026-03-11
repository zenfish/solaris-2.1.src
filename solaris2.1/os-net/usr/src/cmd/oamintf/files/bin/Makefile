#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/files/bin/Makefile
#

PROG = sysfs

include ../../../Makefile.cmd
OAMBASE = $(ROOT)/usr/sadm/sysadm
ROOTBIN = $(OAMBASE)/bin

# shell scripts - built and installed.
SHFILES = dirchk filesearch getdiskuse getfilesize getfsname rmfile \
	unmountfs ckerrs checkfs makefs makesys mountfs chkrun \
	adddef checkfilsys defdev deffs devices devlst dispdef \
	moddef filsys findtype fsnames getdefdev frmdisk getdeffs \
	Identify indeftab invfstab rmdef valdefdev valdeffs \
	validdev validfs fstyp_special fstype mkfs_s5 mkfs_ufs \
	numblocks numfiles ufs_fragsiz existsfs ifdiskette call_fsck \
	dev
ROOTSHFILES = $(SHFILES:%=$(ROOTBIN)/%)
ROOTPROG = $(PROG:%=$(ROOTBIN)/%)

CLOBBERFILES = $(SHFILES)
FILEMODE =	0755 
DIRMODE =	0755

# installed directories.
DIRS = $(ROOTBIN)

.KEEP_STATE:

all: $(PROG) $(SHFILES)

install: all $(DIRS) $(ROOTPROG) $(ROOTSHFILES)

$(DIRS):
	$(INS.dir)

$(ROOTBIN)/%: %
	$(INS.file)

clean:

lint:

include ../../../Makefile.targ
