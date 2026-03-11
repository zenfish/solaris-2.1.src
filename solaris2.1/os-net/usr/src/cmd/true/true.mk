#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)true.mk	1.7	92/07/14 SMI"	/* SVr4.0 1.4	*/

ROOT =
DIR = $(ROOT)/usr/bin
INS = 

all:	install

install:
	-rm -f true
	cp true.sh  true
	$(INS) -f $(DIR) -m 0555 -u bin -g bin true
	-rm -f true
	-if pdp11 ; then rm -f $(DIR)/pdp11 ; ln $(DIR)/true $(DIR)/pdp11 ; fi
	-if vax ; then rm -f $(DIR)/vax ; ln $(DIR)/true $(DIR)/vax ; fi
	-if u370 ; then rm -f $(DIR)/u370 ; ln $(DIR)/true $(DIR)/u370 ; fi
	-if u3b ; then rm -f $(DIR)/u3b ; ln $(DIR)/true $(DIR)/u3b ; fi
	-if u3b15 ; then rm -f $(DIR)/u3b15 ; ln $(DIR)/true $(DIR)/u3b15 ; fi
	-if u3b2 ; then rm -f $(DIR)/u3b2 ; ln $(DIR)/true $(DIR)/u3b2 ; fi
	-if u3b5 ; then rm -f $(DIR)/u3b5 ; ln $(DIR)/true $(DIR)/u3b5 ; fi
	-if i386 ; then rm -f $(DIR)/i386 ; ln $(DIR)/true $(DIR)/i386 ; fi
	-if iAPX286 ; then rm -f $(DIR)/iAPX286 ; ln $(DIR)/true $(DIR)/iAPX286 ; fi
	-if m68k ; then rm -f $(DIR)/m68k ; ln $(DIR)/true $(DIR)/m68k ; fi
	-if mc68010 ; then rm -f $(DIR)/mc68010 ; ln $(DIR)/true $(DIR)/mc68010 ; fi
	-if mc68020 ; then rm -f $(DIR)/mc68020 ; ln $(DIR)/true $(DIR)/mc68020 ; fi
	-if sparc ; then rm -f $(DIR)/sparc ; ln $(DIR)/true $(DIR)/sparc ; fi
	-if sun ; then rm -f $(DIR)/sun ; ln $(DIR)/true $(DIR)/sun ; fi
	-if sun2 ; then rm -f $(DIR)/sun2 ; ln $(DIR)/true $(DIR)/sun2 ; fi
	-if sun3 ; then rm -f $(DIR)/sun3 ; ln $(DIR)/true $(DIR)/sun3 ; fi
	-if sun386 ; then rm -f $(DIR)/sun386 ; ln $(DIR)/true $(DIR)/sun386 ; fi
	-if sun3x ; then rm -f $(DIR)/sun3x ; ln $(DIR)/true $(DIR)/sun3x ; fi
	-if sun4 ; then rm -f $(DIR)/sun4 ; ln $(DIR)/true $(DIR)/sun4 ; fi
	-if sun4c ; then rm -f $(DIR)/sun4c ; ln $(DIR)/true $(DIR)/sun4c ; fi

clean:
	-rm -f true

clobber:	clean
