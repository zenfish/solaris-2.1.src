#
# @(#)customer-svr4.mk	1.1 91/10/22 SMI
#
# Makefile for the Olit Programmer's Guide's Examples
#
 
SUBDIRS =	Abbrev \
		BulletinBoard \
		Caption \
		CheckBox \
		ControlArea \
		Exclusives \
		Flat \
		FooterPanel \
		Form \
		Gauge \
		Help \
		Menu \
		MenuButton \
		Notice \
		OblongButton \
		PopupWindow \
		RectButton \
		RubberTile \
		Scrollbar \
		ScrolledWindow \
		ScrollingList \
		Shells \
		Slider \
		StaticText \
		TextEdit \
		TextField
 
all:
		-@for i in ${SUBDIRS}; do \
		(       echo "<<< Descending into directory: $$i >>>"; \
			cd $$i; \
			${MAKE} ${MFLAGS} all; \
			cd ..; \
		); done
 
clean:
		-@for i in ${SUBDIRS}; do \
		(       echo "<<< Descending into directory: $$i >>>"; \
			cd $$i; \
			${MAKE} ${MFLAGS} clean; \
			cd ..; \
		); done
