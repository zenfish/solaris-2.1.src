#
# ident	"@(#)Makefile	1.3	90/10/11 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/lp/crontab/Makefile
#

include 		../Makefile.lp

ROOTCRONTABS =		$(ROOT)/var/spool/cron/crontabs

PROG =			lp
ROOTCRONTABPROG =	$(PROG:%=$(ROOTCRONTABS)/%)

TXTS =			crontab.mk

OWNER =			root
GROUP =			root
FILEMODE =		444

.KEEP_STATE:

all :			$(TXTS) $(PROG)

install:		all $(ROOTCRONTABPROG)

$(ROOTCRONTABS)/% :	%
			$(INS.file)

clobber clean strip lint:
