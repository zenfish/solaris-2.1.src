#
#ident	"@(#)Makefile	1.2	90/04/19 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# lib/libns/Makefile
#
LIBRARY= libns.a

OBJECTS=   \
astoa.o        attconnect.o   canon.o        getoken.o      ind_data.o  \
logmalloc.o    negotiate.o    netname.o      ns_comm.o      ns_dfinfo.o  \
ns_errlist.o   ns_error.o     ns_findp.o     ns_getaddr.o   ns_getblock.o  \
ns_info.o      ns_initaddr.o  ns_sendpass.o  ns_syntax.o    ns_verify.o  \
nsblock.o      nslog.o        nsports.o      nsquery.o	    nsrports.o  \
rfrcv.o        rfrequest.o    rfs_up.o       rtoken.o       stoa.o  \
swtab.o        uidmap.o

# include library definitions
include ../Makefile.lib

# LIBS += $(LINTLIB) . . . later

$(LINTLIB):= CPPFLAGS= -DLOGGING $(CPPFLAGS.master)
$(LIBRARY):= CPPFLAGS= -DLOGGING -DLOGMALLOC -Dsparc $(CPPFLAGS.master)

.KEEP_STATE:

all: $(TXTS) $(LIBS)

install: all $(ROOTLIBS)

# include library targets
include ../Makefile.targ
