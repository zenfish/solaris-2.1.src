#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)false.mk	1.7	92/07/14 SMI"	/* SVr4.0 1.4	*/

ROOT =
DIR = $(ROOT)/usr/bin
INS = install

all:	install

install:
	@-rm -f false
	cp false.sh  false
	$(INS) -f $(DIR) -m 0555 -u bin -g bin false
	@-rm -f false
	-if pdp11 ; then : ; \
	else rm -f $(DIR)/pdp11 ; ln $(DIR)/false $(DIR)/pdp11 ; fi
	-if vax ; then : ; \
	else rm -f $(DIR)/vax ; ln $(DIR)/false $(DIR)/vax ; fi
	-if u370 ; then : ; \
	else rm -f $(DIR)/u370 ; ln $(DIR)/false $(DIR)/u370 ; fi
	-if u3b ; then : ; \
	else rm -f $(DIR)/u3b ; ln $(DIR)/false $(DIR)/u3b ; fi
	-if u3b15 ; then : ; \
	else rm -f $(DIR)/u3b15 ; ln $(DIR)/false $(DIR)/u3b15 ; fi
	-if u3b2 ; then : ; \
	else rm -f $(DIR)/u3b2 ; ln $(DIR)/false $(DIR)/u3b2 ; fi
	-if u3b5 ; then : ; \
	else rm -f $(DIR)/u3b5 ; ln $(DIR)/false $(DIR)/u3b5 ; fi
	-if i386 ; then : ; \
	else rm -f $(DIR)/i386 ; ln $(DIR)/false $(DIR)/i386 ; fi
	-if iAPX286 ; then : ; \
	else rm -f $(DIR)/iAPX286 ; ln $(DIR)/false $(DIR)/iAPX286 ; fi
	-if m68k ; then : ; \
	else rm -f $(DIR)/m68k ; ln $(DIR)/false $(DIR)/m68k ; fi
	-if mc68010 ; then : ; \
	else rm -f $(DIR)/mc68010 ; ln $(DIR)/false $(DIR)/mc68010 ; fi
	-if mc68020 ; then : ; \
	else rm -f $(DIR)/mc68020 ; ln $(DIR)/false $(DIR)/mc68020 ; fi
	-if sparc ; then : ; \
	else rm -f $(DIR)/sparc ; ln $(DIR)/false $(DIR)/sparc ; fi
	-if sun ; then : ; \
	else rm -f $(DIR)/sun ; ln $(DIR)/false $(DIR)/sun ; fi
	-if sun2 ; then : ; \
	else rm -f $(DIR)/sun2 ; ln $(DIR)/false $(DIR)/sun2 ; fi
	-if sun3 ; then : ; \
	else rm -f $(DIR)/sun3 ; ln $(DIR)/false $(DIR)/sun3 ; fi
	-if sun386 ; then : ; \
	else rm -f $(DIR)/sun386 ; ln $(DIR)/false $(DIR)/sun386 ; fi
	-if sun3x ; then : ; \
	else rm -f $(DIR)/sun3x ; ln $(DIR)/false $(DIR)/sun3x ; fi
	-if sun4 ; then : ; \
	else rm -f $(DIR)/sun4 ; ln $(DIR)/false $(DIR)/sun4 ; fi
	-if sun4c ; then : ; \
	else rm -f $(DIR)/sun4c ; ln $(DIR)/false $(DIR)/sun4c ; fi

clean:

clobber:	clean
	-rm -f false
