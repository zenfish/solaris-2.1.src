/*
 * Change ANSI-C style concatenated string literals to old C literals.
 */

#include <stdio.h>
#include <ctype.h>

enum	states {IDLE, INQUOTE, OUTQUOTE};
char buf[BUFSIZ];		/* storage buffer */
char *sp = buf;			/* storage pointer */
char *prog;			/* our name */

#define	SEEN	1
#define	NOTSEEN	0

/*
 * Stored string manipulation routines.
 */
void
store(c)
	char c;
{

	*sp++ = c;
	if ((sp - buf) >= BUFSIZ) {
		fprintf(stderr, "%s: too many whitespace characters\n", prog);
		exit(1);
	}
}

void
delete_store()
{

	sp = buf;
}

void
emit_store()
{
	char *cp;

	for (cp = buf; cp != sp; cp++)
		putchar(*cp);
	delete_store();
}

main(argc, argv)
	int argc;
	char *argv[];
{
	char c;				/* temporary */
	enum states state = IDLE;	/* current state */
	int escape;			/* escape `\' flag */

	prog = argv[0];

	/*
	 * Work a simple FSM that scans string ends and omits any
	 * sequence of the form <close-quote><white-space><open-quote>.
	 * It's also simple-minded in that it assumes that all quote's
	 * match up.
	 */
	while ((c = getchar()) != EOF) {
		switch (state) {

		/*
		 * IDLE state: emit all characters.  Open-quote causes
		 * transition to INQUOTE, otherwise, remain IDLE.
		 */
		case IDLE:
			putchar(c);
			if (c == '"' && escape == NOTSEEN)
				state = INQUOTE;
			break;

		/*
		 * INQUOTE state: emit all characters unless encountering
		 * a close-quote, then start storing and go to OUTQUOTE.
		 */
		case INQUOTE:
			if (c == '"' && escape == NOTSEEN) {
				state = OUTQUOTE;
				store(c);
			} else
				putchar(c);
			break;

		/*
		 * OUTQUOTE state: as long as we receive whitespace, store.
		 * If we see an open-quote, then return to INQUOTE, deleting
		 * the store and omitting the quote.  On any other character,
		 * emit the store and the character and return to IDLE.
		 */
		case OUTQUOTE:
			if (isspace(c))
				store(c);
			else if (c == '"' && escape == NOTSEEN) {
				delete_store();
				state = INQUOTE;
			} else {
				emit_store();
				putchar(c);
				state = IDLE;
			}
			break;
		}

		if (c == '\\')
			escape = SEEN;
		else
			escape = NOTSEEN;
	}

	/*
	 * End of file handling depends upon state we're in.
	 */
	switch (state) {
	case IDLE:			/* do nothing */
		break;
	case INQUOTE:			/* odd number of quotes */
		fprintf(stderr, "%s: warning: odd number of \"'s\n", prog);
		break;
	case OUTQUOTE:			/* EOF follows closing quote/space */
		emit_store();
		break;
	}
	return (0);
}
