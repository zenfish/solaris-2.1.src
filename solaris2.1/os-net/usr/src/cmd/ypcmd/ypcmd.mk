
#ident	"@(#)ypcmd.mk	1.15	92/07/14 SMI"

#
#
#	Copyright Notice 
#
# Notice of copyright on this source code product does not indicate 
#  publication.
#
#	(c) 1986,1987,1988.1989  Sun Microsystems, Inc
#          All rights reserved.
# 
#
#	Makefile for ypcmd
#

include ../Makefile.cmd

BINDIR = $(ROOT)/usr/bin

SBINDIR = $(ROOT)/usr/sbin

NETSVC = $(ROOT)/usr/lib/netsvc

NETYP = $(NETSVC)/yp

VAR = $(ROOT)/var

VARYP = $(ROOT)/var/yp

VARYPBIND = $(ROOT)/var/yp/binding

LDLIBS += -lnsl -ldl_stubs -ltcpip -lstraddr -lnsl

MAKEFILE = yp.mk

BIN = ypmatch ypwhich ypcat

SBIN = makedbm udpublickey ypalias yppoll ypset

SCRIPT = ypinit

YPSVC = ypbind

VARYPFILES = net_files/aliases net_files/updaters net_files/Makefile

ALL = $(BIN) $(SBIN) $(SCRIPT) $(YPSVC) $(VAR)

OBJS = $(BINOBJ) $(SBINOBJ) $(YPBINDOBJ)

BINOBJ = ypmatch.o ypwhich.o ypcat.o

SBINOBJ = makedbm.o stdethers.o stdhosts.o udpublickey.o ypalias.o \
		yppoll.o yppush.o ypset.o

YPBINDOBJ = getlist.o pong.o yp_b_subr.o yp_b_svc.o yp_getalias.o

BINSRC = $(BINOBJ:.o=.c)

SBINSRC = $(SBINOBJ:.o=.c)

YPBINDSRC = $(YPBINSOBJ:.o=.c)

SRCS = $(BINSRC) $(SBINSRC) $(YPBINDSRC)

.KEEP_STATE:

all: $(BIN) $(SBIN) $(SCRIPT) $(YPSVC) $(VAR)

ypbind: $(YPBINDOBJ)
	$(LINK.c) $(YPBINDOBJ) -o $@ $(LDLIBS)

makedbm : $$@.o yp_getalias.o getlist.o
	$(LINK.c) -o $@ $@.o yp_getalias.o getlist.o $(LDLIBS)

ypalias: yp_getalias.o getlist.o ypalias.o
	-rm $@.o
	$(CC) $(CPPFLAGS) -c -DMAIN $@.c
	$(LINK.c) -o $@ $@.o yp_getalias.o getlist.o $(LDLIBS)

$(BIN) yppoll ypset : $$@.o
	$(LINK.c) $@.o -o $@ $(LDLIBS)

clean:
	rm -f $(OBJS)

clobber:
	rm -f $(OBJECTS) $(ALL)

install: all
	if [ ! -d $(NETSVC) ] ; \
	then \
		mkdir $(NETSVC) ; \
	fi ; \
	if [ ! -d $(NETYP) ] ; \
	then \
		mkdir $(NETYP) ; \
	fi ; \
	$(INS) -f $(BINDIR) ypmatch
	$(INS) -f $(BINDIR) ypcat
	$(INS) -f $(BINDIR) ypwhich
	$(INS) -f $(SBINDIR) ypalias
	$(INS) -f $(SBINDIR) makedbm 
	$(INS) -f $(SBINDIR) yppoll
	$(INS) -f $(SBINDIR) ypset
	$(INS) -f $(SBINDIR) ypinit
	$(INS) -f $(NETYP) ypbind 
	$(INS) -f $(SBINDIR) udpublickey
	if [ ! -d $(VAR) ] ; \
	then \
		mkdir $(VAR) ; \
	fi ; \
	if [ ! -d $(VARYP) ] ; \
	then \
		mkdir $(VARYP) ; \
	fi ; \
	if [ ! -d $(VARYPBIND) ] ; \
	then \
		mkdir $(VARYPBIND) ; \
	fi

