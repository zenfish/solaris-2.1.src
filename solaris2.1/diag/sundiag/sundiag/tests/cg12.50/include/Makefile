#
#       @(#)Makefile 1.2 90/05/23 SMI;
#

.DEFAULT:
	sccs get -G$@ $@

SUBDIR= sun sunwindow sbusdev sundev pixrect suntool

all: rasterfile.h strings.h syscall.h
	@for i in $(SUBDIR); do (set -x; cd $$i; make); done

install: all

clean: FRC 
	rm -f rasterfile.h strings.h syscall.h Makefile
	@for i in $(SUBDIR); do (set -x; cd $$i; make clean); done	

lint:

info: FRC
	sccs info

FRC:
