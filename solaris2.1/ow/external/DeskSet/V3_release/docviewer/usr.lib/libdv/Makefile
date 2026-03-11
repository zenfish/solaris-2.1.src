#
# @(#)Makefile	1.55 28 Oct 1991 Copyright 1989, 1990 Sun Microsystems, Inc.
#

LIBDV		=	libdv.a

all:

ROOTPATH=../../
include $(ROOTPATH)/Makefile.master

SUNOS_DEFINES	=	$(DEBUG)
SVR4_DEFINES	=	$(DEBUG) -DSVR4 -DSYSV
JLE_DEFINES	=	$(DEBUG)
DEFINES		=	$($(TARG_SYS)_DEFINES)

OPTIM		=	$(DBX)

SUNOS_INCLPATH	=	-I../../include -I$(DESTDIR)/include
SVR4_INCLPATH	=	-I../../include/SVR4 -I../../include -I$(DESTDIR)/include
JLE_INCLPATH	=	-I../../include \
			-I$(DESTDIR)/include \
			-I$(SUNDAEHOME)/include
INCLPATH	=	$($(TARG_SYS)_INCLPATH)

CFLAGS		=	$(OPTIM) $(DEFINES) $(INCLPATH)
LIBDIR		=	../../lib
LIBS		=	$(LIBDV)

SUNOS_TIMER	=	timer.cc
SVR4_TIMER	=	
JLE_TIMER	=	timer.cc
TIMER		=	$($(TARG_SYS)_TIMER)

SUNOS_TIMER_TEST=	timer_test.cc
SVR4_TIMER_TEST =	
JLE_TIMER_TEST	=	timer_test.cc
TIMER_TEST	=	$($(TARG_SYS)_TIMER)

LIBDV_SRCS	=	abclient.cc	\
			attrlist.cc	\
			book.cc		\
			bookfinder.cc	\
			composite.cc	\
			console.cc	\
			database.cc	\
			docid.cc	\
			document.cc	\
			dvlink.cc	\
			itimer.cc	\
			list.cc		\
			notify.cc	\
			pathlist.cc	\
			pathname.cc	\
			pgrange.cc	\
			psdoc.cc	\
			ps_link.cc	\
			rpc_clnt.cc	\
			string.cc	\
			$(TIMER)	\
			toklist.cc

LIBDV_OBJS	=	$(LIBDV_SRCS:%.cc=%.o)

TEST_SRCS	=	attrlist_test.cc	\
			bookfinder_test.cc	\
			database_test.cc	\
			docid_test.cc		\
			document_test.cc	\
			pathlist_test.cc	\
			ps_link_test.cc		\
			$(TIMER_TEST)		\
			string_test.cc

TEST_OBJS	=	$(TEST_SRCS:%.cc=%.o)

SOURCES		= 	$(LIBDV_SRCS) $(TEST_SRCS) $(LIBDV_SRCS.h)

OBJECTS 	=	$(LIBDV_OBJS) $(TEST_OBJS)

TESTS		=	$(TEST_SRCS:%.cc=%)


.KEEP_STATE:

#
# Add the rule for creating .o files from .cc files
#
.SUFFIXES: .cc .o
.cc.o:
		${CCC} $(CFLAGS) -c $<

.PRECIOUS:	$(LIBDV)


$(LIBDV):	$(LIBDV)($(LIBDV_OBJS))
		ar rv $@ $?
		$(RANLIB) $@

install:

$(LIBDV)(%.o):	%.o
		@true

attrlist_test:	attrlist_test.o $(LIBDV)
		$(CCC) -o attrlist_test attrlist_test.o $(LIBDV)

bookfinder_test:	bookfinder_test.o $(LIBDV)
		$(CCC) -o bookfinder_test bookfinder_test.o $(LIBDV)

database_test:	database_test.o $(LIBDV)
		$(CCC) -o database_test database_test.o $(LIBDV)

docid_test:	docid_test.o $(LIBDV)
		$(CCC) -o docid_test docid_test.o $(LIBDV)

document_test:	document_test.o $(LIBDV)
		$(CCC) -o document_test document_test.o $(LIBDV)

pathlist_test:	pathlist_test.o $(LIBDV)
		$(CCC) -o pathlist_test pathlist_test.o $(LIBDV)

ps_link_test:	ps_link_test.o $(LIBDV)
		$(CCC) -o ps_link_test ps_link_test.o $(LIBDV)

string_test:	string_test.o $(LIBDV)
		$(CCC) -o string_test string_test.o $(LIBDV)

all:		$(LIBDV)

install:	all

tests:		$(TESTS)

clean:
		rm -f $(OBJECTS) $(LIBDV) $(TESTS)

really_clean:
		rm -f $(OBJECTS) $(SOURCES) $(TESTS) $(LIBS) core

list:
		@echo Makefile $(SOURCES) 
