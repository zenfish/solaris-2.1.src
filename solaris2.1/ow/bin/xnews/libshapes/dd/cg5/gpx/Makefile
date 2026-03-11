#
# @(#)Makefile	1.10	1/8/90 SMI
#
# Makefile for GPX macro library
#

INLINE= /lib/cpp -E
.SUFFIXES:
.SUFFIXES: $(SUFFIXES) .il .IL

%.il: %.IL
	$(INLINE) $< > $@ 

DESTDIR= install
SUBDIRS= objs objs_debug objs_gprof pw pw_debug pw_gprof

OBGETS = gpx.h dev_cg5.h

SOURCES= dev_cg5.c dev_cg5_marker.c dev_cg5_shmem.c dev_cg5_clip.c dev_cg5_cursor.c
FILES.h= gpx.h dev_cg5.h ident.h
LIB= libgpx.a

# path to modified cg5io.h - to be removed when file is submitted to OS
INCLUDES= -I. -I./sun -I./pixrect
CFLAGS= -O $(INCLUDES)
CPPFLAGS= $(INCLUDES)
LINTFLAGS=

MEMBERS= $(SOURCES:.c=.o)
LINTFILES= $(SOURCES:.c=.ln)
LIBRARY=$(LIB:%.a=objs/%.a)
DEBUG=$(LIB:%.a=objs_debug/%_g.a)
GPROF=$(LIB:%.a=objs_gprof/%_p.a)
PWLIBRARY=$(LIB:%.a=pw/%_pw.a)
PWDEBUG=$(LIB:%.a=pw_debug/%_pw_g.a)
PWGPROF=$(LIB:%.a=pw_gprof/%_pw_p.a)
VARIANTS.o= $(MEMBERS)

.KEEP_STATE:
.PRECIOUS: $(LIBRARY)

all: 	subdirs $(LIBRARY)
checkinstall: all
install: all
debug:  subdirs $(DEBUG)	
gprof:  subdirs $(GPROF)	

debug := CFLAGS= -g -DDEV_CG5_DEBUG $(INCLUDES)
gprof := CFLAGS= -pg $(INCLUDES)

pw: subdirs $(PWLIBRARY)

pw := CFLAGS= -DPIXWIN  $(INCLUDES)

pw_debug: subdirs $(PWDEBUG)
pw_gprof: subdirs $(PWGPROF)

pw_debug := CFLAGS= -g -DPIXWIN -DDEV_CG5_DEBUG  $(INCLUDES)
pw_gprof := CFLAGS= -pg -DPIXWIN $(INCLUDES)

local.includes: $(GETS)

$(LIBRARY) := VARIANTS.o = $(MEMBERS:%=objs/%)
$(DEBUG) := VARIANTS.o = $(MEMBERS:%=objs_debug/%)
$(GPROF) := VARIANTS.o = $(MEMBERS:%=objs_gprof/%)
$(PWLIBRARY) := VARIANTS.o = $(MEMBERS:%=pw/%)
$(PWDEBUG) := VARIANTS.o = $(MEMBERS:%=pw_debug/%)
$(PWGPROF) := VARIANTS.o = $(MEMBERS:%=pw_gprof/%)

$(LIBRARY) $(DEBUG) $(GPROF) $(PWLIBRARY) $(PWDEBUG) $(PWGPROF): $$(VARIANTS.o)
	ar ruv $@ $?
	ranlib $@

$(LIBRARY)(objs/%.o): objs/%.o
$(DEBUG)(objs_debug/%.o): objs_debug/%.o
$(GPROF)(objs_gprof/%.o): objs_gprof/%.o
$(PWLIBRARY)(pw/%.o): pw/%.o
$(PWDEBUG)(pw_debug/%.o): pw_debug/%.o
$(PWGPROF)(pw_gprof/%.o): pw_gprof/%.o

objs/%.o: %.c
	$(COMPILE.c) -o $@ $<

objs_debug/%.o: %.c
	$(COMPILE.c) -o $@ $<

objs_gprof/%.o: %.c
	$(COMPILE.c) -o $@ $<

pw/%.o: %.c
	$(COMPILE.c) -o $@ $<

pw_debug/%.o: %.c
	$(COMPILE.c) -o $@ $<

pw_gprof/%.o: %.c
	$(COMPILE.c) -o $@ $<

lint: $(LINTFILES)

$(LINTFILES):
	$(LINT.c) $(LINTFILES)

install: $(LIBRARY) $(FILES.h) $(SYS.h)
	test -d $(DESTDIR) || mkdir $(DESTDIR);
	install -m 664 $(LIBRARY) $(DESTDIR)
#	install -m 664 $(DEBUG) $(DESTDIR)
	install -m 664 $(FILES.h) $(DESTDIR)

dev_cg5.h:	ident.h  pixrect/cg5reg.h pixrect/cg5cmds.h

objs/dev_cg5.o pw/dev_cg5.o objs_debug/dev_cg5.o pw_debug/dev_cg5.o objs_gprof/dev_cg5.o pw_gprof/dev_cg5.o:	dev_cg5.h

objs/dev_cg5_clip.o pw/dev_cg5_clip.o objs_debug/dev_cg5_clip.o pw_debug/dev_cg5_clip.o objs_gprof/dev_cg5_clip.o pw_gprof/dev_cg5_clip.o:	dev_cg5.h

objs/dev_cg5_cursor.o pw/dev_cg5_cursor.o objs_debug/dev_cg5_cursor.o pw_debug/dev_cg5_cursor.o objs_gprof/dev_cg5_cursor.o pw_gprof/dev_cg5_cursor.o:	dev_cg5.h

objs/dev_cg5_marker.o pw/dev_cg5_marker.o objs_debug/dev_cg5_marker.o pw_debug/dev_cg5_marker.o objs_gprof/dev_cg5_marker.o pw_gprof/dev_cg5_marker.o:	dev_cg5.h

objs/dev_cg5_shmem.o pw/dev_cg5_shmem.o objs_debug/dev_cg5_shmem.o pw_debug/dev_cg5_shmem.o objs_gprof/dev_cg5_shmem.o pw_gprof/dev_cg5_shmem.o:	dev_cg5.il dev_cg5.h sun/cg5io.h
	cc $(CFLAGS) $(FLAGS) -c -o $@ dev_cg5_shmem.c dev_cg5.il

gpx.h:		dev_cg5.h

pixrect/cg5reg.h:
	sccs get $@ -G$@
pixrect/cg5cmds.h:
	sccs get $@ -G$@
sun/cg5io.h:
	sccs get $@ -G$@

subdirs: FRC
	@ for d in $(SUBDIRS); do	\
		if [ ! -d $$d ]; then	\
			mkdir $$d; 	\
			chmod 777 $$d;	\
		fi			\
	done;

clean:
	rm -rf $(LIBRARY) $(MEMBERS) $(LINTFILES) $(SUBDIRS) *.a *~ 

FRC:
