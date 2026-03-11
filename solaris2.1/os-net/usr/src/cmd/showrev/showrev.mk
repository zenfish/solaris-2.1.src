#ident	"@(#)showrev.mk	1.2	92/07/14 SMI"

ROOT =
INSDIR = $(ROOT)/usr/kvm
INS = install

all: showrev

showrev: showrev.sh
	cp showrev.sh  showrev

install: all
	$(INS) -f $(INSDIR) -m 0555 showrev
	$(INS) -s $(INSDIR)/showrev $(ROOT)/usr/bin/showrev 
clean:

clobber:	clean
	rm -f showrev
