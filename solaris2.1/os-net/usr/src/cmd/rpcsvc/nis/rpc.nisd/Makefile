#
# @(#)Makefile	1.9 92/11/19   Copyright 1992 Sun Microsystems Inc.
#
# Makefile for the nis+ daemon
#

# XXX - Temporary until CC can pass the -s flag through.
STRIP = strip

INIT_OBJS= nisinit.o 

LOG_OBJS= nislog.o nis_log_common.o

SRV_OBJS= \
  nis_main.o     nis_ns_proc.o     nis_ib_proc.o     nis_xx_proc.o   \
  nis_db.o       nis_subr_proc.o   nis_log_common.o  yp_ns_proc.o    \
  nis_log_svc.o  nis_service.o

SRCS= \
  nis_main.c        nis_ns_proc.c     nis_ib_proc.c   nis_xx_proc.c   nis_db.c  \
  nis_subr_proc.c   nis_log_common.c  yp_ns_proc.c    nis_cc_main.cc  nisinit.c \
  nis_log_svc.c     nis_service.c

OBJS= $(SRV_OBJS) $(INIT_OBJS) nis_cc_main.o
PROG= nisinit rpc.nisd nislog
DERIVED_FILES= nis_svc.h
CLEANFILES += $(DERIVED_FILES)

include $(SRC)/cmd/Makefile.cmd

PROTOCOL_DIR= $(ROOT)/usr/include/rpcsvc
LDLIBS += -lnsl

.KEEP_STATE:

all: $(DERIVED_FILES) $(PROG)

install: all $(ROOTUSRSBINPROG)

clean:
	$(RM) $(OBJS) $(CLEANFILES)

#
# Explicit link rules for the actual programs to get around the C++
# situation.
#
nislog: $(LOG_OBJS)
	$(LINK.c) -o $@ $(LOG_OBJS) $(LDLIBS)
	$(POST_PROCESS)

nisinit: $(INIT_OBJS)
	$(LINK.c) -o $@ $(INIT_OBJS) $(LDLIBS)
	$(POST_PROCESS)

# XXX - Strip is temporary until CC can pass the -s flag through.
rpc.nisd: $(SRV_OBJS) nis_cc_main.o
	$(LINK.cc) -Bdynamic -o $@ nis_cc_main.o $(SRV_OBJS) -lc -ldl -lintl -lw $(LDLIBS) -lnisdb -Bstatic
	$(CH)$(STRIP) $@
	$(POST_PROCESS)

#
# Rules for building the derived files :
#
nis_svc.h: $(PROTOCOL_DIR)/nis.x $(PROTOCOL_DIR)/nis_object.x
	$(RPCGEN) -C -h $(PROTOCOL_DIR)/nis.x |\
	sed -n -e '/EDIT_START/,$$ p' |\
	sed -e 's/_2_svc/_svc/' |\
	sed -e 's/_3_svc/_svc/' |\
	sed -e 's/_3/_clnt/' |\
	sed -e 's/_2/_clnt/' >nis_svc.h

include $(SRC)/cmd/Makefile.targ
