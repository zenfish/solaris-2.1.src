CFLAGS += $(DBX)

MKFILES	= Makefile
DOCS	= comp.int.doc
HDRS	= makestate.h

SRCS =  comp_depinfo.c comp_makestate.c \
	cpp_depinfo.c cpp_makestate.c \
	ld_depinfo.c ld_makestate.c \
	depinfo.c makestate.c lock.c

ALLFILES = $(MKFILES) $(DOCS) $(HDRS) $(SRCS)

OBJS	= $(SRCS:.c=.o)

comp.int.a: $(OBJS)
	ar rv $@ $(OBJS)
	ranlib $@

clean:
	rm -f $(OBJS) comp.int.a

install rinstall:
	-mkdir ${DESTDIR}/usr ${DESTDIR}/usr/nse ${DESTDIR}/usr/nse/lib \
		${DESTDIR}/usr/nse/lib/comp.int
	install -m 644 comp.int.a ${DESTDIR}/usr/nse/lib
	@for i in ${ALLFILES}; do \
		install -m 444 $$i ${DESTDIR}/usr/nse/lib/comp.int; \
	done;
