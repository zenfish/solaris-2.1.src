#
# The Tool Talk (Link Service 2.0) backbone source makefile
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

TT_DIR = ../../..

THIS_DIR = lib/api/c

IN_LIB = LIB

include Makefile.conf

SOURCE_FILES = $(C_API_SOURCE_FILES)

STUB_SOURCE_FILES = $(C_API_HEADER_FILES:.h=_stub.cc)

STUB_OBJECT_FILES = $(STUB_SOURCE_FILES:.cc=.o) tt_status_stub.o

$(C_API_UTIL_FILES:.cc=.o) := OPT += -O $(INLINE_WARNING) $(PG)

#
# uncomment for debugging
#
# $(C_API_SOURCE_FILES:.cc=.o) := MODE = -g
# $(C_API_SOURCE_FILES:%.cc=pic/%.o) := MODE = -g

#
# The SVr4 version of C++ chokes the preprocessor #line hints sometimes,
# so leave out the hints for select files. (See bug 1053057.)
#
#BUG_1053057_OBJECTS = \
#	api_handle.o api_mp_io.o api_mp_otype.o api_mp.o api_utils.o 

$(BUG_1053057_OBJECTS) $(BUG_1053057_OBJECTS:%=pic/%) := \
	CPPFLAGS += $($(SVR4)_ACPP_BUG_FLAGS)


all:: c_api.a $$($$(TT_SHARED)PICLIB) $(STUB_OBJECT_FILES) Sun_ToolTalk.po

c_api.a: $$(OBJECT_FILES)
	$(MAKELIB)

$(STUB_OBJECT_FILES): $$(@:.o=.cc)
	$(PICCOMPILE.cc) -o $@ $<

$(STUB_SOURCE_FILES): $$(@:_stub.cc=.h) convert_stubs
	$(CPP) -D_XSCHEME_ $(@:_stub.cc=.h) | grep '^[^#]' | \
	convert_stubs > $@

convert_stubs: convert_stubs.cc
	$(CCC) $(CCFLAGS) $(CPPFLAGS) $($(SVR4)TARGET_ARCH) -o $@ $@.cc

install::
	install -d $(TT_INSTALL_INCLUDE)
	install -m 444 $(C_API_HEADER_FILES) $(TT_INSTALL_INCLUDE)

release:: release-source

api_summary.c: tt_c.h .indent.pro
	-cat tt_c.h \
		| $(CPP) -D__STDC__ \
		| grep "^[^#]" \
		| indent -st > api_summary.c

Sun_ToolTalk.po:	api_api.cc
	xgettext -d Sun_ToolTalk -n -c STRING_EXTRACTION api_api.cc

include $(TT_DIR)/Makefile.master

clean::
	$(RM) c_api.a api_summary.c convert_stubs Sun_ToolTalk.po \
		$(STUB_OBJECT_FILES) $(STUB_SOURCE_FILES)

space::
	$(RM) c_api.a
