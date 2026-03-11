#
# @(#)Makefile @(#)Makefile 1.1 92/09/23 SMI
# dialtest/Makefile
#
# If OPENWINHOME is not set in the environment, set it here.
#

HDRS=	dial_icon.h dial_mask_icon.h dialtest.h
XSRC=	x_diag.c x_dialtest.c x_dump.c x_pw_circle.c
XOBJ=	$(XSRC:.c=.o)
EXEC=	x_dialtest

CFLAGS	= -O -I$(OPENWINHOME)/share/include

XLIB=	-L$(OPENWINHOME)/lib -lxview -lolgx -lX11
LIBS=	$(XLIB) -lm

INSFILES= Makefile $(XSRC) $(HDRS)
INSDIR= $(DESTDIR)/usr/demo/DIALBOX
OWNER=	bin

.KEEP_STATE:

x_dialtest: $(XOBJ)
	$(CC) $(CFLAGS) -o $@ $(XOBJ) $(LIBS)

install: $(INSFILES) $(HDRS)
	install -d -m 755 -o $(OWNER) $(INSDIR)
	install -m 555 -o $(OWNER) $(EXEC) $(INSDIR)
	install -m 644 -o $(OWNER) $(INSFILES) $(INSDIR)

clean:
	$(RM) *.o a.out core $(EXEC)
