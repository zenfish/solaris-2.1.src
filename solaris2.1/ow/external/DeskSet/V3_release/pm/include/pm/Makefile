# @(#)Makefile	1.5 08 May 1991

PM_ROOT_DIR = ../..

include Makefile.conf

include ${PM_ROOT_DIR}/Makefile.master

SOURCES.h = pm_proto.h pm_client.h
INSTALL.h = pm_proto.h pm_client.h
SOURCES.types = pm.types
INSTALL.types.ce = ${SOURCES.types:%.types=%.types.ce}

all::		${SOURCES.h} ${SOURCES.types}

install::	install_hdrs install_types

clean::

