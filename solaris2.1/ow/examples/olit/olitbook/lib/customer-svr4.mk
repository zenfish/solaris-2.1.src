#
# @(#)customer-svr4.mk	1.4 91/10/15 SMI
# User Makefile for the Olit Programmer's Guide's Examples 
# Requires SunOS 5.x (or later) Make(1).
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

LIB =		libXs.a

SOURCES =       concat.c \
                invert.c \
                talkto.c \
                wprintf.c \
                insert.c \
                pix_buttons.c \
                str2ver.c \
                xor.c \
                send_msg.c \
                create_button.c

OBJECTS =	${SOURCES:.c=.o}


DEFINES		=
		# -DDEBUG	if debugging output is desired

#
# Derived macros
#

INCLUDES	= -I${OPENWINHOME}/include
CPPFLAGS       += ${DEFINES} ${INCLUDES}

CFLAGS	       += -X a -O
		# -g	for debugging

#
# Rule sets
#

all: ${LIB}

${LIB}:	${OBJECTS}
	ar ruv $(LIB) $?

clean:
	rm -f *.o ${LIB}

.KEEP_STATE:


# end of Makefile.customer
#
