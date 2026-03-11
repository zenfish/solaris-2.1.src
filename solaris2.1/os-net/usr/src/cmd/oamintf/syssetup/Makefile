#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/syssetup/Makefile
#

include ../../Makefile.cmd
GREP = grep -v
DIR = syssetup
OAMBASE = $(ROOT)/usr/sadm/sysadm
ROOTMENU = $(OAMBASE)/menu
ROOTBIN = $(OAMBASE)/bin

# text files installed - no building needed.
# syssetup files - . level
SYSSETFILES = Help syssetup.menu
ROOTSYSSETDIR = $(ROOTMENU)/syssetup
ROOTSYSSETFILE = $(SYSSETFILES:%=$(ROOTSYSSETDIR)/%)

# syssetup/datetime files
DATECHGNAME = datetime.Help
DATETIMEFILES = datetime.menu Form.dateset Menu.timezones \
	Text.dateok Text.datenok Text.datedisp
ROOTDATEDIR = $(ROOTSYSSETDIR)/datetime
ROOTDATEFILE = $(DATETIMEFILES:%=$(ROOTDATEDIR)/%) \
	$(DATECHGNAME:datetime.%=$(ROOTDATEDIR)/%)

# syssetup/nodename files
NODECHGNAME = nodename.Help
NODEFILES = nodename.menu Form.nodeset Text.nodenotok Text.nodeokay \
	Text.nodedisp
ROOTNODEDIR = $(ROOTSYSSETDIR)/nodename
ROOTNODEFILE = $(NODEFILES:%=$(ROOTNODEDIR)/%) \
	$(NODECHGNAME:nodename.%=$(ROOTNODEDIR)/%)

# syssetup/password files
PASSWDCHGNAME = password.Help
PASSWDFILES = Form.chgpasswd Form.syspasswd Menu.syspasswd \
	Text.nologins Text.apswdok Text.apswdnok
ROOTPASSDIR = $(ROOTSYSSETDIR)/password
ROOTPASSFILE = $(PASSWDFILES:%=$(ROOTPASSDIR)/%) \
	$(PASSWDCHGNAME:password.%=$(ROOTPASSDIR)/%)

# syssetup/setup files
SETCHGNAME = setup.Help
SETFILES = Form.datetime Menu.timezones Text.dterr Text.dtok \
	Form.nodename Text.nderr Text.ndok Text.setup Form.setup3 \
	Form.setup4 Text.setup2 Form.addusr Form.addpswd \
	Menu.syspasswd Menu.pgrp Menu.sgrp Form.setchgps \
	Form.setadmps Text.setlogerr Text.psok Text.pserr \
	Text.ausrnok Text.setpsok Text.setpserr
ROOTSETDIR = $(ROOTSYSSETDIR)/setup
ROOTSETFILE = $(SETFILES:%=$(ROOTSETDIR)/%) \
	$(SETCHGNAME:setup.%=$(ROOTSETDIR)/%)

# text files - remove ident strings.
MENUFILE =  id.nextstep
ROOTMENUFILE = $(MENUFILE:id.%=$(ROOTMENU)/%)

# Text files that are renamed for installation.
CHGNAME = $(DATECHGNAME) $(NODECHGNAME) $(PASSWDCHGNAME) $(SETCHGNAME)
RENAMEFILES = $(CHGNAME:%.Help=%/Help)

# all local text file macros combined.
ALLTEXTFILES = $(MENUFILE:id.%=%) $(SYSSETFILES) $(RENAMEFILES) \
	       $(DATETIMEFILES) $(NODEFILES) $(PASSWDFILES) \
	       $(SETFILES) $(CHGNAME)

# all local installed text file macros combined.
ROOTTEXTFILES = $(ROOTMENUFILE) $(ROOTSYSSETFILE) \
		$(ROOTDATEFILE) $(ROOTNODEFILE) \
		$(ROOTPASSFILE) $(ROOTSETFILE)

# shell scripts - built and installed.
SHFILES = dateset gettz syspwck syspwend datechk
ROOTSHFILES = $(SHFILES:%=$(ROOTBIN)/%)
CLOBBERFILES += $(SHFILES) $(MENUFILE:id.%=%) $(RENAMEFILES)

TXTS = $(DIR).mk Prototype

# install directories.
DIRS = $(ROOTMENU) $(ROOTSYSSETDIR) $(ROOTDATEDIR) $(ROOTNODEDIR) \
	$(ROOTPASSDIR) $(ROOTSETDIR) $(ROOTBIN)

$(ROOTTEXTFILES) := FILEMODE =	0644
$(ROOTSHFILES) := FILEMODE =	0755 
DIRMODE =	0755

.KEEP_STATE:

# implicit rules for removing ident strings from id.* files
%: id.%
	$(GREP) "^#ident" $< > $@

# implicit rules for file renaming
datetime/%: datetime datetime.%
	$(RM) $@ && $(CP) $< $@
nodename/%: nodename nodename.%
	$(RM) $@ && $(CP) $< $@
password/%: password password.%
	$(RM) $@ && $(CP) $< $@
setup/%: setup setup.%
	$(RM) $@ && $(CP) $< $@

all: $(ALLTEXTFILES) $(SHFILES) $(TXTS)

install: all $(DIRS) $(ROOTTEXTFILES) $(ROOTSHFILES)

# make directories to install rename.
datetime nodename setup password:
	@test -d $@ || mkdir $@
$(DIRS):
	$(INS.dir)

$(ROOTMENU)/% $(ROOTSYSSETDIR)/% $(ROOTDATEDIR)/% $(ROOTNODEDIR)/% \
$(ROOTPASSDIR)/% $(ROOTSETDIR)/% $(ROOTBIN)/%: %
	$(INS.file)

clean:

lint:

include ../../Makefile.targ
