#
# @(#)Makefile	1.16 28 Oct 1991 Copyright 1990 Sun Microsystems, Inc.
#

all:

ROOTPATH=../
include $(ROOTPATH)Makefile.master

LIBSRCDIR	=	../usr.lib
LIBDV		=	libdv
LIBFT		=	libft
LIBS		=	$(LIBDV:%=%.a) $(LIBFT:%=%.a)



all:		$(LIBS)

install:	all

$(LIBFT).a:
	?ln -s $(LIBSRCDIR)/$(LIBFT)/$(LIBFT).a $(LIBFT).a

$(LIBDV).a:
	?ln -s $(LIBSRCDIR)/$(LIBDV)/$(LIBDV).a $(LIBDV).a


FRC:

clean:
		rm -f $(LIBS)
