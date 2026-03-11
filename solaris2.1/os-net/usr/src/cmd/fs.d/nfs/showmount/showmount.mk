#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)showmount.mk	1.4	92/07/14 SMI" /* from SVR4 K14*/
##ident	"@(#)nfs.cmds:nfs/showmount/showmount.mk	1.6"
BINS= showmount
OBJS= showmount.o mountxdr.o
SRCS= $(OBJS:.o=.c)
INC = $(ROOT)/usr/include
INCSYS = $(ROOT)/usr/include/sys
INS = install
INSDIR = $(ROOT)/usr/lib/nfs

CPPFLAGS=
CFLAGS= $(CPPFLAGS) -I$(INC)
LINTFLAGS= -hbax $(CPPFLAGS)
LDFLAGS = -s
#COFFLIBS= -lrpc -ldes -lnsl_s -lnet -ltrans -linet
COFFLIBS=  -lrpc -ldes -lnsl -linet -lnet -lfoo
#ELFLIBS = -dy -lnsl -lrpc -ldes -lnet -ltrans -linet
ELFLIBS= -lnsl -ldl_stubs -ltcpip -lstraddr -lnsl

all: $(BINS)

$(BINS): $(OBJS)
	if [ x$(CCSTYPE) = xCOFF ] ; \
	then	$(CC) -o $@ $(OBJS) $(LDFLAGS) $(LDLIBS) $(COFFLIBS) ; \
	else	$(CC) -o $@ $(OBJS) $(LDFLAGS) $(LDLIBS) $(ELFLIBS) ; \
	fi

install: all
	if [ ! -d $(INSDIR) ] ; \
	then mkdir -p $(INSDIR); \
	fi
	$(INS) -f $(INSDIR) $(BINS)

lint:
	lint $(LINTFLAGS) $(SRCS)

tags: $(SRCS)
	ctags $(SRCS)

clean:
	-rm -f $(OBJS)

clobber: clean
	-rm -f $(BINS)
