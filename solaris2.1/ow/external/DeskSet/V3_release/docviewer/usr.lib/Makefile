#
# @(#)Makefile	1.10 28 Oct 1991 Copyright 1989-1991 Sun Microsystems, Inc.
#
LD		=	ld
#OPTIM		=	-O2
#DEBUG		=	-DDEBUG
DEBUG		=
DEFINES		=	$(DEBUG) -DLOG

DIRS		=	libdv libft

all:

ROOTPATH=../
include $(ROOTPATH)/Makefile.master

MAKE		+=	"OPTIM=$(OPTIM)" "DEFINES=$(DEFINES)"

all clean install install_sources:
	for dir in $(DIRS); \
	do \
		(cd $$dir; \
			echo "  ------ start `pwd` -----"; \
			$(MAKE) $(MFLAGS) ${SUBFLAGS} $@ ; \
			echo "  ------ end   `pwd` -----"; \
			) ;\
	done

install_man:
