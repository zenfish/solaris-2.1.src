#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

#ident	"@(#)Makefile	1.20	92/11/02 SMI"

#
#	This makefile drives the production of all implementation architecture
#	dependent modules for the sun4d architecture.
#

UTSBASE = ..

include Makefile.sun4d

#
#	The following are SPARC specific (rather than sun4d) specific modules
#	which are required for the sun4d kernel to completely lint. They are
#	not involved in the build in any other way. In order to minimize
#	build time, it is assumed that they are up to date.
#
SPARC_LIB_DIR	 = $(UTSBASE)/sparc/lint-libs

SPARC_LINTS	 =

#
#
#
LINT_LIBS	 = $(LINT_LIB) \
		   $(KMODS:%=$(LINT_LIB_DIR)/llib-l%.ln) \
		   $(SPARC_LINTS:%=$(SPARC_LIB_DIR)/llib-l%.ln)

#
#
#
all		:=	TARGET= all
install		:=	TARGET= install
clean		:=	TARGET= clean
clobber		:=	TARGET= clobber
lint		:=	TARGET= lint
lintlib		:=	TARGET= lintlib
clean.lint	:=	TARGET= clean.lint
modlintlib	:=	TARGET= modlintlib

.KEEP_STATE:

all install clean clobber clean.lint: genassym unix $(KMODS)

lintlib:	unix

modlintlib:	$(KMODS)

genassym unix $(KMODS):	FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

install_h:	FRC
	@cd sys; pwd; $(MAKE) install_h
	@cd vm; pwd; $(MAKE) install_h

#
#	Full kernel lint target.
#
lint:	lintlib modlintlib $(SPARC_LINTS)
	@-$(ECHO) "\nFULL KERNEL: global crosschecks:"
	@$(LINT) $(LINTFLAGS) $(LINT_LIBS)

$(SPARC_LINTS):
	@cd $(SPARC_LIB_DIR)/$@; pwd; make lintlib

#
# The cscope.out file is made in the current directory and spans only
# its architecture.
# Things to note:
#	1. We use relative names for cscope and tags.
#	2. We *don't* remove the old cscope.out file, because cscope is
#	   smart enough to only build what has changed.  It can be
#	   confused, however, if files are renamed or removed, so it may
#	   be necessary to manually remove cscope.out if a lot of
#	   reorganization has occured.
#
CSDIR	= ..
CSDIRS	= sun4d srmmu sparc sun common
CSPATHS	= $(CSDIRS:%=$(CSDIR)/%)
CSINCS	= $(CSPATHS:%=-I%)
CSCOPE	= cscope
CTAGS	= ctags

.PRECIOUS: cscope.out

cscope.out: cscope.files FRC
	cscope -b

cscope.files:	stop_list FRC
	@$(RM) -f cscope.files
	echo $(CSINCS) > cscope.files
	find $(CSPATHS) \
		-name SCCS -prune -o -type d -name '.del-*' -prune -o \
		-type f \( -name '*.[chs]' -o -name \*.il -o \
		-name \*.il.cpp \) -print | \
		fgrep -v -f stop_list | sort >> cscope.files
	@wc -l cscope.files
#
# Create a tags data base, similar to above.
# Since assembler files now contain C fragments for lint,
# the lint fragments will allow ctags to "work" on assembler.
#
# Yeah right, and dogs can fly.  Assembler comments and such can
# confuse ctags, let's do this the old fashioned way.
#
tags: cscope.files
#	ctags -wt `sed 1d cscope.files`
#
	sed 1d cscope.files > tags.list
	ctags -wt `grep '\.[ch]$$' tags.list`
	egrep '(ENTRY|ENTRY_NP)2*\(' `egrep '\.s$$|\.il.cpp$$' tags.list` | \
		sed \
		-e 's|^\(.*\):\(.*ENTRY(\)\([^)]*\)\().*\)|\3	\1	/^\2\3\4$$/|' \
		-e 's|^\(.*\):\(.*ENTRY_NP(\)\([^)]*\)\().*\)|\3	\1	/^\2\3\4$$/|' \
		-e 's|^\(.*\):\(.*ENTRY2(\)\([^,]*\)\(, *\)\([^)]*\)\().*\)|\3	\1	/^\2\3\4\5\6$$/\
\5	\1	/^\2\3\4\5\6$$/|' \
		-e 's|^\(.*\):\(.*ENTRY_NP2(\)\([^,]*\)\(, *\)\([^)]*\)\().*\)|\3	\1	/^\2\3\4\5\6$$/\
\5	\1	/^\2\3\4\5\6$$/|' >> tags
	sort -u -o tags tags

FRC:

