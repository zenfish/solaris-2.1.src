#
# The Tool Talk (Link Service 2.0) backbone source directory makefile
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

TT_DIR = ..

THIS_DIR = tool

SUNOS_MAKEFILE_INSTALL = Makefile.shipped
SVR4_MAKEFILE_INSTALL = Makefile.shipped.svr4
MAKEFILE_INSTALL = $($(TARG_SYS)_MAKEFILE_INSTALL)

include Makefile.conf

# The default target, all, does not make anything (but the all:: target
# in Makefile.master ensures that everything is gotten from SCCS in the
# OWN build.)

all::

include $(TT_DIR)/Makefile.master

# All source goes over as-is, but Makefile.shipped goes over as Makefile.
# User should just be able to type "make" in the demo directory.

install::
	install -d $(TT_INSTALL_EXAMPLES)
	install -m 444 $(DEMO_SOURCES) $(TT_INSTALL_EXAMPLES)
	install -m 444 $(MAKEFILE_INSTALL) $(TT_INSTALL_EXAMPLES)/Makefile
