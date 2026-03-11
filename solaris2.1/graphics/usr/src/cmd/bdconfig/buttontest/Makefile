#
# @(#)Makefile @(#)Makefile 1.1 92/09/23 SMI
# buttontest/Makefile
#
# If OPENWINHOME is not set in the environment, set it here.
#

HDRS=	button_icon.h off_off_icon.h on_on_icon.h on_off_icon.h \
		off_on_icon.h button_mask_icon.h buttontest.h
XSRC=	x_buttontest.c x_diag.c
XOBJ=	$(XSRC:.c=.o)
EXEC=	x_buttontest

CFLAGS=	-O -I$(OPENWINHOME)/share/include

XLIB=	-L$(OPENWINHOME)/lib -lxview -lolgx -lX11
LIBS=   $(XLIB) -lm

INSFILES= Makefile $(XSRC) $(HDRS)
INSDIR=	$(DESTDIR)/usr/demo/BUTTONBOX
OWNER=  bin

.KEEP_STATE:

x_buttontest:	$(XOBJ)
	$(CC) $(CFLAGS) -o $@ $(XOBJ) $(LIBS)

install: $(INSFILES) $(HDRS)
	install -d -m 755 -o $(OWNER) $(INSDIR)
	install -m 555 -o $(OWNER) $(EXEC) $(INSDIR)
	install -m 644 -o $(OWNER) $(INSFILES) $(INSDIR)

clean:
	$(RM) *.o a.out core $(EXEC)
