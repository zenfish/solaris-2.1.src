# This is the makefile for the dl() stubs.
 
ROOT =
MAINS = libdl_stubs.a libsunosi.a
INC = $(ROOT)/usr/include
CFLAGS = -O -I$(INC)
STRIP = strip
SIZE = size
LINT = lint
OBJECTS = dl_stubs.o osi.o
SRCS = $(OBJS:%.o=%.c)

all:	$(MAINS)

libdl_stubs.a: dl_stubs.o
	$(AR) rv $@ dl_stubs.o

libsunosi.a: osi.o
	$(AR) rv $@ osi.o

dl_stubs.o:	dl_stubs.c

install: all
	$(INS) -f $(ROOT)/usr/lib -m 644 -u bin -g bin libdl_stubs.a
	$(INS) -f $(ROOT)/usr/lib -m 644 -u bin -g bin libsunosi.a

lint: 
	$(LINT) $(CFLAGS) $(SRCS)

clean:
	rm -f $(OBJECTS)

clobber: clean
	rm -f $(MAINS)

size: all
	$(SIZE) $(OBJECTS)

