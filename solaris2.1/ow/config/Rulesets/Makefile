#

# Copyright

#
#	@(#)Makefile	1.2 92/10/12
#

PWDCMD  = pwd
SUBDIRS	= SunPro 

tool installtool deliverable all:
	@for i in ${SUBDIRS}; do \
	(cd $$i; echo "----["`${PWDCMD}`"]----"; \
	    ${MAKE} all \
	) done


