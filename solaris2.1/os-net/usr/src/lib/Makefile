#
#ident	"@(#)Makefile	1.39	92/09/21 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# lib/Makefile
#
# include global definitions
include ../Makefile.master

# Note that:
#	libdl must preceed the other libraries (or at least libc and libnsl)
#	libw must preceed libintl (for ws*() functions)
#	libintl must preceed libc (for messaging)
#	libc must preceed libcurses (for utilities)
#	libadm must preceed libelf (for nlist)
#	libresolv must preceed libsocket (dependencies)
#	libnsl must preceed librac
#
#	Note that libcurses installs commands along with its library.
#	This is a minor bug which probably should be fixed.
#
#	Also note that cmd/mail has a library (libmail.a) which must be
#	installed (for the use of mailx). However, one can't simply do
#	an install, because mail is a setgid program which causes problems
#	with the Nse. Hence, the special case...
#
SUBDIRS= \
libdl        libdl_stubs  libelf \
libw         libintl      libc         libTL \
libaio       libadm       libbsdmalloc libc2        libcmd \
libcrypt     libcurses    libeti       libgen       libgenIO \
libkstat     libkvm       libmalloc    libmapmalloc libnls       libns \
libnsl       libpkg       libplot      libsocket    libresolv \
librpcsvc    libsys       libnisdb     libmp   \
libkrb       nametoaddr   nsswitch     librac

BWOSDIRS= libg libm libmsg libwindows

all bwos:=	TARGET= all
install:=	TARGET= install
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint

.KEEP_STATE:

all clean clobber: $(SUBDIRS)

# Special case for ../cmd/mail to install libmail.a. It is important that
# mail not be installed in a nse /proto area because it is a set gid program.
# Perhaps the best solution is that libmail be factored out of mail?
#
install: $(SUBDIRS)
	@cd ../cmd/mail; pwd; $(MAKE) install_lib

bwos: $(BWOSDIRS) $(SUBDIRS)

install_h:
	@cd libcurses; pwd; $(MAKE) $@
	@cd libeti; pwd; $(MAKE) $@
	@cd libgen; pwd; $(MAKE) $@
	@cd libintl; pwd; $(MAKE) $@
	@cd libkstat; pwd; $(MAKE) $@
	@cd libkvm; pwd; $(MAKE) $@
	@cd libw; pwd; $(MAKE) $@
	@cd librpcsvc; pwd; $(MAKE) $@
	@cd libkrb; pwd; $(MAKE) $@
	@cd libaio; pwd; $(MAKE) $@

$(BWOSDIRS) $(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
