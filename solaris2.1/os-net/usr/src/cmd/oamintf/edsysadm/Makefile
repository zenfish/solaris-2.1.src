#
#ident	"@(#)Makefile	1.9	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/edsysadm/Makefile
#

USBINPROG = delsysadm
EDPROG = getintdef getfld findmenu updt_pkgdesc getpkgdesc 
PROG = $(USBINPROG) $(EDPROG)

include ../../Makefile.cmd

DIR = edsysadm
OAMBASE = $(ROOT)/usr/sadm/sysadm
ROOTEDBIN = $(OAMBASE)/edbin
ROOTEDFILE = $(EDPROG:%=$(ROOTEDBIN)/%)

LOCALLIBS = ../libintf/libintf.a

# shell scripts - built and installed.
USBINSHFILES = edsysadm
EDSHFILES = mkpkg mkmf mkpf mkchgs test_menu valfiles edhelp
SHFILES = $(USBINSHFILES) $(EDSHFILES)
ROOTSHFILES = $(EDSHFILES:%=$(ROOTEDBIN)/%)

# text files installed - no building needed.
FILES = Help Form.chgmenu Form.chgtask Form.collision \
	Form.getpkg Form.menu Form.save Form.savepkg Form.select \
	Form.task Form.test Form.overwrite Form.redo Menu.choices \
	Menu.menu Menu.pkg Menu.task Menu.testmenu Text.dups \
	Text.ok Text.success Text.mkchgerr Text.tmerr Text.gpderr \
	Text.pkgerr
ROOTADMAPPL = $(OAMBASE)/edmenu
ROOTADMFILE = $(FILES:%=$(ROOTADMAPPL)/%)

# exceptions - these get installed in /usr/sbin....
ROOTUSRSBINFILE = $(USBINPROG:%=$(ROOTUSRSBIN)/%) \
	$(USBINSHFILES:%=$(ROOTUSRSBIN)/%)
	
# generic settings
CLOBBERFILES = $(PROG) $(SHFILES)
TXTS = $(DIR).mk Prototype
DIRMODE =	0755

# conditional assignments
$(ROOTEDFILE) $(ROOTSHFILES) \
$(ROOTUSRSBINFILE) :=	FILEMODE =	0755
$(ROOTADMFILE) :=	FILEMODE =	0644
delsysadm getintdef \
findmenu :=		LDLIBS += $(LOCALLIBS) -ladm
delsysadm getintdef \
findmenu :=		CPPFLAGS = -I../intf_include $(CPPFLAGS.master)

# installed directories.
DIRS = $(ROOTADMAPPL) $(ROOTEDBIN) $(ROOTUSRSBIN)

# install rule
$(ROOTADMAPPL)/% $(ROOTEDBIN)/%: %
	$(INS.file)

# build rule
%: %.c $(LOCALLIBS)
	$(LINK.c) -o $@ $< $(LDLIBS)
	$(POST_PROCESS)

.KEEP_STATE:

all: $(FILES) $(PROG) $(SHFILES) $(TXTS)

# check if local libraries are up to date.
$(LOCALLIBS):
	@cd $(@D); pwd; $(MAKE) all

install: all $(DIRS) $(ROOTADMFILE) $(ROOTEDFILE) $(ROOTSHFILES) \
	$(ROOTUSRSBINFILE)

$(DIRS):
	$(INS.dir)

clean:

lint:

include ../../Makefile.targ
