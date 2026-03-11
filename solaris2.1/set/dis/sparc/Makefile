#
#
# @(#)Makefile 1.11 92/04/20 SMI
#
#
CC	= cc
CFLAGS	= -O
DESTDIR = 
INSTALL = install
LINT	= lint
LINTFLAGS=
MACHINC = ../../inc/common/sys
COMINC = ../../inc/common
SRC	= ../src
STRIP	= strip

HFILES= $(SRC)/structs.h  dis.h $(MACHINC)/sgs.h $(MACHINC)/rel_common.h \
	$(MACHINC)/paths.h

SOURCES=$(SRC)/main.c $(SRC)/utls.c bits.c tables.c \
	$(SRC)/extn.c $(SRC)/lists.c $(SRC)/debug.c \
	disasm.c sas_tables.c

OBJECTS=extn.o main.o utls.o lists.o bits.o tables.o debug.o disasm.o \
	sas_tables.o

PRODUCTS=dis
M32=M32

DBO=FBO

DEFLIST=-DSUN4 -D$(M32) -D$(DBO) -DSPARC -DELF

INCLIST=-I$(MACHINC) -I$(COMINC) -I. -I$(SRC) 

CC_CMD=$(CC) $(CFLAGS) -c $(DEFLIST) $(INCLIST)

all:	$(PRODUCTS)

$(PRODUCTS):	$(HFILES) $(OBJECTS) 
	$(CC) -o $(PRODUCTS) $(OBJECTS) -lelf

 
extn.o:		dis.h $(SRC)/structs.h $(SRC)/extn.c
	$(CC_CMD) $(SRC)/extn.c

main.o:	$(MACHINC)/rel_common.h $(MACHINC)/rel_date.h \
	$(MACHINC)/sgs.h $(SRC)/structs.h $(SRC)/main.c
	$(CC_CMD) $(SRC)/main.c

utls.o:		dis.h $(MACHINC)/sgs.h $(SRC)/structs.h $(SRC)/utls.c
	$(CC_CMD) $(SRC)/utls.c

lists.o:	dis.h $(SRC)/structs.h $(MACHINC)/sgs.h $(SRC)/lists.c
	$(CC_CMD) $(SRC)/lists.c

debug.o:	dis.h $(SRC)/structs.h $(MACHINC)/sgs.h \
		$(MACHINC)/sgs.h $(SRC)/dwarf.h $(SRC)/debug.c
	$(CC_CMD) $(SRC)/debug.c
	
bits.o:		dis.h $(MACHINC)/sgs.h bits.c
	$(CC_CMD) bits.c

sas_tables.o:	sas_tables.c sas_incs.h
	$(CC_CMD) sas_tables.c

disasm.o:	disasm.c sas_incs.h
	$(CC_CMD) disasm.c

tables.o:	dis.h tables.c
	$(CC_CMD) tables.c


install install_unbundled:	all
	$(INSTALL) -d $(DESTDIR)/tools
	$(STRIP) $(PRODUCTS)
	$(INSTALL) -f $(DESTDIR)/tools $(PRODUCTS)

install_bundled : all
	install -d $(DESTDIR)/usr/ccs/bin
	$(STRIP) dis
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin dis


lintit:	$(SOURCES) $(HFILES)
	$(LINT) $(LINTFLAGS)  $(DEFLIST) $(INCLIST) $(SOURCES)

clean:
	rm -rf $(OBJECTS) core a.out

clobber: clean
	rm -f $(PRODUCTS)

