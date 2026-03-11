#
# @(#)Makefile	2.26 28 Jan 1992 Sun Microsystems, Inc.
#
#	Snapshot Makefile
#

SNAP_CFILES	= ck_zmalloc.c dither.c dragdrop.c gif.c prlib.c \
		  rect.c snapshot.c text.c xview.c multivis.c
RAS_CFILES	= ras2ps.c rast.c ck_zmalloc.c
RASH_CFILES	= rash.c rast.c ck_zmalloc.c
CFILES_NO_DISTRIBUTE	=
CFILESALL 	= $(SNAP_CFILES) 
SNAP_OBJS 	= $(SNAP_CFILES:.c=.o)
RASH_OBJS	= $(RASH_CFILES:.c=.o)
RAS_OBJS	= $(RAS_CFILES:.c=.o)
HDRS		= snapshot.h xdefs.h patchlevel.h multivis.h
INFOFILE	= snapshot.info
ICONS 		= snapshot.icon snapshot.mask.icon dupedoc_drag.icon \
		  dupedoc_drop.icon
GPROFLIST	= gprof.list
SRCSALL		= $(CFILESALL) $(HDRS) Makefile
CMDS 		= ras2ps rash 
BINARY		= snapshot
REORDER		= snapshot-reorder
MANSECT		= 1
MYFLAGS		=
MYLIBS		=

#
#       conditional macro to setup the g (symbols included) target
#
g := MYFLAGS += -g


all g: $(CMDS) $(BINARY)
all-reorder: $(CMDS) $(REORDER)

.c.o:
	${ACC} $(CFLAGS_NOT_ROI_DATA) $(MYFLAGS) -c $<
#	cc $(CFLAGS_NOT_ROI_DATA) $(MYFLAGS) -c $<

include ../../Makefile.master
include ../../Makefile.reorder
#
# For I18N string extraction (see Makefile.master)
#
TEXTDOMAIN   = snapshot.error snapshot.label snapshot.message

snapshot-reorder: $(GPROFLIST)

snapshot: $(HDRS) $(SNAP_OBJS) $(ICONS)
	$(ACC) $(LDFLAGS) $(MYFLAGS) -o $@ $(CFLAGS_NOT_ROI_DATA) $(SNAP_OBJS) \
	$(MYLIBS) $(LIBS)

ras2ps: $(RAS_OBJS)
	$(ACC) $(LDFLAGS) $(MYFLAGS) -o $@ $(CFLAGS_NOT_ROI_DATA) $(RAS_OBJS) \
	$(MYLIBS) $(LIBS)

# use /bin/cc for "rash" since /usr/lang/cc has a buggy "strtod" function
#CC=/bin/cc
rash: $(RASH_OBJS)
	$(ACC) $(LDFLAGS) $(MYFLAGS) -o $@ $(CFLAGS_NOT_ROI_DATA) $(RASH_OBJS) \
	$(MYLIBS) $(LIBS) -lm

install_prologue:: default.rash epsf.rash
	install -d $(DESTDIR)/share/xnews/client/snapshot
	install -m 644 default.rash $(DESTDIR)/share/xnews/client/snapshot
	install -m 644 epsf.rash $(DESTDIR)/share/xnews/client/snapshot

install_man:: snapshot.1 rash.1
	install -d $(MANDIR)/man$(MANSECT)
	install -m 644 snapshot.1 $(MANDIR)/man$(MANSECT)/snapshot.$(MANSECT)
	install -m 644 rash.1 $(MANDIR)/man$(MANSECT)/rash.$(MANSECT)

install_common: install_bins install_subdir_info install_man install_prologue strings_multi_domain
install: install_normal_bins install_common
install-reorder: install_reorder_bins install_common

#
# Needed by Makefile.master
#
install_sources:

saber:
	#load $(CPPFLAGS) $(SNAP_CFILES) $(LDFLAGS) $(MYFLAGS) $(MYLIBS) $(LIBS)

clean:
	rm -f *.o core  $(CMDS) *.orig *.rej $(BINARY) ; sccs clean

clean-reorder: subdir_clean
	rm -f *.o core  $(CMDS) *.orig *.rej *.r1 *.r2 $(REORDER) ; sccs clean

ck_zmalloc.o:	ck_zmalloc.c 
dither.o:	dither.c snapshot.h
dragdrop.o:	dragdrop.c snapshot.h xdefs.h
prlib.o:	prlib.c snapshot.h
rect.o:		rect.c snapshot.h
snapshot.o:	snapshot.c snapshot.h patchlevel.h
text.o:         text.c snapshot.h
xview.o:	xview.c snapshot.h xdefs.h snapshot.icon snapshot.mask.icon \
		dupedoc_drag.icon dupedoc_drop.icon
multivis.o:	multivis.c multivis.h xdefs.h snapshot.h
rash.o:		rash.c rast.h
rast.o:		rast.c rast.h
ras2ps.o:	ras2ps.c rast.h
