#
#ident	"@(#)Makefile	1.14	92/07/14 SMI"	/* 	*/
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

FSTYPE=		nfs
TYPEPROG=	automount
ATTMK=		$(TYPEPROG)

include		../../Makefile.fstype

MAPS=		auto_master auto_home
OTHERINSTALL=	$(MAPS:%=$(ROOTETC)/%)
$(OTHERINSTALL)	:= OWNER=root

OBJS=	nfs_prot.o nfs_server.o nfs_trace.o nfs_cast.o \
	auto_main.o auto_look.o auto_proc.o auto_node.o \
	auto_mount.o auto_all.o \
	mountxdr.o ns.o bindresvport.o xdr_nlm.o
SRCS=	$(OBJS:%.o=%.c)
XFILE=  $(ROOT)/usr/include/rpcsvc/nfs_prot.x
CPPFLAGS += -DNISOLD -DNISPLUS
LDLIBS += -lnsl -lintl

$(TYPEPROG):	$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

lint:	lint_SRCS

clean:     
	$(RM) $(OBJS) nfs_prot.c 

nfs_prot.c: $(XFILE)
	rpcgen -c $(XFILE) -o $@

all:		$(TYPEPROG) 	$(MAPS)
install:	$(TYPEPROG)	$(OTHERINSTALL)

