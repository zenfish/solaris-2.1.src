# @(#)Makefile	1.17 - 91/10/03


# don't build or install Mail on SVR4

MAIL:sh = \
 ( \
   case ${TARGET_SYS} in                   \
   ?*) SYS=${TARGET_SYS};;           \
   *)  SYS="";; \
   esac ; \
   if [ ! "${SYS}" ]; \
   then \
      UNAME=` uname -r 2>/dev/null` ||.;   \
      case $UNAME in                       \
      '') SYS=SUNOS;;                     \
      4.*) SYS=SUNOS;;                    \
      *)  SYS=SVR4;;                      \
      esac;                                 \
   fi; \
   \
   if [ "${SYS}" = SUNOS ]; \
   then \
      echo "Mail"; \
   else \
      echo ""; \
   fi; \
 )

TOOLDIRS= \
	binder calctool colorchooser dig_samples docviewer ds_server_init \
	iconedit icons mp mailprint pm printtool tapetool ${MAIL} audiotool

REORDERED_TOOLS= \
	clock cm filemgr mailtool pageview perfmeter snapshot textedit

# duplicate TARG_SYS macro
REORDERED_SUFFIX:sh = \
 ( \
   case ${TARGET_SYS} in                   \
   ?*) SYS=${TARGET_SYS};;           \
   *)  SYS="";; \
   esac ; \
   if [ ! "${SYS}" ]; \
   then \
      UNAME=` uname -r 2>/dev/null` ||.;   \
      case $UNAME in                       \
      '') SYS=SUNOS;;                     \
      4.*) SYS=SUNOS;;                    \
      *)  SYS=SVR4;;                      \
      esac;                                 \
   fi; \
   \
   if [ "${SYS}" = SUNOS ]; \
   then \
      echo "-reorder"; \
   else \
      echo ""; \
   fi; \
 )

LIBDIRS= ce tooltalk libdeskset


SUBFLAGS= ${MFLAGS}


all all-libs		:= TARGET=all
install install-libs	:= TARGET=install
clean			:= TARGET=clean

# make sure the default is set
all:

all-libs install-libs clean: FRC libs
all install clean: FRC common

common:
	@set -e; \
		for i in ${REORDERED_TOOLS} ; do \
		echo "" ;\
		echo "----- working on $${i}${REORDERED_SUFFIX} ------" ; \
		(cd $$i ; ${MAKE} ${SUBFLAGS} ${TARGET}${REORDERED_SUFFIX}); \
		echo "----- done with $$i ------"; \
		done
	@set -e; \
		for i in ${TOOLDIRS} ; do \
		echo "" ;\
		echo "----- working on $$i ------" ; \
		(cd $$i ; ${MAKE} ${SUBFLAGS} ${TARGET}); \
		echo "----- done with $$i ------"; \
		done

libs:
	@set -e; \
		for i in ${LIBDIRS} ; do \
		echo "" ;\
		echo "----- working on $$i ------" ; \
		(cd $$i ; ${MAKE} ${SUBFLAGS} ${TARGET}); \
		if [ '${TARGET}' = all ]; \
		then \
			echo "----- installing $$i ------" ; \
			(cd $$i ; ${MAKE} ${SUBFLAGS} install); \
		fi; \
		echo "----- done with $$i ------"; \
		done

all install clean: FRC
FRC:

