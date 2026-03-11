#
# The Tool Talk (Link Service 2.0) shell command wrappers
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

TT_DIR = ../..

THIS_DIR = bin/shell

include Makefile.conf


COMMANDS = ttmv ttrm ttcp ttrcp
ALIASES = ttrmdir
ALIAS.ttrmdir = ttrm

ttmv := SOURCE_FILES = ttmv.cc mover.cc
ttrm := SOURCE_FILES = ttrm.cc remover.cc
ttcp := SOURCE_FILES = ttcp.cc copier.cc
ttrcp := SOURCE_FILES = ttrcp.cc rcopier.cc
saber-sources clean space release objects := SOURCE_FILES = $(SHELL_SOURCE_FILES) $(SHELL_MAIN_SOURCE_FILES)


all:: $$(COMMANDS) $$(ALIASES)

$(COMMANDS): $$(OBJECT_FILES)
	$(LINKCLIENT.cc)

$(ALIASES): $$(ALIAS.$@)
	rm -fr $@
	ln $(ALIAS.$@) $@	

install::
	install -d $(TT_INSTALL_BIN)
	install ttmv $(TT_INSTALL_BIN)
	install ttrm $(TT_INSTALL_BIN)
	install ttrmdir $(TT_INSTALL_BIN)
	install ttcp $(TT_INSTALL_BIN)
#	install ttrcp $(TT_INSTALL_BIN)

release:: release-source

include $(TT_DIR)/Makefile.master

# force -ldl to come before -Bstatic
IMPLIED_LIBS += -ldl

clean::
	$(RM) $(COMMANDS) $(ALIASES) $(OBJECT_FILES)

space::
	$(RM) $(COMMANDS) $(ALIASES)
