/* @(#)test.c	2.3 - 91/01/05 */

#include <stdio.h>
#include <varargs.h>
#include "obj.h"

int mt_debugging = 1;


main(argc, argv)
int	argc;
char	*argv[];
{
	FILE *fp;
	struct msg *msg;
	struct attach *at;
	struct folder_obj *folder;
	int external;
	char name [80];
	char buff [8];

	if (argc != 2)
	{
		fprintf (stderr, "Usage: %s mail-file\n", argv[0]);
		exit (1);
	}

	/* initalize the hash table for ignores/retain/alias mm_write_msg */
	init_globals();

	/* open the folder without locking */
	folder = folder_methods.fm_read( argv[1], NULL, NULL );
	if (folder == NULL)
	{
		fprintf (stderr, "Can't read folder %s\n", argv[1]);
		exit (1);
	}
	for (msg = msg_methods.mm_first(folder); msg != NULL;
	     msg = msg_methods.mm_next(msg))
	{
		if (!(int) msg_methods.mm_get (msg, MSG_IS_ATTACHMENT))
		{
			/* text message: write it the whole message */
			msg_methods.mm_write_msg(msg, 0, stdout);
		}
		else
		{
			/* attachment: ask if user wants to externalize it
			 * after the read.
			 */
			for (at = attach_methods.at_first(msg); at != NULL;
			     at = attach_methods.at_next(at))
			{
				sprintf (name, "/tmp/%s",
					at->at_name ? at->at_name : "No_Name");
				mktemp (name);
				printf ("Externalized to %s? [y|n] ", name);
				gets (buff);
				if (buff[0] == 'y')
					external = 1;
				else
					external = 0;
				attach_methods.at_read (at, name, external);
			}
		}
	}

	printf("Saving changes to %s.save?  Press <RETURN> to start:", argv[1]);
	gets (name);

	sprintf (name, "%s.save", argv[1]);
	fp = fopen (name, "w");
	for (msg = msg_methods.mm_first(folder); msg != NULL;
	     msg = msg_methods.mm_next(msg))
	{
		if (attach_methods.at_first(msg))
			msg_methods.mm_write_attach (msg, 0, fp);
		else
			msg_methods.mm_write_msg (msg, 0, fp);
	}
	fclose (fp);

	for (msg = msg_methods.mm_first(folder); msg != NULL;
	     msg = msg_methods.mm_next(msg))
	{
		msg_methods.mm_free_msg (msg);
	}

	exit( 0 );
}
