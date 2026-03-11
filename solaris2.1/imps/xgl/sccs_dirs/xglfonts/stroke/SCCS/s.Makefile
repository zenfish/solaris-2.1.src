h18103
s 00012/00000/00125
d D 1.16 92/10/14 21:01:09 davel 16 15
c fix extract-all target
e
s 00027/00019/00098
d D 1.15 92/10/13 21:53:15 davel 15 14
c 1105273 - install new fonts
e
s 00004/00000/00113
d D 1.14 92/10/05 16:05:52 xgl 14 13
c added rm for .phont links before ln
e
s 00007/00007/00106
d D 1.13 92/10/05 15:58:38 xgl 13 12
c another fix of install
e
s 00002/00002/00111
d D 1.12 92/09/30 22:49:13 xgl 12 11
c fixed the release targets
e
s 00008/00008/00105
d D 1.11 92/09/30 10:07:10 zilch 11 10
c added hard-coded path to install
e
s 00002/00002/00111
d D 1.10 92/09/28 09:51:03 davel 10 9
c fixed bug that was causing only Roman_M.font to be installed under 4.x
e
s 00046/00008/00067
d D 1.9 92/09/26 21:55:40 davel 9 8
c added extract-all target to get all fonts
e
s 00002/00002/00073
d D 1.8 92/09/05 18:05:49 davel 8 7
c syntax
e
s 00001/00001/00074
d D 1.7 92/09/05 17:45:02 xgl 7 6
c fixed other OSVER
e
s 00001/00001/00074
d D 1.6 92/09/05 17:43:20 xgl 6 5
c new OSVER check
e
s 00004/00004/00071
d D 1.5 92/08/30 16:00:53 davel 5 4
c sccs header
e
s 00000/00001/00075
d D 1.4 92/08/28 12:19:30 djp 4 3
c 
e
s 00030/00022/00046
d D 1.3 92/08/28 12:16:51 djp 3 2
c changed .phont to .font
e
s 00006/00000/00062
d D 1.2 92/08/28 10:52:54 djp 2 1
c extract now installs Roman_M.phont
e
s 00062/00000/00000
d D 1.1 92/08/28 10:48:41 djp 1 0
c date and time created 92/08/28 10:48:41 by djp
e
u
U
f e 0
t
T
I 1
#
D 5
# @(#)Makefile 1.14 92/08/17 SMI
E 5
I 5
# %Z%%M% %I% %E% SMI
E 5
#
#
D 5
# Makefile for the fonts/stroke directory
E 5
I 5
# Makefile for the xglfonts/stroke directory
E 5
#

SUBDIRS = 

# Default definitions for CCC and CCFLAGS
include $(XGLHOME)/mk_cc_defs.include

D 9
FONTS = \
E 9
I 9
# fonts that the developers need
EXTRACT_FONTS = \
	Roman_M

# all the rest of the fonts shipped with XGL
# NOTE: EXTRACT_FONTS and EXTRACT_ALL_FONTS are
#       disjoint sets which together comprise the entire
#	distribution of XGL fonts.
EXTRACT_ALL_FONTS = \
E 9
D 3
	Cartographic.phont	\
	Cartographic_M.phont	\
	English_G.phont		\
	Greek.phont		\
	Greek_C.phont		\
	Greek_M.phont		\
	Headline.phont		\
	Italic_C.phont		\
	Italic_T.phont		\
	Miscellaneous.phont	\
	Miscellaneous_M.phont	\
	Roman.phont		\
	Roman_C.phont		\
	Roman_D.phont		\
	Roman_M.phont		\
	Roman_T.phont		\
	Script.phont		\
	Script_C.phont	
E 3
I 3
	Cartographic	\
	Cartographic_M	\
	English_G	\
	Greek		\
	Greek_C		\
	Greek_M		\
	Headline	\
	Italic_C	\
	Italic_T	\
	Miscellaneous	\
	Miscellaneous_M	\
	Roman		\
	Roman_C		\
	Roman_D		\
D 9
	Roman_M		\
E 9
	Roman_T		\
	Script		\
	Script_C	
E 3


MKDIR = mkdir
CD = cd 
D 15
LN = ln
E 15

# we assume that the ./SCCS is already made

setup:

info:
	sccs info

extract:
I 15
	-@for i in $(EXTRACT_FONTS) ; do				\
		rm -f $$i.font;						\
		rm -f $$i.phont;					\
	done

E 15
I 2
D 7
	-@if [ "$(OSVER)" = "5" ]; then                                 \
E 7
I 7
D 8
	-@if [ "$(OSVER_LONG)" = "5.0.1" -o "$(OSVER_LONG)" = "5.1"]; then \
E 8
I 8
D 13
	-@if [ "$(OSVER_LONG)" = "5.0.1" -o "$(OSVER_LONG)" = "5.1" ]; then \
