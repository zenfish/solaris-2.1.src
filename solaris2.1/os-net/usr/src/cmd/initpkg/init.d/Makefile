#
#ident	"@(#)Makefile	1.13	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

include		../../Makefile.cmd

PROG=	ANNOUNCE MOUNTFSYS README RMTMPFILES adv cron disks \
	fumounts mkdtab nfs.client nfs.server rfs rpc rumounts sysetup \
	syslog uucp rootusr standardmounts drvconfig devlinks buildmnttab

TXTS= mk.init.d.sh autoconfig

ROOTETCINITD=		$(ROOTETC)/init.d
ROOTETCINITDPROG=	$(PROG:%=$(ROOTETCINITD)/%)

DIRS=	$(ROOTETCINITD) \
	$(ROOTETC)/rcS.d \
	$(ROOTETC)/rc0.d \
	$(ROOTETC)/rc1.d \
	$(ROOTETC)/rc2.d \
	$(ROOTETC)/rc3.d

DIRMODE = 0755
FILEMODE = 0744
$(ROOTETCINITD)/README := FILEMODE = 0644
OWNER = root
GROUP = sys

.KEEP_STATE:

all:		$(PROG) $(TXTS)

$(DIRS):
		$(INS.dir)

$(ROOTETCINITD)/%:	%
		$(INS.file)

install:	all $(DIRS) $(ROOTETCINITDPROG)

lint:

clean:

clobber:
