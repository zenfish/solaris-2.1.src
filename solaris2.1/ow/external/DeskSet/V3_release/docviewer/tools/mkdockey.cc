#ident "@(#)mkdockey.cc	1.2 90/08/23 Copyright 1990 Sun Microsystems, Inc."

#include <doc/docid.h>


int	debug = 0;


STRING		pgmname;
STRING		USAGE = " <dockey precursor>";

void		Usage();
STATUS		BookGen(STRING &, BOOK *);
DOCUMENT	*CreateRoot(STRING &);
BOOK		*CreateBook(STRING &, STRING &, STRING &);


main(int argc, char **argv)
{
	STRING		dockey;
	STRING		precursor;
	int		c;
	extern char    *optarg;
	extern int	optind;

	
	if ((pgmname = rindex(argv[0], '/'))  ==  NULL)
		pgmname = argv[0];


	while ((c = getopt (argc, argv, "x:")) != EOF) {

		switch (c) {
#ifdef	DEBUG
		case 'x':
			debug = atoi(optarg);
			break;
#endif
		default:
			Usage ();
			exit(1);
		}
	}

	if (optind == argc-1) {
		precursor = argv[optind];
	} else {
		Usage();
		exit(1);
	}


	if ((dockey = CvtStringToDocKey(precursor))  ==  NULL) {
		cerr << pgmname << ": can't create doc key from " << precursor << endl;
		exit(1);
	}

	cout << dockey << endl;

	exit(0);
}

void
Usage()
{
	cerr << "usage: " << pgmname << USAGE << endl;
}