E 13
I 13
	-@if [ "$(OSVER)" = "5" ]; then					\
E 13
E 8
E 7
D 3
		install -c . -m 644 SCCS/Roman_M.phont ;		\
E 3
I 3
D 9
		install -c . -m 644 SCCS/Roman_M.font ;			\
		ln -s Roman_M.font Roman_M.phont ;			\
E 9
I 9
	    for i in $(EXTRACT_FONTS) ; do				\
D 11
		install -c . -m 644 SCCS/$$i.font ;			\
E 11
I 11
		/usr/sbin/install -c . -m 644 SCCS/$$i.font ;		\
I 15
		/usr/sbin/install -c . -m 644 SCCS/$$i.phont ;		\
E 15
E 11
	    done ;							\
E 9
E 3
	else								\
I 9
	    for i in $(EXTRACT_FONTS) ; do				\
E 9
D 3
		install -m 644 SCCS/Roman_M.phont .;			\
E 3
I 3
D 10
		install -m 644 SCCS/Roman_M.font .;			\
E 10
I 10
D 11
		install -m 644 SCCS/$$i.font .;				\
E 11
I 11
D 13
		/usr/ucb/install -m 644 SCCS/$$i.font .;		\
E 13
I 13
		install -m 644 SCCS/$$i.font .;				\
I 15
		install -m 644 SCCS/$$i.phont .;				\
E 15
E 13
E 11
E 10
D 9
		ln -s Roman_M.font Roman_M.phont ;			\
E 9
I 9
	    done ;							\
E 9
E 3
	fi

I 9
D 15
	-@for i in $(EXTRACT_FONTS) ; do				\
E 15
I 15

extract-all:
I 16
	-@for i in $(EXTRACT_FONTS) ; do				\
		rm -f $$i.font;						\
		rm -f $$i.phont;					\
	done
E 16
	-@for i in $(EXTRACT_ALL_FONTS) ; do				\
		rm -f $$i.font;						\
E 15
I 14
		rm -f $$i.phont;					\
E 14
D 15
		ln -s $$i.font $$i.phont ;				\
E 15
	done
E 9
E 2

I 9
D 15
extract-all:
E 15
D 13
	-@if [ "$(OSVER_LONG)" = "5.0.1" -o "$(OSVER_LONG)" = "5.1" ]; then \
E 13
I 13
	-@if [ "$(OSVER)" = "5" ]; then					\
I 16
	    for i in $(EXTRACT_FONTS) ; do				\
		/usr/sbin/install -c . -m 644 SCCS/$$i.font ;		\
		/usr/sbin/install -c . -m 644 SCCS/$$i.phont ;		\
	    done ;							\
E 16
E 13
	    for i in $(EXTRACT_ALL_FONTS) ; do				\
D 11
		install -c . -m 644 SCCS/$$i.font ;			\
E 11
I 11
		/usr/sbin/install -c . -m 644 SCCS/$$i.font ;		\
I 15
		/usr/sbin/install -c . -m 644 SCCS/$$i.phont ;		\
E 15
E 11
	    done ;							\
	else								\
I 16
	    for i in $(EXTRACT_FONTS) ; do				\
		install -m 644 SCCS/$$i.font .;				\
		install -m 644 SCCS/$$i.phont .;				\
	    done ;							\
E 16
	    for i in $(EXTRACT_ALL_FONTS) ; do				\
D 10
		install -m 644 SCCS/Roman_M.font .;			\
E 10
I 10
D 11
		install -m 644 SCCS/$$i.font .;				\
E 11
I 11
D 13
		/usr/ucb/install -m 644 SCCS/$$i.font .;		\
E 13
I 13
		install -m 644 SCCS/$$i.font .;				\
I 15
		install -m 644 SCCS/$$i.phont .;				\
E 15
E 13
E 11
E 10
	    done ;							\
	fi

D 15
	-@for i in $(EXTRACT_ALL_FONTS) ; do				\
I 14
		rm -f $$i.phont;					\
E 14
		ln -s $$i.font $$i.phont ;				\
	done
E 15

D 15

E 15
E 9
all-release:

clean:

XGL_FONT_DIR  = lib/xglfonts/stroke

release:
I 15
	-@(cd $(DESTDIR)/$(XGL_FONT_DIR) ;				\
	for i in $(EXTRACT_FONTS) ; do					\
		rm -f $$i.font;						\
		rm -f $$i.phont;					\
	done ;								\
	for i in $(EXTRACT_ALL_FONTS) ; do				\
		rm -f $$i.font;						\
		rm -f $$i.phont;					\
	done)

E 15
D 6
	-@if [ "$(OSVER)" = "5" ]; then					\
