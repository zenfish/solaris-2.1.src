#ident "@(#)dvwhere.cc	1.2 91/08/23 Copyright 1990 Sun Microsystems, Inc."

#include <doc/rpc_clnt.h>
#include <xview/xview.h>

/*
 * dvwhere: determine which document is currently displayed in the Viewer
 *
 * Sends a "WhereAmI" message to the docviewer via RPC.
 */

RPC_CLNT	*rpcClnt;
char		*progName;
int		debug = 0;
void		Usage();


main(int argc, char **argv)
{
	STRING		whereami;
	int		c;
	char		*slash;
	extern char	*optarg;
	extern int	optind;
	

	/*
	 * Initialize XView.
	 * RPC_CLNT needs this.
	 */
	xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv, NULL);


	/*
	 * Parse command line args.
	 */
	progName = argv[0];
	if ((slash = strrchr(progName, '/'))  !=  NULL)
		progName = slash + 1;

	while ((c = getopt(argc, argv, "x:"))  !=  EOF) {
		
		switch (c) {
		case 'x':
			debug = atoi(optarg);
			break;

		default:
			Usage();
			break;
		}
	}

	if (optind != argc)
		Usage();


	/*
	 * Create Viewer rpc link.
	 */
	if ((rpcClnt = new RPC_CLNT())  ==  NULL  ||
	     rpcClnt->Init()            !=  STATUS_OK) {
		cerr << progName << ": can't initialize rpc connection\n";
		exit(1);
	}


	/*
	 * Verify Viewer is present.
	 */
	if ( ! rpcClnt->ViewerPresent()) {
		cerr << progName << ": no Viewer present\n";
		exit(1);
	}


	/*
	 * Ask Viewer about the document on the current page.
	 */
	if ((whereami = rpcClnt->WhereAmI())  ==  NULL_STRING) {
		cerr << progName << ": can't identify current page\n";
		exit(1);
	}

	cout << whereami << endl;

	delete(rpcClnt);

	exit(0);
}

void
Usage()
{
	cerr << "usage: " << progName << endl;
	exit(1);
}
