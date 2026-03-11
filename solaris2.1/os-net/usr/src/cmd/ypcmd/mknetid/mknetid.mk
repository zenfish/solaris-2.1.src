#
#ident	"@(#)mknetid.mk	1.4	92/07/14 SMI"	/* SMI4.1 1.2 */
#

include ../../Makefile.cmd

LDLIBS += -lnsl

SRCS = mknetid.c getname.c 
OBJS = $(SRCS:.c=.o)

MAKEFILE = mknetid.mk

all: mknetid

mknetid: $(OBJS)
	$(LINK.c) $(OBJS) -o mknetid $(LDLIBS)

lint:
	lint $(SRCS)

clean: 
	rm -f $(OBJS)

clobber: 
	rm -f mknetid $(OBJS)

install: mknetid
	install -f $(ROOT)/usr/sbin mknetid 
depend:
	cp /dev/null x.c
	for i in $(SRCS) ; do \
		(/bin/grep '^#[     ]*include' x.c $$i | sed \
			-e 's,<\(.*\)>,"/usr/include/\1",' \
			-e 's/:[^"]*"\([^"]*\)".*/: \1/' \
			-e 's/\.c/\.o/' >>makedep); done
	echo '/^# DO NOT DELETE THIS LINE/' >eddep
	echo '$$r makedep' >>eddep
	echo 'w' >>eddep
	cp $(MAKEFILE) $(MAKEFILE).bak
	ed - $(MAKEFILE) < eddep
	rm eddep makedep x.c
	echo '# DEPENDENCIES MUST END AT END OF FILE' >> $(MAKEFILE)
	echo '# IF YOU PUT STUFF HERE IT WILL GO AWAY' >> $(MAKEFILE)
	echo '# see make depend above' >> $(MAKEFILE)
 
# DO NOT DELETE THIS LINE -- make depend uses it
mknetid.o: $(ROOT)/usr/include/stdio.h
mknetid.o: $(ROOT)/usr/include/pwd.h
mknetid.o: $(ROOT)/usr/include/limits.h
mknetid.o: $(ROOT)/usr/include/sys/param.h
mknetid.o: $(ROOT)/usr/include/rpc/rpc.h
mknetid.o: $(ROOT)/usr/include/rpc/key_prot.h
getname.o: $(ROOT)/usr/include/stdio.h
getname.o: $(ROOT)/usr/include/string.h
mknetid.o: $(ROOT)/usr/include/stdio.h
mknetid.o: $(ROOT)/usr/include/pwd.h
mknetid.o: $(ROOT)/usr/include/limits.h
mknetid.o: $(ROOT)/usr/include/sys/param.h
mknetid.o: $(ROOT)/usr/include/rpc/rpc.h
mknetid.o: $(ROOT)/usr/include/rpc/key_prot.h
getname.o: $(ROOT)/usr/include/stdio.h
getname.o: $(ROOT)/usr/include/string.h
# DEPENDENCIES MUST END AT END OF FILE
# IF YOU PUT STUFF HERE IT WILL GO AWAY
# see make depend above
