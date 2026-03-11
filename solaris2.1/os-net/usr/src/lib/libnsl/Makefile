#
#ident	"@(#)Makefile	1.26	92/12/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# lib/libnsl/Makefile
#
LIBRARY= libnsl.a
VERS = .1
PROTOCOL_DIR= $(ROOT)/usr/include/rpcsvc

# objects are listed by source directory

# Please note that
# the contents of these two files change if make is first called with
# EXPORT_SRC. Not only that, but more interestingly, the contents of the
# *source* files change as the source for the stubs overwrites the *source*
# for the real `interesting' files. All real files are replaced with stubs.
#
# NEVER, BUT NEVER, EXECUTE THE EXPORT_SRC TARGET UNDER NSE!
#
DES_SOURCE=	des/des_crypt.c des/des_soft.c
EXPORT_DES_SRC=	
DES=		des_crypt.o des_soft.o

DIAL= dial.o

# DIALOBJS are not used at all, they were listed as dependencies
# for dial.o under dial/dial.mk. All these .c files are included
# in dial.c. All weird !

DIALOBJS= \
callers.o    conn.o       dkbreak.o    dkdial.o  \
dkerr.o      dkminor.o    dtnamer.o    getargs.o    interface.o  line.o  \
stoa.o       strecpy.o    strsave.o    sysfiles.o   ulockf.o     uucpdefs.o

NETDIR= netdir.o

NETSELECT= netselect.o

NSL=  \
__calloc_def.o  __close_def.o   __errno_def.o   __fcntl_def.o   __free_def.o  \
__getmsg_def.o  __getpmsg_df.o  __ioctl_def.o   __memcpy_def.o  __open_def.o  \
__patch.o       __perror_def.o  __putmsg_def.o  __putpmsg_df.o  __sigset_def.o \
__strlen_def.o  __ulimit_def.o  __write_def.o   _conn_util.o    _data.o  \
_data2.o        _dummy.o        _errlst.o       _utility.o      t_accept.o  \
t_alloc.o       t_bind.o        t_close.o       t_connect.o     t_error.o  \
t_free.o        t_getinfo.o     t_getname.o     t_getstate.o    t_listen.o  \
t_look.o        t_open.o        t_optmgmt.o     t_rcv.o         t_rcvconnect.o \
t_rcvdis.o      t_rcvrel.o      t_rcvudata.o    t_rcvuderr.o    t_snd.o  \
t_snddis.o      t_sndrel.o      t_sndudata.o    t_sync.o        t_unbind.o

RPC=  \
auth_des.o      auth_none.o     auth_sys.o      authdes_prot.o  authsys_prot.o \
clnt_bcast.o    clnt_bsoc.o     clnt_dg.o       clnt_generic.o  clnt_perror.o  \
clnt_raw.o      clnt_simple.o   clnt_vc.o       getdname.o \
gethostent.o    gethost_switch.o gethostname.o  auth_time.o \
getrpcent.o     inet_ntoa.o     key_call.o  \
key_prot.o      netname.o       netnamer.o      openchild.o     pmap_clnt.o  \
pmap_prot.o     port.o          rpc_callmsg.o   rpc_comdata.o   rpc_generic.o \
rpc_prot.o      rpc_soc.o       rpcb_clnt.o     rpcb_prot.o     rpcdname.o  \
rtime_tli.o     svc.o           svc_auth.o      svc_auth_sys.o  svc_dg.o  \
svc_generic.o   svc_raw.o       svc_run.o       svc_simple.o    svc_vc.o  \
svcauth_des.o   svcdesname.o    xdr.o           xdr_array.o     xdr_float.o  \
xdr_mem.o       xdr_rec.o       xdr_refer.o     xdr_sizeof.o    xdr_stdio.o \
ti_opts.o       svid_funcs.o    rpcb_st_xdr.o   rpc_sel2poll.o  rpc_td.o \
rpc_trace.o

SAF= checkver.o  doconfig.o

YP=  \
dbm.o           yp_all.o        yp_b_clnt.o     yp_b_xdr.o      yp_bind.o  \
yp_enum.o       yp_master.o     yp_match.o      yp_order.o      yp_update.o \
yperr_string.o  yp_xdr.o        ypprot_err.o    ypupd.o 

NIS_GEN=  \
nislib.o          nis_callback.o   nis_xdr.o      nis_subr.o     nis_names.o  \
nis_cback_xdr.o   print_obj.o      nis_perror.o   nis_groups.o   nis_tags.o   \
nis_misc.o        nis_lookup.o     nis_rpc.o      nis_clnt.o	 nis_cast.o   \
nis_hash.o

NIS_CACHE=  \
cache_clnt.o     cache_getclnt.o   client_cache.o            client_search.o  \
util.o           local_cache.o     client_cache_interface.o  dircache.o       \
dircache_lock.o  cold_start.o      cache_entry.o             externs.o        \
md5.o

NIS= $(NIS_GEN) $(NIS_CACHE)

RPC_DERIVED_FILES= \
	rpc/key_prot.c

GEN_DERIVED_FILES= \
	nis/gen/nis_clnt.h      \
	nis/gen/nis_clnt.c	\
	nis/gen/nis_xdr.c       \
	nis/gen/nis_cback_xdr.c

CACHE_DERIVED_FILES= \
	nis/cache/cache_clnt.c

DERIVED_FILES= $(GEN_DERIVED_FILES) $(CACHE_DERIVED_FILES) $(RPC_DERIVED_FILES)

#
# Make sure they get cleaned when necessary
#
CLEANFILES += $(DERIVED_FILES)

KEY= publickey.o xcrypt.o


OBJECTS= $(DES) $(DIAL) $(NETDIR) $(NETSELECT) $(NSL) $(RPC) $(SAF) $(YP) \
	 $(NIS) $(KEY)

# libnsl build rules
objs/%.o profs/%.o pics/%.o: des/%.c
	$(COMPILE.c)  -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: dial/%.c
	$(COMPILE.c)  -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: netdir/%.c
	$(COMPILE.c)  -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: netselect/%.c
	$(COMPILE.c)  -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: nsl/%.c
	$(COMPILE.c) -DNO_IMPORT  -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: rpc/%.c
	$(COMPILE.c) -DPORTMAP -DNIS  -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: saf/%.c
	$(COMPILE.c)  -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: yp/%.c
	$(COMPILE.c)   -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: key/%.c
	$(COMPILE.c)  -o $@ $<
	$(POST_PROCESS_O)

objs/%.o pics/%.o profs/%.o: nis/gen/%.c nis/gen/nis_clnt.h
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

objs/%.o pics/%.o profs/%.o: nis/cache/%.c nis/gen/nis_clnt.h
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

objs/%.o pics/%.o profs/%.o: nis/cache/%.cc nis/gen/nis_clnt.h
	$(COMPILE.cc) -o $@ $<
	$(POST_PROCESS_O)

# include library definitions
include ../Makefile.lib

CPPFLAGS += -D_REENTRANT

LIBS += $(DYNLIB)

LDLIBS = -ldl -lc -lintl

TXTS += des/des.mk dial/dial.mk netdir/netdir.mk netselect/netselect.mk  \
	nsl/nsl.mk rpc/rpc.mk saf/saf.mk yp/yp.mk \
	dial/dk.h dial/uucp.h dial/sysexits.h dial/parms.h dial/sysfiles.h

RPCGEN += -C


.KEEP_STATE:

all: $(DERIVED_FILES) txts $(EXPORT_DES_SRC) $(LIBS)

txts: $(TXTS)

install: all $(ROOTLIBS) $(ROOTLINKS)

#
# Rules for building the derived files
#
# Derived header files
#
nis/gen/nis_clnt.h: $(PROTOCOL_DIR)/nis.x
	$(RPCGEN) -C -h $(PROTOCOL_DIR)/nis.x |\
	sed -n -e '/EDIT_START/,$$ p' |\
	sed -e 's/_3_svc/_svc/' |\
	sed -e 's/_3/_clnt/' > $@
#
# Derived source files
#
nis/gen/nis_clnt.c: $(PROTOCOL_DIR)/nis.x
	$(RPCGEN) -l $(PROTOCOL_DIR)/nis.x |\
	sed -e 's/_3/_clnt/' |\
	sed -e 's!\"$(PROTOCOL_DIR)/nis.h\"!\<rpcsvc/nis.h\>!' > $@
 
nis/gen/nis_xdr.c: $(PROTOCOL_DIR)/nis.x
	$(RPCGEN) -c $(PROTOCOL_DIR)/nis.x |\
	sed -e 's!\"$(PROTOCOL_DIR)/nis.h\"!\<rpcsvc/nis.h\>!' > $@

nis/gen/nis_cback_xdr.c: $(PROTOCOL_DIR)/nis_callback.x
	$(RPCGEN) -c $(PROTOCOL_DIR)/nis_callback.x |\
	sed -e 's!\"$(PROTOCOL_DIR)/nis_callback.h\"!\<rpcsvc/nis_callback.h\>!' > $@

nis/cache/cache_clnt.c: $(PROTOCOL_DIR)/nis_cache.x 
	$(RPCGEN) -l $(PROTOCOL_DIR)/nis_cache.x |\
        sed -e 's!\"$(PROTOCOL_DIR)/nis_cache.h\"!<rpcsvc/nis_cache.h>!' > $@

rpc/key_prot.c: $(PROTOCOL_DIR)/key_prot.x
	$(RPCGEN) -c $(PROTOCOL_DIR)/key_prot.x |\
        sed -e 's!"$(PROTOCOL_DIR)/key_prot.h"!<rpc/key_prot.h>!' > $@

# include library targets
include ../Makefile.targ

