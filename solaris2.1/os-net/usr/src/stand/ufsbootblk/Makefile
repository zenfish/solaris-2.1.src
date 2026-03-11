#
#ident	"@(#)Makefile	1.11	92/07/14 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# stand/ufsbootblk/Makefile

include ../../Makefile.master

TOKENIZE=tokenize

STANDDIR = ..
SYSDIR = ../../uts
HDIR = ../../head

BOOTBLKSRT = srt0.o
BOOTBLK = bootblk
C_SRCS = devio.c forthblock.c main.c ufs.c standalloc.c
S_SRCS = goforth.s sadiv.s samul.s util.s
SRCS = $(C_SRCS) $(S_SRCS)
OBJS = $(C_SRCS:%.c=%.o) $(S_SRCS:%.s=%.o)
L_OBJS = $(C_SRCS:%.c=%.ln) ufsvers.ln

C_UTILS = process mkboot
SH_UTILS = makevers installboot
UTILS = $(C_UTILS) $(SH_UTILS)

# ACK, Pthhhht,... gross... This is machine indendent but yet it needs
# $(SYSDIR)/$(MACH) and $(SYSDIR)/sunmmu.h?
CPPINCS = -I. -I$(STANDDIR) -I$(SYSDIR)/$(ARCH) -I$(SYSDIR)/$(MACH) \
	-I$(SYSDIR)/sunmmu -I$(SYSDIR)/sun -I$(SYSDIR)/common
CPPFLAGS += -D_KERNEL -D_MACHDEP $(CPPINCS)
ASFLAGS += -D_ASM -P $(CPPINCS)
LDFLAGS = -dn -M mapfile -e start

LINT2 = lint2
LINTFLAGS += -Dlint
LOPTS = -hbxn
LTMP = /tmp/lint.$(BOOTBLK)

FILES= $(BOOTBLK) installboot
ROOTUSRSBIN=$(ROOT)/usr/sbin
ROOTUSRUFS=$(ROOT)/usr/lib/fs/ufs
ROOTUSRSBINFILES= $(ROOTUSRSBIN)/installboot
ROOTUSRUFSFILES= $(BOOTBLK:%=$(ROOTUSRUFS)/%)
FILEMODE= 744
OWNER= root
GROUP= sys

%.ln: %.c
	$(LINT) $(LINTFLAGS) $(CPPFLAGS) -c $<

.KEEP_STATE:

all:	$(FILES)

$(BOOTBLK): $(UTILS) $(OBJS) $(BOOTBLKSRT) ufsvers.o mapfile
	$(LD) $(LDFLAGS) -o $@.elf $(BOOTBLKSRT) $(OBJS) ufsvers.o
	@./mkboot $@.elf $@

# install rules
$(ROOTUSRUFS):
	$(INS.dir)

$(ROOTUSRSBIN)/%: %
	$(INS.file)

$(ROOTUSRUFS)/%: %
	$(INS.file)

install: all $(ROOTUSRSBINFILES) $(ROOTUSRUFS) $(ROOTUSRUFSFILES)

#
# version stamps in the bootblock...
#
# This is all done with multiple version files in mind.
# (If we ever had other filesystems to support bootblocks on.)
# The version file need not be propagated using this technique.
# Assumption is that the final crankturn changes DEV_CM in Makefile.master
# to something sane.  The way it is during development, this will carry
# a version stamp that means something to developers.
#

#
# Unfortunately, the given DEV_CM makes the bootblk too big...
#

ufsvers.c: makevers FRC
	@-$(RM) $@
	@( \
	DEV_CM=${SMALL_DEV_CM} ; \
	ECHO=${ECHO}; \
	BOOTER=bootblk; \
	FILENAME=$@; \
	export ECHO DEV_CM BOOTER FILENAME; \
	./makevers)

forthblock.c : process boot.fcode
	$(RM) $@; ./process < boot.fcode > $@

boot.fcode : boot.fth
	${TOKENIZE} boot.fth

lint: $(L_OBJS)
	@cat $(L_OBJS) > $(LTMP)
	@echo "Global Cross-checks:"
	@${LINT2} $(LTMP)
	@$(RM) $(LTMP)

clean:
	$(RM) $(L_OBJS) $(OBJS) $(BOOTBLKSRT) $(UTILS) core boot.fcode \
		ufsvers.c ufsvers.o ufsbootblk.version $(BOOTBLK).elf

clobber: clean
	$(RM) $(FILES)

$(C_UTILS) : $$(@).c
	$(NATIVECC) $(CPPFLAGS) $(CFLAGS) -o $@ $@.c

#
# The cscope.out file is made in the current directory
#
# Things to note:
#	1. We use relative names for cscope and tags.
#	2. We *don't* remove the old cscope.out file, because cscope is
#	   smart enough to only build what has changed.  It can be
#	   confused, however, if files are renamed or removed, so it may
#	   be necessary to manually remove cscope.out if a lot of
#	   reorganization has occured.
#	3. We deliberately avoid names that include '.del' in their names
#	   as these are usually files that have been 'deleted' by nsefile.
#
CSDIR   = .
CSDIRS  = ../sys ../../uts/sun/promif ../../uts/sun/sys .
CSPATHS = $(CSDIRS:%=$(CSDIR)/%)
CSINCS  = $(CSPATHS:%=-I%)
CSCOPE	= cscope
CTAGS	= ctags

cscope.out: cscope.files FRC
	${CSCOPE} -b -f `pwd`/$@

cscope.files:	FRC
	@$(RM) -f cscope.files
	echo $(CSINCS) > cscope.files
	find $(CSPATHS) -name SCCS -prune -o \
	    \( -type d -name '.del*' \) -prune -o -type f \
	    \( -name '*.[chs]' -o -name 'Makefile*' -o -name '*.il' \) \
	    -a ! -name '.del*' -print >> cscope.files
	@wc -l cscope.files

#
# Create a tags data base, similar to above.
# Since assembler files now contain C fragments for lint,
# the lint fragments will allow ctags to "work" on assembler.
#
# Things to note:
#	1. We put plain files before headers, and .c before .s (because
#	   ctags doesn't understand assembly comments).
#	2. We *don't* sort the output of find, as we want functions in
#	   architecture directories to take precedence over those in
#	   sun, and those over those in common.
#
tags: cscope.files
	${CTAGS} -wt `sed 1d cscope.files`

FRC:

