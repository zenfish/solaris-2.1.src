#
#ident	"@(#)Makefile.com	1.1	90/09/01 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/face/src/Makefile.com
#
# common makefile included for face definitions and rules

# these first two directories are default, see /usr/src/Targetdirs
# only the rootdirs target in /usr/src/Makefile should make them.
#
ROOTOAMBASE=	$(ROOT)/usr/sadm/sysadm
ROOTADDONS=	$(ROOTOAMBASE)/add-ons

# other common directories
ROOTSAVE=	$(ROOT)/usr/sadm/pkg/face/save
ROOTINTF=	$(ROOTSAVE)/intf_install
ROOTADDONSFACE= $(ROOTADDONS)/face
ROOTFACE=	$(ROOTADDONSFACE)/applmgmt/FACE

ROOTVMSYS=	$(ROOT)/usr/vmsys
ROOTOASYS=	$(ROOT)/usr/oasys

ROOTOABIN=	$(ROOTOASYS)/bin
ROOTEXTERN=	$(ROOTOASYS)/info/OH/externals
ROOTSTD=	$(ROOTVMSYS)/standard
ROOTVMBIN=	$(ROOTVMSYS)/bin
ROOTVMLIB=	$(ROOTVMSYS)/lib

$(ROOTVMSYS) $(ROOTOASYS) := DIRMODE= 755

# common installation rules
#
$(ROOTINTF)/% : %
	$(INS.file)

$(ROOTFACE)/% : %
	$(INS.file)

$(ROOTOASYS)/% : oasys/%
	$(INS.file)

$(ROOTOABIN)/% : %
	$(INS.file)

$(ROOTVMSYS)/% : %
	$(INS.file)

$(ROOTVMBIN)/% : %
	$(INS.file)

$(ROOTVMLIB)/% : %
	$(INS.file)
