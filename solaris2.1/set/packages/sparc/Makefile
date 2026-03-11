#
# @(#)Makefile 1.19 92/07/20 SMI
#


AUDIT	=  /net/zounds/release/jupiter/bin/dev_audit
DESTDIR	=
PACKAGES= \
	SPROacomp \
	SPROcc \
	SPROcpl \
	SPROf77 \
	SPROf77xv \
	SPROlang \
	SPROpas \
	SPROpasxv \
	SPROutool \
	SUNWbtool \
	SUNWlibm

PKGDIR  = setpkgdir
PKGRM   = pkgrm
TARGET_DIR=`pwd`

all: $(PACKAGES)

$(PACKAGES): FRC
	cd $@; $(MAKE) DESTDIR=$(DESTDIR) TARGET_DIR=${TARGET_DIR}

audit: FRC
	for i in $(PACKAGES) ; \
	do \
		(cd $$i; $(AUDIT) $$i) ; \
	done

# Install these packages on a 5.0 machine, after removing them first.
install:	FRC
	@$(PKGRM) $(PACKAGES)
	@for i in $(PACKAGES) ;\
	do \
		(cd $$i ; pkgadd -d `pwd` $$i) ;\
	done

clean clobber: FRC
	for i in $(PACKAGES) ; \
	do \
		(cd $$i; $(MAKE) $@) ; \
	done

FRC:
