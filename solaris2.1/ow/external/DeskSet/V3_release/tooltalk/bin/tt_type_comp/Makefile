#
# The Tool Talk (Link Service 2.0) backbone server makefile
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

TT_DIR = ../..

THIS_DIR = bin/tt_type_comp

include Makefile.conf

SOURCE_FILES = $(TYPE_COMP_SOURCE_FILES)

YACC_SOURCE_FILES = $(TYPE_COMP_YACC_SOURCE_FILES)

LEX_SOURCE_FILES = $(TYPE_COMP_LEX_SOURCE_FILES)

#
# The SVr4 version of C++ chokes the preprocessor #line hints sometimes,
# so leave out the hints for select files. (See bug 1053057.)
#
#mp_type_comp.o := CPPFLAGS += $($(SVR4)_ACPP_BUG_FLAGS)

all:: tt_type_comp

tt_type_comp: $$(OBJECT_FILES)
	$(LINKSERVER.cc) 

install::
	install -d $(TT_INSTALL_BIN)
	install tt_type_comp $(TT_INSTALL_BIN)

release:: release-source

include $(TT_DIR)/Makefile.master

TT_AUX_LIBS += $(CE_LIB)
IMPLIED_LIBS += -ldl

mp_types_gram.cc + mp_types_gram.h : mp_types_gram.y
	$(YACC.y) mp_types_gram.y
	sed 's/^\([int]*[ ]*\)yyparse(/\1_Tt_types_table::yyparse(/' y.tab.c > mp_types_gram.cc
	$(RM) y.tab.c
	mv y.tab.h mp_types_gram.h

mp_types_lex.cc : mp_types_lex.l mp_types_gram.h
	$(LEX.l) mp_types_lex.l | sed -e '/^# define output/d' -e '/^# define input/d' -e '/^# define unput/d' -e 's/^yylex()/int _Tt_types_table::yylex()/' -e 's/^[int]*[ ]*yylook(/int _Tt_types_table::yylook(/' -e 's/^[int]*[ ]*yyback(/int _Tt_types_table::yyback(/' -e 's/(p, m)/(int *p, int m)/' -e 's/lex_input/input/' -e 's/lex_output/output/' -e '/^	int \*p;/ d' -e '/lex library/ q' > mp_types_lex.cc

clean::
	$(RM) tt_type_comp mp_types_gram.cc mp_types_gram.h mp_types_lex.cc

space::
	$(RM) tt_type_comp
