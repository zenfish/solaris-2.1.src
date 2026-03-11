#
# @(#)Makefile 1.5 92/10/13 SMI
#
# di/c++ makefile.  This directory contains the .o's needed from libC
# to allow XGL to run without linking in libC.

CPLUSDIR4 = /net/greenacres/export/home/greenacres/xgl/libC
CPLUSDIR5 = /net/motif/usr2/xgl/libC

OSVER:sh=/usr/bin/uname -r | /usr/bin/cut -f1 -d.

CPLUSDIR = $(CPLUSDIR$(OSVER))

# For all these targets just get latest *.o's
setup extract clean:
	@cp $(CPLUSDIR)/new/*.o .
	@cp $(CPLUSDIR)/static/*.o .

info:
	-@sccs info

# To get rid of those nasty error messages
debug-cc debug-ld debug-sb-cc debug-sb-ld debug-static-cc debug-static-ld \
opt-cc opt-ld opt-sb-cc opt-sb-ld profile-cc profile-ld profile-static-cc \
profile-static-ld tcov-cc tcov-ld debug debug-sb debug-static opt opt-db \
opt-sb profile profile-static:
