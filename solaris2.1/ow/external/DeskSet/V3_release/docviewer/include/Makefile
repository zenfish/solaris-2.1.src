# @(#)Makefile	1.6 - 91/10/25

SUNOS_DIRS	= doc ft images
SVR4_DIRS	= SVR4 doc images
JLE_DIRS	= $(SUNOS_DIRS)
DIRS		= $($(TARGET_SYS)_DIRS)

.INIT:

.KEEP_STATE:

all clean really_clean install:
	for i in ${DIRS}; do \
		(cd $$i ; \
		echo "  ----- start `pwd` ------"; \
		${MAKE} ${MFLAGS} $@ ; \
		echo "  ----- end   `pwd` ------"; \
		); done
