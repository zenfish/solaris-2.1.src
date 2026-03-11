#
# ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/bnu.admin/Makefile
#

#
#       This makefile makes appropriate directories
#       and copies the simple admin shells into
#       the uucpmgmt directory
#
DIR = bnu.admin
OAMBASE =	$(ROOT)/usr/sadm/sysadm

# installation directories.
OAMBIN =	$(OAMBASE)/bin
PKGMI =		$(ROOT)/var/sadm/pkg/bnu/save/intf_install
BASIC_NET = 	$(OAMBASE)/add-ons/bnu/netservices/basic_networking
DEVICE =	$(BASIC_NET)/devices
DEVADD =	$(DEVICE)/add
DEVLIST =	$(DEVICE)/list
DEVRM =		$(DEVICE)/remove
POLLING =	$(BASIC_NET)/polling
POLLADD =	$(POLLING)/add
POLLIST =	$(POLLING)/list
POLLRM =	$(POLLING)/remove
SYS =		$(BASIC_NET)/systems
SYSADD =	$(SYS)/add
SYSLIST =	$(SYS)/list
SYSRM =		$(SYS)/remove
SET =		$(BASIC_NET)/setup
SETADD =	$(SET)/add

# OAMBIN files
OAMBINFILES = delentry validhour validls validname validnetaddr \
	validphone validport validsys
OAMBINROOT = $(OAMBINFILES:%=$(OAMBIN)/%)

# PKGMI files
PKGMIFILES = netserv.mi bnu.mi devices.mi polling.mi systems.mi \
	setup.mi
PKGMIROOT = $(PKGMIFILES:%=$(PKGMI)/%)

# BASIC_NET files - rename to Help.
BASNETCHG = Helpbnu
BASNETROOT = $(BASNETCHG:%bnu=$(BASIC_NET)/%)

# DEVICE files - rename to Help.
DEVICECHG = Helpdev
DEVICEROOT = $(DEVICECHG:%dev=$(DEVICE)/%)

# DEVADD files - note that $(DEVICEFILES)(Help) is used here.
DEVADDCHG = Helpdev_a
DEVADDFILES = Menu.devtype Form.acudev Form.acudev1 \
	Form.acudev2 Form.acudev3 Form.acudev4 Form.acudev5 \
	Form.adddev Form.dirdev Form.othdev Form.streams \
	Form.tlisdev Form.cf_adev Menu.ports Text.aok Text.anok
DEVADDROOT = $(DEVADDFILES:%=$(DEVADD)/%) \
	$(DEVADDCHG:%dev_a=$(DEVADD)/%)

# DEVLIST files - note that Menu.ports from DEVADDFILES is installed
# here as well.
DEVLISTCHG = Helpdev_l
DEVLISTFILES = Menu.lsdev Menu.lsdev_1 Menu.lsdev_2 Menu.lsdev_all \
	Menu.ports Form.listdev
DEVLISTROOT = $(DEVLISTFILES:%=$(DEVLIST)/%) \
		$(DEVLISTCHG:%dev_l=$(DEVLIST)/%)

# DEVRM files.
DEVRMCHG = Helpdev_r
DEVRMFILES = Menu.rmdev Menu.rmdev_1 Menu.rmdev_2 Menu.rmdev_all \
	Form.rmdev Form.cf_rdev Text.rmnok Text.rmok
DEVRMROOT = $(DEVRMFILES:%=$(DEVRM)/%) $(DEVRMCHG:%dev_r=$(DEVRM)/%)

# POLLING files - rename to Help.
POLLINGCHG = Helpol
POLLINGROOT = $(POLLINGCHG:%ol=$(POLLING)/%)

# POLLADD files
POLLADDCHG = Helpol_a
POLLADDFILES = Form.addpoll Menu.sysname Form.cf_apoll Text.aok \
		Text.anok
POLLADDROOT = $(POLLADDFILES:%=$(POLLADD)/%) \
		$(POLLADDCHG:%ol_a=$(POLLADD)/%)

# POLLIST files
POLLISTCHG = Helpol_l
POLLISTFILES = Form.listpoll Menu.lspoll Menu.lspoll_a
POLLISTROOT = $(POLLISTFILES:%=$(POLLIST)/%) \
		$(POLLISTCHG:%ol_l=$(POLLIST)/%)

# POLLRM files - note that Text.rmnok and Text.rmok from DEVRMFILES
# is installed here as well.
POLLRMCHG = Helpol_r
POLLRMFILES = Menu.rmpoll Menu.rmpoll_a Form.cf_rpoll Text.rmnok \
	Text.rmok Form.rmpoll
POLLRMROOT = $(POLLRMFILES:%=$(POLLRM)/%) \
		$(POLLRMCHG:%ol_r=$(POLLRM)/%)

# SYS files.
SYSCHG = Helsys
SYSROOT = $(SYSCHG:%sys=$(SYS)/%p)

# SYSADD files
SYSADDCHG = Helsys_a
SYSADDFILES = Form.acusys Form.addsys Menu.devname Form.dirsys \
	Form.othsys Form.tlissys Form.cf_asys Text.aok Text.anok
SYSADDROOT = $(SYSADDFILES:%=$(SYSADD)/%) \
		$(SYSADDCHG:%sys_a=$(SYSADD)/%p)

# SYSLIST files
SYSLISTCHG = Helsys_l
SYSLISTFILES = Menu.lssys Menu.lssys_all Form.listsys
SYSLISTROOT = $(SYSLISTFILES:%=$(SYSLIST)/%) \
		$(SYSLISTCHG:%sys_l=$(SYSLIST)/%p)

# SYSRM files - shares files from DEVRMFILES - Text.rm{n,}ok
SYSRMCHG = Helsys_r
SYSRMFILES = Menu.rmsys Menu.rmsys_all Form.cf_rsys Form.rmsys \
	Text.rmnok Text.rmok
SYSRMROOT = $(SYSRMFILES:%=$(SYSRM)/%) $(SYSRMCHG:%sys_r=$(SYSRM)/%p)

# SET files
SETCHG = Helpset
SETROOT = $(SETCHG:%set=$(SET)/%)

# SETADD files
SETADDCHG= Helpset_a
SETADDFILES = Menu.setup
SETADDROOT = $(SETADDFILES:%=$(SETADD)/%) \
		$(SETADDCHG:%set_a=$(SETADD)/%)

# files that change name:
CHGNAME = $(BASNETCHG) $(DEVICECHG) $(DEVADDCHG) $(DEVLISTCHG) $(DEVRMCHG) \
	$(POLLINGCHG) $(POLLADDCHG) $(POLLISTCHG) $(POLLRMCHG) \
	$(SYSCHG) $(SYSADDCHG) $(SYSLISTCHG) $(SYSRMCHG) $(SETCHG) \
	$(SETADDCHG) 
# all files:
APPLFILES = $(OAMBINFILES) $(PKGMIFILES) $(DEVADDFILES) \
	$(DEVLISTFILES) $(DEVRMFILES) $(POLLADDFILES) \
	$(POLLISTFILES) $(POLLRMFILES) $(SYSADDFILES) \
	$(SYSLISTFILES) $(SYSRMFILES) $(SETADDFILES) \
	$(CHGNAME) 

# all installed files:
ROOTDIRFILES = $(OAMBINROOT) $(PKGMIROOT) $(BASNETROOT) \
	$(DEVICEROOT) $(DEVADDROOT) $(DEVLISTROOT) $(DEVRMROOT) \
	$(POLLINGROOT) $(POLLADDROOT) $(POLLISTROOT) $(POLLRMROOT) \
	$(SYSROOT) $(SYSADDROOT) $(SYSLISTROOT) $(SYSRMROOT) \
	$(SETROOT) $(SETADDROOT)

# all installation directories
DIRS = $(OAMBIN) $(PKGMI) $(BASIC_NET) $(DEVICE) $(DEVADD) \
	$(DEVLIST) $(DEVRM) $(POLLING) $(POLLADD) $(POLLIST) \
	$(POLLRM) $(SYSADD) $(SYSLIST) $(SYSRM) $(SET) $(SETADD)

include ../Makefile.cmd

TXTS = $(DIR).mk

OWNER = root
GROUP = sys

FILEMODE =	0755
DIRMODE =	0755
CLOBBERFILES += $(RENAMEFILES)

# conditional assignments:
$(PKGMIROOT) $(BASNETROOT):= FILEMODE= 0644

# explicit install rules for Help files, renamed as installed.
# WARNING: only can be one dependency (else $? will not work)
# first, a macro for install and rename
#
INS.rename =	$(RM) $@; $(INS.file); $(MV) $(@D)/$< $@

$(BASIC_NET)/%: %bnu
	$(INS.rename)
$(DEVICE)/%: %dev
	$(INS.rename)
$(DEVADD)/%: %dev_a
	$(INS.rename)
$(DEVLIST)/%: %dev_l
	$(INS.rename)
$(DEVRM)/%: %dev_r
	$(INS.rename)
$(POLLING)/%: %ol
	$(INS.rename)
$(POLLADD)/%: %ol_a
	$(INS.rename)
$(POLLIST)/%: %ol_l
	$(INS.rename)
$(POLLRM)/%: %ol_r
	$(INS.rename)
$(SYS)/%p: %sys
	$(INS.rename)
$(SYSADD)/%p: %sys_a
	$(INS.rename)
$(SYSLIST)/%p: %sys_l
	$(INS.rename)
$(SYSRM)/%p: %sys_r
	$(INS.rename)
$(SET)/%: %set
	$(INS.rename)
$(SETADD)/%: %set_a
	$(INS.rename)

# regular install rules
#
$(OAMBIN)/% $(PKGMI)/% $(BASIC_NET)/% $(DEVICE)/% $(DEVADD)/% \
$(DEVLIST)/% $(DEVRM)/% $(POLLING)/% $(POLLADD)/% $(POLLIST)/% \
$(POLLRM)/% $(SYSADD)/% $(SYSLIST)/% $(SYSRM)/% $(SET)/% \
$(SETADD)/%: %
	$(INS.file)

.KEEP_STATE:

all: $(APPLFILES) $(TXTS)

install: all $(DIRS) $(ROOTDIRFILES)

$(DIRS):
	$(INS.dir)

clean:

lint:

include ../Makefile.targ
