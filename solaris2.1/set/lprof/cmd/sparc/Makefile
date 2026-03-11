#
# @(#)Makefile 6.10 91/12/11 SMI
#

AR		= ar
CC		= cc
CFLAGS		= -O
DESTDIR		=
GRP		= bin
INCBASE		= ../../hdr
INSTALL		= install
LDFLAGS		=
LDLIBS		= 
LIBELF		= -lelf
LIBPROF		= $(PLBBASE)/libprof/sparc/libprof.a
LIBS		= $(LIBPROF) $(LIBELF)
LINT		= lint
LINTFLAGS 	=
MACHINC		= ../../../inc/common/sys
OWN		= bin
PCFLAGS		= $(CFLAGS) -DTARGETPROFILER=1 -DELF
PROFLIBD	= $(PLBBASE)/sparc
PLBBASE		= ../../libprof
SRC		= ../src
STRIP		= strip
HFILES		= $(SRC)/env.h $(SRC)/glob.h $(SRC)/coredefs.h 	\
		$(SRC)/cor_errs.h $(MACHINC)/sgs.h $(INCBASE)/retcode.h \
		$(INCBASE)/funcdata.h $(INCBASE)/covfile.h  \
		$(INCBASE)/filedata.h	$(PLBBASE)/src/symint.h	 \
		$(PLBBASE)/src/symintHdr.h \
		$(MACHINC)/rel_common.h $(MACHINC)/rel_date.h

INCDIRS		= \
		-I. \
		-I../src \
		-I../../hdr \
		-I../../libprof/src \
		-I../../../inc/common \
		-I$(MACHINC)
SOURCES		= $(SRC)/merge.c $(SRC)/rept_utl.c $(SRC)/src_list.c $(SRC)/utility.c \
		$(SRC)/lin_rept.c $(SRC)/sum.c $(SRC)/list_rept.c $(SRC)/main.c
OBJECTS		= merge.o rept_utl.o src_list.o utility.o \
		lin_rept.o sum.o list_rept.o main.o
PRODUCTS	= lprof


ENVPARMS	= \
	OWN="$(OWN)" GRP="$(GRP)" \
	AR=$(AR) CC="$(CC)" CFLAGS="$(CFLAGS)" LDLIBS="$(LDLIBS)" \
	LINT="$(LINT)" \ LINTFLAGS="$(LINTFLAGS)" STRIP="$(STRIP)" \
	MACHINC="$(MACHINC)" RANLIB=$(RANLIB) LIBS="$(LIBS)" 


all:	$(PRODUCTS)

$(PRODUCTS): $(PROFLIBD)/libprof.a $(OBJECTS)
	$(CC) -o $(PRODUCTS) $(PCFLAGS) $(OBJECTS) \
	$(LDFLAGS) $(LDLIBS) $(LIBS) $(LINK_MODE)

main.o:	$(HFILES) $(SRC)/main.c
	$(CC) -c $(PCFLAGS) $(INCDIRS) $(SRC)/main.c

lin_rept.o: $(HFILES) $(SRC)/lin_rept.c
	$(CC) -c $(PCFLAGS) $(INCDIRS) $(SRC)/lin_rept.c

sum.o: $(HFILES) $(SRC)/sum.c
	$(CC) -c $(PCFLAGS) $(INCDIRS) $(SRC)/sum.c

list_rept.o: $(HFILES) $(SRC)/list_rept.c
	$(CC) -c $(PCFLAGS) $(INCDIRS) $(SRC)/list_rept.c

merge.o: $(HFILES) $(SRC)/merge.c
	$(CC) -c $(PCFLAGS) $(INCDIRS) $(SRC)/merge.c

rept_utl.o: $(HFILES) $(SRC)/rept_utl.c
	$(CC) -c $(PCFLAGS) $(INCDIRS) $(SRC)/rept_utl.c

src_list.o: $(HFILES) $(SRC)/src_list.c
	$(CC) -c $(PCFLAGS) $(INCDIRS) $(SRC)/src_list.c

utility.o: $(HFILES) $(SRC)/utility.c
	$(CC) -c $(PCFLAGS) $(INCDIRS) $(SRC)/utility.c

install_unbundled install: all
	install -d $(DESTDIR)/tools
	$(STRIP) $(PRODUCTS)
	$(INSTALL) -f $(DESTDIR)/tools $(PRODUCTS)

lintit:	$(SOURCES)
	$(LINT) $(LINTFLAGS) $(SOURCES)

clean:
	rm -f $(OBJECTS) core a.out

clobber: clean
	rm -f $(PRODUCTS)

$(PLBBASE)/sparc/libprof.a:
	cd $(PLBBASE)/sparc; $(MAKE) $(ENVPARMS)

