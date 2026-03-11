#
# The Tool Talk (Link Service 2.0) backbone source makefile
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

TT_DIR = ../..

THIS_DIR = lib/mp

IN_LIB = LIB

include Makefile.conf

SOURCE_FILES = $(MP_SOURCE_FILES)

C_SOURCE_FILES = $(MP_C_SOURCE_FILES)

MP_SERVER_ONLY_OBJECTS = $(MP_SERVER_ONLY_FILES:.cc=.o)

#
# uncomment for debugging
#
# $(MP_SERVER_ONLY_OBJECTS) := MODE = -g
# $(MP_SOURCE_FILES:.cc=.o) := MODE = -g
# $(MP_SOURCE_FILES:%.cc=pic/%.o) := MODE = -g

# only files that reference Classing Engine functions
CE_USERS= mp_typedb.o
$(CE_USERS) $(CE_USERS:%=pic/%) := INCLUDES += -I$(OWV3_OPENWINHOME)/include

#
# Sun optimizer causes some real problems in this file (slows
# performance down by a factor of 20!!!). Therefore, optimization is
# turned off for this file until we can figure out what the cause is. 
#
SUNOS_OPTBUG_FILES = mp_s_procid.o
SVR4_OPTBUG_FILES  = 
OPTBUG_FILES = $($(TARG_SYS)_OPTBUG_FILES)
$(OPTBUG_FILES) := MODE =

$(MP_UTIL_FILES:.cc=.o) := OPT = -O $(INLINE_WARNING) $(PG)
saber-s-sources := OPT = -O

#
# The SVr4 version of C++ chokes the preprocessor #line hints sometimes,
# so leave out the hints for select files. (See bug 1053057.)
#
#BUG_1053057_OBJECTS = \
#	mp_rpc_implement.o mp_procid.o mp_mp.o mp_file.o mp_mp_utils.o \
#	mp_message.o mp_pattern.o mp_node.o


$(BUG_1053057_OBJECTS) $(BUG_1053057_OBJECTS:%=pic/%) := \
	CPPFLAGS += $($(SVR4)_ACPP_BUG_FLAGS)

#
# If we're using TLI but not SVR4, we need the ONC toolkit.
#
TLI_ONCTK = ONCTK
ONCTK = $($(SVR4)$(TLI)_ONCTK)

TLI_ONCTK_CPPFLAGS = -I/usr/onctk/include

MP_TLI_CPPFLAGS = $($(TLI)_$(ONCTK)_CPPFLAGS)

CPPFLAGS += $(MP_TLI_CPPFLAGS)

all::  mp_s.a mp.a $$($$(TT_SHARED)PICLIB)

mp.a: $$(OBJECT_FILES)
	$(MAKELIB)

mp_s.a: $(MP_SERVER_ONLY_OBJECTS)
	$(RM) $@; $(AR) $(ARFLAGS) $@ $(MP_SERVER_ONLY_FILES:.cc=.o);$(RANLIB) $@

saber-s-sources: $(MP_SERVER_ONLY_FILES:.cc=.c)

saber-s:
	#$(SABER_LOAD) $(MP_SERVER_ONLY_FILES:.cc=.c)
saber-s++:
	#$(SABER_LOAD) $(MP_SERVER_ONLY_FILES)

saber++:
	#$(SABER_LOAD) $(MP_NONUTIL_FILES)

release:: release-source

TEST_PROGS = $(MP_TEST_SOURCES:.cc=)

utest: mp.a $(TEST_PROGS) ttsession

$(TEST_PROGS) : $$@.o $$(TT_SERVER_LIBS)
	$(LINK.cc) -o $@ $@.o $(TT_SERVER_LIBS) $(NETISAM_LIB) $(XLIB)


include $(TT_DIR)/Makefile.master

clean::
	$(RM) mp.a mp_s.a
	-$(RM) $(MP_SERVER_ONLY_OBJECTS)

space::
	$(RM) mp.a
