#
# @(#)customer.mk	1.1 91/10/22 SMI
# User Makefile for the Olit Programmer's Guide's Examples 
# Requires SunOS 4.1 (or later) Make(1).
#

#
# Environment set up
#

# If OPENWINHOME is not set, default to /usr/openwin for the location of 
# OpenWindows Version 3
OPENWINHOME:sh	= echo ${OPENWINHOME:-/usr/openwin}

#
# Source package description
#

COMMAND =       controldata \
                monitordata \
                xtalk \
                memo \
                clipboard \
                dropedit \
                dragfile \
                coloreditDnD \
                drawDnD

DEFINES		= 
		# -DDEBUG	if debugging output is desired

LIBRARIES	= -lXol -lXt -lX11

#
# Derived macros
#
INCLUDES	= -I../lib -I${OPENWINHOME}/include
CPPFLAGS       += ${DEFINES} ${INCLUDES}

CFLAGS	       += -O
		# -g	for debugging

LIBDIRS		= -L$(OPENWINHOME)/lib
LDFLAGS		= ../lib/libXs.a $(LIBDIRS) $(LIBRARIES)


#
# Rule sets
#

all: ${COMMAND} 

${COMMAND}: $$@.c $$@.o 
	$(CC) $(CFLAGS) $(CPPFLAGS) $@.o $(LDFLAGS) -o $@

.KEEP_STATE:


# end of Makefile.customer
