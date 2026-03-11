#
#	@(#)Makefile 1.11 91/11/04 SMI;
#

.DEFAULT:
	sccs get -G$@ $@

OS = SVR4
#specify "OS=" for 4.x build

INCDIR	= ../include
INCLUDES = $(INCDIR)/tcm_dtm.h $(INCDIR)/dtm_tcm.h $(INCDIR)/probe_sundiag.h

XSRCS	= xdr_probe.c tcm_dtm.c dtm_tcm.c
XOBJS	= $(XSRCS:.c=.o)

XDRLIB	= libxdr.a

DBX	= -O
# = -g for dbx version
CFLAGS	= $(DBX) -D$(OS) -I$(INCDIR)
LDFLAGS = $(DBX)

.KEEP_STATE:

##### beginning of dependency lines #####

all: $(XDRLIB)

$(XDRLIB): $(INCLUDES) $(XOBJS)
	ar cru $(XDRLIB) $(XOBJS)
	@if [ $(OS) ] ; then set -x ;\
	else set -x ; ranlib $(XDRLIB) ; fi

install: all

clean: FRC
	rm -f $(XDRLIB) *.o

lint:

info: FRC
	sccs info

FRC:
