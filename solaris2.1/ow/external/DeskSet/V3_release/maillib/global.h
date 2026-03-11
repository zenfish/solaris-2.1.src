/* @(#)global.h	2.2 - 91/11/05 */

struct globals {
	char *g_myname;
	void *g_ignore;		/* hash list of ignored fields */
	void *g_retain;		/* hash list of retained fields */
	void *g_alias;		/* hash list of alias names */
	void *g_alternates;	/* hash list of alternate names */
	int g_nretained;	/* the number of retained fields */
};

extern struct globals glob;
