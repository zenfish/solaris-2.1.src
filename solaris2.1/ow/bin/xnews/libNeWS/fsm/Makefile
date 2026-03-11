all:		parser fsm.actions

parser:		parser.c tables.h
	cc -o parser parser.c

tables.h:	fsm
	./fsm > tables.h

fsm:		fsm.c fsm.h
	cc -o fsm fsm.c

fsm.c:		fsm.awk fsm.moves
	awk -f fsm.awk fsm.moves > fsm.c

clean:
	rm -f fsm.c fsm tables.h parser

