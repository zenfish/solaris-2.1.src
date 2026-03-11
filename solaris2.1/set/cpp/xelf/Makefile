#
# @(#)Makefile 1.3 91/08/15 SMI
#


BROWSER_DIR = ../../browser/cblib
BROWSER_BIN_DIR = $(BROWSER_DIR)/4.x
BROWSER_SRC_DIR = $(BROWSER_DIR)/src
BROWSER	= -DBROWSER
CPU	= xelf
CROSSROOT=
ELFDEF	= -DELF -I../../inc/common
NSESUPPORT = -DNSE_SUPPORT
MAKEFILENAME = Makefile
NSEDIR	= ../../nse/4.x
NSELIB	= $(NSEDIR)/comp.int.a
RANLIB	= ranlib
RFLAG	= 
TARGET	= xelf 
YYFIX_SH= elf.yyfix.sh
VROOT	= ../../vroot/4.x
VROOTSRC = ../../vroot/src
UNDEF	=

include ../src/Makefile.common

install_cross:	cpp
	install -d $(DESTDIR)/usr/ccs/lib
	$(INSTALL) cpp $(DESTDIR)/usr/ccs/lib

# DO NOT DELETE THIS LINE

cpy.o: ../src/cpy.c
cpp.o: ../src/cpp.c
cpp.o: /usr/include/stdio.h
cpp.o: /usr/include/ctype.h
cpp.o: /usr/include/sys/file.h
cpp.o: /usr/include/sys/fcntlcom.h
cpp.o: ../../vroot/src/vroot.h
cpp.o: /usr/include/stdio.h
cpp.o: ../../vroot/src/report.h
cpp.o: /usr/include/stdio.h
cpp.o: /usr/include/sys/types.h
cpp.o: /usr/include/sys/sysmacros.h
cpp.o: /usr/include/sys/stat.h
yylex.o: ../src/yylex.c
yylex.o: ./y.tab.h
yylex.o: /usr/include/stdio.h
# DEPENDENCIES MUST END AT END OF FILE
# IF YOU PUT STUFF HERE IT WILL GO AWAY
# see make depend above
