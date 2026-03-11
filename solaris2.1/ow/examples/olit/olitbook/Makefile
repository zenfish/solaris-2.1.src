#
# Makefile for the Olit Programmer's Guide's Examples
#
# @(#)Makefile	1.5 91/09/11  SMI
#

SOURCEDIR       = ../../..
 
include ${SOURCEDIR}/config/Master.cfg

SUBDIRS		= ch2 \
		  ch3 \
		  ch4 \
		  ch5 \
		  ch6 \
		  ch7 \
		  ch9 \
		  ch10 \
		  ch11 \
		  ch12 \
		  ch13 \
		  ch14 \
		  lib

PUBLICSOURCE    = README Makefile.customer
 
MAKE.install.target             = install_publicsource
INSTALL.publicsource.dir        = ${DEST.source.olit.olitbook}

include ${RULESET.step}
