#
#ident	"@(#)Makefile 1.20 92/02/10 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# Makefile for system source
#
# include global definitions
include Makefile.master
#
# the Targetdirs file is the AT&T target.dirs file in a makefile format.
# it defines TARGETDIRS and ROOTDIRS.
include Targetdirs

# IMPORTANT!  Make sure the "pkg" directory is last in the SUBDIRS list.
SUBDIRS=	lib cmd classes pkg

all:=		TARGET= all
install:=	TARGET= install
clean:=		TARGET= clean
clobber:=	TARGET= clobber

.KEEP_STATE:

all install:	headers $(SUBDIRS)

clean clobber: $(SUBDIRS)

crankturn: headers
	@cd lib; pwd; $(MAKE) install
	@cd cmd; pwd; $(MAKE) all

headers: $(ROOTDIRS) proto-setup
	 @cd lib; pwd; $(MAKE) install_h

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

$(ROOTDIRS):
	$(INS.dir)

# Used when ROOT is not /, to set up links to the
# system header files.
# PROTO should point to where the SVr4 header files
# are.  For native builds, this is /usr/include,
# so normally you'd just not set PROTO.
proto-setup:
	if [ "${ROOT}" != "/" ] ; \
	then \
		cd ${ROOT}/usr/include ;\
		for i in ${PROTO}/usr/include/* ;\
		do \
			if [ `basename $${i}` != "admin" ] ;\
			then \
				test -h `basename $${i}` || $(SYMLINK) $$i `basename $${i}` ;\
			fi ;\
		done ;\
		cd ${SRC} ;\
	fi

FRC:
