#
#ident	"@(#)Makefile	1.15	92/08/03 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# uts/common/rpc/Makefile
#
# include global definitions
include ../../../Makefile.master

RPCHDRS=pmap_prot.x	  rpcb_prot.x \
	rpc.h		  des_crypt.h		auth.h  \
	auth_des.h	  auth_kerb.h		auth_sys.h	auth_unix.h \
	clnt.h		  clnt_soc.h		kerb_private.h	key_prot.h \
	nettype.h	  pmap_clnt.h		pmap_prot.h	pmap_rmt.h  \
	raw.h		  rpc_com.h		rpc_msg.h	rpcb_clnt.h \
	rpcb_prot.h	  rpcent.h		svc.h		svc_auth.h \
	svc_soc.h	  types.h		xdr.h	trace.h \
	rac.h

RPCSVCHDRS=key_prot.x

# derived files are also listed above
DERIVED_FILES = key_prot.h pmap_prot.h rpcb_prot.h

RPCDIRS= $(ROOT)/usr/include/rpc
RPCSVCDIRS= $(ROOT)/usr/include/rpcsvc

ROOTHDRS= $(RPCHDRS:%=$(RPCDIRS)/%) $(RPCSVCHDRS:%=$(RPCSVCDIRS)/%)

$(RPCDIRS)/%: %
	$(INS.file)

$(RPCSVCDIRS)/%: %
	$(INS.file)

.KEEP_STATE:

install_h: all_h $(RPCDIRS) $(RPCSVCDIRS) $(ROOTHDRS)

# all_h permits derived headers to be built here in the uts source area
# for the kernel to reference, without going so far as to install them.
#
all_h: $(DERIVED_FILES)

clean:
	$(RM) $(DERIVED_FILES)

$(RPCDIRS):
	$(INS.dir)

$(RPCSVCDIRS):
	$(INS.dir)

key_prot.h: key_prot.x
	$(RPCGEN) -C -h key_prot.x > $@

pmap_prot.h: pmap_prot.x
	$(RPCGEN) -h pmap_prot.x > $@

rpcb_prot.h: rpcb_prot.x
	$(RPCGEN) -h rpcb_prot.x > $@
