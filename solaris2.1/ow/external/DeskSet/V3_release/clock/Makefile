#
# @(#)Makefile	2.13 09 Dec 1991 Copyright (c) 1987-1990 Sun Microsystems, Inc.
# All Rights Reserved
#

# CFILES_USER are C files distributed to the user
CFILES_USER= clock.c xview.c text.c core.c
CFILES_NO_DISTRIBUTE=

CMDS= clock 
BINARY= clock 

ICONS= clock.icon clock.rom.icon

HDRS= clock.h patchlevel.h xdefs.h
INFOFILE= clock.info
SRCSALL=$(CFILESALL) $(HDRS) ${ICONS} Makefile
CFILESALL=  ${CFILES_USER} ${CFILES_NO_DISTRIBUTE}
MANSECT=1
LIB_TOOL = -lm

.KEEP_STATE:

all: ${CMDS}
	
PATH_TO_SUBROOT=../..
include ${PATH_TO_SUBROOT}/Makefile.master
include ${PATH_TO_SUBROOT}/Makefile.reorder
#
# For I18N string extraction (see Makefile.master)
#
TEXTDOMAIN   = clock.label clock.message clock.error

all-reorder: $(RBIN)

lint:: 
	${MAKE} ${MFLAGS} ${COMMONFLAGS} lint

${CMDS}: ${HDRS} ${ICONS} ${OFILES}
	${ACC} ${LDFLAGS} ${CFLAGS_NOT_ROI_DATA} -o clock ${OFILES} ${LIBS} -lm

FRC:
# non-existent so always younger

install_common: install_subdir_info install_man strings_multi_domain
install: install_normal_bins install_common
install-reorder: install_reorder_bins install_common

 
install_man:: clock.1
	if [ ! -d ${MANDIR}/man${MANSECT} ]; then \
		mkdir -p ${MANDIR}/man${MANSECT}; \
	fi 
	install -m 644 clock.1 ${MANDIR}/man${MANSECT}/clock.${MANSECT}
 


tar:
	echo You will want to have an empty directory that you are taring to!
	tar fc - . | rsh ${DESTMACH} \
		"cd ${DESTDIR}${SRCDIR};tar xpBf -"

clean clean-reorder:: subdir_clean
	rm -f *.o *.pg core $(CMDS) *.orig *.rej .make.state .nse*

tags::	$(CFILESALL)
	${CTAGS} $(CFILESALL);
