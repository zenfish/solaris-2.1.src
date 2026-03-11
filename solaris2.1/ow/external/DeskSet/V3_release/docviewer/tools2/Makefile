#
# @(#)Makefile	1.8 91/08/02 Copyright 1990 Sun Microsystems, Inc.
#
CC		=	cc

DEFINES		=	$(DEBUG)
CCFLAGS		+=	$(OPTIM) $(DEFINES) $(INCLPATH)
CFLAGS		+=	$(OPTIM) $(DEFINES) $(INCLPATH)

TOOLS		=	checkbook	\
			checkbookdb	\
			checkbookpages	\
			checkbookview	\
			checkcoll	\
			checkdocdir	\
			checkfile	\
			checkfilelinks	\
			checkimage	\
			checkindex	\
			checklinks	\
			checkmanpages	\
			checkps		\
			checkpsfiles	\
			checkviewman	\
			checkviewprint	\
			checkxref	\
			doxref		\
			ftcout		\
			ftiprt		\
			listbookcruft	\
			listbookfiles	\
			listbooks	\
			listcollcruft	\
			listcollfiles	\
			listimagefiles	\
			listindexcruft	\
			listindexfiles	\
			listtocfiles	\
			stat		\
			watchviewer

.KEEP_STATE:

all:		$(TOOLS)


ftcout:


ftiprt:


install install_dv1.1:	


install_tools:	$(TOOLS)
		install -o bin -g bin -m 755 $(TOOLS) $(INSTALLDIR)

clean:
		rm -f $(OBJECTS) core *~
		

really_clean:	clean
		rm -f $(TOOLS)
		sccs clean

list:
		@echo Makefile $(SOURCES) 

list_tools:
		@echo $(TOOLS)
