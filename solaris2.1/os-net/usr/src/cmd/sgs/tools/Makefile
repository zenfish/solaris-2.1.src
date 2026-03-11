#ident	"@(#)Makefile	1.7	92/07/14 SMI"
#
# Makefile to support tools used for linker development:
# i)	shell scripts allow for the creation of debugging and native
#	variants.  These are normally called through `make debug' and
#	`make native'.
#	Note. when building a native `ld' only build a static libelf.a: 
# 
#		cd /usr/src/cmd/sgs/tools 
#		make decat decatem 
#		decatem
#		cd /usr/src/lib/libelf/sparc 
#		make /proto/usr/lib/libelf.a
#		cd /usr/src/cmd/sgs/ld
#		make 
#
# ii)	decat provides for decatenation of ANSI style comments, thus
#	allowing linker source to be compiled on SunOS 4.1.
# iii)	elfdump provides a mechanism of dumping the information within elf
#	files (see also dump(1)).
# iv)	interface produces a `physical binary interface' for a file.
# v)	hashdump dumps an ELF files hash table.
# vi)	dyntoexec converts a shared library into and executable (for use
#	with prof(1)).
# vii)	ldmon takes a profile file created by ld.so.1 abd creates a mon.out
#	or gmon.out file (for prof(1) or gprof(1)).
# viii)	info gives generic information about an object (this is a good
#	place to stash all those neat little tricks :-)
# ix)	arsyms prints the symbol table of an archive file.

include		../../../Makefile.master

S_SRC=		addvar.sh	addproto.sh	decatem.sh	info.sh \
		ldinstall.sh	interface.sh
C_SRC=		arsyms.c	decat.c    	dyntoexec.c	elfdump.c \
		hashdump.c	ldmon.c		

EXECS=		$(S_SRC:%.sh=%)  $(C_SRC:%.c=%)

CPPFLAGS +=	-I../include
LINTFLAGS=	-ax

all:		$(EXECS) 

arsyms:		arsyms.c 
		$(LINK.c) -o $@ arsyms.c -lelf

hashdump:	hashdump.c
		$(LINK.c) -o $@ hashdump.c -lelf

elfdump:	elfdump.c 
		$(LINK.c) -o $@ elfdump.c -R . -L../ld/debug -llddbg -lelf

%:		%.c
		$(LINK.c) -o $@ $<

clean:
		$(RM) $(EXECS)

lint:
		$(LINT.c) $(C_SRC)

# Create a native (4.1) variant.

native:		addvar  addproto  decatem
		addvar   -t 4.1 -v native
		@ nsevar info native
		addproto -t 4.1 -v native
		@ echo
		@ echo ... now run decatem in the activated \`native\' variant

# Create a 5.0 debugging variant.

debug:		addvar addproto
		addvar   -t 5.0 -v debug
		@ nsevar info debug
		addproto -t 5.0 -v debug
