/*
 * xgetsh is a version of xgettext which works for shell scripts.
 *
 * The -m and -d parameters work the same as for xgettext.
 */
#include <stdio.h>
#include <unistd.h>

#define MAX_LEN 4096

FILE *open_file(char *);
void chk_len(char []);
void do_file(FILE *fp);
void set_ofp();
int is_continuation(char *);
int is_private_function(char *);

FILE *ofp;
char *domainname = "messages"; 
char *msgstrtag = NULL;
char buf[MAX_LEN], string[MAX_LEN];

main(int argc, char *argv[])
{
	extern char *optarg;
	extern int optind, opterr;
	FILE *fp;
	int c;

	while ((c = getopt(argc, argv, "d:m:")) != EOF) {
		switch (c) {
		case 'd':
			domainname=optarg;
			break;
		case 'm':
			msgstrtag = optarg;
			break;
		case '?':
			fprintf(stderr, "Unknown option\n");
			exit(1);
		}
	}
	
	if (argv[optind] == NULL) {
		printf("Usage: %s [-m string] [ -d domainname ] fname [fname]\n", argv[0]);
		exit(1);
	}
	
	set_ofp();

	fprintf(ofp, "domain \"%s\"\n", domainname);

	for (; optind < argc; optind++) {
		fp = open_file(argv[optind]);
		do_file(fp);
	}

	exit(0);
}

void
do_file(FILE *fp) 
{
	char *cp, *begin, ch;
	int continuation = 0, quotes_found = 0;

	while (fgets(buf, MAX_LEN, fp)) {
		chk_len(buf);
	
		cp = buf;
		if (*cp == '#') continue;
	
		if (!continuation) {
			/*
	 	 	* Look for gettext. 
	 	 	*/
			while (strncmp(cp, "gettext", 7) != 0) {
				cp++;
				if (!*cp) break;
			}
			if (!*cp) continue;
		}

		if (is_private_function(cp)) 
			continue;

		continuation=0;
		if (quotes_found == 0) {
			/*
	 	 	* Find first quote after gettext.
	 	 	*/
			while (*cp != '"' && *cp != '\'' && *cp) {
				if (is_continuation(cp)) {
					continuation = 1;
					break;
				}
				cp++;
			}
			if (!*cp) {
				fprintf(stderr, "Cannot find quote after gettext():\n");
				fprintf(stderr, "%s\n", buf);
				continue;
			}
			if (continuation)
				continue;

			/*
		 	* We have our first quote.
		 	*/
			ch = *cp;
			quotes_found = 1;
			cp++;
			if (!*cp) {
				fprintf(stderr, "String ended unexpectedly: %s\n", buf);
				continue;
			}
	
			/*
	 	 	* Remember the start of our string.
	 	 	*/
			begin = cp;
		}
		/*
	 	* Look for second quote.
	 	*/
		while (*cp) {
			if (is_continuation(cp)) {
				/* 
			 	* Remove backslash and newline 
			 	*/
				buf[cp - buf] = '\0';
				continuation = 1;
				break;
			}
			/*  
		 	* Allow backslash quotes in the string.  
		 	*/
			if (*cp == '\\') {
				cp++;
				continue;
			}
			/*
		 	* Is this our second quote.
		 	*/
			if (*cp == ch) {
				*cp = '\0';
				strcat(string, begin);
				quotes_found = 2; continuation = 0;
				break;
			}
			cp++;
		}
		if (continuation) {	
			strcat(string, begin);
			begin = buf;
			continue;
		}

		if (quotes_found != 2) {
			fprintf(stderr, "Missing matching quote:\n");
			fprintf(stderr, "%s\n", buf);
			continue;
		}

		fprintf(ofp, "msgid  \"%s\"\n", string);
		if (msgstrtag) {
			fprintf(ofp, "msgstr  \"%s%s\"\n", msgstrtag, string);
		}
		else {
			fprintf(ofp, "msgstr  \"\"\n");
		}
		memset(string, '\0', MAX_LEN);
		memset(buf, '\0', MAX_LEN);
		quotes_found = 0;
	}
}
			
FILE *
open_file(char *fname)
{
	FILE *fp, *fopen();

	if (access(fname, F_OK) < 0) {
		printf("Can't access %s\n", fname);
		exit(1);
	}

	if ((fp = fopen(fname, "r")) == NULL) {
		printf("fopen() failed for %s !\n", fname);
		exit(1);
	}
	return(fp);
}

void
chk_len(char buf[])
{
	if (buf[MAX_LEN - 2]) {
		fprintf(stderr, "Error: string exceeds limit of %d characters:\n", MAX_LEN);
		fprintf(stderr, "%s\n", buf);
		exit(1);
	}
}

int
is_continuation(char *cp)
{
	if (*cp == '\\' && *(cp+1) == '\n')
		return (1);
	return(0);
}

void
set_ofp() 
{
	char ofile[256];

	sprintf(ofile, "%s.po", domainname);
	if ((ofp = fopen(ofile, "w")) == NULL) {
		printf("fopen() failed for %s !\n", ofile);
		exit(1);
	}
}

/*
 * Is this a private version of gettext(). Used in scripts designed to work both
 * under 4.x and 5.0. Look for () before quotes.
 */
int
is_private_function(char *cp)
{
	while (*cp) {
		if (*cp == '\'' || *cp == '"')
			return(0);
		if (*(cp+1) == '\0')
			return(0);
		if ((*cp == '(') && (*(cp+1) == ')'))
			return(1);
		cp++;
	}
}
