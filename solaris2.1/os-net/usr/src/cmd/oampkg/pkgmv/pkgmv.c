
#ident "@(#)pkgmv.c 1.2 92/06/30"

/*	Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
	Sun considers its source code as an unpublished, proprietary
	trade secret, and it is available only under strict license
	provisions.  This copyright notice is placed here only to protect
	Sun in the event the source is deemed a published work.	 Dissassembly,
	decompilation, or other means of reducing the object code to human
	readable form is prohibited by the license agreement under which
	this code is provided to the user or company in possession of this
	copy.

	RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
	Government is subject to restrictions as set forth in subparagraph
	(c)(1)(ii) of the Rights in Technical Data and Computer Software
	clause at DFARS 52.227-7013 and in similar clauses in the FAR and
	NASA FAR Supplement.
 */

/*	pkgmv - moves package content file entries from one contents file
	to another contents file
*/

#include <stdio.h>
#include <string.h>
#include <locale.h>
#include <limits.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <pkglocs.h>
#include <errno.h>
#include <pkgstrct.h>
#include <pkginfo.h>

#define WRN_PKG "package <%s> conflict - use removef\n"
#define ERR_MEMORY	"memory allocation failure, errno=%d"

extern char	*optarg,
		*get_PKGADM();

extern int	optind,
		errno;

extern int	srchcfile (),
		canonize (),
		putcfile ();

extern void	exit (),
		set_PKGpaths ();

char		*pkginst = NULL,
		*prog;

int		warnflag = 0,
		nocnflct = 1,
		nosetuid = 0,
		nointeract = 0;


struct cfent	**eptlist;

struct mergstat
		*mstat;

static char	*lstrndup();

static void	quit (),
		keep_record (),
		remove_pinfo (),
		sort_rules (),
		swap_entries (),
		usage ();

static int	xlate_path ();

enum rule_type {pkgname, pkg_xlate};

struct rule {
	struct rule	*next;
	enum rule_type	type;
	char		*input;
	char		*output;
	};

struct rule *rules = NULL;
int	    rcount = 0;

struct cfent_hold {
	struct cfent_hold	*next;
	struct cfent		*pcfent;
	};

struct cfent_hold	*hold_rec = NULL,
			*crec = NULL;
static int	nrecs = 0;
static int	delete_entry = 0,
		ascii_out = 0;
static char	*source_dir = NULL,
		*dest_dir = NULL;

static struct pinfo	*remove_dups ();

main (argc, argv)
int	argc;
char	*argv[];
{

	struct rule	*trules = NULL;
	int c;
	int	fd;
	char	*pt = NULL;
	FILE	*fpin, *fpout_source, *fpout_dest;
	char	contents[PATH_MAX],
		dest_contents[PATH_MAX];
	int	got_record, warn;
	int	n, i, j;

	struct cfent	entry;
	struct pinfo	*pinfoptr;

	(void) setlocale(LC_ALL, "");

#if !defined(TEXT_DOMAIN)	/* Should be defined by cc -D */
#define TEXT_DOMAIN "SYS_TEST"
#endif
	(void) textdomain(TEXT_DOMAIN);

	prog = strrchr(argv[0], '/');
	if (!prog++)
		prog = argv[0];

	while ((c = getopt(argc, argv, "R:S:zo?")) != EOF)
		switch (c) {

		    case 'R':
			source_dir = optarg;
			break;

		    case 'S':
			dest_dir = optarg;
			break;

		    case 'o':
			ascii_out++;
			break;

		    case 'z':
			delete_entry++;
			break;

		    case '?':
			usage ();
			quit(1);

		    default:
			usage ();
			quit (1);
		}

	if (!dest_dir && !ascii_out){
		progerr(gettext("either -S or -o must be specified"));
		quit (1);
	}

	if (dest_dir && (dest_dir[0] != '/')){
		progerr(gettext("path name must be full path name"));
		quit(1);
	}

	/*  Build the list of packages and rules */

	while (optind < argc){
		if (!rules){
			rules = (struct rule *) malloc (sizeof (struct rule));
			trules = rules;
		} else {
			trules->next = (struct rule *)
			    malloc (sizeof (struct rule));
			trules = trules->next;
		}
		trules->next = NULL;
		rcount++;
		if ((pt = strstr(argv[optind], "=")) != NULL){
			trules->type = pkg_xlate;
			trules->input = lstrndup(argv[optind], (pt -
				(char *)(argv[optind])));
			trules->output = strdup (pt+1);
		} else {
			trules->type = pkgname;
			trules->input = strdup((argv[optind]));
		}
		optind++;
	}

	sort_rules();
	set_PKGpaths(source_dir);
	(void) sprintf(contents, "%s/contents", get_PKGADM());

	if (delete_entry)
		n = ocfile(&fpin, &fpout_source);
	else {
		fpin = fopen(contents, "rw");
		fpout_source = NULL;
	}

	if ((fpin == NULL) || (n == -1)){
		progerr(gettext("could not access <%s>"), contents);
		quit(99);
	}

/*
 *	now that the input contents file is open, and the output
 *	contents file is opened it is time to do something.  Start by
 *	srchcfile with a path of *, to step through the input contents
 *	file.  Then see if a record is selected, if so keep it otherwise
 *	don't.
*/

	while ((n = srchcfile(&entry, "*", fpin, fpout_source)) != 0){
		trules = rules;
		got_record = 0;
		warn = 0;
		while (trules){
			pinfoptr = entry.pinfo;
			if (trules->type == pkgname){
				while (pinfoptr){
					if (strcmp(pinfoptr->pkg, trules->input)
					    == 0){
						if (!got_record){
							(void) xlate_path
							    (&entry);
							keep_record(entry);
							got_record++;
							nrecs++;
						}
					} else {
						if (got_record && !warn){
							printf(gettext(WRN_PKG),
							    pinfoptr->pkg);
							warn++;
						}
					}
					pinfoptr = pinfoptr->next;
				}
			} else {
				if (xlate_path(&entry) == 1){
					keep_record(entry);
					got_record++;
					nrecs++;
					break;
				}
			}
			trules = trules->next;
		}
		if (delete_entry && got_record)
			remove_pinfo(rules, &entry);
		if (entry.npkgs <= 0)
			continue;
		if (delete_entry)
			if (putcfile(entry, fpout_source) != 0){
				progerr(gettext("could not write records to <t.%s>"), contents);
				quit(99);
		}
	}
	(void) fclose (fpin);

/*
 *	At this point in time all of the records are collected in a an
 *	linked list pointed to by hold_rec.  It is now time to create
 *	a sorted array called eptlist, of the records.
*/

	if ((eptlist = (struct cfent **) calloc (nrecs + 1, 
	    sizeof (struct cfent *))) == NULL){
		progerr(gettext(ERR_MEMORY));
		quit(99);
	}

	crec = hold_rec;
	i = 0;
	while (crec){
		eptlist[i++] = crec->pcfent;
		crec = crec->next;
	}

	for (i = 0; i < nrecs; i++)
		for (j = 0; j < nrecs; j++){
			n = strcmp(eptlist[i]->path, eptlist[j]->path);
			if (n < 0){
				struct cfent *ptemp;
				ptemp = eptlist[i];
				eptlist[i] = eptlist[j];
				eptlist[j] = ptemp;
			}
		}

	if (dest_dir){
		set_PKGpaths(dest_dir);
		if (ocfile(&fpin, &fpout_dest) == -1)
			quit(99);
		i = mergedb(fpin, fpout_dest, eptlist);
		if (i != nrecs ){
			progerr(gettext("bad merge of contents file ... aborted"));
			quit(99);
		}
		(void) fclose(fpin);
		if (swapcfile(fpout_dest, "move"))
			quit(99);
		if(delete_entry)
			set_PKGpaths(source_dir);
			if (swapcfile(fpout_source, "move"))
				quit(99);
	}

	if (ascii_out)
		for (i = 0; i < nrecs; i++)
			putcfile(eptlist[i], stdout);

	quit(0);
}

char
*lstrndup(string, count)
char *string;
int  count;
{
	char *pt;

	if (count <= 0)
		return (0);

	if (!string)
		return (0);

	if ((pt = (char *) malloc(count+1)) == NULL){
		progerr(gettext("ERR_MEMORY"));
		return (0);
	}

	if (strncpy(pt, string, count) != pt)
		return (0);

	return (pt);
}

void
quit(reason)
int reason;
{

	if (reason > 1)
		printf(gettext("pkgmv: ERROR: internal error - nothing done\n"));
	exit(reason);
}

void
usage()
{
	printf(gettext("usage pkgmv [RSod] pkginst | path1=path2"));
	quit(1);
}


void
keep_record(entry)
struct cfent	*entry;
{
	struct cfent	*pentry;
	int		i = 0;
	struct pinfo	*ppinfo, *npinfo,
			*pppinfo = NULL;

/*
 *	now that we know there is work to do allocate memory and
 *	place the record into it.
*/

	if ((pentry = (struct cfent *) malloc(sizeof (struct cfent) + 1))
	    == NULL){
		progerr(gettext(ERR_MEMORY));
		quit(99);
	}
	memcpy (pentry, entry, sizeof (struct cfent));
	if ((pentry->path = strdup(entry->path)) == NULL){
		progerr(gettext(ERR_MEMORY));
		quit(99);
	}
	if (entry->ainfo.local != NULL)
		if ((pentry->ainfo.local = strdup(entry->ainfo.local)) == NULL){
			progerr(gettext(ERR_MEMORY));
			quit(99);
	}

	ppinfo = entry->pinfo;

	while ((ppinfo != NULL)){
		if ((npinfo = (struct pinfo *) malloc (sizeof (struct pinfo)))
		    == NULL){
			progerr(gettext(ERR_MEMORY));
			quit(99);
		}
		memcpy (npinfo, ppinfo, sizeof (struct pinfo));
		if (!pppinfo)
			pentry->pinfo = npinfo;

		if (pppinfo)
			pppinfo->next = npinfo;
		pppinfo = npinfo;
		ppinfo = ppinfo->next;
	}

