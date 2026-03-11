#ident	"@(#)Makefile 1.11	92/07/27 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# cmd/framework/Makefile
#
# include global definitions
include $(SRC)/Makefile.master

# May need to add this to Makefile.master, and override with /usr/5bin/echo
# on 4.x
ECHO=		/usr/bin/echo

PKGINFODIR=	$(SRC)/pkg/framework
PKGNAME=	`fgrep PKG ${PKGINFODIR}/pkginfo | awk -F= '{print $$2}' | awk -F\" '{print $$2}'`
PROTOTMPLT=	$(PKGINFODIR)/prototype
PROTOTYPE=	$(PKGINFODIR)/Prototype
SPOOLDEV=	$(ROOT)/package
TMPFILE=	$(PKGINFODIR)/tmpfile
USRPROTO=	`find ./usr -prune -print | pkgproto`
BINPROTO=	`find ./usr/bin -prune -print | pkgproto`
SBINPROTO=	`find ./usr/sbin -prune -print | pkgproto`
LIBPROTO=	`find ./usr/lib -prune -print | pkgproto`
INCPROTO=	`find ./usr/include -prune -print | pkgproto`
OPTIONS=

# List files that will reside in well-known directories that we do
# not own, AND directories that we do own.  For instance we own
# `snadm', so don't need to list everything under it.
# These act as filters for `find' after it travels thru $ROOT.
# You actually don't have to list filenames - just portions 
# of relocatable paths are unique relative to $ROOT.
OBJECTS=	admind  admsec  apm  tpm  include/admin  libadmsec \
		libadmagt libadmapm libadmcom

$(SPOOLDEV) :=	DIRMODE = 777

all:

install:	pkgmk

pkgmk:	pkgproto $(SPOOLDEV)
	@(cd $(PKGINFODIR) ;\
	  $(ECHO) "Creating spooled package in $(SPOOLDEV) from package src directory `pwd` for package \c" ;\
	  $(ECHO) ${PKGNAME} ;\
	  pkgmk -d $(SPOOLDEV) -b $(ROOT) -f $(PROTOTYPE) $(OPTIONS) ;\
	)

pkgproto:
	-@for i in ${OBJECTS} ;\
	do \
		$(ECHO) $$i >> $(TMPFILE) ;\
	done ;\
	(cd $(ROOT) ;\
	  $(CP) $(PROTOTMPLT) $(PROTOTYPE) ;\
	  $(ECHO) "" >> $(PROTOTYPE) ;\
	  $(ECHO) "# DO NOT ATTEMPT TO EDIT THIS FILE.  IT IS" >> $(PROTOTYPE) ;\
	  $(ECHO) "# AUTOMATICALLY GENERATED AND ALL CHANGES WILL BE LOST." >> $(PROTOTYPE) ;\
	  $(ECHO) "" >> $(PROTOTYPE) ;\
	  $(CHMOD) +w $(PROTOTYPE) ;\
	  $(ECHO) "Searching for package objects in `pwd` to create prototype file for package \c" ;\
	  $(ECHO) ${PKGNAME} ;\
	  find . -print -name `basename $(SPOOLDEV)` -prune | egrep -f $(TMPFILE) | pkgproto >> ${PROTOTYPE} ;\
	  $(ECHO) ${USRPROTO} >> ${PROTOTYPE} ;\
	  $(ECHO) ${BINPROTO} >> ${PROTOTYPE} ;\
	  $(ECHO) ${SBINPROTO} >> ${PROTOTYPE} ;\
	  $(ECHO) ${LIBPROTO} >> ${PROTOTYPE} ;\
	  $(ECHO) ${INCPROTO} >> ${PROTOTYPE} ;\
	)
	-@$(RM) $(TMPFILE)

$(SPOOLDEV):
	$(INS.dir)

clobber:	clean
	$(RM) -r $(SPOOLDEV)/$(PKGNAME)

clean:
	$(RM) $(PROTOTYPE)
