#
# @(#)Makefile	1.4	92/06/30 SMI
#

#
# Makefile for audio tools - include files
#

BASEDIR		= ..
include ${BASEDIR}/Makefile.cfg

TARGETS		= subdirs

SUBDIRS		= sun

# this .INIT makes sure the multimedia sym link is created ...
.INIT: multimedia

include ${BASEDIR}/Makefile.rules

multimedia: FRC
	@if [ ! -h multimedia -a ! -d multimedia ] ; then \
		echo "creating sym-link: ../libAudio -> multimedia"; \
		ln -s ../libAudio multimedia; \
	fi
FRC:
