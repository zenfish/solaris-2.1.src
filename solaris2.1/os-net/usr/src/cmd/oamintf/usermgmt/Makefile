#
#ident	"@(#)Makefile	1.3	90/05/08 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/usermgmt/Makefile
#

PROG = lsgrp getmaxuid getdfl

include ../../Makefile.cmd

GREP = grep -v

DIR = usermgmt
OAMBASE = $(ROOT)/usr/sadm/sysadm
ROOTMENU = $(OAMBASE)/menu
ROOTBIN = $(OAMBASE)/bin

# text files installed - no building needed.
# usermgmt files - . level
USERFILES = Help user.menu 
ROOTUSRMGDIR = $(ROOTMENU)/usermgmt
ROOTUSRFILE = $(USERFILES:%=$(ROOTUSRMGDIR)/%)

# usermgmt/add files
ADDCHGNAME = add.Help
ADDFILES = Form.add Form.addgrp Form.addpswd Form.addusr  \
	Text.agrpnok Text.agrpok Text.apswdnok Text.apswdok \
	Text.ausrnok Menu.mlogins Menu.pgrp Menu.sgrp Text.badprim \
	Text.badsup
ROOTADDDIR = $(ROOTUSRMGDIR)/add
ROOTADDFILE = $(ADDFILES:%=$(ROOTADDDIR)/%) \
	      $(ADDCHGNAME:add.%=$(ROOTADDDIR)/%)

# usermgmt/defaults files
DEFCHGNAME = defaults.Help
DEFFILES = Form.defaults Menu.pgrp Text.dfltok Text.dfltnok
ROOTDEFDIR = $(ROOTUSRMGDIR)/defaults
ROOTDEFFILE = $(DEFFILES:%=$(ROOTDEFDIR)/%) \
	      $(DEFCHGNAME:defaults.%=$(ROOTDEFDIR)/%)

# usermgmt/list files
LSTCHGNAME = list.Help
LSTFILES = Form.list Text.lsgrp Text.lsusr
ROOTLSTDIR = $(ROOTUSRMGDIR)/list
ROOTLSTFILE = $(LSTFILES:%=$(ROOTLSTDIR)/%) \
	      $(LSTCHGNAME:list.%=$(ROOTLSTDIR)/%)

# usermgmt/modify files
MODCHGNAME = modify.Help
MODFILES = Form.modgrp1 Form.modgrp2 Form.modify Form.modusr1 \
	Form.modusr2 Text.mgrpnok Text.mgrpok Text.musrnok \
	Text.musrok Menu.mlogins Menu.logins Menu.pgrp Menu.sgrp
ROOTMODDIR = $(ROOTUSRMGDIR)/modify
ROOTMODFILE = $(MODFILES:%=$(ROOTMODDIR)/%) \
	      $(MODCHGNAME:modify.%=$(ROOTMODDIR)/%)

# usermgmt/password files
PASSCHGNAME = password.Help
PASSFILES = Form.password Menu.passwd Text.pswdok Text.pswdnok
ROOTPASSDIR = $(ROOTUSRMGDIR)/password
ROOTPASSFILE = $(PASSFILES:%=$(ROOTPASSDIR)/%) \
	       $(PASSCHGNAME:password.%=$(ROOTPASSDIR)/%)

# usermgmt/remove files
RMCHGNAME = remove.Help
RMFILES = Form.remove Form.rmgrp Form.rmusr1 Form.rmusr2 \
	Text.rmgrp Text.rgrpnok Text.rgrpok Text.rusrnok \
	Text.rusrok Menu.logins Menu.pgrp
ROOTRMDIR = $(ROOTUSRMGDIR)/remove
ROOTRMFILE = $(RMFILES:%=$(ROOTRMDIR)/%) \
	     $(RMCHGNAME:remove.%=$(ROOTRMDIR)/%)

# Text files that are renamed for installation.
CHGNAME = $(ADDCHGNAME) $(DEFCHGNAME) $(LSTCHGNAME) $(MODCHGNAME) \
	$(MODCHGNAME) $(PASSCHGNAME) $(RMCHGNAME)
RENAMEFILES = $(CHGNAME:%.Help=%/Help)

# all text files that are installed (w/renamed versions)
ALLTEXTFILES = $(USERFILES) $(ADDFILES) $(DEFFILES) $(LSTFILES) \
	$(MODFILES) $(PASSFILES) $(RMFILES) $(RENAMEFILES) \
	$(CHGNAME)

# all text files installed.
ROOTTEXTFILES = $(ROOTUSRFILE) $(ROOTADDFILE) $(ROOTDEFFILE) \
	$(ROOTLSTFILE) $(ROOTMODFILE) $(ROOTPASSFILE) \
	$(ROOTRMFILE)

# shell scripts - built and installed.
SHFILES = grpchk redeflt pswdchk pswddef addgrp chk_logins \
	chk_sgrp getval giddflt uiddflt uniq_gid uniq_uid \
	uniq_gnam uniq_lnam chk_pgrp modgrp
ROOTSHFILES = $(SHFILES:%=$(ROOTBIN)/%)

SRCS = $(PROG:%=%.c)
ROOTPROG = $(PROG:%=$(ROOTBIN)/%)
CLOBBERFILES = $(SHFILES) $(RENAMEFILES)

TXTS = $(DIR).mk Prototype id.contmsg id.reptmsg

# install directories.
DIRS =  $(ROOTMENU) $(ROOTUSRMGDIR) $(ROOTADDDIR) $(ROOTDEFDIR) \
	$(ROOTLSTDIR) $(ROOTMODDIR) $(ROOTPASSDIR) $(ROOTRMDIR) \
	$(ROOTBIN)
DIRMODE =	0755

# conditional assignments
getdfl := LDLIBS += -lcmd
$(ROOTTEXTFILES) := FILEMODE =	0644
$(ROOTPROG) $(ROOTSHFILES) := FILEMODE =	0755 

# implicit rules for file renaming
add/%: add add.%
	$(RM) $@ && $(CP) $< $@
defaults/%: defaults defaults.%
	$(RM) $@ && $(CP) $< $@
list/%: list list.%
	$(RM) $@ && $(CP) $< $@
modify/%: modify modify.%
	$(RM) $@ && $(CP) $< $@
password/%: password password.%
	$(RM) $@ && $(CP) $< $@
remove/%: remove remove.%
	$(RM) $@ && $(CP) $< $@

# install rules
$(ROOTMENU)/% $(ROOTUSRMGDIR)/% $(ROOTADDDIR)/% $(ROOTDEFDIR)/% \
$(ROOTLSTDIR)/% $(ROOTMODDIR)/% $(ROOTPASSDIR)/% $(ROOTRMDIR)/% \
$(ROOTBIN)/%: %
	$(INS.file)

.KEEP_STATE:

all: $(ALLTEXTFILES) $(SHFILES) $(PROG) $(TXTS)

install: all $(DIRS) $(ROOTTEXTFILES) $(ROOTSHFILES) $(ROOTPROG)

# make directories to install rename.
add defaults list modify password remove:
	@test -d $@ || mkdir $@

$(DIRS):
	$(INS.dir)

clean:

lint:

include ../../Makefile.targ
