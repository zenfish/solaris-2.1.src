#
# devices/Makefile
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
#ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
#	This makefile populates the minimal set of configuration
#	independent special nodes and links required to boot an
#	initial system. Configuration specific devices (such as
#	disks) are not created.
#

#
#	Include common rules.
#
include $(SRC)/Makefile.master

#
#	Define the module and object file sets.
#
MKNOD		= mknod

FILEMODE	= 644
OWNER		= root
GROUP		= sys

ROOTDEV		= $(ROOT)/dev
ROOTDEVSAD	= $(ROOTDEV)/sad

DEVICES		= devices
ROOTDEVICES	= $(ROOT)/$(DEVICES)
DEVPSEUDO	= $(DEVICES)/pseudo
ROOTPSEUDO	= $(ROOT)/$(DEVPSEUDO)

#
#	If not root, only create the directories.
#
PSEUDO_DEVS	=
$(CH)PSEUDO_DEVS= pseudo_devices
DEV_LINKS	=
$(CH)DEV_LINKS	= dev_links

#
#	Nothing to do for all, clean, or clobber; nothing to track.
#
.KEEP_STATE:

all clean clobber:

#
#	Default build targets.
#
$(ROOTDEVICES) $(ROOTDEV):
	$(INS.dir)

$(ROOTPSEUDO):	$(ROOTDEVICES)
	$(INS.dir)

$(ROOTDEVSAD):	$(ROOTDEV)
	$(INS.dir)

#
#	Creat installation directories and (if ROOT) create the device
#	nodes and links.
#
install: $(ROOTPSEUDO) $(ROOTDEV) $(ROOTDEVSAD) $(PSEUDO_DEVS) $(DEV_LINKS)

