#
# @(#)Makefile	1.5 7/15/88
#
DOCS=	refcount.ms
TESTS=	testprimitive
TARGETS=${DOCS:.ms=.dit}
PRINT_TARGS=	${TARGETS:.dit=.print}
PVIEW_TARGS=	${TARGETS:.dit=.pview}

DIR=	/usr/doctools/bin
PRINT=	ditprint
PVIEW=	preview3

all:	print test

print: ${PRINT_TARGS}

#
# Refcount document
#
refcount.print: refcount.dit
	${DIR}/${PRINT} refcount.dit
refcount.pview: refcount.dit
	${DIR}/${PVIEW} refcount.dit
refcount.dit: refcount.ms ref.info ref.types app.ref
	soelim refcount.ms | tbl | ${DIR}/troff -Tlw -t -rF1 -ms > refcount.dit

#
# space_war plan and status
#
print_space: space_war
	enscript -F Times-Bold12 -f Times-Roman12 -k space_war

test: ${TESTS}

testprimitive: testprim.ps
	rm -f testprimitive
	cp testprim.ps testprimitive
	chmod +x testprimitive
