#ident "@(#)idlookup.cc	1.4 91/08/23 Copyright 1990 Sun Microsystems, Inc."

#include "idtab.h"


int	debug = 0;
int	verbose = 0;


STRING	pgmname;
void	Usage();


main(int argc, char **argv)
{
	IDTAB		*idtab;
	STRING		idpath;
	STRING		key;
	BOOL		newkey = BOOL_FALSE;
	BOOL		create = BOOL_FALSE;
	BOOL		readkey = BOOL_FALSE;
	int		id;
	int		oflags;
	int		c;
	extern char    *optarg;
	extern int	optind;

	
	if ((pgmname = strrchr(argv[0], '/'))  ==  NULL_STRING)
		pgmname = argv[0];


	/*
	 * Parse command line arguments.
	 */
	while ((c = getopt (argc, argv, "cf:nsvx:")) != EOF) {

		switch (c) {
#ifdef	DEBUG
		case 'x':
			debug = atoi(optarg);
			break;
#endif
		case 'f':
			idpath = optarg;
			break;

		case 'c':
			create = BOOL_TRUE;
			break;

		case 'n':
			newkey = BOOL_TRUE;
			break;

		case 's':
			readkey = BOOL_TRUE;
			break;

		case 'v':
			verbose = 1;
			break;

		default:
			Usage ();
			exit(1);
		}
	}


	/*
	 * Allocate new id table object.
	 */
	if ((idpath == NULL_STRING) &&
	    (idpath = getenv("IDPATH")) == NULL_STRING) {
		Usage();
		exit(1);
	}

	if ((idtab = new IDTAB(idpath))  ==  NULL) {
		cerr << pgmname << ": out of memory" << endl;
		exit(1);
	}


	/*
	 * Create new id table.
	 */
	if (create) {

		/*
		 * Make sure there are no more arguments
		 * on the command line.
		 */
		if (optind != argc) {
			Usage();
			exit(1);
		}

		/*
		 * See if id table already exists.
		 * (This is not considered an error.
		 */
		if (idtab->Exists()) {
			if (verbose) {
				cerr	<< pgmname
					<< ": id table already exists: "
					<< idpath
					<< endl;
			}
			exit(0);
		}

		if (verbose) {
			cerr	<< pgmname << ": creating new id table: "
				<< idpath
				<< endl;
		}


		/*
		 * Create it.
		 */
		if (idtab->Open(O_RDWR|O_CREAT, 0644)) {
			cerr	<< pgmname << ": can't create id table: "
				<< idpath
				<< endl;
			exit(1);
		}

		exit(0);
	}


	/*
	 * Get key from stdin.
	 */
	if (readkey) {

		char	buf[1024];

		/*
		 * Command line should be empty.
		 */
		if (optind != argc) {
			Usage();
			exit(1);
		}

		/*
		 * Read key.
		 */
		cin.getline(buf, 1024);

		if (cin.fail()) {
			cerr	<< pgmname << ": can't read key from stdin"
				<< endl;
			exit(1);
		}

		key = buf;

	} else {

		/*
		 * Get key from command line.
		 */
		if (optind != argc-1) {
			Usage();
			exit(1);
		}

		key = argv[optind];
	}


	/*
	 * Verify that id table exists.
	 */
	if ( ! idtab->Exists()) {
		cerr	<< pgmname << ": id table non-existent: "
			<< idpath
			<< endl;
		exit(1);
	}


	/*
	 * Open id table.
	 */
	oflags = (newkey ? O_RDWR : O_RDONLY);

	if (idtab->Open(oflags)) {
		cerr	<< pgmname << ": can't open id table: "
			<< idpath
			<< endl;
		exit(1);
	}


	/*
	 * Do that thing.
	 */
	if (newkey) {

		if (verbose) {
			cerr << pgmname << ": adding key to table: "
				<< key << endl;
		}

		if ((id = idtab->AddKey(key))  <  0) {
			cerr << pgmname << ": can't add key to table: "
				<< key << endl;
			exit(1);
		}

	} else {

		if (verbose) {
			cerr << pgmname << ": looking up key in table: "
				<< key << endl;
		}

		if ((id = idtab->LookupId(key))  <  0) {
			cerr << pgmname << ": can't find key in table: "
				<< key << endl;
			exit(1);
		}
	}

	cout << id << endl;

	exit(0);
}

void
Usage()
{
	cerr	<< "Usage: "						<< endl

	<< "\tTo lookup existing key in id table:"			<< endl
	<< "\t\t" << pgmname << " -f <idpath> <key>"			<< endl
									<< endl
	<< "\tUse '-n' to add new key to id table:"			<< endl
	<< "\t\t" << pgmname << " -n -f <idpath> <key>"			<< endl
									<< endl
	<< "\tUse '-s' to pass key via stdin:"				<< endl
	<< "\t\techo $KEY | " << pgmname << " -s -f <idpath>"		<< endl
									<< endl
	<< "\tUse '-c' to create new id table:"				<< endl
	<< "\t\t" << pgmname << " -c -f <idpath>"			<< endl
									<< endl
	<< "\tUse $IDPATH to specify id table via environ variable: "	<< endl
	<< "\t\tsetenv $IDPATH <idpath> ; " << pgmname << " <key>"	<< endl
	<< endl;
}
