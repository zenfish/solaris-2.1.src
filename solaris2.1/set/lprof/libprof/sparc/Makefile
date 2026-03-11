#
# @(#)Makefile 6.11 92/04/10 SMI
#

PROF_RUNLD=ld
PROF_PCRTI=
PROF_PCRTN=
PLBBASE		= ../../libprof

AR		= ar
ARFLAGS		= r
CC		= cc
CFLAGS		= -O
DESTDIR		=
GRP		= bin
INCBASE		= ../../hdr
INSTALL		= install
LDLIBS		= 
LINT		= lint
LINTFLAGS 	=
LORDER		= lorder
MACHINC		= ../../../inc/common/sys
OWN		= bin
SRC		= ../src
STRIP		= strip
TSORT		= tsort

# TARGETPROFILER:   1 => lprof   2 => prof
CFLAGS_1	= $(CFLAGS) -DTARGETPROFILER=1
CFLAGS_2	= $(CFLAGS) -DTARGETPROFILER=2


HFILES_A	= $(SRC)/lst_str.h $(SRC)/cov_errs.h \
		$(INCBASE)/covfile.h $(INCBASE)/retcode.h \
		$(INCBASE)/filedata.h $(MACHINC)/rel_common.h \
		$(MACHINC)/rel_date.h 		
HFILES_B	= $(SRC)/symint.h $(SRC)/symintHdr.h $(SRC)/debug.h \
		$(SRC)/profopt.h ../../hdr/hidelibc.h \
		../../hdr/hidelibelf.h
HFILES		= $(HFILES_A) $(HFILES_B)

INCDIRS		= \
		-I$(SRC) \
		-I../../hdr \
		-I../../../inc/common \
		-I$(MACHINC)

PROD_1		= libprof.a
PROD_2		= libsymint.a
PROD_1SO	= libprof.so
PROD_2SO	= libsymint.so
PRODUCTS	= $(PROD_1) $(PROD_2)

SRCS_1		= $(SRC)/dump.c $(SRC)/comops.c $(SRC)/cov_join.c \
		$(SRC)/exist.c $(SRC)/new.c soqueue.c $(SRC)/version.c
SRCS_2		= $(SRC)/symintClose.c $(SRC)/symintErr.c $(SRC)/symintLoad.c \
		$(SRC)/symintOpen.c $(SRC)/symintUtil.c
SOURCES		= $(SRCS_1) $(SRCS_2)

IOBJS_0		= symintClose.o symintErr.o symintLoad.o \
		symintOpen.o symintUtil.o
IOBJS_1		= symintCl1.o symintErr1.o symintLoad1.o \
		symintOpen1.o symintUtil1.o
IOBJS_2		= symintCl2.o symintErr2.o symintLoad2.o \
		symintOpen2.o symintUtil2.o
OBJS_1		= $(IOBJS_1) dump.o comops.o cov_join.o exist.o new.o soqueue.o version.o
OBJS_2		= $(IOBJS_2)
OBJECTS		= $(OBJS_1) $(OBJS_2) $(IOBJS_0)

LIBELF		= -lelf
PLBBASE		= ../../libprof
PROFLIBD	= $(PLBBASE)
LDFLAGS		=
LIBS		= $(PLBBASE)/libprof.a $(LIBELF)

all: $(PRODUCTS)

$(PROD_1): $(OBJS_1)
	$(AR) $(ARFLAGS) $(PROD_1) $(OBJS_1)

$(PROD_2): $(OBJS_2)
	$(AR) $(ARFLAGS) $(PROD_2) $(OBJS_2)

$(PROD_1SO): $(PROD_1) $(OBJS_1)
	if echo $(CFLAGS) | grep ql > /dev/null; then \
		$(PROF_RUNLD) -dy -G -Bsymbolic $(OBJS_1) \
			$(PROF_PCRTI) $(PROF_PCRTN) \
			-lelf -lc -lm -Qy -o $(PROD_1SO); \
	else \
		$(PROF_RUNLD) -dy -G -Bsymbolic $(OBJS_1) \
			-lelf -lc -lm -Qy -o $(PROD_1SO); \
	fi