depend:
	cp /dev/null x.c
	for i in $(SRCS) ; do \
		(/bin/grep '^#[     ]*include' x.c $$i | sed \
			-e 's,<\(.*\)>,"/usr/include/\1",' \
			-e 's/:[^"]*"\([^"]*\)".*/: \1/' \
			-e 's/\.c/\.o/' >>makedep); done
	echo '/^# DO NOT DELETE THIS LINE/' >eddep
	echo '$$r makedep' >>eddep
	echo 'w' >>eddep
	cp $(MAKEFILE) $(MAKEFILE).bak
	ed - $(MAKEFILE) < eddep
	rm eddep makedep x.c
	echo '# DEPENDENCIES MUST END AT END OF FILE' >> $(MAKEFILE)
	echo '# IF YOU PUT STUFF HERE IT WILL GO AWAY' >> $(MAKEFILE)
	echo '# see make depend above' >> $(MAKEFILE)
 
# DO NOT DELETE THIS LINE -- make depend uses it
# DEPENDENCIES MUST END AT END OF FILE
ypmatch.o: $(ROOT)/usr/include/stdio.h
ypmatch.o: $(ROOT)/usr/include/rpc/rpc.h
ypmatch.o: $(ROOT)/usr/include/rpcsvc/yp_prot.h
ypmatch.o: $(ROOT)/usr/include/rpcsvc/ypclnt.h
ypwhich.o: $(ROOT)/usr/include/stdio.h
ypwhich.o: $(ROOT)/usr/include/ctype.h
ypwhich.o: $(ROOT)/usr/include/rpc/rpc.h
ypwhich.o: yp_b.h
ypwhich.o: $(ROOT)/usr/include/rpcsvc/yp_prot.h
ypwhich.o: $(ROOT)/usr/include/rpcsvc/ypclnt.h
ypwhich.o: ypv2_bind.h
ypcat.o: $(ROOT)/usr/include/stdio.h
ypcat.o: $(ROOT)/usr/include/rpc/rpc.h
ypcat.o: yp_b.h
ypcat.o: $(ROOT)/usr/include/rpcsvc/ypclnt.h
ypcat.o: $(ROOT)/usr/include/rpcsvc/yp_prot.h
makedbm.o: $(ROOT)/usr/include/stdio.h
makedbm.o: $(ROOT)/usr/include/sys/types.h
makedbm.o: $(ROOT)/usr/include/sys/file.h
makedbm.o: $(ROOT)/usr/include/sys/param.h
makedbm.o: $(ROOT)/usr/include/sys/stat.h
makedbm.o: $(ROOT)/usr/include/ctype.h
makedbm.o: $(ROOT)/usr/include/limits.h
makedbm.o: $(ROOT)/usr/include/string.h
makedbm.o: ypdefs.h
makedbm.o: ypsym.h
udpublickey.o: $(ROOT)/usr/include/stdio.h
udpublickey.o: $(ROOT)/usr/include/rpc/rpc.h
udpublickey.o: $(ROOT)/usr/include/rpcsvc/ypclnt.h
udpublickey.o: $(ROOT)/usr/include/sys/file.h
ypalias.o: $(ROOT)/usr/include/stdio.h
ypalias.o: $(ROOT)/usr/include/string.h
ypalias.o: $(ROOT)/usr/include/limits.h
ypalias.o: $(ROOT)/usr/include/sys/types.h
ypalias.o: $(ROOT)/usr/include/sys/statvfs.h
ypalias.o: ypsym.h
yppoll.o: $(ROOT)/usr/include/stdio.h
yppoll.o: $(ROOT)/usr/include/ctype.h
yppoll.o: $(ROOT)/usr/include/rpc/rpc.h
yppoll.o: $(ROOT)/usr/include/rpcsvc/ypclnt.h
yppoll.o: $(ROOT)/usr/include/rpcsvc/yp_prot.h
yppoll.o: yp_b.h
ypset.o: $(ROOT)/usr/include/stdio.h
ypset.o: $(ROOT)/usr/include/ctype.h
ypset.o: $(ROOT)/usr/include/rpc/rpc.h
ypset.o: $(ROOT)/usr/include/rpcsvc/ypclnt.h
ypset.o: yp_b.h
ypset.o: $(ROOT)/usr/include/rpcsvc/yp_prot.h
getlist.o: $(ROOT)/usr/include/stdio.h
getlist.o: ypsym.h
yp_getalias.o: $(ROOT)/usr/include/stdio.h
yp_getalias.o: $(ROOT)/usr/include/string.h
yp_getalias.o: $(ROOT)/usr/include/sys/types.h
yp_getalias.o: $(ROOT)/usr/include/sys/statvfs.h
yp_getalias.o: ypsym.h
openchild.o: $(ROOT)/usr/include/stdio.h
ypmatch.o: $(ROOT)/usr/include/stdio.h
ypmatch.o: $(ROOT)/usr/include/rpc/rpc.h
ypmatch.o: $(ROOT)/usr/include/rpcsvc/yp_prot.h
ypmatch.o: $(ROOT)/usr/include/rpcsvc/ypclnt.h
ypwhich.o: $(ROOT)/usr/include/stdio.h
ypwhich.o: $(ROOT)/usr/include/ctype.h
ypwhich.o: $(ROOT)/usr/include/rpc/rpc.h
ypwhich.o: yp_b.h
ypwhich.o: $(ROOT)/usr/include/rpcsvc/yp_prot.h
ypwhich.o: $(ROOT)/usr/include/rpcsvc/ypclnt.h
ypwhich.o: ypv2_bind.h
ypcat.o: $(ROOT)/usr/include/stdio.h
ypcat.o: $(ROOT)/usr/include/rpc/rpc.h
ypcat.o: yp_b.h
ypcat.o: $(ROOT)/usr/include/rpcsvc/ypclnt.h
ypcat.o: $(ROOT)/usr/include/rpcsvc/yp_prot.h
makedbm.o: $(ROOT)/usr/include/stdio.h
makedbm.o: $(ROOT)/usr/include/sys/types.h
makedbm.o: $(ROOT)/usr/include/sys/file.h
makedbm.o: $(ROOT)/usr/include/sys/param.h
makedbm.o: $(ROOT)/usr/include/sys/stat.h
makedbm.o: $(ROOT)/usr/include/ctype.h
makedbm.o: $(ROOT)/usr/include/limits.h
makedbm.o: $(ROOT)/usr/include/string.h
makedbm.o: ypdefs.h
makedbm.o: ypsym.h
udpublickey.o: $(ROOT)/usr/include/stdio.h
udpublickey.o: $(ROOT)/usr/include/rpc/rpc.h
udpublickey.o: $(ROOT)/usr/include/rpcsvc/ypclnt.h
udpublickey.o: $(ROOT)/usr/include/sys/file.h
ypalias.o: $(ROOT)/usr/include/stdio.h
ypalias.o: $(ROOT)/usr/include/string.h
ypalias.o: $(ROOT)/usr/include/limits.h
ypalias.o: $(ROOT)/usr/include/sys/types.h
ypalias.o: $(ROOT)/usr/include/sys/statvfs.h
ypalias.o: ypsym.h
yppoll.o: $(ROOT)/usr/include/stdio.h
yppoll.o: $(ROOT)/usr/include/ctype.h
yppoll.o: $(ROOT)/usr/include/rpc/rpc.h
yppoll.o: $(ROOT)/usr/include/rpcsvc/ypclnt.h
yppoll.o: $(ROOT)/usr/include/rpcsvc/yp_prot.h
yppoll.o: yp_b.h
ypset.o: $(ROOT)/usr/include/stdio.h
ypset.o: $(ROOT)/usr/include/ctype.h
ypset.o: $(ROOT)/usr/include/rpc/rpc.h
ypset.o: $(ROOT)/usr/include/rpcsvc/ypclnt.h
ypset.o: yp_b.h
ypset.o: $(ROOT)/usr/include/rpcsvc/yp_prot.h
getlist.o: $(ROOT)/usr/include/stdio.h
getlist.o: ypsym.h
yp_getalias.o: $(ROOT)/usr/include/stdio.h
yp_getalias.o: $(ROOT)/usr/include/string.h
yp_getalias.o: $(ROOT)/usr/include/sys/types.h
yp_getalias.o: $(ROOT)/usr/include/sys/statvfs.h
yp_getalias.o: ypsym.h
openchild.o: $(ROOT)/usr/include/stdio.h
# DEPENDENCIES MUST END AT END OF FILE
# IF YOU PUT STUFF HERE IT WILL GO AWAY
# see make depend above