#
# I don't know a better way to do this because of the way make deals with
# `:' character, in names, escaped or otherwise...
#
# I consider it a bug that the entries for le and ie are in this list.
#
# le and ie, although clone, streams drivers reflect the physical hardware
# configuration of the machine.
#
#
pseudo_devices:
	@-$(RM) $(ROOTPSEUDO)/cn:console
	$(MKNOD) $(ROOTPSEUDO)/cn:console c 0 0
	$(CHMOD) 0620 $(ROOTPSEUDO)/cn:console
	$(CHOWN) root $(ROOTPSEUDO)/cn:console
	$(CHGRP) tty $(ROOTPSEUDO)/cn:console
	@-$(RM) $(ROOTPSEUDO)/cn:syscon
	$(MKNOD) $(ROOTPSEUDO)/cn:syscon c 0 0
	$(CHMOD) 0620 $(ROOTPSEUDO)/cn:syscon
	$(CHOWN) root $(ROOTPSEUDO)/cn:syscon
	$(CHGRP) tty $(ROOTPSEUDO)/cn:syscon
	@-$(RM) $(ROOTPSEUDO)/cn:systty
	$(MKNOD) $(ROOTPSEUDO)/cn:systty c 0 0
	$(CHMOD) 0620 $(ROOTPSEUDO)/cn:systty
	$(CHOWN) root $(ROOTPSEUDO)/cn:systty
	$(CHGRP) tty $(ROOTPSEUDO)/cn:systty
	@-$(RM) $(ROOTPSEUDO)/clone:ie
	$(MKNOD) $(ROOTPSEUDO)/clone:ie c 11 63
	$(CHMOD) 0666 $(ROOTPSEUDO)/clone:ie
	$(CHOWN) root $(ROOTPSEUDO)/clone:ie
	$(CHGRP) sys $(ROOTPSEUDO)/clone:ie
	@-$(RM) $(ROOTPSEUDO)/clone:ip
	$(MKNOD) $(ROOTPSEUDO)/clone:ip c 11 3
	$(CHMOD) 0666 $(ROOTPSEUDO)/clone:ip
	$(CHOWN) root $(ROOTPSEUDO)/clone:ip
	$(CHGRP) sys $(ROOTPSEUDO)/clone:ip
	@-$(RM) $(ROOTPSEUDO)/clone:ticlts
	$(MKNOD) $(ROOTPSEUDO)/clone:ticlts c 11 7 
	$(CHMOD) 0666 $(ROOTPSEUDO)/clone:ticlts
	$(CHOWN) root $(ROOTPSEUDO)/clone:ticlts
	$(CHGRP) sys $(ROOTPSEUDO)/clone:ticlts
	@-$(RM) $(ROOTPSEUDO)/clone:ticots
	$(MKNOD) $(ROOTPSEUDO)/clone:ticots c 11 8
	$(CHMOD) 0666 $(ROOTPSEUDO)/clone:ticots
	$(CHOWN) root $(ROOTPSEUDO)/clone:ticots
	$(CHGRP) sys $(ROOTPSEUDO)/clone:ticots
	@-$(RM) $(ROOTPSEUDO)/clone:ticotsord
	$(MKNOD) $(ROOTPSEUDO)/clone:ticotsord c 11 9 
	$(CHMOD) 0666 $(ROOTPSEUDO)/clone:ticotsord
	$(CHOWN) root $(ROOTPSEUDO)/clone:ticotsord
	$(CHGRP) sys $(ROOTPSEUDO)/clone:ticotsord
	@-$(RM) $(ROOTPSEUDO)/clone:udp
	$(MKNOD) $(ROOTPSEUDO)/clone:udp c 11 41
	$(CHMOD) 0666 $(ROOTPSEUDO)/clone:udp
	$(CHOWN) root $(ROOTPSEUDO)/clone:udp
	$(CHGRP) sys $(ROOTPSEUDO)/clone:udp
	@-$(RM) $(ROOTPSEUDO)/clone:le
	$(MKNOD) $(ROOTPSEUDO)/clone:le c 11 40
	$(CHMOD) 0666 $(ROOTPSEUDO)/clone:le
	$(CHOWN) root $(ROOTPSEUDO)/clone:le
	$(CHGRP) sys $(ROOTPSEUDO)/clone:le
	@-$(RM) $(ROOTPSEUDO)/ksyms:ksyms
	$(MKNOD) $(ROOTPSEUDO)/ksyms:ksyms c 72 0
	$(CHMOD) 0666 $(ROOTPSEUDO)/ksyms:ksyms
	$(CHOWN) root $(ROOTPSEUDO)/ksyms:ksyms
	$(CHGRP) sys $(ROOTPSEUDO)/ksyms:ksyms
	@-$(RM) $(ROOTPSEUDO)/log:conslog
	$(MKNOD) $(ROOTPSEUDO)/log:conslog c 21 0
	$(CHMOD) 0666 $(ROOTPSEUDO)/log:conslog
	$(CHOWN) root $(ROOTPSEUDO)/log:conslog
	$(CHGRP) sys $(ROOTPSEUDO)/log:conslog
	@-$(RM) $(ROOTPSEUDO)/log:log
	$(MKNOD) $(ROOTPSEUDO)/log:log c 21 5
	$(CHMOD) 0640 $(ROOTPSEUDO)/log:log
	$(CHOWN) root $(ROOTPSEUDO)/log:log
	$(CHGRP) sys $(ROOTPSEUDO)/log:log
	@-$(RM) $(ROOTPSEUDO)/mm:kmem
	$(MKNOD) $(ROOTPSEUDO)/mm:kmem c 13 1
	$(CHMOD) 0640 $(ROOTPSEUDO)/mm:kmem
	$(CHOWN) root $(ROOTPSEUDO)/mm:kmem
	$(CHGRP) sys $(ROOTPSEUDO)/mm:kmem
	@-$(RM) $(ROOTPSEUDO)/mm:mem
	$(MKNOD) $(ROOTPSEUDO)/mm:mem c 13 0
	$(CHMOD) 0640 $(ROOTPSEUDO)/mm:mem
	$(CHOWN) root $(ROOTPSEUDO)/mm:mem
	$(CHGRP) sys $(ROOTPSEUDO)/mm:mem
	@-$(RM) $(ROOTPSEUDO)/mm:null
	$(MKNOD) $(ROOTPSEUDO)/mm:null c 13 2
	$(CHMOD) 0666 $(ROOTPSEUDO)/mm:null
	$(CHOWN) root $(ROOTPSEUDO)/mm:null
	$(CHGRP) sys $(ROOTPSEUDO)/mm:null
	@-$(RM) $(ROOTPSEUDO)/mm:zero
	$(MKNOD) $(ROOTPSEUDO)/mm:zero c 13 12
	$(CHMOD) 0666 $(ROOTPSEUDO)/mm:zero
	$(CHOWN) root $(ROOTPSEUDO)/mm:zero
	$(CHGRP) sys $(ROOTPSEUDO)/mm:zero
	@-$(RM) $(ROOTPSEUDO)/sad:admin
	$(MKNOD) $(ROOTPSEUDO)/sad:admin c 12 1
	$(CHMOD) 0600 $(ROOTPSEUDO)/sad:admin
	$(CHOWN) root $(ROOTPSEUDO)/sad:admin
	$(CHGRP) sys $(ROOTPSEUDO)/sad:admin
	@-$(RM) $(ROOTPSEUDO)/sad:user
	$(MKNOD) $(ROOTPSEUDO)/sad:user c 12 0
	$(CHMOD) 0666 $(ROOTPSEUDO)/sad:user
	$(CHOWN) root $(ROOTPSEUDO)/sad:user
	$(CHGRP) sys $(ROOTPSEUDO)/sad:user
	@-$(RM) $(ROOTPSEUDO)/sy:tty
	$(MKNOD) $(ROOTPSEUDO)/sy:tty c 22 0
	$(CHMOD) 0666 $(ROOTPSEUDO)/sy:tty
	$(CHOWN) root $(ROOTPSEUDO)/sy:tty
	$(CHGRP) tty $(ROOTPSEUDO)/sy:tty
	@-$(RM) $(ROOTPSEUDO)/wc:wscons
	$(MKNOD) $(ROOTPSEUDO)/wc:wscons c 15 0
	$(CHMOD) 0600 $(ROOTPSEUDO)/wc:wscons
	$(CHOWN) root $(ROOTPSEUDO)/wc:wscons
	$(CHGRP) sys $(ROOTPSEUDO)/wc:wscons

