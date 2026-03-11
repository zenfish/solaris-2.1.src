#
#ident	"@(#)Makefile	1.7	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

ETCFILES= ioctl.syscon passwd shadow motd

include ../../Makefile.cmd

ROOTETCFILES= $(ETCFILES:%=$(ROOTETC)/%)

FILEMODE= 0644
TOUCHTIME= 0101000070
OWNER= root
GROUP= sys

$(ROOTETC)/shadow :=	FILEMODE =	400

.KEEP_STATE:

all: $(ETCFILES)

install: all $(ROOTETCFILES)

TOUCHIT=
$(CH)TOUCHIT= ; $(TOUCH) $(TOUCHTIME) $@

$(CH)$(ROOTETCFILES) := INS.file += $(TOUCHIT)

clean:

lint:

clobber:

motd:	FRC
	@-$(ECHO) "rebuilding motd"
	@$(RELEASE_BUILD)-$(ECHO) "Sun Microsystems Inc.\tSunOS $(RELEASE)\t$(VERSION)\t$(RELEASE_DATE)" > motd
	@$(NOT_RELEASE_BUILD)-$(ECHO) "Sun Microsystems Inc.\tSunOS $(RELEASE)\t$(VERSION)\t`date +'%h. %d, 19%y'`" > motd
	@$(NOT_RELEASE_BUILD)-$(ECHO) $(DEV_CM) | sed -e "s/@(#)//" >> motd

clean:

lint:

clobber:
	$(RM) motd

FRC:
