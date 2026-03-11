#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)Adm.mk	1.5	92/07/14 SMI"	/* SVr4.0 1.18.1.13	*/

ROOT =
LIB = $(ROOT)/usr/lib
CRONTABS = $(ROOT)/var/spool/cron/crontabs
SYMLINK = :
LIBCRON = $(ROOT)/etc/cron.d
INSDIR = $(ROOT)/etc
TOUCH=touch

CRON_ENT= adm root sys sysadm

CRON_LIB= .proto at.allow cron.allow queuedefs

ETC_SCRIPTS= group ioctl.syscon motd passwd shadow ttysrch

all:	etc_scripts crontab cronlib

crontab: $(CRON_ENT)

cronlib: $(CRON_LIB)

etc_scripts: $(ETC_SCRIPTS)

clean:

clobber: clean

install:
	-mkdir $(ROOT)/var/spool/cron
	-mkdir $(ROOT)/var/spool/crontabs
	-mkdir $(ROOT)/usr/lib/cron
	$(MAKE) -f adm.mk $(ARGS)

adm::
	$(INS) -f $(CRONTABS) -m 644 -g sys -u root adm
	$(CH)-$(TOUCH) 0101000070 $(CRONTABS)/adm

root::
	$(INS) -f $(CRONTABS) -m 644 -g sys -u root root
	$(CH)-$(TOUCH) 0101000070 $(CRONTABS)/root

sys::
	$(INS) -f $(CRONTABS) -m 644 -g sys -u root sys
	$(CH)-$(TOUCH) 0101000070 $(CRONTABS)/sys

sysadm::
	$(INS) -f $(CRONTABS) -m 644 -g sys -u root sysadm
	$(CH)-$(TOUCH) 0101000070 $(CRONTABS)/sysadm

.proto::
	$(INS) -f $(LIBCRON) -m 744 -g sys -u root .proto
	$(CH)-$(TOUCH) 0101000070 $(LIBCRON)/.proto

at.allow::
	$(INS) -f $(LIBCRON) -m 644 -g sys -u root at.allow
	$(CH)-$(TOUCH) 0101000070 $(LIBCRON)/at.allow

cron.allow::
	$(INS) -f $(LIBCRON) -m 644 -g sys -u root cron.allow
	$(CH)-$(TOUCH) 0101000070 $(LIBCRON)/cron.allow

queuedefs::
	$(INS) -f $(LIBCRON) -m 644 -g sys -u root queuedefs
	$(CH)-$(TOUCH) 0101000070 $(LIBCRON)/queuedefs


group::
	$(INS) -f $(INSDIR) -m 644 -g sys -u root group
	$(CH)$(TOUCH) 0101000070 $(INSDIR)/group

ioctl.syscon::
	-if vax;\
	then cd vax;\
	elif sun;\
	then cd sun;\
	elif u3b15;\
	then cd u3b15;\
	elif u3b;\
	then cd u3b;\
	else cd u3b2;\
	fi;\
	$(INS) -f $(INSDIR) -m 644 -g sys -u root ioctl.syscon;\
	$(CH)$(TOUCH) 0101000070 $(INSDIR)/ioctl.syscon

motd::
	-if vax;\
	then cd vax;\
	elif sun4;\
	then cd sun4;\
	elif sun3;\
	then cd sun3;\
	elif u3b15;\
	then cd u3b15;\
	elif u3b;\
	then cd u3b;\
	else cd u3b2;\
	fi;\
	sed 1d motd > ../motd;\
	$(INS) -f $(INSDIR) -m 644 -g sys -u root ../motd;\
	rm -f ../motd

passwd::
	-if vax;\
	then cd vax;\
	elif sun;\
	then cd sun;\
	elif u3b15;\
	then cd u3b15;\
	elif u3b;\
	then cd u3b;\
	else cd u3b2;\
	fi;\
	$(INS) -f $(INSDIR) -m 644 -g sys -u root passwd;\
	$(CH)$(TOUCH) 0101000070 $(INSDIR)/passwd

shadow::
	-if u3b2;\
	then cd u3b2;\
	elif sun;\
	then cd sun;\
	fi;\
	$(INS) -f $(INSDIR) -m 400 -g sys -u root shadow;\
	$(CH)$(TOUCH) 0101000070 $(INSDIR)/shadow

ttysrch::
	$(INS) -f $(INSDIR) -m 644 -g sys -u root ttysrch
	$(CH)$(TOUCH) 0101000070 $(INSDIR)/ttysrch

