#
# @(#)Makefile 1.4 90/11/21 SMI
#
# Copyright (c) 1991, by Sun Microsystems, Inc.
#
# cmd/loadkeys/Makefile

PROG= loadkeys dumpkeys

KEYTABLES = us belgium_france germany swiss_german swiss_french uk canada \
	denmark italy netherlands norway portugal spain_latin_america \
	sweden_finland japan korea taiwan layout_20njle korea layout_81 \
	layout_82 reset germany_5 norway_5 sweden_5 uk_5 italy_5 \
	portugal_5 swiss_french_5 us_5 denmark_5 netherlands_5 spain_5 \
	swiss_german_5 france_5 japan_5 korea_5 taiwan_5 canadian_french_5

include ../Makefile.cmd

ROOTKEYDIR= $(ROOTSHLIB)/keytables
ROOTKEYTABLES= $(KEYTABLES:%=$(ROOTKEYDIR)/%)

# there is an install target for each ROOT layout link
#
LAYOUTS=layout_00 layout_01 layout_02 layout_03 layout_04 layout_05 \
	layout_06 layout_07 layout_08 layout_09 layout_0a layout_0b \
	layout_0c layout_0d layout_0e layout_10 layout_11 layout_20 \
	layout_21 layout_22 layout_23 layout_24 layout_25 \
	layout_26 layout_27 layout_28 layout_29 layout_2a layout_2b \
	layout_2c layout_2d layout_2e layout_2f \
	layout_30 layout_31 layout_32

ROOTLINKS= $(LAYOUTS:%=$(ROOTKEYDIR)/%)

$(ROOTKEYTABLES) := FILEMODE = 444

# install rule
$(ROOTKEYDIR)/%: %
	$(INS.file)

.KEEP_STATE:

all:  $(PROG) $(KEYTABLES)

install: all $(ROOTPROG) $(ROOTKEYDIR) $(ROOTKEYTABLES) $(ROOTLINKS)

$(ROOTKEYDIR):
	$(INS.dir)

# install targets for ROOT layout links
#
$(ROOTKEYDIR)/layout_00: $(ROOTKEYDIR)/us
	$(RM) $@; $(LN) $(ROOTKEYDIR)/us $@

$(ROOTKEYDIR)/layout_01: $(ROOTKEYDIR)/us
	$(RM) $@; $(LN) $(ROOTKEYDIR)/us $@

$(ROOTKEYDIR)/layout_02: $(ROOTKEYDIR)/belgium_france
	$(RM) $@; $(LN) $(ROOTKEYDIR)/belgium_france $@

$(ROOTKEYDIR)/layout_03: $(ROOTKEYDIR)/canada
	$(RM) $@; $(LN) $(ROOTKEYDIR)/canada $@

$(ROOTKEYDIR)/layout_04: $(ROOTKEYDIR)/denmark
	$(RM) $@; $(LN) $(ROOTKEYDIR)/denmark $@

$(ROOTKEYDIR)/layout_05: $(ROOTKEYDIR)/germany
	$(RM) $@; $(LN) $(ROOTKEYDIR)/germany $@

$(ROOTKEYDIR)/layout_06: $(ROOTKEYDIR)/italy
	$(RM) $@; $(LN) $(ROOTKEYDIR)/italy $@

$(ROOTKEYDIR)/layout_07: $(ROOTKEYDIR)/netherlands
	$(RM) $@; $(LN) $(ROOTKEYDIR)/netherlands $@

$(ROOTKEYDIR)/layout_08: $(ROOTKEYDIR)/norway
	$(RM) $@; $(LN) $(ROOTKEYDIR)/norway $@

$(ROOTKEYDIR)/layout_09: $(ROOTKEYDIR)/portugal
	$(RM) $@; $(LN) $(ROOTKEYDIR)/portugal $@

$(ROOTKEYDIR)/layout_0a: $(ROOTKEYDIR)/spain_latin_america
	$(RM) $@; $(LN) $(ROOTKEYDIR)/spain_latin_america $@

$(ROOTKEYDIR)/layout_0b: $(ROOTKEYDIR)/sweden_finland
	$(RM) $@; $(LN) $(ROOTKEYDIR)/sweden_finland $@

$(ROOTKEYDIR)/layout_0c: $(ROOTKEYDIR)/swiss_french
	$(RM) $@; $(LN) $(ROOTKEYDIR)/swiss_french $@

$(ROOTKEYDIR)/layout_0d: $(ROOTKEYDIR)/swiss_german
	$(RM) $@; $(LN) $(ROOTKEYDIR)/swiss_german $@

$(ROOTKEYDIR)/layout_0e: $(ROOTKEYDIR)/uk
	$(RM) $@; $(LN) $(ROOTKEYDIR)/uk $@

$(ROOTKEYDIR)/layout_10: $(ROOTKEYDIR)/korea
	$(RM) $@; $(LN) $(ROOTKEYDIR)/korea $@

$(ROOTKEYDIR)/layout_11: $(ROOTKEYDIR)/taiwan
	$(RM) $@; $(LN) $(ROOTKEYDIR)/taiwan $@

$(ROOTKEYDIR)/layout_20: $(ROOTKEYDIR)/japan
	$(RM) $@; $(LN) $(ROOTKEYDIR)/japan $@

$(ROOTKEYDIR)/layout_21: $(ROOTKEYDIR)/us_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/us_5 $@

$(ROOTKEYDIR)/layout_22: $(ROOTKEYDIR)/us_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/us_5 $@

$(ROOTKEYDIR)/layout_23: $(ROOTKEYDIR)/france_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/france_5 $@

$(ROOTKEYDIR)/layout_24: $(ROOTKEYDIR)/denmark_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/denmark_5 $@

$(ROOTKEYDIR)/layout_25: $(ROOTKEYDIR)/germany_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/germany_5 $@

$(ROOTKEYDIR)/layout_26: $(ROOTKEYDIR)/italy_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/italy_5 $@

$(ROOTKEYDIR)/layout_27: $(ROOTKEYDIR)/netherlands_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/netherlands_5 $@

$(ROOTKEYDIR)/layout_28: $(ROOTKEYDIR)/norway_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/norway_5 $@

$(ROOTKEYDIR)/layout_29: $(ROOTKEYDIR)/portugal_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/portugal_5 $@

$(ROOTKEYDIR)/layout_2a: $(ROOTKEYDIR)/spain_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/spain_5 $@

$(ROOTKEYDIR)/layout_2b: $(ROOTKEYDIR)/sweden_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/sweden_5 $@

$(ROOTKEYDIR)/layout_2c: $(ROOTKEYDIR)/swiss_french_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/swiss_french_5 $@

$(ROOTKEYDIR)/layout_2d: $(ROOTKEYDIR)/swiss_german_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/swiss_german_5 $@

$(ROOTKEYDIR)/layout_2e: $(ROOTKEYDIR)/uk_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/uk_5 $@

$(ROOTKEYDIR)/layout_2f: $(ROOTKEYDIR)/korea_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/korea_5 $@

$(ROOTKEYDIR)/layout_30: $(ROOTKEYDIR)/taiwan_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/taiwan_5 $@

$(ROOTKEYDIR)/layout_31: $(ROOTKEYDIR)/japan_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/japan_5 $@

$(ROOTKEYDIR)/layout_32: $(ROOTKEYDIR)/canadian_french_5
	$(RM) $@; $(LN) $(ROOTKEYDIR)/canadian_french_5 $@

clean:
	$(RM) loadkeys.c

include ../Makefile.targ

# explicit yacc work for the NSE
#
loadkeys.c: loadkeys.y
	$(YACC.y) loadkeys.y
	mv y.tab.c $@

loadkeys: loadkeys.c
	$(LINK.c) -o $@ loadkeys.c $(LDLIBS)
	$(POST_PROCESS)
