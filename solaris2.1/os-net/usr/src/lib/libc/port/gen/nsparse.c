#include "synonyms.h"
#include <sys/types.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include <dlfcn.h>
#include <nsswitch.h>
#include <syslog.h>

/*
 * This file has all the routines that access the configuration
 * information.
 */

static struct cons_cell { /* private to the parser */
	struct __nsw_switchconfig *sw;
	struct cons_cell *next;
};

/*
 * Local routines
 */

static char *skip(), *alphaskip(), *spaceskip();
static struct __nsw_switchconfig *scrounge_cache();
static void *nslhandle, *sockhandle;
static int printed;

static struct cons_cell *concell_list; /* stays with add_concell() */

struct __nsw_switchconfig *
__nsw_getconfig(dbase, errp)
char *dbase;
enum __nsw_parse_err *errp;
{
	struct __nsw_switchconfig *cfp, *retp = NULL;
	struct cons_cell *cellp = concell_list;
	struct __nsw_lookup *lkp, *lkq;
	FILE *fp;
	char *linep, *lineq;	/* pointer to a line in the file */
	char	*retvalp, *tokenp, *p;
	int act, end_crit;
	
/*	openlog("libc", LOG_CONS | LOG_NOWAIT, 0);	*/
	if (cfp = scrounge_cache(dbase)) {
		*errp = __NSW_PARSE_SUCCESS;
		return(cfp);
	}

	if ((fp = fopen(__NSW_CONFIG_FILE, "r")) == NULL) {
		*errp = __NSW_PARSE_NOFILE;
		return(NULL);
	}

	if ((lineq = (char *)malloc(BUFSIZ)) == NULL) {
		fclose(fp);
		*errp = __NSW_PARSE_SYSERR;
		return(NULL);
	}
	linep = lineq;
	/* linep is the working variable, lineq is saved for memsets and free */

	/*
	 * skip past blank lines and comments.
	 * otherwise, cache as a struct switchconfig.
	 */

	*errp = __NSW_PARSE_NOPOLICY;
	while (retvalp = fgets(linep, BUFSIZ, fp)) {
		if (isspace(*linep) || (*linep == '#'))
				continue;
		if ((tokenp = skip(&linep, ':')) == NULL) {
			memset(lineq, 0, BUFSIZ);
			continue; /* ignore this line */
		}
		if (*linep == '\0' || *linep == '\n')
			goto commit_line;
		if (cfp = scrounge_cache(tokenp)) {
			memset(lineq, 0, BUFSIZ);
			continue; /* ??? somehow this database is in the cache */
		}
		if ((cfp = (struct __nsw_switchconfig *)calloc(1,
			sizeof(struct __nsw_switchconfig))) == NULL) {
			fclose(fp);
			*errp = __NSW_PARSE_SYSERR;
			return(NULL);
		}
		if (strcmp(tokenp, dbase) == 0) {
			*errp = __NSW_PARSE_SUCCESS;
			retp = cfp;
		}
		cfp->dbase = strdup(tokenp);

		/* linep points to a naming service name */
		while (1) {
			int i;

			/* white space following the last service */
			if (*linep == '\0' || *linep == '\n') {
				cfp = NULL;
				goto commit_line;
			}
			if ((lkp = (struct __nsw_lookup *)calloc(1,
					sizeof(struct __nsw_lookup))) == NULL) { 
				fclose(fp);
				*errp = __NSW_PARSE_SYSERR;
				freeconf(cfp);
				return(NULL);
			}
			if (cfp->lookups == NULL)
				cfp->lookups = lkp;
			else
				for (lkq = cfp->lookups; lkq; lkq = lkq->next) {
					if (lkq->next == NULL) {
						lkq->next = lkp;
						break;
					}
				}
				
			for (i = 0; i < __NSW_STD_ERRS; i++)
				if (i == __NSW_SUCCESS)
					lkp->actions[i] = 1;
				else
					lkp->actions[i] = 0;

			/* get criteria for the naming service */
			if (tokenp = skip(&linep, '[')) { /* got criteria */

				/* premature end, illegal char following [ */
				if (!isalpha(*linep))
					goto barf_line;
				lkp->service_name = strdup(tokenp);
				cfp->num_lookups++;
				end_crit = 0;

				/* linep points to a switch_err */
				while (1) {
					if ((tokenp = skip(&linep, '=')) == NULL) {
						goto barf_line;
					}

					/* premature end, ill char following = */
					if (!isalpha(*linep))
						goto barf_line;

					/* linep points to the string following '=' */
					p = alphaskip(linep); 
					if (*p == ']')
						end_crit = 1;
					else if (*p != ' ' && *p != '\t')
						goto barf_line;
					*p++ = '\0'; /* null terminate linep */
					p = spaceskip(p);
					if (!end_crit && *p == ']') {
						end_crit = 1;
						*p++ = '\0';
					} else if (*p == '\0' || *p == '\n')
						goto commit_line;
					else if (!isalpha(*p))
					/* p better be the next switch_err */
						goto barf_line;
					if (strcasecmp(linep, __NSW_STR_RETURN) == 0)
						act = 1;
					else if (strcasecmp(linep, __NSW_STR_CONTINUE) == 0)
						act = 0;
					else
						goto ignore_line; /* could barf */
					if (strcasecmp(tokenp, __NSW_STR_SUCCESS) == 0) {
						lkp->actions[__NSW_SUCCESS] = act;
					} else if (strcasecmp(tokenp, __NSW_STR_NOTFOUND) == 0) {
						lkp->actions[__NSW_NOTFOUND] = act;
					} else if (strcasecmp(tokenp, __NSW_STR_UNAVAIL) == 0) {
						lkp->actions[__NSW_UNAVAIL] = act;
					} else if (strcasecmp(tokenp, __NSW_STR_TRYAGAIN) == 0) {
						lkp->actions[__NSW_TRYAGAIN] = act;
					} else {
					/* convert string tokenp to integer and put in long_errs */
					}
					if (end_crit) {
						linep = spaceskip(p);
						if (*linep == '\0' || *linep == '\n')
							goto commit_line;
						break; /* process next naming service */
					}
					linep = p;
				} /* end of while loop for a name service's criteria */
			} else {
				/*
				 * no criteria for this naming service.
				 * linep points to name service, but not null terminated.
				 */
				p = alphaskip(linep);
				if (*p == '\0' || *p == '\n') {
					*p = '\0';
					lkp->service_name = strdup(linep);
					cfp->num_lookups++;
					goto commit_line;
				}
				if (*p != ' ' && *p != '\t')
					goto barf_line;
				*p++ = '\0';
				lkp->service_name = strdup(linep);
				cfp->num_lookups++;
				linep = spaceskip(p);
			}
		} /* end of while loop for a name service */
	ignore_line:
		memset(lineq, 0, BUFSIZ);
		freeconf(cfp);
		continue;
	commit_line:
		memset(lineq, 0, BUFSIZ);
		add_concell(cfp);
		continue;
	barf_line:
		memset(lineq, 0, BUFSIZ);
		if (*errp == __NSW_PARSE_SUCCESS && (strcmp(dbase, cfp->dbase)== 0)) {
			char *conf;
			conf = strdup(__NSW_CONFIG_FILE);
	syslog(LOG_WARNING, "libc: bad lookup policy for %s in %s, using defaults..\n",
				dbase, conf);
			*errp = __NSW_PARSE_NOPOLICY;
			retp = NULL;
			/* could return as well, but we want other dbases benefit */
		}
		freeconf(cfp);
	}
	free(lineq);
	fclose(fp);
	return(retp);
}

