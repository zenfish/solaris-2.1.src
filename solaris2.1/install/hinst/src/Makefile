#
# Makefile for hinst programs other than xdrtoc4x
# @(#)Makefile 1.7 92/07/13
#
#CC = /usr/local/lang/acc
#CFLAGS = -g -Xc -I/usr/local/lang/SC1.0/include/CC_4.1.1 -I/usr/local/lang/SC1.0/include/CC -L/usr/local/lang/SC1.0

CFLAGS = -O 
MCSSTRING=@\(\#\)SunOS\ 5.0\ FCS\ June\ 1992

SRCS = install.c globs.c subr.c menu.c
OBJS = install.o globs.o subr.o menu.o

all: install4x discover4x convert4x

install4x: $(OBJS)
	cc $(CFLAGS) -o install4x $(OBJS) -lcurses
	strip install4x
	mcs -d install4x
	mcs -a ${MCSSTRING} install4x

lint:
	-@lint -n -lc.rbk -lcurses -ltermcap $(SRCS) > /tmp/lint.out
	@/home/rmtc/kolstad/perl/linthelp < /tmp/lint.out
	@rm -f /tmp/lint.out

alint:
	/usr/local/lang/alint $(CFLAGS) $(SRCS)

clean:
	rm -f $(OBJS) install4x discover4x convert4x

clobber: clean
	rm -f install4x

$(OBJS): install.h
