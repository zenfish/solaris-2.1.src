# @(#)Makefile	2.36 - 92/07/31


CFILESALL= ck_free.c ck_malloc.c ck_strdup.c ck_zmalloc.c contype.c msg.c \
	folder.c headers.c vars.c submission.c attach.c tools.c \
	global.c hash.c misc.c lockf.c encode.c base64.c quoted.c buffer.c \
	charset.c enconv.c

HDRS= assert.h ck_strings.h debug.h global.h hash.h obj.h submission.h \
	folder.h msg.h attach.h buffer.h headers.h misc.h bool.h charset.h \
	mailintl.h
ARCH= ${TARGET_ARCH:-%=%}
TARGETS= $(ARCH)/libmail.a
CEDIR= ../ce
MYLIBS += -L${CEDIR} -lce -ldl -ltt -L${OPENWINHOME}/lib -lX11


all: $(TARGETS)
include ../../Makefile.master
include ../../Makefile.reorder
#
# For I18N string extraction
#
TEXTDOMAIN   = maillib

# set the BROWSER environment variable to "-sb" to compile with the source
# browser
CFLAGS += $(BROWSER) -DSENDMAIL -DLINE_COUNT ${DBX}
CC=$(ACC)

#
#uncomment this to use RFC-MIME format
#
#CFLAGS += -DRFC_MIME

#
# uncomment this to use Tool-Talk locking
#
CFLAGS += -DTOOLTALK_LOCK

#OBJFILES= ${CFILESALL:%.c=${ARCH}/%.o}

$(GFILES) := CFLAGS += -DDEBUG

$(ARCH)/libmail.a: $(OFILES)
	ar rv $@ $?
	$(RANLIB) $@

$(ARCH)-g/libmail.a: $(GFILES)
	ar rv $@ $?
	$(RANLIB) $@

$(ARCH)-pg/libmail.a: $(PGFILES)
	ar rv $@ $?
	$(RANLIB) $@

$(ARCH)-r/libmail.a: $(RFILES)
	ar rv $@ $?
	$(RANLIB) $@

$(ARCH)/test: $(ARCH)/test.o $(ARCH)/libmail.a
	$(LINK.c) -o $@ $(ARCH)/test.o $(ARCH)/libmail.a $(MYLIBS) $(LIBS)

clean :
	-sccs clean
	-rm -rf $(ARCH) $(ARCH)-r $(ARCH)-g $(ARCH)-pg

install: strings_multi_domain
install_sources:

tags :	${CFILESALL}
	ctags -w ${CFILESALL}

etags :	${CFILESALL}
	etags -w ${CFILESALL}

# boiler plate
.KEEP_STATE:
.INIT:	$(HFILES)
#${OBJFILES}: ${ARCH}
#${ARCH}/%.o: %.c; ${COMPILE.c} -o $@ $<
#${ARCH}:; ?mkdir ${ARCH}
