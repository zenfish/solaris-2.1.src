#
#ident	"@(#)Makefile	1.18	92/08/12 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# uts/sparc/sys/Makefile
#
# include global definitions
include ../../../Makefile.master

HDRS=  \
asm_linkage.h	cpu.h		frame.h		inline.h	kobj.h \
machlock.h	machsig.h	machtypes.h	mutex.h		pcb.h \
procfs.h	psw.h		reg.h		regset.h	stack.h \
trap.h

FPUHDRS=   fpu_simulator.h	globals.h	ieee.h

ROOTDIR=	$(ROOT)/usr/include/sys
ROOTDIRS=	$(ROOTDIR) $(ROOTDIR)/fpu

ROOTHDRS= $(HDRS:%=$(ROOTDIR)/%)
ROOTFPUHDRS= $(FPUHDRS:%=$(ROOTDIR)/fpu/%)

# install rules
$(ROOTDIR)/%: %
	$(INS.file)

$(ROOTDIR)/fpu/%: fpu/%
	$(INS.file)

.KEEP_STATE:

install_h: $(ROOTDIRS) $(ROOTHDRS) $(ROOTFPUHDRS)

$(ROOTDIRS):
	$(INS.dir)
