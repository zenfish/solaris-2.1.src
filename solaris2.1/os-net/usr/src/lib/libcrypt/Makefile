#
#ident	"@(#)Makefile	1.7	92/12/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# lib/libcrypt/Makefile
#

OBJECTS.i= crypt.o cryptio.o des_encrypt.o
OBJECTS= $(OBJECTS.i) des_crypt.o des_decrypt.o des.o des_soft.o

LIB_DOMESTIC=	libcrypt_d.a
LIB_INTERNTL=	libcrypt_i.a
LIBCRYPT=	libcrypt.a
LIBRARY=	$(LIB_DOMESTIC)

# include library definitions
include ../Makefile.lib

LIBS += $(LIB_INTERNTL)

# one object has an international version; it should not overwrite
# the domestic version
#
OBJ.i=	obj.i/des_crypt.o
OBJS.i= $(OBJECTS.i:%=objs/%) $(OBJ.i)

TXTS= libcrypt.mk
CLEANFILES= $(OBJ.i)

# conditional assignments
$(LIB_INTERNTL):= AROBJS = $(OBJS.i)
$(OBJ.i):= CPPFLAGS += -DINTERNATIONAL

ROOTLIBSYMLINK=	$(ROOTLIBDIR)/$(LIBCRYPT)

.KEEP_STATE:

all: $(TXTS) $(LIBS)

$(LIB_INTERNTL): objs $(OBJS.i)
	$(BUILD.AR)
	$(POST_PROCESS_A)

install: $(ROOTLIBS) $(ROOTLIBSYMLINK)

$(ROOTLIBSYMLINK):
	$(RM) $@; $(SYMLINK) ./$(LIB_INTERNTL) $@

lint:
	$(LINT.c) (SRCS)

$(OBJ.i): obj.i
	$(COMPILE.c) -o $@ $(@F:.o=.c)
	$(POST_PROCESS_O)

obj.i:
	-@mkdir $@

# include library targets
include ../Makefile.targ

EXPORT_SRC:
	rm -f des_decrypt.c des_encrypt.c Makefile+
	rm -f des.c+ des_crypt.c+ des_soft.c+
	sed -e "/EXPORT DELETE START/,/EXPORT DELETE END/d" < des.c > des.c+
	mv -f des.c+ des.c
	sed -e "/EXPORT DELETE START/,/EXPORT DELETE END/d" < des_crypt.c > des_crypt.c+
	mv -f des_crypt.c+ des_crypt.c
	sed -e "/EXPORT DELETE START/,/EXPORT DELETE END/d" < des_soft.c > des_soft.c+
	mv -f des_soft.c+ des_soft.c
	sed -e "" < Makefile |	\
		sed -e "s/des_..crypt.o//" > Makefile+
	chmod -w Makefile des.c des_crypt.c des_soft.c

