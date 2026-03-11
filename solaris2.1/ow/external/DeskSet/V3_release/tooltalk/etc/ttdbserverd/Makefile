#
# The Tool Talk (Link Service 2.0) backbone source makefile
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

TT_DIR = ../..

THIS_DIR = etc/ttdbserverd

include Makefile.conf

SOURCE_FILES = $(DM_SERVER_SOURCE_FILES)

all:: rpc.ttdbserverd

rpc.ttdbserverd: $$(OBJECT_FILES)
	$(LINK_DBSERVER)

install::
	install -d $(TT_INSTALL_ETC)
	install rpc.ttdbserverd $(TT_INSTALL_ETC)

release:: release-source

include $(TT_DIR)/Makefile.master

SVR4_LINK_DBSERVER = $(CCC) $(CCFLAGS) -o $@ $(LINKFLAGS) $(OBJECT_FILES) \
	$(NETISAM_LIB) -Bstatic  $(TT_LIB) -Bdynamic $(NETLIBS) \
	$(IMPLIED_LIBS) -Bstatic
SUNOS_LINK_DBSERVER = sh $(TT_DIR)/tt_ld.sh $(CCLIBDIR) $@ $(LINKFLAGS) -- \
	$(OBJECT_FILES)  $(NETISAM_LIB) -Bstatic $(TT_LIB) -Bdynamic $(NETLIBS)
LINK_DBSERVER = $($(TARG_SYS)_LINK_DBSERVER)

IMPLIED_LIBS += -ldl

clean::
	$(RM) rpc.ttdbserverd

space::
	$(RM) rpc.ttdbserverd