E 6
I 6
D 8
	-@if [ "$(OSVER_LONG)" = "5.0.1" -o "$(OSVER_LONG)" = "5.1"]; then \
E 8
I 8
D 13
	-@if [ "$(OSVER_LONG)" = "5.0.1" -o "$(OSVER_LONG)" = "5.1" ]; then \
E 13
I 13
	-@if [ "$(OSVER)" = "5" ]; then					\
E 13
E 8
E 6
D 9
	    for i in $(FONTS) ; do					\
E 9
I 9
	    for i in $(EXTRACT_FONTS) ; do				\
E 9
D 3
		install -c $(DESTDIR)/$(XGL_FONT_DIR) -m 644 SCCS/$$i ;	\
E 3
I 3
D 5
     	      install -c $(DESTDIR)/$(XGL_FONT_DIR) -m 644 SCCS/$$i.font ;	\
E 5
I 5
D 11
     	      install -c $(DESTDIR)/$(XGL_FONT_DIR) -m 644 SCCS/$$i.font ; \
E 11
I 11
     	      /usr/sbin/install -c $(DESTDIR)/$(XGL_FONT_DIR) -m 644 SCCS/$$i.font ; \
I 15
     	      /usr/sbin/install -c $(DESTDIR)/$(XGL_FONT_DIR) -m 644 SCCS/$$i.phont ; \
E 15
E 11
E 5
E 3
	    done ;							\
I 9
	    for i in $(EXTRACT_ALL_FONTS) ; do				\
D 11
     	      install -c $(DESTDIR)/$(XGL_FONT_DIR) -m 644 SCCS/$$i.font ; \
E 11
I 11
D 12
     	      /usr/ucb/install -c $(DESTDIR)/$(XGL_FONT_DIR) -m 644 SCCS/$$i.font ; \
E 12
I 12
     	      /usr/sbin/install -c $(DESTDIR)/$(XGL_FONT_DIR) -m 644 SCCS/$$i.font ; \
I 15
     	      /usr/sbin/install -c $(DESTDIR)/$(XGL_FONT_DIR) -m 644 SCCS/$$i.phont ; \
E 15
E 12
E 11
	    done ;							\
E 9
	else								\
D 9
	    for i in $(FONTS) ; do					\
E 9
I 9
	    for i in $(EXTRACT_FONTS) ; do				\
E 9
D 3
		install -m 644 SCCS/$$i $(DESTDIR)/$(XGL_FONT_DIR) ;	\
E 3
I 3
D 5
		install -m 644 SCCS/$$i.font $(DESTDIR)/$(XGL_FONT_DIR) ;	\
E 5
I 5
D 11
		install -m 644 SCCS/$$i.font $(DESTDIR)/$(XGL_FONT_DIR) ; \
E 11
I 11
D 12
		/usr/sbin/install -m 644 SCCS/$$i.font $(DESTDIR)/$(XGL_FONT_DIR) ; \
E 12
I 12
D 13
		/usr/ucb/install -m 644 SCCS/$$i.font $(DESTDIR)/$(XGL_FONT_DIR) ; \
E 13
I 13
		install -m 644 SCCS/$$i.font $(DESTDIR)/$(XGL_FONT_DIR) ; \
I 15
		install -m 644 SCCS/$$i.phont $(DESTDIR)/$(XGL_FONT_DIR) ; \
E 15
E 13
E 12
E 11
E 5
E 3
	    done ;							\
I 9
	    for i in $(EXTRACT_ALL_FONTS) ; do				\
D 11
		install -m 644 SCCS/$$i.font $(DESTDIR)/$(XGL_FONT_DIR) ; \
E 11
I 11
D 13
		/usr/ucb/install -m 644 SCCS/$$i.font $(DESTDIR)/$(XGL_FONT_DIR) ; \
E 13
I 13
		install -m 644 SCCS/$$i.font $(DESTDIR)/$(XGL_FONT_DIR) ; \
I 15
		install -m 644 SCCS/$$i.phont $(DESTDIR)/$(XGL_FONT_DIR) ; \
E 15
E 13
E 11
	    done ;							\
E 9
	fi
I 3
D 15

D 4
re:
E 4
	-@(cd $(DESTDIR)/$(XGL_FONT_DIR) ;				\
D 9
	for i in $(FONTS) ; do						\
E 9
I 9
	for i in $(EXTRACT_FONTS) ; do					\
I 14
		rm -f $$i.phont;					\
E 14
E 9
		ln -s $$i.font $$i.phont ;				\
I 9
	done ;								\
	for i in $(EXTRACT_ALL_FONTS) ; do				\
I 14
		rm -f $$i.phont;					\
E 14
		ln -s $$i.font $$i.phont ;				\
E 9
	done)
E 15
I 9

E 9
E 3
E 1
