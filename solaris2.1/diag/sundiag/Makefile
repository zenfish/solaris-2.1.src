#
#       @(#)Makefile 1.0 92/09/15 SMI;
#
.DEFAULT:
	sccs get -G$@ $@

OS=SVR4

DBX=-O

WIN=OL

REV=NEW

DESTDIR=
##### DESTDIR needs to be specified as an absolute directory #####
PKG_BUILD_DIR= pkg

PKGMK=/usr/bin/pkgmk
##### PKGMK command currently lives here #####

LIB=lib
SUNDIAGDIR= sundiag
##### to be appended after $(DESTDIR) #####

# Programs that live in subdirectories, and have makefiles of their own.
SUBDIR= lib sundiag

# Directories that must exist before make install
DIRS= $(DESTDIR)/$(SUNDIAGDIR) $(DESTDIR)/$(LIB)

.KEEP_STATE:

##### beginning of dependency lines #####

all: FRC
	@ for i in $(SUBDIR); do \
	(cd $$i; make $(MFLAGS) all OS=$(OS) REV=$(REV) DBX=$(DBX) WIN=$(WIN)); \
	done;

install: FRC
	for i in $(SUBDIR); do \
	(cd $$i; make $(MFLAGS) install OS=$(OS) REV=$(REV) DBX=$(DBX) WIN=$(WIN)); \
	done;

package: install FRC
	@ rm -rf $(PKG_BUILD_DIR)/SUNWdiag/bin; \
	rm -f $(PKG_BUILD_DIR)/SUNWdiag/include/sdrtns.h; \
	rm -f $(PKG_BUILD_DIR)/SUNWdiag/lib/libtest.a; \
	cp -r $(SUNDIAGDIR)/bin $(PKG_BUILD_DIR)/SUNWdiag/bin; \
	cp $(SUNDIAGDIR)/include/sdrtns.h $(PKG_BUILD_DIR)/SUNWdiag/include; \
	cp $(SUNDIAGDIR)/lib/libtest.a $(PKG_BUILD_DIR)/SUNWdiag/lib; \
	if [ $(DESTDIR) ]; then \
	echo "Running pkgmk...";\
	($(PKGMK) -b $(PKG_BUILD_DIR) -f $(PKG_BUILD_DIR)/prototype \
	 -o -r `pwd` -d $(DESTDIR) ); \
	else \
	echo "Running pkgmk...";\
	($(PKGMK) -b $(PKG_BUILD_DIR) -f $(PKG_BUILD_DIR)/prototype \
	-o -r `pwd` ); \
	fi;

clean: FRC
	@ for i in $(SUBDIR); do \
	(cd $$i; make $(MFLAGS) clean OS=$(OS) REV=$(REV) DBX=$(DBX) WIN=$(WIN)); \
	done;

lint: FRC
	@ for i in $(SUBDIR); do \
	(cd $$i; make $(MFLAGS) lint OS=$(OS) REV=$(REV) DBX=$(DBX) WIN=$(WIN)); \
	done;

info: FRC
	@ for i in $(SUBDIR); do \
	(cd $$i; make $(MFLAGS) info OS=$(OS) REV=$(REV) DBX=$(DBX) WIN=$(WIN)); \
	done;

FRC:
