#ident "@(#)ps_link_test.cc	1.2 5/8/91 Copyright 1991 Sun Microsystems, Inc."

#include <doc/ps_link.h>

#ifdef	DEBUG
int	debug = 0;
#endif	/* DEBUG */

main(int argc, char **argv)
{
#ifdef	DEBUG
	int		c;
#endif	/* DEBUG */

	PSLINK		link1,
			link2,
			link3,
			link4,
		       *link5	= new PSLINK();

#ifdef	DEBUG
	while ((c = getopt(argc, argv, "x:")) != EOF) {
		switch (c) {
		case 'x':
			debug = atoi(optarg);
			break;
		default:
			cerr << "usage: " << argv[0] << "[ -x<0-6> ]\n";
			exit(1);
		}
	}
#endif	/* DEBUG */
		

	link1.Init("%%Link:v1:0:385 496 522 508:view:<OWUG>1069");
	link2.Init("v2 23:1 2 3 4:<OWUG>1039");
	link3.Init("%%Link:v2:23:1 2 3 4:system:echo hello");
	link4.Init("%%Link:v2:1:527 164 555 176:view:foobie bletch");
	link5->Init("");

	link1.InsertAfter(&link2);
	link1.InsertAtEnd(&link3);

	link5->InsertBefore(&link4);
	link3.InsertAfter(&link4);

	DbgHigh("link1: " << link1 << "\n"
		<< "link2: " << link1.Next() << "\n"
		<< "link3: " << link2.Next() << "\n"
		<< "link4: " << (PSLINK *) link5->Prev() << "\n"
		<< "link5: " << link5 << endl);

	exit(0);
}
