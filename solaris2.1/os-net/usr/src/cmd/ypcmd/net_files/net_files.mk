#
#ident	"@(#)net_files.mk	1.3	92/07/14 SMI"
#

include ../../Makefile.cmd

MAKEFILE = net_files.mk

all: 

lint:

clean: 

clobber: 

install: make.script aliases 
	install -f $(ROOT)/var/yp aliases
	cp make.script $(ROOT)/var/yp/Makefile
	-chmod 555 $(ROOT)/var/yp/Makefile