static struct __nsw_switchconfig *
scrounge_cache(dbase)
	char *dbase;
{
	struct cons_cell *cellp = concell_list;

	for (; cellp; cellp = cellp->next)
		if (strcmp(dbase, cellp->sw->dbase) == 0)
			return(cellp->sw);	
	return(NULL);
}

static
freeconf(cfp)
	struct __nsw_switchconfig *cfp;
{
	if (cfp) {
		if (cfp->dbase)
			free(cfp->dbase);
		if (cfp->lookups) {
/* XXX: fix this leak once sure how to free a linked list
			struct __nsw_lookup *nex, *cur;
			for (cur = cfp->lookups; cur; cur = nex) {
				free(cur->service_name); 
				nex = cur->next;
				free(cur);
			}
*/
			free(cfp->lookups);
		}
		free(cfp);
	}
}

action_t
__nsw_extended_action(lkp, err)
	struct __nsw_lookup *lkp;
	int err;
{
	struct __nsw_long_err *lerrp;

	for (lerrp = lkp->long_errs; lerrp; lerrp = lerrp->next) {
		if (lerrp->errno == err)
			return(lerrp->action);
	}
	return(__NSW_CONTINUE);
}

/* give the next non-alpha character */
static char *
alphaskip(cur)
	register char *cur;
{
	char *p = cur;
	while (isalpha(*p))
		++p;
	return(p);
}

/* give the next non-space character */
static char *
spaceskip(cur)
	register char *cur;
{
	char *p = cur;
	while (*p == ' ' || *p == '\t')
		++p;
	return(p);
}

/*
 * terminate the *cur pointed string by null only if it is
 * followed by "key" surrounded by zero or more spaces and
 * return value is the same as the original *cur pointer and
 * *cur pointer is advanced to the first non {space, key} char
 * followed by the key. Otherwise, return NULL and keep
 * *cur unchanged. 
 */
static char *
skip(cur, key)
	register char **cur;
	register char key;
{
	char *p = *cur, *q = *cur, *tmp;
	int found = 0, tmpfound = 0;

	tmp = alphaskip(*cur);
	p = tmp;
	if (found = (*p == key)) {
		*p++ = '\0'; /* overwrite the key */
		p = spaceskip(p);
	} else {
		while (*p == ' ' || *p == '\t')
			if (tmpfound = (*++p == key)) {
				found = tmpfound;
				*tmp = '\0'; /* null terminate the return token */
				p++; /* skip the key */
			}
	}
	if (!found)
		return(NULL); /* *cur unchanged */
	*cur = p;
	return(q);
}

/* add to the front: LRU */
static int
add_concell(cfp)
	struct __nsw_switchconfig *cfp;
{
	struct cons_cell *cp;

	if (cfp == NULL)
		return(1);
	if ((cp = (struct cons_cell *)malloc(sizeof(struct cons_cell)))
			== NULL)
		return(1);
	cp->sw = cfp;
	cp->next = concell_list;
	concell_list = cp;
	return(0);
}

int
__nsw_freeconfig(conf)
struct __nsw_switchconfig *conf;
{
	return;
}

