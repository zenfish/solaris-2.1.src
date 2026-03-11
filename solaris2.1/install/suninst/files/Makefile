#
#       @(#)Makefile 1.30 92/09/22 SMI
#
# Makefile for 50install/files
#

# FILES are those things that are just used as is
FILES= inittab system

# SCRIPTS are .sh files, use the default rules
SCRIPTS=rcS suninstall S01cdinit setup_cd add_install_client \
	rm_install_client re-preinstall sulogin rcS.stub setup_install_server \
	startup

.SILENT:

all: ${FILES} ${SCRIPTS}

strip:

messages:
	make
	@../xgetsh/xgetsh -d install ${SCRIPTS}

messages_test:
	make
	@../xgetsh/xgetsh -d install -m àöñ ${SCRIPTS}
	@msgfmt install.po

clean:
	-rm -f ${SCRIPTS} *.po *.mo
