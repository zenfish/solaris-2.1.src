#
#ident	"@(#)Makefile	1.12	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# lib/librpcsvc/Makefile
#
LIBRARY= librpcsvc.a
VERS = .1
PROTOCOL_DIR= $(ROOT)/usr/include/rpcsvc

OBJECTS= rstat_simple.o rstat_xdr.o rusers_simple.o rusersxdr.o rusers_xdr.o \
	 rwallxdr.o spray_xdr.o klm_prot.o nlm_prot.o sm_inter_xdr.o \
	 bootparam_prot_xdr.o

# include library definitions
include ../Makefile.lib

TXTS=

DERIVED_FILES= bootparam_prot_xdr.c rstat_xdr.c \
	rusers_xdr.c spray_xdr.c klm_prot.c nlm_prot.c sm_inter_xdr.c

CLEANFILES += $(DERIVED_FILES)

CPPFLAGS += -DYP
LINTFLAGS=
LDLIBS= -lnsl -lc

LIBS += $(DYNLIB)

# definitions for install_h target
HDRS= 		$(TXTS)
ROOTHDRDIR=	$(ROOT)/usr/include/rpcsvc
ROOTHDRS=	$(HDRS:%=$(ROOTHDRDIR)/%)

.KEEP_STATE:

all: $(DERIVED_FILES) $(TXTS) $(LIBS)

install: all $(ROOTLIBS) $(ROOTLINKS)

install_h: $(DERIVED_FILES) $(ROOTHDRS)

#
# Rules for building the derived files
#
# Derived files
#
bootparam_prot_xdr.c: $(PROTOCOL_DIR)/bootparam_prot.x
	$(RPCGEN) -c $(PROTOCOL_DIR)/bootparam_prot.x > $@

rstat_xdr.c: $(PROTOCOL_DIR)/rstat.x
	$(RPCGEN) -c $(PROTOCOL_DIR)/rstat.x > $@

rusers_xdr.c: $(PROTOCOL_DIR)/rusers.x
	$(RPCGEN) -c $(PROTOCOL_DIR)/rusers.x > $@

sm_inter_xdr.c: $(PROTOCOL_DIR)/sm_inter.x
	$(RPCGEN) -c $(PROTOCOL_DIR)/sm_inter.x > $@

spray_xdr.c: $(PROTOCOL_DIR)/spray.x
	$(RPCGEN) -c $(PROTOCOL_DIR)/spray.x > $@

klm_prot.c: $(PROTOCOL_DIR)/klm_prot.x
	$(RPCGEN) -c $(PROTOCOL_DIR)/klm_prot.x > $@

nlm_prot.c: $(PROTOCOL_DIR)/nlm_prot.x
	$(RPCGEN) -c $(PROTOCOL_DIR)/nlm_prot.x > $@

# include library targets
include ../Makefile.targ