	if (!hold_rec){
		hold_rec = (struct cfent_hold *)
		    malloc (sizeof (struct cfent_hold));
		crec = hold_rec;
	} else {
		crec->next = (struct cfent_hold *)
		    malloc (sizeof (struct cfent_hold));
		crec = crec->next;
	}

	if (!crec || !hold_rec){
		progerr(gettext(ERR_MEMORY));
		quit(99);
	}

	crec->pcfent = pentry;
	crec->next = NULL;
	return;
}

int
mergedb (fpin, fpout, eptlist)
FILE *fpin, *fpout;
struct cfent **eptlist;
{
	int	i = 0, n, j;
	struct cfent	entry;
	struct pinfo	*pinfo;

	entry.pinfo = NULL;
	entry.ainfo.local = NULL;
	for (;;){
		n = srchcfile(&entry, eptlist[i] ? eptlist[i]->path : NULL , 
		    fpin, fpout);
		if (!eptlist[i])
			break;

		if (n < 0){
			progerr(gettext("bad destination contents file"));
			quit(99);
		}

		if (n == 1){
			entry.pinfo = 
		    	    remove_dups(entry, eptlist[i] ); 

			if (putcfile(entry, fpout) == -1){
				progerr(gettext("could not write to t.contents"));
					quit(99);
			}
		} else if (putcfile(eptlist[i], fpout) == -1){
			progerr(gettext("could not write to t.contents"));
				quit(99);
		}
		i++;
	}
	return (i);
}

static struct pinfo *
remove_dups(entry, eptlist)
struct cfent	*entry, *eptlist;
{
	struct pinfo	*pinfo, *pinfo1, *last_pinfo;
	int		found, moved;

	for (pinfo = entry->pinfo; pinfo->next; pinfo = pinfo->next);
	pinfo->next = eptlist->pinfo;

	for (pinfo = entry->pinfo; pinfo; pinfo = pinfo->next){
		found = 0;
		for (pinfo1 = entry->pinfo; pinfo1; pinfo1 = pinfo1->next){
			moved = 0;
			if (strcmp(pinfo->pkg, pinfo1->pkg) == 0){
				if (found){
					last_pinfo->next = pinfo1->next;
					moved++;
				} else {
					found++;
				}
			}
			if (!moved)
				last_pinfo = pinfo1;
		}
	}
	return (entry->pinfo);
}

void
remove_pinfo(rules, entry)
struct rule	*rules;
struct cfent	*entry;
{
	struct pinfo	*pinfo, *last_pinfo = NULL;
	int		moved;
	struct rule	*current_rule;

	for (pinfo = entry->pinfo; pinfo; pinfo = pinfo->next){
		moved = 0;
		for (current_rule = rules; current_rule; 
		    current_rule = current_rule->next){
			if (current_rule->type != pkgname)
				continue;
			if (strcmp(current_rule->input, pinfo->pkg) == 0){
				moved++;	
				entry->npkgs--;
				if(!last_pinfo)
					entry->pinfo = pinfo->next;
				else
					last_pinfo->next = pinfo->next;
			}
		}
		if((moved && !last_pinfo) || moved)
			continue;

		last_pinfo = pinfo;
	}
}

int
xlate_path(entry)
struct cfent	*entry;
{
	struct rule	*prules;

	for (prules = rules; prules; prules = prules->next){
		if (strstr(entry->path, prules->input) == entry->path){
			char *pc, *pc1;
			signed int  i,j;
		
			i = strlen (entry->path);
			j = strlen (prules->input);
			if (i >= j) 
				pc = entry->path + j;
			else
				return (-1);

			if ((*pc != '/') && (*pc != NULL))
				return (0);

			pc1 = (char *) malloc(strlen(pc) + 
			    strlen(prules->output) + 1);
			(void) strcpy(pc1, prules->output);
			(void) strcat(pc1, pc);
			(void) free(entry->path);
			entry->path = pc1;
			return (1);
		}
	}

	return (0);
}

void
sort_rules()
{
	struct rule	**srules;
	struct rule	*prules;
	int 		i = 0, j;

	srules = (struct rule **)calloc(rcount + 1, sizeof(struct rule *));
	if (srules == NULL){
		progerr(gettext(ERR_MEMORY));
		quit(99);
	}

	for (prules = rules; prules; prules = prules->next)
		srules[i++] = prules;

	for (i = 0; srules[i]; i++){
		for (j = 0; srules[j]; j++){
			int swap = 0;

			if ((srules[i]->type == pkgname) && 
			    (srules[j]->type == pkg_xlate))
				swap++;

			if ((srules[i]->type == pkg_xlate) && 
			    (srules[j]->type == pkg_xlate))
				if ((int) strlen(srules[i]->input) >
				    (int) strlen(srules[j]->input))
					swap++;

			if (swap){
				struct rule *temp;
				temp = srules[i];
				srules[i] = srules[j];
				srules[j] = temp;
			}
		}
	}
	for (i = 0; srules[i]; i++)
		srules[i]->next = srules[i + 1];
	rules = srules[0];
	(void) free(srules);
}
