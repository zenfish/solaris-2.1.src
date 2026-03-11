#
#	@(#)Makefile 1.15 91/12/20 SMI
#

BROWSER_DIR = ../../browser/cblib
BROWSER_BIN_DIR = $(BROWSER_DIR)/$(CPU)
BROWSER_SRC_DIR = $(BROWSER_DIR)/src
BROWSER	= -DBROWSER
CC	= cc
CPU	= sparc
CROSSROOT=
ELFDEF	= -DELF -I../../inc/common
LINT	= lint
LINTFLAGS =
NSESUPPORT =
MAKEFILENAME = Makefile
NSEDIR	= ../../nse/$(CPU)
NSELIB	= $(NSEDIR)/comp.int.a
RFLAG	=
RANLIB	= echo
TARGET	= SPARC
UNDEF	=
VROOT	= ../../vroot/$(CPU)
VROOTSRC = ../../vroot/src
YYFIX_SH= elf.yyfix.sh


include ../src/Makefile.common

install_unbundled install : cpp
	install -d $(DESTDIR) 
	$(STRIP) cpp
	$(INSTALL) -f $(DESTDIR) cpp

install_bundled : cpp
	install -d $(DESTDIR)/usr/ccs/lib
	$(STRIP) cpp
	$(INSTALL) -f $(DESTDIR)/usr/ccs/lib cpp



# DO NOT DELETE THIS LINE

cpp.o: ../src/cpp.c
cpp.o: ../../inc/common/sys/rel_common.h
cpp.o: /usr/include/stdio.h
cpp.o: /usr/include/ctype.h
cpp.o: /usr/include/sys/file.h
cpp.o: /usr/include/sys/types.h
cpp.o: /usr/include/sys/sysmacros.h
cpp.o: /usr/include/sys/stat.h
cpp.o: /usr/include/sys/types.h
cpp.o: ../../vroot/src/vroot.h
cpp.o: /usr/include/stdio.h
cpp.o: ../../vroot/src/report.h
cpp.o: /usr/include/stdio.h
cpp.o: /usr/include/sys/types.h
cpp.o: /usr/include/sys/stat.h
cpp.o: ../../browser/cblib/src/cb_cpp_protocol.h
cpp.o: ../../browser/cblib/src/cb_portability.h
cpp.o: ../../browser/cblib/src/cb_line_id.h
cpp.o: ../../browser/cblib/src/cb_swap_bytes.h
cpp.o: ../../browser/cblib/src/cb_line_id.h
yylex.o: ../src/yylex.c
yylex.o: ./y.tab.h
yylex.o: /usr/include/stdio.h
yylex.o: ../../browser/cblib/src/cb_cpp_protocol.h
yylex.o: ../../browser/cblib/src/cb_portability.h
yylex.o: ../../browser/cblib/src/cb_line_id.h
yylex.o: ../../browser/cblib/src/cb_swap_bytes.h
# DEPENDENCIES MUST END AT END OF FILE
# IF YOU PUT STUFF HERE IT WILL GO AWAY
# see make depend above