$(PROD_2SO): $(PROD_1) $(OBJS_2)
	if echo $(CFLAGS) | grep ql > /dev/null; then \
		$(PROF_RUNLD) -dy -G -Bsymbolic $(OBJS_2) \
			$(PROF_PCRTI) $(PROF_PCRTN) \
			-lelf -lc -lm -Qy -o $(PROD_2SO); \
	else \
		$(PROF_RUNLD) -dy -G -Bsymbolic $(OBJS_2) \
			-lelf -lc -lm -Qy -o $(PROD_2SO); \
	fi

comops.o:	$(HFILES) $(SRC)/comops.c
	$(CC) -c $(CFLAGS_1) $(INCDIRS) $(SRC)/comops.c
cov_join.o:	$(HFILES) $(SRC)/cov_join.c
	$(CC) -c $(CFLAGS_1) $(INCDIRS) $(SRC)/cov_join.c
dump.o:		$(HFILES) $(SRC)/dump.c
	$(CC) -c $(CFLAGS_1) $(INCDIRS) $(SRC)/dump.c
exist.o:	$(HFILES) $(SRC)/exist.c
	$(CC) -c $(CFLAGS_1) $(INCDIRS) $(SRC)/exist.c
new.o:		$(HFILES) $(SRC)/new.c
	$(CC) -c $(CFLAGS_1) $(INCDIRS) $(SRC)/new.c
soqueue.o:	$(HFILES) $(SRC)/soqueue.c
	$(CC) -c $(CFLAGS_1) $(INCDIRS) $(SRC)/soqueue.c
version.o:		$(HFILES) $(SRC)/version.c
	$(CC) -c $(CFLAGS_1) $(INCDIRS) $(SRC)/version.c

symintCl1.o symintCl2.o: symintClose.o
symintClose.o: $(HFILES_B) $(SRC)/symintClose.c
	$(CC) -c $(CFLAGS_1) $(INCDIRS) $(SRC)/$(SRC)/symintClose.c;	mv symintClose.o symintCl1.o
	$(CC) -c $(CFLAGS_2) $(INCDIRS) $(SRC)/$(SRC)/symintClose.c;	rm -f symintCl2.o ; ln symintClose.o symintCl2.o

symintErr1.o symintErr2.o: symintErr.o
symintErr.o: $(HFILES_B) $(SRC)/symintErr.c
	$(CC) -c $(CFLAGS_1) $(INCDIRS) $(SRC)/symintErr.c;	mv symintErr.o symintErr1.o
	$(CC) -c $(CFLAGS_2) $(INCDIRS) $(SRC)/symintErr.c;	rm -f symintErr2.o; ln symintErr.o symintErr2.o

symintLoad1.o symintLoad2.o: symintLoad.o
symintLoad.o: $(HFILES_B) $(SRC)/symintLoad.c
	$(CC) -c $(CFLAGS_1) $(INCDIRS) $(SRC)/symintLoad.c;	mv symintLoad.o symintLoad1.o
	$(CC) -c $(CFLAGS_2) $(INCDIRS) $(SRC)/symintLoad.c;	rm -f symintLoad2.o; ln symintLoad.o symintLoad2.o

symintOpen1.o symintOpen2.o: symintOpen.o
symintOpen.o: $(HFILES_B) $(SRC)/symintOpen.c
	$(CC) -c $(CFLAGS_1) $(INCDIRS) $(SRC)/symintOpen.c;	mv symintOpen.o symintOpen1.o
	$(CC) -c $(CFLAGS_2) $(INCDIRS) $(SRC)/symintOpen.c;	rm -f symintOpen2.o ; ln symintOpen.o symintOpen2.o

symintUtil1.o symintUtil2.o: symintUtil.o
symintUtil.o: $(HFILES_B) $(SRC)/symintUtil.c
	$(CC) -c $(CFLAGS_1) $(INCDIRS) $(SRC)/symintUtil.c;	mv symintUtil.o symintUtil1.o
	$(CC) -c $(CFLAGS_2) $(INCDIRS) $(SRC)/symintUtil.c;	rm -f symintUtil2.o ; ln symintUtil.o symintUtil2.o


install_unbundled install: all
	install -d $(DESTDIR)
	$(INSTALL) -f $(DESTDIR) libprof.a

lintit:	$(SOURCES)
	$(LINT) $(LINTFLAGS) $(SOURCES)

clean:
	rm -f $(OBJECTS) core a.out

clobber: clean
	rm -f $(PRODUCTS)
	rm -f $(PROD_1SO) $(PROD_2SO)
