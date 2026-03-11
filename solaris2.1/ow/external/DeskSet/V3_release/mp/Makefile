#
#  Makefile for mp, the PostScript pretty printer.
#
#  @(#)Makefile	2.33 - 92/09/21
#
#  Copyright (c) Steve Holden and Rich Burridge.
#                All rights reserved.
#
#  Permission is given to distribute these sources, as long as the
#  copyright messages are not removed, and no monies are exchanged.
#
#  No responsibility is taken for any errors inherent either
#  to the comments or the code of this program, but if reported
#  to me then an attempt will be made to fix them.
#
#=====================================================================
#
#  It is possible to change the location of the mp prologue file
#  with the -p command line option. It can also be defined at compile
#  time, by uncommenting the macro definition below and setting
#  appropriately. If it's not present, then a sensible default value
#  is used.
#
PROLOGUE = -DPROLOGUE=\"/usr/openwin/share/xnews/client/mp\"
#---------------------------------------------------------------------
#  Mp will extract the user's gecos field, and try to make sense of what
#  it finds. It applies various rules to do this. If this field is too long,
#  then it needs to truncate sensibly. If it's extracted N "words" or has
#  found a comma, then it stops extracting. If an ampersand is found, this
#  is expanded to the users name in capitals.
#  This option allows you to change the number of "words" that mp extracts
#  from the gecos field. By default this is 3. If needed, then it should
#  be uncommented, and set accordingly.
#
#GECOSFIELDS     = -DGECOSFIELDS=3
#---------------------------------------------------------------------
#  Mp will extract upto a certain number of characters from the user's
#  passwd gecos field. By default, this is 18. This option allows you to
#  set this to something different. If needed, then it should be uncommented,
#  and set accordingly.
#
#GECOSLENGTH     = -DGECOSLENGTH=18
#---------------------------------------------------------------------
#  Not all machines have the index() string library function. If you
#  don't have this function then you should uncomment the NOINDEX
#  definition below.
#
#NOINDEX         = -DNOINDEX
#---------------------------------------------------------------------
#  If you are running on a Unix System V machine, then you should
#  uncomment the next definition.
#
#SYSV           = -DSYSV
#=====================================================================
#
#  Default locations where mp files will be installed.
#  You might wish to alter these values.
#
#  This has been modified to install in the OPENWINDOWS default 
#  locations.  Make sure Makefile.master is included before
#  BINDIR, etc. are defined.  Make sure all is defined before
#  Makefile.master are included.
#
BINARIES = mp
# INFOFILE needs to here for Makefile.master to work.  Yeesh.
INFOFILE =
all:       $(BINARIES)

include ../../Makefile.master

BINDIR   = $(PRODBINDIR)
LIBDIR   = $(DESTDIR)/share/xnews/client/mp
# MANDIR   = { already defined by Makefile.master }
MANSECT  = 1
#---------------------------------------------------------------------
#  Alternate names for the mailp frontend
#
MAILPNAMES = newsp digestp filep filofaxp franklinp timemanp timesysp
#---------------------------------------------------------------------
#  Compilation flags and standard macro definitions.
#
CDEFS	 = $(GECOSFIELDS) $(GECOSLENGTH) $(NOINDEX) $(PROLOGUE) $(SYSV)
#CCOMP	 = -g
#CFLAGS   = $(CCOMP) $(CDEFS)
#LDFLAGS  =

#CC	 = cc
#=================================================================

.KEEPSTATE:

SRCS     = header.c io.c main.c misc.c print.c
OBJS     = header.o io.o main.o misc.o print.o

HDRS     = extern.h mp.h patchlevel.h
SRCOTHERS= README Makefile.dist mp.el MANIFEST FILES CHANGES TODO mp.man
MP.PRO	 = mp.pro.ps mp.pro.alt.ps mp.pro.altl.ps mp.pro.l.ps \
	   mp.pro.ff.ps mp.pro.fp.ps mp.pro.tm.ps mp.pro.ts.ps mp.common.ps
OTHERS   = mailp mp.1 mailp.1 $(MP.PRO)

SFILES1  = $(SRCS) $(HDRS) README MANIFEST FILES CHANGES TODO
SFILES2  = Makefile.dist mailp mp.man mailp.1 mp.el mp.pro.ps mp.pro.l.ps \
	   mp.pro.alt.ps mp.pro.ff.ps mp.pro.tm.ps mp.pro.ts.ps mp.common.ps \
	   mp.pro.fp.ps

mp:        $(OBJS)
	   $(CC) $(LDFLAGS) -o mp $(OBJS)

SHELL = /bin/sh
install-a4: common-install
	   @echo "      Adjusting for A4 paper"
	   -@cd $(LIBDIR); \
		cp mp.common.ps /tmp/tmp-pro; \
		sed < /tmp/tmp-pro > $$pro \
		   -e 's|^/fullwidth 8.5 inch def|/fullwidth 595 def|' \
		   -e 's|^/fullheight 11 inch def|/fullheight 842 def|'; \
		rm /tmp/tmp-pro

install:   common-install
#	   @echo
#	   @echo "**IMPORTANT NOTE**"
#	   @echo
#	   @echo "Mp is setup by default to work with US Letter sized paper."
#	   @echo "If you are using A4 sized paper, you should reinstall, by
#	   @echo "doing a:"
#	   @echo
#	   @echo "make install-a4"
#	   @echo

common-install: $(BINARIES) $(OTHERS)
# binaries
	   install -d $(BINDIR)
	   install -m 755 -s mp $(BINDIR)/mp
	   install -m 755 mailp $(BINDIR)/mailp

#
#  NOTE: If you don't want the newsp, filep ... shell scripts installed, 
#        then you should comment out the following seven lines. 
# 
	   @echo Making mailp links
	   @cd $(BINDIR) ; \
	     for name in $(MAILPNAMES); do \
		echo -n $$name " "; \
		rm -f ./$$name; \
		ln -s mailp ./$$name; \
	     done
	   @echo

# manuals
	   install -d $(MANDIR)/man$(MANSECT)
	   install -m 644 mailp.1 mp.1 $(MANDIR)/man$(MANSECT)

#
#  NOTE: If you don't want the newsp, filep ... man pages installed, 
#        then you should comment out the following seven lines. 
# 
	   @echo Making mailp.1 man page links
	   @cd $(MANDIR)/man$(MANSECT) ; \
	     for name in $(MAILPNAMES); do \
		echo -n $$name.$(MANSECT) " "; \
		rm -f ./$$name.$(MANSECT); \
		echo ".so mailp.$(MANSECT)" > ./$$name.$(MANSECT); \
	     done
	   @echo

# mp.pro.ps
	   install -d $(LIBDIR)
	   install -m 644 $(MP.PRO) $(LIBDIR)


#
# These are needed for the XView Makefile.master
#

clean:;    rm -rf Part? *.Z *.uu mp mp.1 *.o core *.orig *.rej; sccs clean

create:    SCCS
	   -sccs create $(SRCS) $(OTHERS) $(SRCOTHERS)

#lint:;     lint $(CDEFS) $(SRCS)

saber_src:
	   #load $(CDEFS) $(SRCS)

shar:;     shar.script $(SFILES1) > Part1
	   shar.script $(SFILES2) > Part2

SCCS:
	   mkdir SCCS
	   chmod 755 SCCS

header.o:	mp.h extern.h
io.o:		mp.h extern.h
main.o:		mp.h
misc.o:		mp.h extern.h patchlevel.h
print.o:	mp.h extern.h
