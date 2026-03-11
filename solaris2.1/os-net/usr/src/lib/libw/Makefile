#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# lib/libw/Makefile
#
LIBRARY= libw.a
VERS = .1

OBJECTS= \
	iswctype.o 	wscat.o		wschr.o		wscmp.o\
	wscol.o		wscpy.o		wscspn.o	wsdup.o\
	wslen.o\
	wsncat.o	wsncmp.o	wsncpy.o	wspbrk.o\
	wsrchr.o	wssize.o	wsspn.o			\
	wstok.o		wstol.o		wstod.o		wsxfrm.o\
	fgetwc.o	fgetws.o	fputwc.o	fputws.o\
	getwchar.o	getws.o		putwchar.o	putws.o\
	trwctype.o	mbftowc.o\
	ungetwc.o	wsprintf.o\
	wsscanf.o	scrwidth.o

# include library definitions
include ../Makefile.lib

# building an archive
BUILD.AR= $(RM) $@ ; \
	$(AR) q $@ $(OBJECTS:%=$(DIR)/%)

LIBS += $(DYNLIB)

# definitions for install_h target
HDRS=		libw.h
ROOTHDRDIR=	$(ROOT)/usr/include
ROOTHDRS=	$(HDRS:%=$(ROOTHDRDIR)/%)
ROOTSHLIBDIR=	$(ROOT)/usr/lib/shlib.etc
ROOTSHLIB=	$(LIB_PIC:%=$(ROOTSHLIBDIR)/%)

# install rule for install_h target
$(ROOTHDRDIR)/%: %
	$(INS.file)

.KEEP_STATE:

all: $(TXTS) $(LIBS) $(LIB_PIC)

install: all $(ROOTLIBS)  $(ROOTLINKS)

install_h: $(ROOTHDRS)

# install rules for lib_pic.a
$(ROOTSHLIBDIR):
	$(INS.dir)

$(ROOTSHLIBDIR)/%: %
	$(INS.file)


# include library targets
include ../Makefile.targ

$(LIB_PIC) := DIR = pics
$(LIB_PIC): pics $$(PICS)
	$(BUILD.AR)
	$(POST_PROCESS_A)

# special cases
objs/wstod.o pics/wstod.o profs/wstod.o := CPPFLAGS += -I../libc/sparc/fp

# explicit dependency for the NSE, needed because the build from
# above does not use the all target.
$(LIBRARY): $(TXTS)
