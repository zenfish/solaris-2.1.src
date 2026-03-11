#
# ident	"@(#)Makefile	1.9	90/11/14 SMI"	/* SVr4.0 1.13	*/
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp/lib/lpNet/Makefile
#

LIBRARY	=	liblpNet.a

XDROBJS =	xdrMsgs.o	\
		_xdrMsgs.o

OBJECTS =	networkMgmt.o	\
		_networkMgmt.o	\
		errorMgmt.o	\
		logMgmt.o	\
		mpipes.o	\
		lists.o		\
		memdup.o	\
		$(XDROBJS)

LPINC =		../../include

XDRSRCS =	$(XDROBJS:%.o=%.c)
XDRHDRS =	$(XDROBJS:%.o=$(LPINC)/%.h)

# CLEANFILES =	$(XDRSRCS)

RPCGEN	=	rpcgen -DRPCGEN

include		../../../../lib/Makefile.lib

CPPFLAGS =	-I$(LPINC) $(CPPFLAGS.master)

TXTS =		lpNet.mk $(XDROBJS:.o=.x)

.KEEP_STATE:

all install :	$(TXTS) $(LIBS)

strip lint :

include		../../../../lib/Makefile.targ

#$(XDROBJS) :	$$(@:%.o=$(LPINC)/%.h)

#$(XDRSRC) :	$$(@:%.c=%.x)
#		$(RM) $@
#		echo "#""ident\t\"@(#)lp:lib/lpNet/Makefile	1.10\"" > $@
#		$(RPCGEN) -c $(@:%.c=%.x)  >> $@

#$(XDRHDRS) :	$$(@:$(LPINC)/%.h=%.x)
#		$(RM) $@
#		echo "#""ident\t\"@(#)lp:lib/lpNet/Makefile	1.10\"" > $@
#		$(RPCGEN) -h $(@:%.h=%.x)  >> $@
