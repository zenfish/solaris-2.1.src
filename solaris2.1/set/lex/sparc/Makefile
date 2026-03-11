#
# @(#)Makefile 1.8 92/03/02 SMI
#

AR      = ar
ARFLAGS = rv
CC      = cc
CFLAGS  = -O
DEFLIST	= -DELF
DESTDIR =
HFILES  = $(SRC)/ldefs.c $(SRC)/once.h \
		$(MACHINC)/rel_common.h $(MACHINC)/rel_date.h
INSTALL = install
LIBBASIC_OBJS= allprint.o libmain.o reject.o yyless.o yywrap.o
LIBOBJS_W  = allprint_w.o reject_w.o yyless_w.o
LIBOBJS_E  = reject_e.o yyless_e.o
LIBOBJS    = $(LIBBASIC_OBJS) $(LIBOBJS_W) $(LIBOBJS_E)
LINT    = lint
LINTFLAGS=
LORDER	= lorder
MACHINC = ../../inc/common/sys
OBJECTS = main.o sub1.o sub2.o sub3.o header.o y.tab.o whatdir.o
OBJDIR	= ../../lex/sparc

SRC     = .
STRIP   = strip
TSORT	= tsort
WHATDIRDIR = ../../whatdir/sparc
YACC    = yacc



all:	lex libl.a

lex:	$(OBJECTS)
	$(CC) $(OBJECTS) -o lex -lw -lgen

main.o:	$(SRC)/main.c $(SRC)/ldefs.c $(SRC)/once.h \
	$(MACHINC)/rel_common.h $(MACHINC)/rel_date.h
	$(CC) $(CFLAGS) $(DEFLIST) -c -I$(INC) -I$(COMINC) -I$(MACHINC) $(SRC)/main.c

sub1.o:	$(SRC)/sub1.c $(SRC)/ldefs.c
	$(CC) $(CFLAGS) -c -I$(INC) -I$(COMINC) -I$(MACHINC) $(SRC)/sub1.c

sub2.o:	$(SRC)/sub2.c $(SRC)/ldefs.c
	$(CC) $(CFLAGS) -c -I$(INC) -I$(COMINC) -I$(MACHINC) $(SRC)/sub2.c

sub3.o:	$(SRC)/sub3.c $(SRC)/ldefs.c
	$(CC) $(CFLAGS) -c -I$(INC) -I$(COMINC) -I$(MACHINC) $(SRC)/sub3.c

header.o:	$(SRC)/header.c $(SRC)/ldefs.c
	$(CC) $(CFLAGS) -c -I$(INC) -I$(COMINC) -I$(MACHINC) $(SRC)/header.c

y.tab.o:	$(SRC)/parser.y
		$(YACC) $(SRC)/parser.y
		$(CC) $(CFLAGS) -c -I$(INC) -I$(COMINC) -I$(MACHINC) -I$(SRC) y.tab.c

whatdir.o:
	cd $(WHATDIRDIR); $(MAKE) CC="$(CC)" CFLAGS="$(CFLAGS)" OBJDIR=$(OBJDIR) $(OBJDIR)/whatdir.o


libl.a: $(LIBOBJS)
	$(AR) $(ARFLAGS) libl.a `$(LORDER) $(LIBOBJS) | $(TSORT)`

lintlib:        $(SRC)/llib-ll
	$(LINT) -nvxc -ol -I$(SRC) $(SRC)/llib-ll

allprint.o:     $(SRC)/allprint.c $(MACHINC)/rel_common.h $(MACHINC)/rel_date.h
	$(CC) -c $(CFLAGS) -I$(MACHINC) $(SRC)/allprint.c

reject.o:       $(SRC)/reject.c
	$(CC) -c $(CFLAGS) $(SRC)/reject.c

yyless.o:       $(SRC)/yyless.c
	$(CC) -c $(CFLAGS) $(SRC)/yyless.c

yywrap.o:       $(SRC)/yywrap.c
	$(CC) -c $(CFLAGS) $(SRC)/yywrap.c

# These rules make, for exmple, yyreject_w.o from yyreject.c.
%_w.o:$(SRC)/%.c
	$(COMPILE.c) $(INC) -DJLSLEX  -DWOPTION -DCHR=wchar_t \
		-DYYTEXT=yytext -DYYLENG=yyleng \
		-DYYINPUT=yyinput -DYYUNPUT=yyunput -DYYOUTPUT=yyoutput \
		-D$*=$*_w       -o $@ $<
allprint_w.o:= CFLAGS += -Dsprint=sprint_w -I$(MACHINC)
#               Too bad this has two extern functions in a single file.
# These rules make, for exmple, yyreject_e.o from yyreject.c.
%_e.o:$(SRC)/%.c
	$(COMPILE.c) $(INC) -DJLSLEX -DEOPTION -DCHR=wchar_t \
	-DYYTEXT=yywtext -DYYLENG=yywleng \
	-DYYINPUT=yywinput -DYYUNPUT=yywunput -DYYOUTPUT=yywoutput \
	-D$*=$*_e       -o $@ $<


install_unbundled install: $(SRC)/nceucform $(SRC)/ncform $(SRC)/nrform all lintlib
	install -d $(DESTDIR)/tools
	$(STRIP) lex
	$(INSTALL) -f $(DESTDIR)/tools lex
	$(INSTALL) -f $(DESTDIR) libl.a
	$(INSTALL) -f $(DESTDIR)/tools $(SRC)/ncform
	$(INSTALL) -f $(DESTDIR)/tools $(SRC)/nrform
	$(INSTALL) -f $(DESTDIR)/tools $(SRC)/nceucform
	$(INSTALL) -f $(DESTDIR) llib-ll.ln

install_bundled: $(SRC)/nceucform $(SRC)/ncform $(SRC)/nrform all lintlib
	install -d $(DESTDIR)/usr/ccs/bin
	install -d $(DESTDIR)/usr/ccs/lib
	$(STRIP) lex
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin lex
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin $(SRC)/ncform
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin $(SRC)/nrform
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin $(SRC)/nceucform
	$(INSTALL) -f $(DESTDIR)/usr/ccs/lib libl.a
	$(INSTALL) -f $(DESTDIR)/usr/ccs/lib llib-ll.ln


$(SRC)/nceucform $(SRC)/ncform $(SRC)/nrform: $(HFILES)
	sccs get -s $@ -G$@


clean:
		-rm -f $(LIBOBJS) $(OBJECTS) y.tab.c core a.out

clobber:	clean
		-rm -f lex libl.a
