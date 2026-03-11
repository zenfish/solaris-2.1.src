
#
# @(#)Makefile 6.13 92/01/28 SMI
#

CC		= cc
CFLAGS		= -O
DESTDIR		=
INSTALL		= install
LDLIBS		= 
LDFLAGS		=
LINT		= lint
LIBS		= -lelf 
LINTFLAGS 	=
LPBASE		= ../../hdr
MACH		= sparc
MACHINC		= ../../../inc/common/sys
OWN		= bin
PRODUCTS	= basicblk
SRC		= ../src
STRIP		= strip 

HFILES		= $(SRC)/comdef.h $(SRC)/comext.h $(SRC)/macdef.h \
		  $(LPBASE)/hidelibc.h $(LPBASE)/hidelibelf.h \
			../../../inc/common/dwarf.h \
			$(MACHINC)/rel_common.h $(MACHINC)/rel_date.h

INCDIRS		= \
		-I. \
		-I$(SRC) \
		-I$(MACHINC) \
		-I../../../inc/common \
		-I$(LPBASE)
SOURCES		= $(SRC)/comglb.c $(SRC)/macglb.c \
		$(SRC)/mac.c $(SRC)/parse.c
OBJECTS		= comglb.o macglb.o mac.o parse.o


all: $(PRODUCTS)

$(PRODUCTS): $(OBJECTS)
	$(CC) -o $(PRODUCTS) $(CFLAGS) $(OBJECTS) \
	$(LDFLAGS) $(LIBS) $(LDLIBS)

mac.o: $(SRC)/mac.c
	$(CC) $(CFLAGS) -c $(INCDIRS) $(SRC)/mac.c

macglb.o: $(SRC)/macglb.c
	$(CC) $(CFLAGS) -c $(INCDIRS) $(SRC)/macglb.c

comglb.o: $(HFILES) $(SRC)/comglb.c
	$(CC) $(CFLAGS) $(INCDIRS) -c $(SRC)/comglb.c 

parse.o: $(HFILES) $(SRC)/parse.c
	$(CC) $(CFLAGS) $(INCDIRS) -c $(SRC)/parse.c -DELF -DMACH_IS_$(MACH)

install_unbundled install: all
	install -d $(DESTDIR)
	$(STRIP) $(PRODUCTS)
	$(INSTALL) -f $(DESTDIR) $(PRODUCTS) 

clean:
	rm -f *.o core a.out

clobber: clean
	rm -f $(PRODUCTS)
