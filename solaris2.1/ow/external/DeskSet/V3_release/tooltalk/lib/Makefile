#
# The Tool Talk (Link Service 2.0) backbone source directory makefile
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

TT_DIR = ..

THIS_DIR = lib

include Makefile.conf


LIB_OBJECT_FILES = $(LIB_CC_OBJECT_FILES) $(LIB_C_OBJECT_FILES) \
		   $(LIB_YACC_OBJECT_FILES) $(LIB_LEX_OBJECT_FILES)

SLLIB_OBJECT_FILES = $(SLLIB_CC_OBJECT_FILES) $(SLLIB_C_OBJECT_FILES) \
		   $(SLLIB_YACC_OBJECT_FILES) $(SLLIB_LEX_OBJECT_FILES)

NSTT_LIB_NAME = libtt.a
SERVER_LIB_NAME = libtts.a

#No minor version numbers in SVR4 

SVR4_SLTT_LIB_NAME = libtt.so.1
SUNOS_SLTT_LIB_NAME = libtt.so.1.1
JLE_SLTT_LIB_NAME = libtt.so.1.1
SLTT_LIB_NAME = $($(TARG_SYS)_SLTT_LIB_NAME)
SLTT_LIB_CORE_NAME = libtt.so

SVR4_SLTT_STUB_NAME = libttstub.so.1
JLE_SLTT_STUB_NAME = libttstub.so.1.1
SUNOS_SLTT_STUB_NAME = libttstub.so.1.1
SLTT_STUB_NAME = $($(TARG_SYS)_SLTT_STUB_NAME)
SLTT_STUB_CORE_NAME = libttstub.so

STUB_OBJECT_FILES = $(TT_DIR)/lib/api/c/tt_c_stub.o \
		    $(TT_DIR)/lib/api/c/tt_status_stub.o \
		    $(TT_DIR)/lib/patch.o

# The ld flags for building a shared library differ in SVR4

SUNOS_LD_SHARELIB_FLAGS	= -assert pure-text
JLE_LD_SHARELIB_FLAGS = -assert pure-text
SVR4_LD_SHARELIB_FLAGS	= -h $@ -G -z text $(LINKFLAGS)
LD_SHARELIB_FLAGS = $($(TARG_SYS)_LD_SHARELIB_FLAGS)

SUNOS_LD_SHARELIB_LIBS = 
JLE_LD_SHARELIB_LIBS =
SVR4_LD_SHARELIB_LIBS = -lnsl -lsocket -lintl -lc -ldl
LD_SHARELIB_LIBS = $($(TARG_SYS)_LD_SHARELIB_LIBS)

# This says that "all" is the main target, then we build the subdirs
# from the all target in Makefile.master, then we build the all below
# which makes the library
all::

include $(TT_DIR)/Makefile.master

all:: $$($$(TT_SHARED)PICLIB) $(NSTT_LIB_NAME) $($(TT_SHARED)TT_LIB_NAME) \
	  $($(TT_SHARED)TT_STUB_NAME)

$(NSTT_LIB_NAME): FRC $(PATCH_C_SOURCE_FILES:%.c=%.o)   # always build
	$(RM) $@ ; $(AR) $(ARFLAGS) $@ $(LIB_OBJECT_FILES) ; $(RANLIB) $@


$(SLTT_LIB_NAME): FRC $(PATCH_C_SOURCE_FILES:%.c=pic/%.o)
	ld -o $@ $(LD_SHARELIB_FLAGS) $(SLLIB_OBJECT_FILES) $(LD_SHARELIB_LIBS); \
	rm -f $(SLTT_LIB_CORE_NAME); \
	ln -s $(SLTT_LIB_NAME) $(SLTT_LIB_CORE_NAME);

$(SLTT_STUB_NAME): FRC $(PATCH_C_SOURCE_FILES:%.c=%.o)
	ld -o $@ $(LD_SHARELIB_FLAGS) $(STUB_OBJECT_FILES) $(LD_SHARELIB_LIBS)

release:: release-source
	$(RM) $(RELEASE_ROOT)/$(THIS_DIR)/SCCS/s.Makefile
	/usr/sccs/admin -iMakefile.release $(RELEASE_ROOT)/$(THIS_DIR)/SCCS/s.Makefile

SLINSTALL_LIB = \
	install $(SLTT_LIB_NAME) $(SLTT_STUB_NAME) $(TT_INSTALL_LIB); \
	rm -f $(TT_INSTALL_LIB)/$(SLTT_LIB_CORE_NAME); \
	rm -f $(TT_INSTALL_LIB)/$(SLTT_STUB_CORE_NAME); \
	ln -s $(SLTT_LIB_NAME) $(TT_INSTALL_LIB)/$(SLTT_LIB_CORE_NAME); \
	ln -s $(SLTT_STUB_NAME) $(TT_INSTALL_LIB)/$(SLTT_STUB_CORE_NAME)

install::
	install -d $(TT_INSTALL_LIB)
	install $(NSTT_LIB_NAME) $(TT_INSTALL_LIB); $(RANLIB) -t $(TT_INSTALL_LIB)/$(NSTT_LIB_NAME)
	$($(TT_SHARED)INSTALL_LIB)

clean::
	$(RM) $(NSTT_LIB_NAME) $(SLTT_LIB_NAME) $(SLTT_STUB_NAME)

space::
	$(RM) $(NSTT_LIB_NAME) $(SLTT_LIB_NAME) $(SLTT_STUB_NAME)
