#
# The Tool Talk (Link Service 2.0) data base inspect and repair tools
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

TT_DIR = ../..

THIS_DIR = etc/dbck

include Makefile.conf

COMMANDS = ttdbck
ttdbck := SOURCE_FILES = \
	$(TTDBCK_SOURCE_FILES) $(DBCK_COMMON_SOURCE_FILES) $(NETISAM_LIB)
install release saber-sources clean space objects := SOURCE_FILES = \
	$(TTDBCK_SOURCE_FILES) \
	$(DBCK_COMMON_SOURCE_FILES)

$(DBCK_UTIL_FILES:.cc=.o) := MODE= -O

#
# The SVr4 version of C++ chokes the preprocessor #line hints sometimes,
# so leave out the hints for select files. (See bug 1053057.)
#
#ttdbck.o spec_repair.o spec.o prop.o := CPPFLAGS += $($(SVR4)_ACPP_BUG_FLAGS)


all:: $(COMMANDS)

$(COMMANDS): $$(OBJECT_FILES)
	$(LINKSERVER.cc) 

install::
	install -d $(TT_INSTALL_BIN)
	install ttdbck $(TT_INSTALL_BIN)

release:: release-source

include $(TT_DIR)/Makefile.master

TT_AUX_LIBS += $(CE_LIB)

IMPLIED_LIBS += -ldl

clean::
	$(RM) $(COMMANDS) $(OBJECT_FILES)

space::
	$(RM) $(COMMANDS)
