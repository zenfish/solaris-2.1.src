# @(#)Makefile	1.5 - 92/02/21

#HFILES_SCCS:sh=	echo SCCS/s.*.h
#HFILES= $(HFILES_SCCS:SCCS/s.%=%)

DIRS=	ft

#.INIT:		$(HFILES)

.KEEP_STATE:

all clean install:
	for i in ${DIRS}; do \
		(cd $$i ; \
		echo "  ----- start `pwd` ------"; \
		${MAKE} ${MFLAGS} $@ ; \
		echo "  ----- end   `pwd` ------"; \
		); done
