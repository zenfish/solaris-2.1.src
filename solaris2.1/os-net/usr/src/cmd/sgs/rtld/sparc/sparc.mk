#	Copyright (c) 1988 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)sparc.mk	1.3	92/07/14 SMI"	/* from SVr4.0 H6.2 load  */

# makefile for sparc version of the run-time linker
# we first build the pic version of libsys and
# link that with rtld to make ld.so

SGSBASE=../../../cmd/sgs
SGSINC=$(SGSBASE)/inc
MODE= -K pic
COMDIR=../common
MACH=sparc
MACHDIR=../$(MACH)
DEFLIST=-DDEBUG
INCLIST= -I$(COMDIR) -I$(MACHDIR) -I$(SGSINC)/common -I$(SGSINC)/sys
PROPTS= -dxerox -omode=l -omode=h
AWK=awk
ECHO=echo
AS=$(SGS)/as
ASFLAGS=-P -D_SYS_SYS_S

HFILES= $(COMDIR)/rtld.h $(COMDIR)/dllib.h $(COMDIR)/externs.h \
	$(MACHDIR)/machdep.h $(COMDIR)/rtinc.h

SOURCES= $(COMDIR)/dlfcns.c $(COMDIR)/globals.c $(COMDIR)/map.c \
	 $(COMDIR)/rtfcns.c $(COMDIR)/rtld.c $(COMDIR)/paths.c  \
	 $(MACHDIR)/reloc.c $(MACHDIR)/rtsetup.c $(MACHDIR)/binder.c \
	 $(MACHDIR)/rtmemcpy.c

AS_SOURCES= $(MACHDIR)/rtbinder.s $(MACHDIR)/rtboot.s \
	 $(MACHDIR)/rtmemset.s

# rtboot.o, which contains the startup code, must be linked first
OBJECTS= rtboot.o binder.o dlfcns.o globals.o map.o paths.o reloc.o \
	rtfcns.o rtld.o rtbinder.o rtmemset.o rtsetaddr.o rtmemcpy.o \
	rtabiaddr.o rtsetup.o

PRODUCTS= $(OBJECTS)


all:	$(OBJECTS) 

dlfcns.o:	$(COMDIR)/dlfcns.c $(HFILES)
	$(CC) -c $(CFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(COMDIR)/dlfcns.c

globals.o:	$(COMDIR)/globals.c $(HFILES)
	$(CC) -c $(CFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(COMDIR)/globals.c

map.o:	$(COMDIR)/map.c $(HFILES)
	$(CC) -c $(CFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(COMDIR)/map.c

rtfcns.o:	$(COMDIR)/rtfcns.c $(HFILES)
	$(CC) -c $(CFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(COMDIR)/rtfcns.c

rtld.o:	$(COMDIR)/rtld.c $(HFILES)
	$(CC) -c $(CFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(COMDIR)/rtld.c

paths.o:	$(COMDIR)/paths.c $(HFILES)
	$(CC) -c $(CFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(COMDIR)/paths.c

binder.o:	$(MACHDIR)/binder.c $(HFILES)
	$(CC) -c $(CFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(MACHDIR)/binder.c

rtsetup.o:	$(MACHDIR)/rtsetup.c $(HFILES)
	$(CC) -c $(CFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(MACHDIR)/rtsetup.c

reloc.o:	$(MACHDIR)/reloc.c $(HFILES)
	$(CC) -c $(CFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(MACHDIR)/reloc.c

rtboot.o:	$(MACHDIR)/rtboot.s $(HFILES)
	$(AS) $(ASFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(MACHDIR)/rtboot.s

rtbinder.o:	$(MACHDIR)/rtbinder.s $(HFILES)
	$(AS) $(ASFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(MACHDIR)/rtbinder.s

rtmemset.o:	$(MACHDIR)/rtmemset.s
	$(AS) $(ASFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(MACHDIR)/rtmemset.s

rtmemcpy.o:	$(MACHDIR)/rtmemcpy.c
	$(CC) -c $(CFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(MACHDIR)/rtmemcpy.c

rtsetaddr.o:	$(MACHDIR)/genset.awk $(MACHDIR)/genset.in $(HFILES)
	$(ECHO) "@FULL" | $(AWK) -f $(MACHDIR)/genset.awk - $(MACHDIR)/genset.in \
		> $(MACHDIR)/rtsetaddr.s
	$(AS) $(ASFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(MACHDIR)/rtsetaddr.s

rtabiaddr.o:	$(MACHDIR)/genset.awk $(MACHDIR)/genset.in $(HFILES)
	$(ECHO) "@MIN" | $(AWK) -f $(MACHDIR)/genset.awk - $(MACHDIR)/genset.in \
		> $(MACHDIR)/rtabiaddr.s
	$(AS)  $(ASFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(MACHDIR)/rtabiaddr.s

lintit:	$(SOURCES) $(HFILES)
	$(LINT) $(LINTFLAGS) $(INCLIST) $(DEFLIST) $(SOURCES)

clean:
	-rm -f $(OBJECTS)

clobber:	clean
	-rm -f rtsetaddr.s rtabiaddr.s

print:	$(SOURCES) $(AS_SOURCES) $(HFILES)
	pr -n $(SOURCES) $(AS_SOURCES) $(HFILES) | lp $(PROPTS) 


