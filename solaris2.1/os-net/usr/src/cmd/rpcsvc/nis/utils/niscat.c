/*
 *	niscat.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)niscat.c	1.6	92/07/14 SMI"

/*
 * niscat.c
 *
 * nis+ table cat utility
 */

#include <stdio.h>
#include <rpc/rpc.h>
#include <rpcsvc/nis.h>

extern int 	optind;
extern char	*optarg;


#define BINARY_STR "*B*"


struct pl_data {
	unsigned flags;
	char ta_sep;
};

#define	PL_BINARY 1

int
print_line(tab, ent, udata)
	char *tab;
	nis_object *ent;
	void *udata;
{
	register entry_col *ec = ent->EN_data.en_cols.en_cols_val;
	register int ncol = ent->EN_data.en_cols.en_cols_len;
	register struct pl_data *d = (struct pl_data*)udata;
	register int i;

	for (i = 0; i < ncol; i++) {
		if (i > 0)
			printf("%c", d->ta_sep);
		if (ec[i].ec_value.ec_value_len) {
			if ((ec[i].ec_flags & EN_BINARY) &&
			    !(d->flags & PL_BINARY))
				printf(BINARY_STR);
			else
				printf("%s", ec[i].ec_value.ec_value_val);
		}
	}
	printf("\n");

	return(0);
}

int
print_object(tab, ent, udata)
	char *tab;
	nis_object *ent;
	void *udata;
{
	nis_print_object(ent);
	return(0);
}


#define F_HEADER 1
#define F_OBJECT 2

void
usage()
{
	fprintf(stderr, "usage: niscat [-LAMhv] tablename ...\n");
	fprintf(stderr, "       niscat [-LPAM] -o name ...\n");
	exit(1);
}

main(argc, argv)
	int argc;
	char *argv[];
{
	char c;
	unsigned flags = 0;
	char *name;
	nis_result *tres, *eres;
	char tname[NIS_MAXNAMELEN];
	struct pl_data pld;
	int ncol, i;
	u_long flinks = 0, fpath = 0, allres = 0, master = 0;
	int error = 0;

	/*
	 * By default, don't print binary data to ttys.
	 */
	pld.flags = (isatty(1))?0:PL_BINARY;

	while ((c = getopt(argc, argv, "LPAMohv")) != -1) {
		switch(c) {
		case 'L' :
			flinks = FOLLOW_LINKS;
			break;
		case 'P':
			fpath = FOLLOW_PATH;
			break;
		case 'A':
			allres = ALL_RESULTS;
			break;
		case 'M':
			master = MASTER_ONLY;
			break;
		case 'h':
			flags |= F_HEADER;
			break;
		case 'v':
			pld.flags &= ~PL_BINARY;
			break;
		case 'o':
			flags |= F_OBJECT;
			break;
		default:
			usage();
		}
	}

	if (optind == argc)
		usage();

	while (optind < argc) {
		name = argv[optind++];

		if (flags & F_OBJECT) {
			if (*name == '[') {
				tres = nis_list(name, fpath|allres|master|FOLLOW_LINKS|EXPAND_NAME, print_object, 0);
				if ((tres->status != NIS_CBRESULTS) &&
				    (tres->status != NIS_NOTFOUND)) {
					nis_perror(tres->status, name);
					error = 1;
					goto loop;
				}
			} else {
				tres = nis_lookup(name, flinks|master|EXPAND_NAME);
				if (tres->status != NIS_SUCCESS) {
					nis_perror(tres->status, name);
					error = 1;
					goto loop;
				}
				nis_print_object(tres->objects.objects_val);
			}
			goto loop;
		}

		/*
		 * Get the table object using expand name magic.
		 */
		tres = nis_lookup(name, master|FOLLOW_LINKS|EXPAND_NAME);
		if (tres->status != NIS_SUCCESS) {
			nis_perror(tres->status, name);
			error = 1;
			goto loop;
		}

		/*
		 * Construct the name for the table that we found.
		 */
		sprintf(tname, "%s.", tres->objects.objects_val[0].zo_name);
		if (*(tres->objects.objects_val[0].zo_domain) != '.')
			strcat(tname, tres->objects.objects_val[0].zo_domain);

		/*
		 * Make sure it's a table object.
		 */
		if (tres->objects.objects_val[0].zo_data.zo_type != TABLE_OBJ) {
			fprintf(stderr, "%s is not a table!\n", tname);
			error = 1;
			goto loop;
		}

		/*
		 * Use the table's separator character when printing entries.
		 */
		pld.ta_sep = tres->objects.objects_val[0].TA_data.ta_sep;

		/*
		 * Print column names if F_HEADER is set.
		 */
		if (flags & F_HEADER) {
			ncol = tres->objects.objects_val[0].TA_data.ta_cols.ta_cols_len;
			c = pld.ta_sep;
			printf("# ");
			for (i = 0; i < ncol; i++) {
				if (i > 0)
					printf("%c", c);
				printf("%s", tres->objects.objects_val[0].TA_data.ta_cols.ta_cols_val[i].tc_name);
			}
			printf("\n");
		}

		/*
		 * Cat the table using a callback function.
		 */
		eres = nis_list(tname, allres|master, print_line, (void *)&(pld));
		if ((eres->status != NIS_CBRESULTS) &&
		    (eres->status != NIS_NOTFOUND)) {
			nis_perror(eres->status, "can't list table");
			error = 1;
		}
		nis_freeresult(eres);

	loop:
		nis_freeresult(tres);
	}

	exit(error);
}