dev_links:
	@-$(RM) $(ROOTDEV)/console
	$(SYMLINK) ../$(DEVPSEUDO)/cn:console $(ROOTDEV)/console;
	@-$(RM) $(ROOTDEV)/syscon
	$(SYMLINK) ../$(DEVPSEUDO)/cn:syscon $(ROOTDEV)/syscon;
	@-$(RM) $(ROOTDEV)/systty
	$(SYMLINK) ../$(DEVPSEUDO)/cn:systty $(ROOTDEV)/systty;
	@-$(RM) $(ROOTDEV)/ie
	$(SYMLINK) ../$(DEVPSEUDO)/clone:ie $(ROOTDEV)/ie
	@-$(RM) $(ROOTDEV)/ip
	$(SYMLINK) ../$(DEVPSEUDO)/clone:ip $(ROOTDEV)/ip
	@-$(RM) $(ROOTDEV)/udp
	$(SYMLINK) ../$(DEVPSEUDO)/clone:udp $(ROOTDEV)/udp
	@-$(RM) $(ROOTDEV)/le
	$(SYMLINK) ../$(DEVPSEUDO)/clone:le $(ROOTDEV)/le
	@-$(RM) $(ROOTDEV)/ksyms
	$(SYMLINK) ../$(DEVPSEUDO)/ksyms:ksyms $(ROOTDEV)/ksyms
	@-$(RM) $(ROOTDEV)/conslog
	$(SYMLINK) ../$(DEVPSEUDO)/log:conslog $(ROOTDEV)/conslog
	@-$(RM) $(ROOTDEV)/log
	$(SYMLINK) ../$(DEVPSEUDO)/log:log $(ROOTDEV)/log
	@-$(RM) $(ROOTDEV)/kmem
	$(SYMLINK) ../$(DEVPSEUDO)/mm:kmem $(ROOTDEV)/kmem;
	@-$(RM) $(ROOTDEV)/mem
	$(SYMLINK) ../$(DEVPSEUDO)/mm:mem $(ROOTDEV)/mem;
	@-$(RM) $(ROOTDEV)/null
	$(SYMLINK) ../$(DEVPSEUDO)/mm:null $(ROOTDEV)/null;
	@-$(RM) $(ROOTDEV)/zero
	$(SYMLINK) ../$(DEVPSEUDO)/mm:zero $(ROOTDEV)/zero;
	@-$(RM) $(ROOTDEVSAD)/admin
	$(SYMLINK) ../../$(DEVPSEUDO)/sad:admin $(ROOTDEVSAD)/admin;
	@-$(RM) $(ROOTDEVSAD)/user
	$(SYMLINK) ../../$(DEVPSEUDO)/sad:user $(ROOTDEVSAD)/user;
	@-$(RM) $(ROOTDEV)/ticlts
	$(SYMLINK) ../$(DEVPSEUDO)/clone:ticlts $(ROOTDEV)/ticlts;
	@-$(RM) $(ROOTDEV)/ticots
	$(SYMLINK) ../$(DEVPSEUDO)/clone:ticots $(ROOTDEV)/ticots;
	@-$(RM) $(ROOTDEV)/ticotsord
	$(SYMLINK) ../$(DEVPSEUDO)/clone:ticotsord $(ROOTDEV)/ticotsord;
	@-$(RM) $(ROOTDEV)/tty
	$(SYMLINK) ../$(DEVPSEUDO)/sy:tty $(ROOTDEV)/tty;
