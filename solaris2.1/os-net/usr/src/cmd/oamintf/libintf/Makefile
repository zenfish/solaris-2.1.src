#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/libintf/Makefile
#
LIBRARY = libintf.a

OBJECTS = find_menu.o save_old.o read_item.o write_item.o \
	rec_pkg.o sys_calls.o menu_io.o inst_err.o iexpr.o \
	menutok.o

# include library definitions
include ../../../lib/Makefile.lib

# intf_include must be first.
CPPFLAGS = -I../intf_include $(CPPFLAGS.master)

.KEEP_STATE:

all: $(TXTS) $(LIBS)

install: all
	@echo "$(LIBRARY) is not installed."

# include library targets
include ../../../lib/Makefile.targ
