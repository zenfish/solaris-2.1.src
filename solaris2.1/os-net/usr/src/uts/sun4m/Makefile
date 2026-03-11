#
# uts/sun4m/Makefile
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
#ident	"@(#)Makefile	1.14	92/11/02 SMI"
#
#	This makefile drives the production of all implementation architecture
#	dependent modules for the sun4m architecture.
#

UTSBASE = ..

include Makefile.sun4m

#
#	The following are SPARC specific (rather than sun4m) specific modules
#	which are required for the sun4m kernel to completely lint. They are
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
# the sun4m architecture.
# Things to note:
#     1. We use relative names for cscope and tags
#     2. we *don't* remove the old cscope.out files, becasue cscope is
#        smart enough to only build what has changed.  It can be
#        confused, however, if files are renamed or removed, so it may
#        be necessary to manually remove cscope.out if a lot of
#        reorganization has occured.
#
CSDIR	= ..
CSDIRS	= sun4m srmmu sparc sun common
CSPATHS	= $(CSDIRS:%=$(CSDIR)/%)
CSINCS	= $(CSPATHS:%=-I%)
CSCOPE	= cscope
CTAGS	= ctags

cscope.out: cscope.files FRC
	${CSCOPE} -b -f `pwd`/cscope.out

cscope.files: FRC
	@$(RM) cscope.files
	echo "$(CSINCS)" > cscope.files
	find $(CSPATHS) -name SCCS -prune -o \
	    -type d -name '.del-*' -prune -o -type f \
	    \( -name '*.[csh]' -o -name 'Makefile*' -o -name '*.il' \) \
	    -print >> cscope.files
	@wc -l cscope.files

#
# Create a tags data base, similar to above.
# Since assembler files now contain C fragments for lint,
# the lint fragments will allow ctags to "work" on assembler.
# Things to note:
#	1. We put plain files before headers, and .c before .s (because
#	   ctags doesn't understand assembly comments).
#	2. We *don't* sort the output of find, as we want functions in
#	   architecture directories to take precedence over those in
#	   sun, and those over those in common.
#
tags: tags.list FRC
	${CTAGS} -wt `cat tags.list`

# THIS IS A KLUDGE
# We should really only list the files we use to build the kernel; this
# picks up things like mpsas directories which are not used in normal
# kernels.

tags.list: cscope.files
	@$(RM) tags.list
	grep '\.c$$' cscope.files | grep -v '/mpsas/' | grep -v '/sas/' \
		> tags.list
	grep '\.h$$' cscope.files | grep -v '/mpsas/' | grep -v '/sas/' \
		>> tags.list
	grep '\.s$$' cscope.files | grep -v '/mpsas/' | grep -v '/sas/' \
		>> tags.list

FRC:

