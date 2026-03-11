#
# The Tool Talk (Link Service 2.0) top level Makefile
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

TT_DIR = .

THIS_DIR = .

include Makefile.conf

# Make the sub directories.

all::

# the .INIT target makes sure the api header files are sccs gotten on the
# OWv3 side before any compilations happen.

.INIT::
	cd lib/api/c;make .INIT

install::

release:: MAKE_RELEASE release-source
	$(RM) $(RELEASE_ROOT)/$(THIS_DIR)/SCCS/s.Makefile.master
	/usr/sccs/admin -iMakefile.master.release $(RELEASE_ROOT)/$(THIS_DIR)/SCCS/s.Makefile.master

MAKE_RELEASE:
	@-mkdir $(RELEASE_ROOT)

include Makefile.master
