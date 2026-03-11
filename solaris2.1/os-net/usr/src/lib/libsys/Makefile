#
#ident	"@(#)Makefile	1.4	92/07/22 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# lib/libsys/Makefile
#

# include common definitions
include ../../Makefile.master

.KEEP_STATE:

all clean clobber install lint: FRC
	@cd $(MACH); pwd; $(MAKE) $@

links:
	-$(RM) $(MACH)
	$(SYMLINK) `mach` $(MACH)

FRC:

