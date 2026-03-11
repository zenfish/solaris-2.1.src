/*
 *	nisaddent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident "@(#)nisaddent.c	1.10	92/05/15 SMI"

/*
 * nisaddent.c
 *
 * utility to add/merge /etc files and YP dbm files into nis+ tables
 */

#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <ndbm.h>
#include <sys/param.h>
#include <rpc/rpc.h>
#include <rpcsvc/nis.h>
#include <pwd.h>

#ifdef TDRPC
#define FOURDOTX
#endif

#define NIS_ALL_ACC (NIS_READ_ACC|NIS_MODIFY_ACC|NIS_CREATE_ACC|NIS_DESTROY_ACC)
#define NIS_WORLD_MASK(a)	(a)
#define NIS_GROUP_MASK(a)	(a << 8)
#define NIS_OWNER_MASK(a)	(a << 16)
#define NIS_NOBODY_MASK(a)	(a << 24)


extern int 	optind;
extern char	*optarg;

extern nis_object nis_default_obj;


struct ttypelist_t {
	char *ttype;		/* type tag */
	char *ypmap;		/* nis map to use */
	char *nistbl;		/* nis+ table to use */
	char *ta_type;		/* nis+ table type */
	char *clrsrch;		/* nis+ search critera to clear table */
	int niskeycol;		/* nis+ key column */
	int filekeycol;		/* file key column */
	char *filesep;		/* chars marking columns in files */
	char *(*dbmniskey)();	/* routine to turn dbm key into nis key */
	datum (*nisdbmkey)();	/* routine to turn nis entry into dbm key */
	datum (*filedbmkey)();	/* routine to turn file line into dbm key */
	int (*genent)();	/* routine to turn line into nis+ entries */
	void (*dump)();		/* routine to print nis+ table */
	int (*filedbmline)();	/* routine to turn file line into dbm line */
	char *(*fetchfile)();	/* routine to fetch a etc file line */
	char *(*fetchdbm)();	/* routine to fetch a nis map line */
	void (*printfkeystr)();	/* routine to print keystr for -v */
} *tt;

char *nisdomain;

char ta_name[NIS_MAXNAMELEN];
char ta_type[BUFSIZ];
nis_object *ta_obj;

FILE *etcf = 0;
DBM *dbmf = 0;

#define OP_ADD 0
#define OP_REPLACE 1
#define OP_MERGE 2
#define OP_DUMP 3

#define F_VERBOSE 1

unsigned flags = 0;

unsigned nent_add = 0;
unsigned nent_del = 0;

u_long fpath = 0, allres = 0, master = 0;


void
usage ()
{
	fprintf(stderr, "usage: nisaddent [-D defaults] [-Parv] [-t table] type [nisdomain]\n");
	fprintf(stderr, "       nisaddent [-D defaults] [-Parmv] -f file [-t table] type [nisdomain]\n");
	fprintf(stderr, "       nisaddent [-D defaults] [-Parmv] -y ypdomain [-Y map] [-t table] type [nisdomain]\n");
	fprintf(stderr, "       nisaddent [-AM] -d [-t table] type [nisdomain]\n");
	exit(1);
}


int
col_equal (tc, ec1, ec2, mod)
	table_col *tc;
	entry_col *ec1;
	entry_col *ec2;
	int mod;
{
	/* ignore unset columns in modified entries */
	if (mod && (ec1->ec_value.ec_value_val == 0))
		return 1;

	if (ec1->ec_value.ec_value_len != ec2->ec_value.ec_value_len)
		return 0;

	if (ec1->ec_value.ec_value_val == 0 ||
	    ec2->ec_value.ec_value_val == 0) {
		if (ec1->ec_value.ec_value_val == 0 &&
		    ec2->ec_value.ec_value_val == 0)
			return 1;
		else
			return 0;
	}

	if (tc->tc_flags & TA_CASE)
		return (strncasecmp(ec1->ec_value.ec_value_val,
				    ec2->ec_value.ec_value_val,
				    ec1->ec_value.ec_value_len) == 0);
	else
		return (strncmp(ec1->ec_value.ec_value_val,
				ec2->ec_value.ec_value_val,
				ec1->ec_value.ec_value_len) == 0);
}

int
entry_equal (e1, e2, mod)
	nis_object *e1;
	nis_object *e2;
	int mod;
{
	int i;
	table_col *tc;
	entry_col *ec1, *ec2;

	for (i = e1->zo_data.objdata_u.en_data.en_cols.en_cols_len,
	     tc = ta_obj->zo_data.objdata_u.ta_data.ta_cols.ta_cols_val,
	     ec1 = e1->zo_data.objdata_u.en_data.en_cols.en_cols_val,
	     ec2 = e2->zo_data.objdata_u.en_data.en_cols.en_cols_val;
	     i > 0;
	     tc++, ec1++, ec2++, i--)
		if (!col_equal(tc, ec1, ec2, mod))
			return 0;

	return 1;
}

int
entry_inresult (e, r, mod)
	nis_object *e;
	nis_result *r;
	int mod;
{
	int i;

	for (i = r->objects.objects_len-1; i >= 0; i--) {
		if (entry_equal(e, &(r->objects.objects_val[i]), mod))
			return 1;
	}

	return 0;
}

int
addentry (table, entry, udata, mod)
	nis_name table;
	nis_object *entry;
	void *udata;
	int mod;
{
	nis_result *ares;

	if (udata && entry_inresult(entry, (nis_result*)udata, mod))
		return 0;

	if (flags & F_VERBOSE)
		(*(tt->printfkeystr))("adding/updating %s\n", entry);

	if (mod) {
		ares = nis_modify_entry(table, entry, 0);
		if (ares->status == NIS_NOTFOUND)
			ares = nis_add_entry(table, entry, 0);
	} else
		ares = nis_add_entry(table, entry, ADD_OVERWRITE);
	if (ares->status == NIS_SUCCESS)
		nent_add++;
	else {
		if (!(flags & F_VERBOSE))
			(*(tt->printfkeystr))("adding/updating %s\n", entry);
		if (mod)
			nis_perror(ares->status, "can't modify entry");
		else
			nis_perror(ares->status, "can't add entry");
	}
	nis_freeresult(ares);

	return 0;
}

int
matchentry (table, entry, udata, mod)
	nis_name table;
	nis_object *entry;
	void *udata;
	int mod;
{
	datum key, val;

	if (udata && entry_inresult(entry, (nis_result*)udata, mod))
		return 1;

	return 0;
}


int
removeentry (table, entry)
	nis_name table;
	nis_object *entry;
{
	nis_result *rres;

	if (flags & F_VERBOSE)
		(*(tt->printfkeystr))("removing %s\n", entry);

	rres = nis_remove_entry(table, entry, 0);
	if (rres->status == NIS_SUCCESS)
		nent_del++;
	else {
		if (!(flags & F_VERBOSE))
			(*(tt->printfkeystr))("removing %s\n", entry);
		nis_perror(rres->status, "can't remove entry");
	}
	nis_freeresult(rres);

	return 0;
}


/*
 * return a string of tab characters that when concatenated with the
 * specified string leave the cursor at the beginning of the specified
 * column.  if the string is too long, then return a single space.  the
 * specified column must be less than 10.
 */

char *
tabtocol (str, col)
	char *str;
	int col;
{
	int c, l;
	char *p;

	for (c = l = 0, p = str; *p; p++) {
		if (*p == '\t' || ++l == 8) {
			c++;
			l = 0;
		}
	}

	if (c < col)
		return &("\t\t\t\t\t\t\t\t\t\t"[10-col+c]);

	return " ";
}


char *
dbmniskey (key)
	datum key;
{
	static char buf[NIS_MAXNAMELEN];

	sprintf(buf, "%s=%.*s",
		ta_obj->zo_data.objdata_u.ta_data.ta_cols.ta_cols_val[tt->niskeycol].tc_name,
		key.dsize, key.dptr);

	return buf;
}

datum
nisdbmkey (entry)
	nis_object *entry;
{
	static char buf[BUFSIZ+1];
	datum key;

	strcpy(buf, entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[tt->niskeycol].ec_value.ec_value_val);

	key.dptr = buf;
	key.dsize = strlen(buf);

	return key;
}

datum
filedbmkey (line)
	char *line;
{
	static char buf[BUFSIZ+1];
	int i;
	char *p;
	datum key;

	for (i = tt->filekeycol; i >= 0; i--) {
		p = strpbrk(line, tt->filesep);
		if (i > 0) {
			if (p == 0) {
				key.dptr = 0;
				key.dsize = 0;
				return key;
			}
			line = p + strspn(p, tt->filesep);
		}
	}

	if (p)
		sprintf(buf, "%.*s", p-line, line);
	else
		strcpy(buf, line);

	key.dptr = buf;
	key.dsize = strlen(buf);

	return key;
}


int
blankline (line)
	char *line;
{
	char *p;

	for (p = line; *p; p++)
		if (*p != ' ' && *p != '\t')
			return 0;
	return 1;
}

int
filedbmline (line, maxlen, etcf, lineno)
	char *line;
	int maxlen;
	FILE *etcf;
	int *lineno;
{
	char *p;

	do {
		if (fgets(line, maxlen, etcf) == 0)
			return 0;

		if (lineno)
			(*lineno)++;

		p = line + strlen(line) - 1;
		if (p >= line && *p == '\n')
			*p = 0;

	} while (blankline(line));

	return 1;
}

int
filedbmline_comment (line, maxlen, etcf, lineno)
	char *line;
	int maxlen;
	FILE *etcf;
	int *lineno;
{
	char *p;

	do {
		if (fgets(line, maxlen, etcf) == 0)
			return 0;

		if (lineno)
			(*lineno)++;

		p = line + strlen(line) - 1;
		if (p >= line && *p == '\n')
			*p = 0;

	} while (blankline(line) || *line == '#');

	return 1;
}

int
filedbmline_plus (line, maxlen, etcf, lineno)
	char *line;
	int maxlen;
	FILE *etcf;
	int *lineno;
{
	char *p;

	do {
		if (fgets(line, maxlen, etcf) == 0)
			return 0;

		if (lineno)
			(*lineno)++;

		p = line + strlen(line) - 1;
		if (p >= line && *p == '\n')
			*p = 0;

	} while (blankline(line) || *line == '+' || *line == '-');

	return 1;
}


char *
fetchdbm (key)
	datum key;
{
	static char line[BUFSIZ+1];
	datum val;

	val = dbm_fetch(dbmf, key);
	if (val.dptr) {
		sprintf(line, "%.*s", val.dsize, val.dptr);
		return line;
	}
	return 0;
}

char *
fetchdbm_addkey (key)
	datum key;
{
	static char line[BUFSIZ+1];
	datum val;

	val = dbm_fetch(dbmf, key);
	if (val.dptr) {
		sprintf(line, "%.*s %.*s",
			key.dsize, key.dptr,
			val.dsize, val.dptr);
		return line;
	}
	return 0;
}

char *
fetchfile (key)
	datum key;
{
	static char line[BUFSIZ+1];
	char *p;
	datum lkey;

	rewind(etcf);

	while (tt->filedbmline(line, sizeof line, etcf, 0)) {

		lkey = tt->filedbmkey(line);
		if (lkey.dptr == 0)
			break;

		if (key.dsize == lkey.dsize &&
		    strncmp(key.dptr, lkey.dptr, key.dsize) == 0)
			return line;
	}

	return 0;
}


void
printfkeystr_0 (fstr, entry)
	char *fstr;
	nis_object *entry;
{
	char keystr[BUFSIZ];

	sprintf(keystr, "%s",
		entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val);

	printf(fstr, keystr);
}

void
printfkeystr_01 (fstr, entry)
	char *fstr;
	nis_object *entry;
{
	char keystr[BUFSIZ];

	sprintf(keystr, "%s %s",
		entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val,
		entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val);

	printf(fstr, keystr);
}

void
printfkeystr_cname (fstr, entry)
	char *fstr;
	nis_object *entry;
{
	char keystr[BUFSIZ];

	if (strcasecmp(entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val,
		       entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) == 0)
		sprintf(keystr, "%s",
			entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val);
	else
		sprintf(keystr, "%s (%s)",
			entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val,
			entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val);

	printf(fstr, keystr);
}


#define GENENT_OK 0
#define GENENT_PARSEERR 1
#define GENENT_CBERR 2
#define GENENT_ERR 3


/*
 * /etc/hosts
 * nis+ table: (hosts_tbl) cname, name, addr, comment
 *
 */

int
genent_hosts (line, cback, udata)
	char *line;
	int (*cback)();
	void *udata;
{
	char buf[BUFSIZ+1];
	char *t;
	nis_object eobj;
	entry_col ecol[4];
	char *cname;

	/*
	 * don't clobber our argument
	 */
	if (strlen(line) >= sizeof buf)
		return GENENT_PARSEERR;
	strcpy(buf, line);

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof ecol);

	/*
	 * comment (col 3)
	 */
	t = strchr(buf, '#');
	if (t) {
		*t++ = 0;
		ecol[3].ec_value.ec_value_val = t;
		ecol[3].ec_value.ec_value_len = strlen(t)+1;
	} else {
		ecol[3].ec_value.ec_value_val = 0;
		ecol[3].ec_value.ec_value_len = 0;
	}

 	/*
	 * addr (col 2)
	 */
	if ((t = strtok(buf, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[2].ec_value.ec_value_val = t;
	ecol[2].ec_value.ec_value_len = strlen(t)+1;

	/*
	 * cname (col 0)
	 */
	if ((t = strtok(NULL, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[0].ec_value.ec_value_val = t;
	ecol[0].ec_value.ec_value_len = strlen(t)+1;
	cname = t;

	/*
	 * build entry
	 */
	eobj = nis_default_obj;
	eobj.zo_data.zo_type = ENTRY_OBJ;
	eobj.EN_data.en_type = ta_type;
	eobj.EN_data.en_cols.en_cols_val = ecol;
	eobj.EN_data.en_cols.en_cols_len = 4;

	if (!cback)
		cback = addentry;

	/*
	 * name (col 1)
	 */
	do {
		/*
		 * don't clobber comment in canonical entry
		 */
		if (t != cname && strcasecmp(t, cname) == 0)
			continue;

		ecol[1].ec_value.ec_value_val = t;
		ecol[1].ec_value.ec_value_len = strlen(t)+1;

		if ((*cback)(ta_name, &eobj, udata, 0))
			return GENENT_CBERR;

		/*
		 * only put comment in canonical entry
		 */
		ecol[3].ec_value.ec_value_val = 0;
		ecol[3].ec_value.ec_value_len = 0;

	} while (t = strtok(NULL, " \t"));

	return GENENT_OK;
}

void
dump_hosts ()
{
	nis_result *res;
	int i, j;
	char buf[BUFSIZ+1], *c0, *c1, *c2, *c3, *c0a, *c1a;

	res = nis_list(ta_name, allres|master, 0, 0);
	switch (res->status) {
	case NIS_SUCCESS:
		break;
	case NIS_NOTFOUND:
		exit(0);
	default:
		nis_perror(res->status, "can't list table");
		exit(1);
	}

	for (i = 0; i < res->objects.objects_len; i++) {
		if ((c0 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
		    *c0 &&
		    (c1 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) &&
		    (c2 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val) &&
		    (strcasecmp(c0, c1) == 0)) {
			strcpy(buf, c2);
			strcat(buf, tabtocol(buf, 2));
			strcat(buf, c0);
			for (j = 0; j < res->objects.objects_len; j++)
				if (j != i &&
				    (c0a = res->objects.objects_val[j].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
				    *c0a &&
				    (c1a = res->objects.objects_val[j].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) &&
				    strcasecmp(c0, c0a) == 0) {
					strcat(buf, " ");
					strcat(buf, c1a);
					*c0a = 0;
				}
			if ((c3 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[3].ec_value.ec_value_val) &&
			    !blankline(c3)) {
				strcat(buf, tabtocol(buf, 5));
				strcat(buf, "#");
				strcat(buf, c3);
			}
			*c0 = 0;
			printf("%s\n", buf);
		}
	}
}


/*
 * /etc/passwd
 * /etc/shadow
 * nis+ table: (passwd_tbl) name, passwd, uid, gid, gcos, home, shell, shadow
 *
 */

int
genent_passwd (line, cback, udata)
	char *line;
	int (*cback)();
	void *udata;
{
	char buf[BUFSIZ+1];
	char *s, *t;
	nis_object eobj;
	entry_col ecol[8];
	char *name, pname[NIS_MAXNAMELEN];
	char aname[NIS_MAXNAMELEN];

	/*
	 * don't clobber our argument
	 */
	if (strlen(line) >= sizeof buf)
		return GENENT_PARSEERR;
	strcpy(buf, line);
	t = buf;

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof ecol);

	/*
	 * name (col 0)
	 */
	if ((s = strchr(t, ':')) == 0)
		return GENENT_PARSEERR;
	*s++ = 0;
	ecol[0].ec_value.ec_value_val = t;
	ecol[0].ec_value.ec_value_len = strlen(t)+1;
	name = t;
	t = s;

	/*
	 * passwd (col 1)
	 */
	if ((s = strchr(t, ':')) == 0)
		return GENENT_PARSEERR;
	*s++ = 0;
#ifndef FOURDOTX
	if (dbmf) {
#endif
		ecol[1].ec_value.ec_value_val = t;
		ecol[1].ec_value.ec_value_len = strlen(t)+1;
		ecol[1].ec_flags = EN_CRYPT|EN_MODIFIED;
#ifndef FOURDOTX
	}
#endif
	t = s;

	/*
	 * uid (col 2)
	 */
	if ((s = strchr(t, ':')) == 0 || s == t)
		return GENENT_PARSEERR;
	*s++ = 0;
	ecol[2].ec_value.ec_value_val = t;
	ecol[2].ec_value.ec_value_len = strlen(t)+1;
	t = s;

	/*
	 * gid (col 3)
	 */
	if ((s = strchr(t, ':')) == 0 || s == t)
		return GENENT_PARSEERR;
	*s++ = 0;
	ecol[3].ec_value.ec_value_val = t;
	ecol[3].ec_value.ec_value_len = strlen(t)+1;
	ecol[3].ec_flags = EN_MODIFIED;
	t = s;

	/*
	 * gcos (col 4)
	 */
	if ((s = strchr(t, ':')) == 0)
		return GENENT_PARSEERR;
	*s++ = 0;
	ecol[4].ec_value.ec_value_val = t;
	ecol[4].ec_value.ec_value_len = strlen(t)+1;
	ecol[4].ec_flags = EN_MODIFIED;
	t = s;

	/*
	 * home (col 5)
	 */
	if ((s = strchr(t, ':')) == 0 || s == t)
		return GENENT_PARSEERR;
	*s++ = 0;
	ecol[5].ec_value.ec_value_val = t;
	ecol[5].ec_value.ec_value_len = strlen(t)+1;
	ecol[5].ec_flags = EN_MODIFIED;
	t = s;

	/*
	 * shell (col 6)
	 */
	ecol[6].ec_value.ec_value_val = t;
	ecol[6].ec_value.ec_value_len = strlen(t)+1;
	ecol[6].ec_flags = EN_MODIFIED;

	/*
	 * NIS+ principal name
	 */
	sprintf(pname, "%s.%s", name, nisdomain);

	/*
	 * build entry
	 */
	eobj = nis_default_obj;
	eobj.zo_owner = pname;
	eobj.zo_access = NIS_OWNER_MASK(NIS_READ_ACC);
	eobj.zo_data.zo_type = ENTRY_OBJ;
	eobj.EN_data.en_type = ta_type;
	eobj.EN_data.en_cols.en_cols_val = ecol;
	eobj.EN_data.en_cols.en_cols_len = 8;

	if (!cback)
		cback = addentry;

	/* specify entry by name alone (ignore uid) */
	sprintf(aname, "[name=%s],%s", name, ta_name);

	if ((*cback)(aname, &eobj, udata, 1))
		return GENENT_CBERR;

	return GENENT_OK;
}

void
dump_passwd ()
{
	nis_result *res;
	int i;
	char *c0, *c1, *c2, *c3, *c4, *c5, *c6;

	res = nis_list(ta_name, allres|master, 0, 0);
	switch (res->status) {
	case NIS_SUCCESS:
		break;
	case NIS_NOTFOUND:
		exit(0);
	default:
		nis_perror(res->status, "can't list table");
		exit(1);
	}

	for (i = 0; i < res->objects.objects_len; i++) {
		if ((c0 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
		    (c1 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) &&
		    (c2 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val) &&
		    (c3 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[3].ec_value.ec_value_val) &&
		    (c4 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[4].ec_value.ec_value_val) &&
		    (c5 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[5].ec_value.ec_value_val) &&
		    (c6 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[6].ec_value.ec_value_val))
			printf("%s:%s:%s:%s:%s:%s:%s\n",
			       c0,
#ifndef FOURDOTX
			       "x",
#else
			       c1,
#endif
			       c2, c3, c4, c5, c6);
	}
}

int
genent_shadow (line, cback, udata)
	char *line;
	int (*cback)();
	void *udata;
{
	char buf[BUFSIZ+1];
	char *s, *t;
	nis_object eobj;
	entry_col ecol[8];
	char *name, mname[NIS_MAXNAMELEN], pname[NIS_MAXNAMELEN];

	/*
	 * don't clobber our argument
	 */
	if (strlen(line) >= sizeof buf)
		return GENENT_PARSEERR;
	strcpy(buf, line);
	t = buf;

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof ecol);

	/*
	 * name (col 0)
	 */
	if ((s = strchr(t, ':')) == 0)
		return GENENT_PARSEERR;
	*s++ = 0;
	ecol[0].ec_value.ec_value_val = t;
	ecol[0].ec_value.ec_value_len = strlen(t)+1;
	name = t;
	t = s;

	/*
	 * passwd (col 1)
	 */
	if ((s = strchr(t, ':')) == 0)
		return GENENT_PARSEERR;
	*s++ = 0;
	ecol[1].ec_value.ec_value_val = t;
	ecol[1].ec_value.ec_value_len = strlen(t)+1;
	ecol[1].ec_flags = EN_CRYPT|EN_MODIFIED;
	t = s;

	/*
	 * shadow (col 7)
	 */
	ecol[7].ec_value.ec_value_val = t;
	ecol[7].ec_value.ec_value_len = strlen(t)+1;
	ecol[7].ec_flags = EN_CRYPT|EN_MODIFIED;

	/*
	 * NIS+ principal name
	 */
	sprintf(pname, "%s.%s", name, nisdomain);

	/*
	 * build entry
	 */
	eobj = nis_default_obj;
	eobj.zo_owner = pname;
	eobj.zo_access = NIS_OWNER_MASK(NIS_READ_ACC);
	eobj.zo_data.zo_type = ENTRY_OBJ;
	eobj.EN_data.en_type = ta_type;
	eobj.EN_data.en_cols.en_cols_val = ecol;
	eobj.EN_data.en_cols.en_cols_len = 8;

	if (!cback)
		cback = addentry;

	/* specify entry by name alone (ignore uid) */
	sprintf(mname, "[name=%s],%s", name, ta_name);

	if ((*cback)(mname, &eobj, udata, 1))
		return GENENT_CBERR;

	return GENENT_OK;
}

void
dump_shadow ()
{
	nis_result *res;
	int i;
	char *c0, *c1, *c7;

	res = nis_list(ta_name, allres|master, 0, 0);
	switch (res->status) {
	case NIS_SUCCESS:
		break;
	case NIS_NOTFOUND:
		exit(0);
	default:
		nis_perror(res->status, "can't list table");
		exit(1);
	}

	for (i = 0; i < res->objects.objects_len; i++) {
		if ((c0 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
		    (c1 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val)) {
			if (c7 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[7].ec_value.ec_value_val)
				printf("%s:%s:%s\n", c0, c1, c7);
			else
				printf("%s:%s::::::\n", c0, c1);
		}
	}
}


/*
 * /etc/ethers
 * nis+ table: (ethers_tbl) addr, name, comment
 *
 */

int
genent_ethers (line, cback, udata)
	char *line;
	int (*cback)();
	void *udata;
{
	char buf[BUFSIZ+1];
	char *t;
	nis_object eobj;
	entry_col ecol[3];
	char *name;
	char *addr, aname[NIS_MAXNAMELEN];

	/*
	 * don't clobber our argument
	 */
	if (strlen(line) >= sizeof buf)
		return GENENT_PARSEERR;
	strcpy(buf, line);

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof ecol);

	/*
	 * comment (col 2)
	 */
	t = strchr(buf, '#');
	if (t) {
		*t++ = 0;
		ecol[2].ec_value.ec_value_val = t;
		ecol[2].ec_value.ec_value_len = strlen(t)+1;
	} else {
		ecol[2].ec_value.ec_value_val = 0;
		ecol[2].ec_value.ec_value_len = 0;
	}

 	/*
	 * addr (col 0)
	 */
	if ((t = strtok(buf, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[0].ec_value.ec_value_val = t;
	ecol[0].ec_value.ec_value_len = strlen(t)+1;
	addr = t;

	/*
	 * name (col 1)
	 */
	if ((t = strtok(NULL, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[1].ec_value.ec_value_val = t;
	ecol[1].ec_value.ec_value_len = strlen(t)+1;
	name = t;

	/*
	 * build entry
	 */
	eobj = nis_default_obj;
	eobj.zo_data.zo_type = ENTRY_OBJ;
	eobj.EN_data.en_type = ta_type;
	eobj.EN_data.en_cols.en_cols_val = ecol;
	eobj.EN_data.en_cols.en_cols_len = 3;

	if (!cback)
		cback = addentry;

	/* specify entry by addr alone (ignore name) */
	sprintf(aname, "[addr=%s],%s", addr, ta_name);

	if ((*cback)(aname, &eobj, udata, 0))
		return GENENT_CBERR;

	return GENENT_OK;
}

void
dump_ethers ()
{
	nis_result *res;
	int i;
	char buf[BUFSIZ+1], *c0, *c1, *c2;

	res = nis_list(ta_name, allres|master, 0, 0);
	switch (res->status) {
	case NIS_SUCCESS:
		break;
	case NIS_NOTFOUND:
		exit(0);
	default:
		nis_perror(res->status, "can't list table");
		exit(1);
	}

	for (i = 0; i < res->objects.objects_len; i++) {
		if ((c0 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
		    (c1 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val)) {
			strcpy(buf, c0);
			strcat(buf, tabtocol(buf, 2));
			strcat(buf, c1);
			if ((c2 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val) &&
			    !blankline(c2)) {
				strcat(buf, tabtocol(buf, 5));
				strcat(buf, "#");
				strcat(buf, c2);
			}
			printf("%s\n", buf);
		}
	}
}


/*
 * /etc/group
 * nis+ table: (group_tbl) name, passwd, gid, members
 *
 */

int
genent_group (line, cback, udata)
	char *line;
	int (*cback)();
	void *udata;
{
	char buf[BUFSIZ+1];
	char *s, *t;
	nis_object eobj;
	entry_col ecol[4];
	char *name;

	/*
	 * don't clobber our argument
	 */
	if (strlen(line) >= sizeof buf)
		return GENENT_PARSEERR;
	strcpy(buf, line);
	t = buf;

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof ecol);

	/*
	 * name (col 0)
	 */
	if ((s = strchr(t, ':')) == 0)
		return GENENT_PARSEERR;
	*s++ = 0;
	ecol[0].ec_value.ec_value_val = t;
	ecol[0].ec_value.ec_value_len = strlen(t)+1;
	name = t;
	t = s;

	/*
	 * passwd (col 1)
	 */
	if ((s = strchr(t, ':')) == 0)
		return GENENT_PARSEERR;
	*s++ = 0;
	ecol[1].ec_value.ec_value_val = t;
	ecol[1].ec_value.ec_value_len = strlen(t)+1;
	ecol[1].ec_flags = EN_CRYPT;
	t = s;

	/*
	 * gid (col 2)
	 */
	if ((s = strchr(t, ':')) == 0 || s == t)
		return GENENT_PARSEERR;
	*s++ = 0;
	ecol[2].ec_value.ec_value_val = t;
	ecol[2].ec_value.ec_value_len = strlen(t)+1;
	t = s;

	/*
	 * members (col 3)
	 */
	ecol[3].ec_value.ec_value_val = t;
	ecol[3].ec_value.ec_value_len = strlen(t)+1;

	/*
	 * build entry
	 */
	eobj = nis_default_obj;
	eobj.zo_data.zo_type = ENTRY_OBJ;
	eobj.EN_data.en_type = ta_type;
	eobj.EN_data.en_cols.en_cols_val = ecol;
	eobj.EN_data.en_cols.en_cols_len = 4;

	if (!cback)
		cback = addentry;

	if ((*cback)(ta_name, &eobj, udata, 0))
		return GENENT_CBERR;

	return GENENT_OK;
}

void
dump_group ()
{
	nis_result *res;
	int i;
	char *c0, *c1, *c2, *c3;

	res = nis_list(ta_name, allres|master, 0, 0);
	switch (res->status) {
	case NIS_SUCCESS:
		break;
	case NIS_NOTFOUND:
		exit(0);
	default:
		nis_perror(res->status, "can't list table");
		exit(1);
	}

	for (i = 0; i < res->objects.objects_len; i++) {
		if ((c0 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
		    (c1 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) &&
		    (c2 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val) &&
		    (c3 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[3].ec_value.ec_value_val))
			printf("%s:%s:%s:%s\n", c0, c1, c2, c3);
	}
}


/*
 * /etc/netmasks
 * nis+ table: (netmasks_tbl) number, mask, comment
 *
 */

int
genent_netmasks (line, cback, udata)
	char *line;
	int (*cback)();
	void *udata;
{
	char buf[BUFSIZ+1];
	char *t;
	nis_object eobj;
	entry_col ecol[3];
	char *addr, aname[NIS_MAXNAMELEN];

	/*
	 * don't clobber our argument
	 */
	if (strlen(line) >= sizeof buf)
		return GENENT_PARSEERR;
	strcpy(buf, line);

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof ecol);

	/*
	 * comment (col 2)
	 */
	t = strchr(buf, '#');
	if (t) {
		*t++ = 0;
		ecol[2].ec_value.ec_value_val = t;
		ecol[2].ec_value.ec_value_len = strlen(t)+1;
	} else {
		ecol[2].ec_value.ec_value_val = 0;
		ecol[2].ec_value.ec_value_len = 0;
	}

 	/*
	 * addr (col 0)
	 */
	if ((t = strtok(buf, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[0].ec_value.ec_value_val = t;
	ecol[0].ec_value.ec_value_len = strlen(t)+1;
	addr = t;

	/*
	 * mask (col 1)
	 */
	if ((t = strtok(NULL, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[1].ec_value.ec_value_val = t;
	ecol[1].ec_value.ec_value_len = strlen(t)+1;

	/*
	 * build entry
	 */
	eobj = nis_default_obj;
	eobj.zo_data.zo_type = ENTRY_OBJ;
	eobj.EN_data.en_type = ta_type;
	eobj.EN_data.en_cols.en_cols_val = ecol;
	eobj.EN_data.en_cols.en_cols_len = 3;

	if (!cback)
		cback = addentry;

	/* specify entry by addr alone (ignore mask) */
	sprintf(aname, "[addr=%s],%s", addr, ta_name);

	if ((*cback)(aname, &eobj, udata, 0))
		return GENENT_CBERR;

	return GENENT_OK;
}

void
dump_netmasks ()
{
	nis_result *res;
	int i;
	char buf[BUFSIZ+1], *c0, *c1, *c2;

	res = nis_list(ta_name, allres|master, 0, 0);
	switch (res->status) {
	case NIS_SUCCESS:
		break;
	case NIS_NOTFOUND:
		exit(0);
	default:
		nis_perror(res->status, "can't list table");
		exit(1);
	}

	for (i = 0; i < res->objects.objects_len; i++) {
		if ((c0 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
		    (c1 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val)) {
			strcpy(buf, c0);
			strcat(buf, tabtocol(buf, 2));
			strcat(buf, c1);
			if ((c2 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val) &&
			    !blankline(c2)) {
				strcat(buf, tabtocol(buf, 5));
				strcat(buf, "#");
				strcat(buf, c2);
			}
			printf("%s\n", buf);
		}
	}
}


/*
 * /etc/networks
 * nis+ table: (networks_tbl) cname, name, addr, comment
 *
 */

int
genent_networks (line, cback, udata)
	char *line;
	int (*cback)();
	void *udata;
{
	char buf[BUFSIZ+1];
	char *t;
	nis_object eobj;
	entry_col ecol[4];
	char *cname;

	/*
	 * don't clobber our argument
	 */
	if (strlen(line) >= sizeof buf)
		return GENENT_PARSEERR;
	strcpy(buf, line);

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof ecol);

	/*
	 * comment (col 3)
	 */
	t = strchr(buf, '#');
	if (t) {
		*t++ = 0;
		ecol[3].ec_value.ec_value_val = t;
		ecol[3].ec_value.ec_value_len = strlen(t)+1;
	} else {
		ecol[3].ec_value.ec_value_val = 0;
		ecol[3].ec_value.ec_value_len = 0;
	}

 	/*
	 * cname (col 0)
	 */
	if ((t = strtok(buf, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[0].ec_value.ec_value_val = t;
	ecol[0].ec_value.ec_value_len = strlen(t)+1;
	cname = t;

	/*
	 * number (col 2)
	 */
	if ((t = strtok(NULL, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[2].ec_value.ec_value_val = t;
	ecol[2].ec_value.ec_value_len = strlen(t)+1;

	/*
	 * build entry
	 */
	eobj = nis_default_obj;
	eobj.zo_data.zo_type = ENTRY_OBJ;
	eobj.EN_data.en_type = ta_type;
	eobj.EN_data.en_cols.en_cols_val = ecol;
	eobj.EN_data.en_cols.en_cols_len = 4;

	if (!cback)
		cback = addentry;

	/*
	 * name (col 1)
	 */
	t = cname;
	do {
		/*
		 * don't clobber comment in canonical entry
		 */
		if (t != cname && strcasecmp(t, cname) == 0)
			continue;

		ecol[1].ec_value.ec_value_val = t;
		ecol[1].ec_value.ec_value_len = strlen(t)+1;

		if ((*cback)(ta_name, &eobj, udata, 0))
			return GENENT_CBERR;

		/*
		 * only put comment in canonical entry
		 */
		ecol[3].ec_value.ec_value_val = 0;
		ecol[3].ec_value.ec_value_len = 0;

	} while (t = strtok(NULL, " \t"));

	return GENENT_OK;
}

void
dump_networks ()
{
	nis_result *res;
	int i, j, a;
	char buf[BUFSIZ+1], *c0, *c1, *c2, *c3, *c0a, *c1a;

	res = nis_list(ta_name, allres|master, 0, 0);
	switch (res->status) {
	case NIS_SUCCESS:
		break;
	case NIS_NOTFOUND:
		exit(0);
	default:
		nis_perror(res->status, "can't list table");
		exit(1);
	}

	for (i = 0; i < res->objects.objects_len; i++) {
		if ((c0 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
		    *c0 &&
		    (c1 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) &&
		    (c2 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val) &&
		    (strcasecmp(c0, c1) == 0)) {
			strcpy(buf, c0);
			strcat(buf, tabtocol(buf, 2));
			strcat(buf, c2);
			for (a = j = 0; j < res->objects.objects_len; j++)
				if (j != i &&
				    (c0a = res->objects.objects_val[j].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
				    *c0a &&
				    (c1a = res->objects.objects_val[j].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) &&
				    strcasecmp(c0, c0a) == 0) {
					if (a++ > 0)
						strcat(buf, " ");
					else
						strcat(buf, tabtocol(buf, 4));
					strcat(buf, c1a);
					*c0a = 0;
				}
			if ((c3 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[3].ec_value.ec_value_val) &&
			    !blankline(c3)) {
				strcat(buf, tabtocol(buf, 6));
				strcat(buf, "#");
				strcat(buf, c3);
			}
			*c0 = 0;
			printf("%s\n", buf);
		}
	}
}


/*
 * /etc/protocols
 * nis+ table: (protocols_tbl) cname, name, number, comment
 *
 */

int
genent_protocols (line, cback, udata)
	char *line;
	int (*cback)();
	void *udata;
{
	char buf[BUFSIZ+1];
	char *t;
	nis_object eobj;
	entry_col ecol[4];
	char *cname;

	/*
	 * don't clobber our argument
	 */
	if (strlen(line) >= sizeof buf)
		return GENENT_PARSEERR;
	strcpy(buf, line);

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof ecol);

	/*
	 * comment (col 3)
	 */
	t = strchr(buf, '#');
	if (t) {
		*t++ = 0;
		ecol[3].ec_value.ec_value_val = t;
		ecol[3].ec_value.ec_value_len = strlen(t)+1;
	} else {
		ecol[3].ec_value.ec_value_val = 0;
		ecol[3].ec_value.ec_value_len = 0;
	}

 	/*
	 * cname (col 0)
	 */
	if ((t = strtok(buf, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[0].ec_value.ec_value_val = t;
	ecol[0].ec_value.ec_value_len = strlen(t)+1;
	cname = t;

	/*
	 * number (col 2)
	 */
	if ((t = strtok(NULL, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[2].ec_value.ec_value_val = t;
	ecol[2].ec_value.ec_value_len = strlen(t)+1;

	/*
	 * build entry
	 */
	eobj = nis_default_obj;
	eobj.zo_data.zo_type = ENTRY_OBJ;
	eobj.EN_data.en_type = ta_type;
	eobj.EN_data.en_cols.en_cols_val = ecol;
	eobj.EN_data.en_cols.en_cols_len = 4;

	if (!cback)
		cback = addentry;

	/*
	 * name (col 1)
	 */
	t = cname;
	do {
		/*
		 * don't clobber comment in canonical entry
		 */
		if (t != cname && strcasecmp(t, cname) == 0)
			continue;

		ecol[1].ec_value.ec_value_val = t;
		ecol[1].ec_value.ec_value_len = strlen(t)+1;

		if ((*cback)(ta_name, &eobj, udata, 0))
			return GENENT_CBERR;

		/*
		 * only put comment in canonical entry
		 */
		ecol[3].ec_value.ec_value_val = 0;
		ecol[3].ec_value.ec_value_len = 0;

	} while (t = strtok(NULL, " \t"));

	return GENENT_OK;
}

void
dump_protocols ()
{
	nis_result *res;
	int i, j, a;
	char buf[BUFSIZ+1], *c0, *c1, *c2, *c3, *c0a, *c1a;

	res = nis_list(ta_name, allres|master, 0, 0);
	switch (res->status) {
	case NIS_SUCCESS:
		break;
	case NIS_NOTFOUND:
		exit(0);
	default:
		nis_perror(res->status, "can't list table");
		exit(1);
	}

	for (i = 0; i < res->objects.objects_len; i++) {
		if ((c0 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
		    *c0 &&
		    (c1 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) &&
		    (c2 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val) &&
		    (strcasecmp(c0, c1) == 0)) {
			strcpy(buf, c0);
			strcat(buf, tabtocol(buf, 2));
			strcat(buf, c2);
			for (a = j = 0; j < res->objects.objects_len; j++)
				if (j != i &&
				    (c0a = res->objects.objects_val[j].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
				    *c0a &&
				    (c1a = res->objects.objects_val[j].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) &&
				    strcasecmp(c0, c0a) == 0) {
					if (a++ > 0)
						strcat(buf, " ");
					else
						strcat(buf, tabtocol(buf, 4));
					strcat(buf, c1a);
					*c0a = 0;
				}
			if ((c3 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[3].ec_value.ec_value_val) &&
			    !blankline(c3)) {
				strcat(buf, tabtocol(buf, 6));
				strcat(buf, "#");
				strcat(buf, c3);
			}
			*c0 = 0;
			printf("%s\n", buf);
		}
	}
}


/*
 * /etc/rpc
 * nis+ table: (rpc_tbl) cname, name, number, comment
 *
 */

int
genent_rpc(line, cback, udata)
	char *line;
	int (*cback)();
	void *udata;
{
	char buf[BUFSIZ+1];
	char *t;
	nis_object eobj;
	entry_col ecol[4];
	char *cname;

	/*
	 * don't clobber our argument
	 */
	if (strlen(line) >= sizeof buf)
		return GENENT_PARSEERR;
	strcpy(buf, line);

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof ecol);

	/*
	 * comment (col 3)
	 */
	t = strchr(buf, '#');
	if (t) {
		*t++ = 0;
		ecol[3].ec_value.ec_value_val = t;
		ecol[3].ec_value.ec_value_len = strlen(t)+1;
	} else {
		ecol[3].ec_value.ec_value_val = 0;
		ecol[3].ec_value.ec_value_len = 0;
	}

 	/*
	 * cname (col 0)
	 */
	if ((t = strtok(buf, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[0].ec_value.ec_value_val = t;
	ecol[0].ec_value.ec_value_len = strlen(t)+1;
	cname = t;

	/*
	 * number (col 2)
	 */
	if ((t = strtok(NULL, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[2].ec_value.ec_value_val = t;
	ecol[2].ec_value.ec_value_len = strlen(t)+1;

	/*
	 * build entry
	 */
	eobj = nis_default_obj;
	eobj.zo_data.zo_type = ENTRY_OBJ;
	eobj.EN_data.en_type = ta_type;
	eobj.EN_data.en_cols.en_cols_val = ecol;
	eobj.EN_data.en_cols.en_cols_len = 4;

	if (!cback)
		cback = addentry;

	/*
	 * name (col 1)
	 */
	t = cname;
	do {
		/*
		 * don't clobber comment in canonical entry
		 */
		if (t != cname && strcasecmp(t, cname) == 0)
			continue;

		ecol[1].ec_value.ec_value_val = t;
		ecol[1].ec_value.ec_value_len = strlen(t)+1;

		if ((*cback)(ta_name, &eobj, udata, 0))
			return GENENT_CBERR;

		/*
		 * only put comment in canonical entry
		 */
		ecol[3].ec_value.ec_value_val = 0;
		ecol[3].ec_value.ec_value_len = 0;

	} while (t = strtok(NULL, " \t"));

	return GENENT_OK;
}

void
dump_rpc ()
{
	nis_result *res;
	int i, j, a;
	char buf[BUFSIZ+1], *c0, *c1, *c2, *c3, *c0a, *c1a;

	res = nis_list(ta_name, allres|master, 0, 0);
	switch (res->status) {
	case NIS_SUCCESS:
		break;
	case NIS_NOTFOUND:
		exit(0);
	default:
		nis_perror(res->status, "can't list table");
		exit(1);
	}

	for (i = 0; i < res->objects.objects_len; i++) {
		if ((c0 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
		    *c0 &&
		    (c1 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) &&
		    (c2 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val) &&
		    (strcasecmp(c0, c1) == 0)) {
			strcpy(buf, c0);
			strcat(buf, tabtocol(buf, 2));
			strcat(buf, c2);
			for (a = j = 0; j < res->objects.objects_len; j++)
				if (j != i &&
				    (c0a = res->objects.objects_val[j].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
				    *c0a &&
				    (c1a = res->objects.objects_val[j].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) &&
				    strcasecmp(c0, c0a) == 0) {
					if (a++ > 0)
						strcat(buf, " ");
					else
						strcat(buf, tabtocol(buf, 4));
					strcat(buf, c1a);
					*c0a = 0;
				}
			if ((c3 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[3].ec_value.ec_value_val) &&
			    !blankline(c3)) {
				strcat(buf, tabtocol(buf, 6));
				strcat(buf, "#");
				strcat(buf, c3);
			}
			*c0 = 0;
			printf("%s\n", buf);
		}
	}
}


/*
 * /etc/services
 * nis+ table: (services_tbl) cname, name, proto, port, comment
 *
 */

int
genent_services (line, cback, udata)
	char *line;
	int (*cback)();
	void *udata;
{
	char buf[BUFSIZ+1];
	char *t, *p;
	nis_object eobj;
	entry_col ecol[5];
	char *cname;

	/*
	 * don't clobber our argument
	 */
	if (strlen(line) >= sizeof buf)
		return GENENT_PARSEERR;
	strcpy(buf, line);

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof ecol);

	/*
	 * comment (col 4)
	 */
	t = strchr(buf, '#');
	if (t) {
		*t++ = 0;
		ecol[4].ec_value.ec_value_val = t;
		ecol[4].ec_value.ec_value_len = strlen(t)+1;
	} else {
		ecol[4].ec_value.ec_value_val = 0;
		ecol[4].ec_value.ec_value_len = 0;
	}

 	/*
	 * cname (col 0)
	 */
	if ((t = strtok(buf, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[0].ec_value.ec_value_val = t;
	ecol[0].ec_value.ec_value_len = strlen(t)+1;
	cname = t;

	/*
	 * port (col 3)
	 */
	if ((t = strtok(NULL, " \t")) == 0)
		return GENENT_PARSEERR;
	if ((p = strchr(t, '/')) == 0)
		return GENENT_PARSEERR;
	*(p++) = 0;
	ecol[3].ec_value.ec_value_val = t;
	ecol[3].ec_value.ec_value_len = strlen(t)+1;

	/*
	 * proto (col 2)
	 */
	ecol[2].ec_value.ec_value_val = p;
	ecol[2].ec_value.ec_value_len = strlen(p)+1;

	/*
	 * build entry
	 */
	eobj = nis_default_obj;
	eobj.zo_data.zo_type = ENTRY_OBJ;
	eobj.EN_data.en_type = ta_type;
	eobj.EN_data.en_cols.en_cols_val = ecol;
	eobj.EN_data.en_cols.en_cols_len = 5;

	if (!cback)
		cback = addentry;

	/*
	 * name (col 1)
	 */
	t = cname;
	do {
		/*
		 * don't clobber comment in canonical entry
		 */
		if (t != cname && strcasecmp(t, cname) == 0)
			continue;

		ecol[1].ec_value.ec_value_val = t;
		ecol[1].ec_value.ec_value_len = strlen(t)+1;

		if ((*cback)(ta_name, &eobj, udata, 0))
			return GENENT_CBERR;

		/*
		 * only put comment in canonical entry
		 */
		ecol[4].ec_value.ec_value_val = 0;
		ecol[4].ec_value.ec_value_len = 0;

	} while (t = strtok(NULL, " \t"));

	return GENENT_OK;
}

void
dump_services ()
{
	nis_result *res;
	int i, j, a;
	char buf[BUFSIZ+1], *c0, *c1, *c2, *c3, *c4, *c0a, *c1a;

	res = nis_list(ta_name, allres|master, 0, 0);
	switch (res->status) {
	case NIS_SUCCESS:
		break;
	case NIS_NOTFOUND:
		exit(0);
	default:
		nis_perror(res->status, "can't list table");
		exit(1);
	}

	for (i = 0; i < res->objects.objects_len; i++) {
		if ((c0 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
		    *c0 &&
		    (c1 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) &&
		    (c2 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val) &&
		    (c3 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[3].ec_value.ec_value_val) &&
		    (strcasecmp(c0, c1) == 0)) {
			strcpy(buf, c0);
			strcat(buf, tabtocol(buf, 2));
			strcat(buf, c3);
			strcat(buf, "/");
			strcat(buf, c2);
			for (a = j = 0; j < res->objects.objects_len; j++)
				if (j != i &&
				    (c0a = res->objects.objects_val[j].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
				    *c0a &&
				    (c1a = res->objects.objects_val[j].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) &&
				    strcasecmp(c0, c0a) == 0) {
					if (a++ > 0)
						strcat(buf, " ");
					else
						strcat(buf, tabtocol(buf, 4));
					strcat(buf, c1a);
					*c0a = 0;
				}
			if ((c4 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[4].ec_value.ec_value_val) &&
			    !blankline(c4)) {
				strcat(buf, tabtocol(buf, 6));
				strcat(buf, "#");
				strcat(buf, c4);
			}
			*c0 = 0;
			printf("%s\n", buf);
		}
	}
}

char *
dbmniskey_services (key)
	datum key;
{
	static char buf[NIS_MAXNAMELEN];
	char *p;

	if ((p = strchr(key.dptr, '/')) == 0)
		return 0;

	sprintf(buf, "%s=%.*s,%s=%.*s",
		ta_obj->zo_data.objdata_u.ta_data.ta_cols.ta_cols_val[2].tc_name,
		key.dsize-(p-key.dptr)-1, p+1,
		ta_obj->zo_data.objdata_u.ta_data.ta_cols.ta_cols_val[3].tc_name,
		p-key.dptr, key.dptr);

	return buf;
}

datum
nisdbmkey_services (entry)
	nis_object *entry;
{
	static char buf[BUFSIZ+1];
	datum key;

	sprintf(buf, "%s/%s",
		entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[3].ec_value.ec_value_val,
		entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val);

	key.dptr = buf;
	key.dsize = strlen(buf);

	return key;
}

void
printfkeystr_services (fstr, entry)
	char *fstr;
	nis_object *entry;
{
	char keystr[BUFSIZ];

	if (strcasecmp(entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val,
		       entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) == 0)
		sprintf(keystr, "%s %s/%s",
			entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val,
			entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[3].ec_value.ec_value_val,
			entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val);
	else
		sprintf(keystr, "%s %s/%s (%s)",
			entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val,
			entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[3].ec_value.ec_value_val,
			entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val,
			entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val);

	printf(fstr, keystr);
}


/*
 * /etc/publickey
 * /etc/netid
 * nis+ table: (cred_tbl) cname, auth_type, auth_name, public_data,
 *                        private_data
 *
 */

int
genent_publickey (line, cback, udata)
	char *line;
	int (*cback)();
	void *udata;
{
	char buf[BUFSIZ+1], tmpbuf[BUFSIZ+1], cname[NIS_MAXNAMELEN];
	char *t, *p;
	nis_object eobj;
	entry_col ecol[5];
	int uid;
	struct passwd *pwd;
	char aname[NIS_MAXNAMELEN];

	/*
	 * don't clobber our argument
	 */
	if (strlen(line) >= sizeof buf)
		return GENENT_PARSEERR;
	strcpy(buf, line);

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof ecol);

	/*
	 * auth_name (col 2)
	 */
	if ((t = strtok(buf, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[2].ec_value.ec_value_val = t;
	ecol[2].ec_value.ec_value_len = strlen(t)+1;

	/*
	 * cname (col 0)
	 */
	if (strncmp(t, "unix.", 5))
		return GENENT_PARSEERR;
	strcpy(tmpbuf, &(t[5]));
	if ((p = strchr(tmpbuf, '@')) == 0)
		return GENENT_PARSEERR;
	*(p++) = 0;
	if (isdigit(*tmpbuf)) {
		uid = atoi(tmpbuf);
		/*
		 * don't generate entries for uids without passwd entries
		 */
		if ((pwd = getpwuid(uid)) == 0)
			return GENENT_OK;
		strcpy(cname, pwd->pw_name);
	} else
		strcpy(cname, tmpbuf);
	if (*p != '.')
		strcat(cname, ".");
	strcat(cname, p);
	if (cname[strlen(cname)-1] != '.')
		strcat(cname, ".");
	/*
	 *XXX complain if domain in netname not same as nisdomain?
	 */
	ecol[0].ec_value.ec_value_val = cname;
	ecol[0].ec_value.ec_value_len = strlen(cname)+1;

	/*
	 * public_data (col 3)
	 */
	if ((t = strtok(NULL, " \t")) == 0)
		return GENENT_PARSEERR;
	if ((p = strchr(t, ':')) == 0)
		return GENENT_PARSEERR;
	*(p++) = 0;
	ecol[3].ec_value.ec_value_val = t;
	ecol[3].ec_value.ec_value_len = strlen(t)+1;

	/*
	 * private_data (col 4)
	 */
	ecol[4].ec_value.ec_value_val = p;
	ecol[4].ec_value.ec_value_len = strlen(p)+1;
	ecol[4].ec_flags = EN_CRYPT;

	/*
	 * auth_type (col 1)
	 */
	ecol[1].ec_value.ec_value_val = "DES";
	ecol[1].ec_value.ec_value_len = 4;

	/*
	 * build entry
	 */
	eobj = nis_default_obj;
	eobj.zo_owner = cname;
	eobj.zo_access = NIS_OWNER_MASK(NIS_READ_ACC) |
			 NIS_GROUP_MASK(NIS_ALL_ACC);
	eobj.zo_data.zo_type = ENTRY_OBJ;
	eobj.EN_data.en_type = ta_type;
	eobj.EN_data.en_cols.en_cols_val = ecol;
	eobj.EN_data.en_cols.en_cols_len = 5;

	if (!cback)
		cback = addentry;

	/* specify entry by cname/auth_type alone (ignore auth_name) */
	sprintf(aname, "[cname=%s,auth_type=DES],%s", cname, ta_name);

	if ((*cback)(aname, &eobj, udata, 0))
		return GENENT_CBERR;

	return GENENT_OK;
}

void
dump_publickey ()
{
	nis_result *res;
	int i, j;
	char buf[BUFSIZ+1], srch[NIS_MAXNAMELEN], *c0, *c1, *c2, *c3, *c4;

	sprintf(srch, "[auth_type=DES],%s", ta_name);
	res = nis_list(srch, allres|master, 0, 0);
	switch (res->status) {
	case NIS_SUCCESS:
		break;
	case NIS_NOTFOUND:
		exit(0);
	default:
		nis_perror(res->status, "can't list table");
		exit(1);
	}

	for (i = 0; i < res->objects.objects_len; i++) {
		if ((c0 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
		    (c1 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) &&
		    (c2 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val) &&
		    (c3 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[3].ec_value.ec_value_val) &&
		    (c4 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[4].ec_value.ec_value_val)) {
			strcpy(buf, c2);
			strcat(buf, tabtocol(buf, 2));
			strcat(buf, c3);
			strcat(buf, ":");
			strcat(buf, c4);
			printf("%s\n", buf);
		}
	}
}

int
genent_netid (line, cback, udata)
	char *line;
	int (*cback)();
	void *udata;
{
	char buf[BUFSIZ+1], tmpbuf[BUFSIZ+1], cname[NIS_MAXNAMELEN];
	char *t, *p;
	nis_object eobj;
	entry_col ecol[5];
	int uid;
	struct passwd *pwd;

	/*
	 * don't clobber our argument
	 */
	if (strlen(line) >= sizeof buf)
		return GENENT_PARSEERR;
	strcpy(buf, line);

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof ecol);

	/*
	 * cname (col 0)
	 */
	if ((t = strtok(buf, " \t")) == 0)
		return GENENT_PARSEERR;
	if (strncmp(t, "unix.", 5))
		return GENENT_PARSEERR;
	strcpy(tmpbuf, &(t[5]));
	if ((t[5] == '@') || ((p = strchr(tmpbuf, '@')) == 0))
		return GENENT_PARSEERR;
	*(p++) = 0;
	if (isdigit(*tmpbuf)) {
		uid = atoi(tmpbuf);
		/*
		 * don't generate entries for uids without passwd entries
		 */
		if ((pwd = getpwuid(uid)) == 0)
			return GENENT_OK;
		strcpy(cname, pwd->pw_name);
	} else
		uid = 0;
	/*
	 * don't generate LOCAL entries for root
	 */
	if (uid == 0)
		return GENENT_OK;
	if (*p != '.')
		strcat(cname, ".");
	strcat(cname, p);
	if (cname[strlen(cname)-1] != '.')
		strcat(cname, ".");
	/*
	 *XXX complain if domain in netname not same as nisdomain?
	 */
	ecol[0].ec_value.ec_value_val = cname;
	ecol[0].ec_value.ec_value_len = strlen(cname)+1;

	/*
	 * auth_name (col 2)
	 */
	if ((t = strtok(NULL, " \t")) == 0)
		return GENENT_PARSEERR;
	if ((p = strchr(t, ':')) == 0)
		return GENENT_PARSEERR;
	*(p++) = 0;
	ecol[2].ec_value.ec_value_val = t;
	ecol[2].ec_value.ec_value_len = strlen(t)+1;

	/*
	 * public_data (col 3)
	 */
	ecol[3].ec_value.ec_value_val = p;
	ecol[3].ec_value.ec_value_len = strlen(p)+1;

	/*
	 * private_data (col 4)
	 */
	ecol[4].ec_value.ec_value_val = 0;
	ecol[4].ec_value.ec_value_len = 0;

	/*
	 * auth_type (col 1)
	 */
	ecol[1].ec_value.ec_value_val = "LOCAL";
	ecol[1].ec_value.ec_value_len = 6;

	/*
	 * build entry
	 */
	eobj = nis_default_obj;
	eobj.zo_data.zo_type = ENTRY_OBJ;
	eobj.EN_data.en_type = ta_type;
	eobj.EN_data.en_cols.en_cols_val = ecol;
	eobj.EN_data.en_cols.en_cols_len = 5;

	if (!cback)
		cback = addentry;

	if ((*cback)(ta_name, &eobj, udata, 0))
		return GENENT_CBERR;

	return GENENT_OK;
}

void
dump_netid ()
{
	nis_result *res;
	int i, j;
	char buf[BUFSIZ+1], srch[NIS_MAXNAMELEN], *c0, *c1, *c2, *c3, *c4;

	sprintf(srch, "[auth_type=LOCAL],%s", ta_name);
	res = nis_list(srch, allres|master, 0, 0);
	switch (res->status) {
	case NIS_SUCCESS:
		break;
	case NIS_NOTFOUND:
		exit(0);
	default:
		nis_perror(res->status, "can't list table");
		exit(1);
	}

	for (i = 0; i < res->objects.objects_len; i++) {
		if ((c0 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
		    (c1 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) &&
		    (c2 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val) &&
		    (c3 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[3].ec_value.ec_value_val)) {
			sprintf(buf, "unix.%s@%s", c2, nis_domain_of(c0));
			strcat(buf, tabtocol(buf, 2));
			strcat(buf, c2);
			strcat(buf, ":");
			strcat(buf, c3);
			printf("%s\n", buf);
		}
	}
}

char *
dbmniskey_netid (key)
	datum key;
{
	static char buf[NIS_MAXNAMELEN];
	int i;

	strcpy(buf, "auth_name=xxx");

	if (key.dsize < 7 || strncmp(key.dptr, "unix.", 5))
		return buf;
	for (i = 5; i < key.dsize; i++)
		if (key.dptr[i] == '@')
			break;
	if (i == 5 || i == key.dsize)
		return buf;
	strncpy(&(buf[10]), &(key.dptr[5]), i-5);
	buf[5+i] = 0;

	return buf;
}

datum
nisdbmkey_netid (entry)
	nis_object *entry;
{
	static char buf[BUFSIZ+1];
	datum key;

	sprintf(buf, "unix.%s@%s",
		entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val,
		nis_domain_of(entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val));
	buf[strlen(buf)-1] = 0;

	key.dptr = buf;
	key.dsize = strlen(buf);

	return key;
}


/*
 * /etc/aliases
 * nis+ table: (mail_aliases) alias, expansion, comments, options
 *
 */

int
genent_aliases (line, cback, udata)
	char *line;
	int (*cback)();
	void *udata;
{
	char buf[BUFSIZ+1];
	char *t;
	nis_object eobj;
	entry_col ecol[4];
	char *alias, aname[NIS_MAXNAMELEN];

	/*
	 * don't clobber our argument
	 */
	if (strlen(line) >= sizeof buf)
		return GENENT_PARSEERR;
	strcpy(buf, line);

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof ecol);

 	/*
	 * alias (col 0)
	 */
	if ((t = strtok(buf, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[0].ec_value.ec_value_val = t;
	ecol[0].ec_value.ec_value_len = strlen(t)+1;
	alias = t;

	/*
	 * expansion (col 1)
	 */
	if ((t = strtok(NULL, "")) == 0)
		return GENENT_PARSEERR;
	ecol[1].ec_value.ec_value_val = t;
	ecol[1].ec_value.ec_value_len = strlen(t)+1;

	/*
	 * comments (col 2)
	 */
	ecol[2].ec_value.ec_value_val = 0;
	ecol[2].ec_value.ec_value_len = 0;

	/*
	 * options (col 3)
	 */
	ecol[3].ec_value.ec_value_val = 0;
	ecol[3].ec_value.ec_value_len = 0;

	/*
	 * build entry
	 */
	eobj = nis_default_obj;
	eobj.zo_data.zo_type = ENTRY_OBJ;
	eobj.EN_data.en_type = ta_type;
	eobj.EN_data.en_cols.en_cols_val = ecol;
	eobj.EN_data.en_cols.en_cols_len = 4;

	if (!cback)
		cback = addentry;

	/* specify entry by alias alone (ignore expansion) */
	sprintf(aname, "[alias=%s],%s", alias, ta_name);

	if ((*cback)(aname, &eobj, udata, 0))
		return GENENT_CBERR;

	return GENENT_OK;
}

void
dump_aliases ()
{
	int i;
	nis_result *res;
	char *c0, *c1, *c2;

	res = nis_list(ta_name, allres|master, 0, 0);
	switch (res->status) {
	case NIS_SUCCESS:
		break;
	case NIS_NOTFOUND:
		exit(0);
	default:
		nis_perror(res->status, "can't list table");
		exit(1);
	}

	for (i = 0; i < res->objects.objects_len; i++) {
		if ((c0 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
		    (c1 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val)) {
			if ((c2 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val) &&
			    !blankline(c2))
				printf("# %s\n", c2);
			printf("%s: %s\n", c0, c1);
		}
	}
}

datum
nisdbmkey_aliases (entry)
	nis_object *entry;
{
	static char buf[BUFSIZ+1];
	datum key;

	strcpy(buf, entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[tt->niskeycol].ec_value.ec_value_val);

	key.dptr = buf;
	key.dsize = strlen(buf)+1;

	return key;
}

datum
filedbmkey_aliases (line)
	char *line;
{
	static char buf[BUFSIZ+1];
	int i;
	char *p;
	datum key;

	for (i = tt->filekeycol; i >= 0; i--) {
		p = strpbrk(line, tt->filesep);
		if (i > 0) {
			if (p == 0) {
				key.dptr = 0;
				key.dsize = 0;
				return key;
			}
			line = p + strspn(p, tt->filesep);
		}
	}

	if (p)
		sprintf(buf, "%.*s", p-line, line);
	else
		strcpy(buf, line);

	key.dptr = buf;
	key.dsize = strlen(buf)+1;

	return key;
}

int
filedbmline_aliases (line, maxlen, etcf, lineno)
	char *line;
	int maxlen;
	FILE *etcf;
	int *lineno;
{
	char *lp, *p, c;
	int ll;

	do {
		lp = line;
		ll = maxlen;

		do {
			if (fgets(lp, ll, etcf) == 0)
				return 0;

			if (lineno)
				(*lineno)++;

			p = lp + strlen(lp) - 1;
			if (p >= lp && *p == '\n')
				*(lp = p) = 0;
			else
				lp = p + 1;
			ll = maxlen - (lp - line);

		} while ((c = fgetc(etcf)) != EOF && ungetc(c, etcf) != EOF &&
			 (c == ' ' || c == '\t'));

	} while (blankline(line) || *line == '#');

	if (p = strchr(line, ':'))
		*p = ' ';

	return 1;
}


/*
 * key-value
 * nis+ table: key, value
 *
 */

int
genent_keyvalue (line, cback, udata)
	char *line;
	int (*cback)();
	void *udata;
{
	char buf[BUFSIZ+1];
	char *t;
	nis_object eobj;
	entry_col ecol[2];

	/*
	 * don't clobber our argument
	 */
	if (strlen(line) >= sizeof buf)
		return GENENT_PARSEERR;
	strcpy(buf, line);

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof ecol);

 	/*
	 * key (col 0)
	 */
	if ((t = strtok(buf, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[0].ec_value.ec_value_val = t;
	ecol[0].ec_value.ec_value_len = strlen(t)+1;

	/*
	 * value (col 1)
	 */
	if ((t = strtok(NULL, "")) == 0)
		t = "";
	ecol[1].ec_value.ec_value_val = t;
	ecol[1].ec_value.ec_value_len = strlen(t)+1;

	/*
	 * build entry
	 */
	eobj = nis_default_obj;
	eobj.zo_data.zo_type = ENTRY_OBJ;
	eobj.EN_data.en_type = ta_type;
	eobj.EN_data.en_cols.en_cols_val = ecol;
	eobj.EN_data.en_cols.en_cols_len = 2;

	if (!cback)
		cback = addentry;

	if ((*cback)(ta_name, &eobj, udata, 0))
		return GENENT_CBERR;

	return GENENT_OK;
}

void
dump_keyvalue ()
{
	nis_result *res;
	int i, j;
	char buf[BUFSIZ+1], *c0, *c1;

	res = nis_list(ta_name, allres|master, 0, 0);
	switch (res->status) {
	case NIS_SUCCESS:
		break;
	case NIS_NOTFOUND:
		exit(0);
	default:
		nis_perror(res->status, "can't list table");
		exit(1);
	}

	for (i = 0; i < res->objects.objects_len; i++) {
		if (c0 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) {
			strcpy(buf, c0);
			if (c1 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) {
				strcat(buf, tabtocol(buf, 2));
				strcat(buf, c1);
			}
			printf("%s\n", buf);
		}
	}
}


/*
 * /etc/netgroup
 * nis+ table: (netgroup_tbl) name, group, host, user, domain, comment
 *
 */

int
genent_netgroup (line, cback, udata)
	char *line;
	int (*cback)();
	void *udata;
{
	char buf[BUFSIZ+1];
	char *t, *p;
	nis_object eobj;
	entry_col ecol[6];

	/*
	 * don't clobber our argument
	 */
	if (strlen(line) >= sizeof buf)
		return GENENT_PARSEERR;
	strcpy(buf, line);

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof ecol);

	/*
	 * comment (col 5)
	 */
	t = strchr(buf, '#');
	if (t) {
		*t++ = 0;
		ecol[5].ec_value.ec_value_val = t;
		ecol[5].ec_value.ec_value_len = strlen(t)+1;
	} else {
		ecol[5].ec_value.ec_value_val = 0;
		ecol[5].ec_value.ec_value_len = 0;
	}

 	/*
	 * name (col 0)
	 */
	if ((t = strtok(buf, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[0].ec_value.ec_value_val = t;
	ecol[0].ec_value.ec_value_len = strlen(t)+1;

	/*
	 * membership list
	 */
	if ((p = strtok(NULL, "")) == 0)
		p = "";

	/*
	 * build entry
	 */
	eobj = nis_default_obj;
	eobj.zo_data.zo_type = ENTRY_OBJ;
	eobj.EN_data.en_type = ta_type;
	eobj.EN_data.en_cols.en_cols_val = ecol;
	eobj.EN_data.en_cols.en_cols_len = 6;

	if (!cback)
		cback = addentry;

	/*
	 * group (col 1)
	 * host (col 2)
	 * user (col 3)
	 * domain (col 4)
	 */
	while (*p) {
		while (*p == ' ' || *p == '\t')
			p++;

		if (*p == '\0')
			break;

		if (*p == '(') {
			/*
			 * group (col 1)
			 */
			ecol[1].ec_value.ec_value_val = 0;
			ecol[1].ec_value.ec_value_len = 0;

			/*
			 * host (col 2)
			 */
			p++;
			while (*p == ' ' || *p == '\t')
				p++;
			t = p;
			while (*p != ' ' && *p != '\t' && *p != ',')
				if (*p == '\0' || *p == ')')
					return GENENT_PARSEERR;
				else
					p++;
			*p++ = 0;
			ecol[2].ec_value.ec_value_val = t;
			ecol[2].ec_value.ec_value_len = strlen(t)+1;


			/*
			 * user (col 3)
			 */
			while (*p == ' ' || *p == '\t')
				p++;
			t = p;
			while (*p != ' ' && *p != '\t' && *p != ',')
				if (*p == '\0' || *p == ')')
					return GENENT_PARSEERR;
				else
					p++;
			*p++ = 0;
			ecol[3].ec_value.ec_value_val = t;
			ecol[3].ec_value.ec_value_len = strlen(t)+1;

			/*
			 * domain (col 4)
			 */
			while (*p == ' ' || *p == '\t')
				p++;
			t = p;
			while (*p != ' ' && *p != '\t' && *p != ')')
				if (*p == '\0' || *p == ',')
					return GENENT_PARSEERR;
				else
					p++;
			*p++ = 0;
			ecol[4].ec_value.ec_value_val = t;
			ecol[4].ec_value.ec_value_len = strlen(t)+1;

		} else {
			/*
			 * host (col 2)
			 */
			ecol[2].ec_value.ec_value_val = 0;
			ecol[2].ec_value.ec_value_len = 0;

			/*
			 * user (col 3)
			 */
			ecol[3].ec_value.ec_value_val = 0;
			ecol[3].ec_value.ec_value_len = 0;

			/*
			 * domain (col 4)
			 */
			ecol[4].ec_value.ec_value_val = 0;
			ecol[4].ec_value.ec_value_len = 0;

			/*
			 * group (col 1)
			 */
			t = p;
			while (*p != ' ' && *p != '\t' && *p != '\0')
				p++;
			if (*p)
				*p++ = 0;
			ecol[1].ec_value.ec_value_val = t;
			ecol[1].ec_value.ec_value_len = strlen(t)+1;
		}

		/*
		 * XXX should avoid adding duplicates of first entry in
		 * order to keep from clobbering comment
		 */

		if ((*cback)(ta_name, &eobj, udata, 0))
			return GENENT_CBERR;

		/*
		 * only put comment in first entry
		 */
		ecol[5].ec_value.ec_value_val = 0;
		ecol[5].ec_value.ec_value_len = 0;

	};

	return GENENT_OK;
}

void
dump_netgroup ()
{
	nis_result *res;
	int i, j;
	char buf[BUFSIZ+1], *c0, *c1, *c2, *c3, *c4, *c5;
	char *c0a, *c1a, *c2a, *c3a, *c4a;

	res = nis_list(ta_name, allres|master, 0, 0);
	switch (res->status) {
	case NIS_SUCCESS:
		break;
	case NIS_NOTFOUND:
		exit(0);
	default:
		nis_perror(res->status, "can't list table");
		exit(1);
	}

	for (i = 0; i < res->objects.objects_len; i++) {
		if ((c0 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
		    *c0 &&
		    ((c1 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) ||
		     ((c2 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val) &&
		      (c3 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[3].ec_value.ec_value_val) &&
		      (c4 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[4].ec_value.ec_value_val)))) {
			strcpy(buf, c0);
			strcat(buf, tabtocol(buf, 2));
			if (c1)
				strcat(buf, c1);
			else {
				strcat(buf, "(");
				strcat(buf, c2);
				strcat(buf, ",");
				strcat(buf, c3);
				strcat(buf, ",");
				strcat(buf, c4);
				strcat(buf, ")");
			}
			c5 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[5].ec_value.ec_value_val;
			for (j = i+1; j < res->objects.objects_len; j++) {
				if ((c0a = res->objects.objects_val[j].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
				    *c0a &&
				    ((c1a = res->objects.objects_val[j].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val) ||
				     ((c2a = res->objects.objects_val[j].zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val) &&
				      (c3a = res->objects.objects_val[j].zo_data.objdata_u.en_data.en_cols.en_cols_val[3].ec_value.ec_value_val) &&
				      (c4a = res->objects.objects_val[j].zo_data.objdata_u.en_data.en_cols.en_cols_val[4].ec_value.ec_value_val))) &&
				    strcmp(c0, c0a) == 0) {
					strcat(buf, " ");
					if (c1a)
						strcat(buf, c1a);
					else {
						strcat(buf, "(");
						strcat(buf, c2a);
						strcat(buf, ",");
						strcat(buf, c3a);
						strcat(buf, ",");
						strcat(buf, c4a);
						strcat(buf, ")");
					}
					if (!c5)
						c5 = res->objects.objects_val[j].zo_data.objdata_u.en_data.en_cols.en_cols_val[5].ec_value.ec_value_val;
					*c0a = 0;
				}
			}
			if (c5 && !blankline(c5)) {
				strcat(buf, tabtocol(buf, 6));
				strcat(buf, "#");
				strcat(buf, c5);
			}
			*c0 = 0;
			printf("%s\n", buf);
		}
	}
}

void
printfkeystr_netgroup (fstr, entry)
	char *fstr;
	nis_object *entry;
{
	char keystr[BUFSIZ];

	if (entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val)
		sprintf(keystr, "%s %s",
			entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val,
			entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val);
	else
		sprintf(keystr, "%s (%s,%s,%s)",
			entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val,
			entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val,
			entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[3].ec_value.ec_value_val,
			entry->zo_data.objdata_u.en_data.en_cols.en_cols_val[4].ec_value.ec_value_val);

	printf(fstr, keystr);
}

/*
 * /etc/timezone
 * nis+ table: (timezone_tbl) name, tzone, comment
 *
 */

int
genent_timezone (line, cback, udata)
	char *line;
	int (*cback)();
	void *udata;
{
	char buf[BUFSIZ+1];
	char *t;
	nis_object eobj;
	entry_col ecol[3];
	char *cname;

	/*
	 * don't clobber our argument
	 */
	if (strlen(line) >= sizeof buf)
		return GENENT_PARSEERR;
	strcpy(buf, line);

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof ecol);

	/*
	 * comment (col 2)
	 */
	t = strchr(buf, '#');
	if (t) {
		*t++ = 0;
		ecol[2].ec_value.ec_value_val = t;
		ecol[2].ec_value.ec_value_len = strlen(t)+1;
	} else {
		ecol[2].ec_value.ec_value_val = 0;
		ecol[2].ec_value.ec_value_len = 0;
	}

	/*
	 * tzone (col 1)
	 */
	if ((t = strtok(buf, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[1].ec_value.ec_value_val = t;
	ecol[1].ec_value.ec_value_len = strlen(t)+1;

 	/*
	 * name (col 0)
	 */
	if ((t = strtok(NULL, " \t")) == 0)
		return GENENT_PARSEERR;
	ecol[0].ec_value.ec_value_val = t;
	ecol[0].ec_value.ec_value_len = strlen(t)+1;

	/*
	 * build entry
	 */
	eobj = nis_default_obj;
	eobj.zo_data.zo_type = ENTRY_OBJ;
	eobj.EN_data.en_type = ta_type;
	eobj.EN_data.en_cols.en_cols_val = ecol;
	eobj.EN_data.en_cols.en_cols_len = 3;

	if (!cback)
		cback = addentry;

	if ((*cback)(ta_name, &eobj, udata, 0))
		return GENENT_CBERR;

	return GENENT_OK;
}

void
dump_timezone ()
{
	nis_result *res;
	int i, j;
	char buf[BUFSIZ+1], *c0, *c1, *c2;

	res = nis_list(ta_name, allres|master, 0, 0);
	switch (res->status) {
	case NIS_SUCCESS:
		break;
	case NIS_NOTFOUND:
		exit(0);
	default:
		nis_perror(res->status, "can't list table");
		exit(1);
	}

	for (i = 0; i < res->objects.objects_len; i++) {
		if ((c0 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[0].ec_value.ec_value_val) &&
		    (c1 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[1].ec_value.ec_value_val)) {
			strcpy(buf, c1);
			strcat(buf, tabtocol(buf, 2));
			strcat(buf, c0);
			if ((c2 = res->objects.objects_val[i].zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val) &&
			    !blankline(c2)) {
				strcat(buf, tabtocol(buf, 6));
				strcat(buf, "#");
				strcat(buf, c2);
			}
			printf("%s\n", buf);
		}
	}
}


struct ttypelist_t ttypelist[] = {
	{ "key-value", 0, 0, 0, 0, 0, 0, " \t", dbmniskey, nisdbmkey, filedbmkey, genent_keyvalue, dump_keyvalue, filedbmline_comment, fetchfile, fetchdbm_addkey, printfkeystr_0 },
	{ "aliases", "mail.aliases", "mail_aliases.org_dir", "mail_aliases", 0, 0, 0, " \t", dbmniskey, nisdbmkey_aliases, filedbmkey_aliases, genent_aliases, dump_aliases, filedbmline_aliases, fetchfile, fetchdbm_addkey, printfkeystr_0 },
	{ "bootparams", "bootparams", "bootparams.org_dir", "bootparams_tbl", 0, 0, 0, " \t", dbmniskey, nisdbmkey, filedbmkey, genent_keyvalue, dump_keyvalue, filedbmline_comment, fetchfile, fetchdbm_addkey, printfkeystr_0 },
	{ "ethers", "ethers.byaddr", "ethers.org_dir", "ethers_tbl", 0, 0, 0, " \t", dbmniskey, nisdbmkey, filedbmkey, genent_ethers, dump_ethers, filedbmline_comment, fetchfile, fetchdbm, printfkeystr_0 },
	{ "group", "group.byname", "group.org_dir", "group_tbl", 0, 0, 0, ":", dbmniskey, nisdbmkey, filedbmkey, genent_group, dump_group, filedbmline_plus, fetchfile, fetchdbm, printfkeystr_0 },
	{ "hosts", "hosts.byaddr", "hosts.org_dir", "hosts_tbl", 0, 2, 0, " \t", dbmniskey, nisdbmkey, filedbmkey, genent_hosts, dump_hosts, filedbmline_comment, fetchfile, fetchdbm, printfkeystr_cname },
	{ "netgroup", "netgroup", "netgroup.org_dir", "netgroup_tbl", 0, 0, 0, " \t", dbmniskey, nisdbmkey, filedbmkey, genent_netgroup, dump_netgroup, filedbmline_comment, fetchfile, fetchdbm_addkey, printfkeystr_netgroup },
	{ "netid", "netid.byname", "cred.org_dir", "cred_tbl", "auth_type=LOCAL", 0, 0, " \t", dbmniskey_netid, nisdbmkey_netid, filedbmkey, genent_netid, dump_netid, filedbmline_comment, fetchfile, fetchdbm_addkey, printfkeystr_01 },
	{ "netmasks", "netmasks.byaddr", "netmasks.org_dir", "netmasks_tbl", 0, 0, 0, " \t", dbmniskey, nisdbmkey, filedbmkey, genent_netmasks, dump_netmasks, filedbmline_comment, fetchfile, fetchdbm_addkey, printfkeystr_0 },
	{ "networks", "networks.byname", "networks.org_dir", "networks_tbl", 0, 0, 0, " \t", dbmniskey, nisdbmkey, filedbmkey, genent_networks, dump_networks, filedbmline_comment, fetchfile, fetchdbm, printfkeystr_cname },
	{ "passwd", "passwd.byname", "passwd.org_dir", "passwd_tbl", 0, 0, 0, ":", dbmniskey, nisdbmkey, filedbmkey, genent_passwd, dump_passwd, filedbmline_plus, fetchfile, fetchdbm, printfkeystr_0 },
	{ "protocols", "protocols.byname", "protocols.org_dir", "protocols_tbl", 0, 0, 0, " \t", dbmniskey, nisdbmkey, filedbmkey, genent_protocols, dump_protocols, filedbmline_comment, fetchfile, fetchdbm, printfkeystr_cname },
	{"publickey", "publickey.byname", "cred.org_dir", "cred_tbl", "auth_type=DES", 2, 0, " \t", dbmniskey, nisdbmkey, filedbmkey, genent_publickey, dump_publickey, filedbmline_comment, fetchfile, fetchdbm_addkey, printfkeystr_01 },
	{ "rpc", "rpc.bynumber", "rpc.org_dir", "rpc_tbl", 0, 2, 1, " \t", dbmniskey, nisdbmkey, filedbmkey, genent_rpc, dump_rpc, filedbmline_comment, fetchfile, fetchdbm, printfkeystr_cname },
	{ "services", "services.byname", "services.org_dir", "services_tbl", 0, -1, 1, " \t", dbmniskey_services, nisdbmkey_services, filedbmkey, genent_services, dump_services, filedbmline_comment, fetchfile, fetchdbm, printfkeystr_services },
#ifndef FOURDOTX
	{ "shadow", 0, "passwd.org_dir", "passwd_tbl", 0, 0, 0, ":", dbmniskey, nisdbmkey, filedbmkey, genent_shadow, dump_shadow, filedbmline_plus, fetchfile, fetchdbm, printfkeystr_0 },
#endif
	{ "timezone", "timezone.byname", "timezone.org_dir", "timezone_tbl", 0, 0, 1, " \t", dbmniskey, nisdbmkey, filedbmkey, genent_timezone, dump_timezone, filedbmline_comment, fetchfile, fetchdbm, printfkeystr_0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
};


void
dumptable ()
{
	(*(tt->dump))();
}


int lineno = 0;

int
putfile ()
{
	char line[BUFSIZ+1], *p;

	while (tt->filedbmline(line, sizeof line, etcf, &lineno)) {

		switch ((*(tt->genent))(line, 0, 0)) {
		case GENENT_OK:
			break;
		case GENENT_PARSEERR:
			fprintf(stderr, "parse error (line %d)\n", lineno);
			break;
		default:
			return 1;
		}
	}

	return 0;
}


int
isypsym(key)
        datum *key;
{
	if (key->dptr && (key->dsize > 3) && !memcmp(key->dptr, "YP_", 3))
		return 1;

	return 0;
}

int
putdbm ()
{
	datum key, val;
	char *line;

	for (key = dbm_firstkey(dbmf); key.dptr; key = dbm_nextkey(dbmf)) {

		if (isypsym(&key))
			continue;

		if (line = tt->fetchdbm(key)) {
			switch ((*(tt->genent))(line, 0, 0)) {
			case GENENT_OK:
				break;
			case GENENT_PARSEERR:
				fprintf(stderr, "parse error (key %.*s)\n", key.dsize, key.dptr);
				break;
			default:
				return 1;
			}
		} else {
			fprintf(stderr, "bad dbm file");
			exit(1);
		}
	}

	return 0;
}


int
addfile ()
{
	char line[BUFSIZ+1], *p;
	datum key;
	char *niskey, keyname[NIS_MAXNAMELEN];
	nis_result *eres;

	while (tt->filedbmline(line, sizeof line, etcf, &lineno)) {

		key = tt->filedbmkey(line);
		if (key.dptr == 0) {
			fprintf(stderr, "parse error (line %d)\n", lineno);
			continue;
		}

		sprintf(keyname, "[%s],%s",  tt->dbmniskey(key), ta_name);
		eres = nis_list(keyname, fpath|MASTER_ONLY, 0, 0);
		switch (eres->status) {
		case NIS_BADATTRIBUTE:
			fprintf(stderr, "parse error (line %d)\n", lineno);
			break;
		case NIS_SUCCESS:
			switch ((*(tt->genent))(line, 0, eres)) {
			case GENENT_OK:
				break;
			case GENENT_PARSEERR:
				fprintf(stderr, "parse error (line %d)\n", lineno);
				break;
			default:
				nis_freeresult(eres);
				return 1;
			}
			break;
		case NIS_NOTFOUND:
			switch ((*(tt->genent))(line, 0, 0)) {
			case GENENT_OK:
				break;
			case GENENT_PARSEERR:
				fprintf(stderr, "parse error (line %d)\n", lineno);
				break;
			default:
				nis_freeresult(eres);
				return 1;
			}
			break;
		default:
			nis_perror(eres->status, "can't list table");
			exit(1);
		}
		nis_freeresult(eres);
	}

	return 0;
}


int
adddbm ()
{
	datum key, val;
	char *line;
	char *niskey, keyname[NIS_MAXNAMELEN];
	nis_result *eres;

	for (key = dbm_firstkey(dbmf); key.dptr; key = dbm_nextkey(dbmf)) {

		if (isypsym(&key))
			continue;

		if (line = tt->fetchdbm(key)) {
			sprintf(keyname, "[%s],%s", tt->dbmniskey(key), ta_name);
			eres = nis_list(keyname, fpath|MASTER_ONLY, 0, 0);
			switch (eres->status) {
			case NIS_BADATTRIBUTE:
				fprintf(stderr, "bad key (%.*s)\n", key.dsize, key.dptr);
				break;
			case NIS_SUCCESS:
				switch ((*(tt->genent))(line, 0, eres)) {
				case GENENT_OK:
					break;
				case GENENT_PARSEERR:
					fprintf(stderr, "parse error (key %.*s)\n", key.dsize, key.dptr);
					break;
				default:
					nis_freeresult(eres);
					return 1;
				}
				break;
			case NIS_NOTFOUND:
				switch ((*(tt->genent))(line, 0, 0)) {
				case GENENT_OK:
					break;
				case GENENT_PARSEERR:
					fprintf(stderr, "parse error (key %.*s)\n", key.dsize, key.dptr);
					break;
				default:
					nis_freeresult(eres);
					return 1;
				}
				break;
			default:
				nis_perror(eres->status, "can't list table");
				exit(1);
			}
			nis_freeresult(eres);
			
		} else {
			fprintf(stderr, "bad dbm file");
			exit(1);
		}
	}

	return 0;
}


int
deletecback (table, entry, udata)
	nis_name table;
	nis_object *entry;
	void *udata;
{
	datum key, val;
	char *line;
	nis_result matchres;
	nis_result *rres;

	key = tt->nisdbmkey(entry);

	if (line = ((char *(*)())udata)(key)) {
		matchres.objects.objects_len = 1;
		matchres.objects.objects_val = entry;

		switch ((*(tt->genent))(line, matchentry, &matchres)) {
		case GENENT_CBERR:
			return 0;
		case GENENT_OK:
			break;
		case GENENT_PARSEERR:
			fprintf(stderr, "parse error (key %.*s)\n", key.dsize, key.dptr);
			break;
		default:
			return 1;
		}
	}

	return removeentry(table, entry);
}

int
mergefile ()
{
	nis_result *eres;
	char lname[NIS_MAXNAMELEN];

	if (addfile())
		return 1;

	sprintf(lname, "[%s],%s",
		(tt->clrsrch)?tt->clrsrch:"", ta_name);
	eres = nis_list(lname, MASTER_ONLY, deletecback, (void*)(tt->fetchfile));
	if (eres->status != NIS_CBRESULTS &&
	    eres->status != NIS_NOTFOUND) {
		nis_perror(eres->status, "can't list table");
		exit(1);
	}

	nis_freeresult(eres);
	return 0;
}

int
mergedbm ()
{
	nis_result *eres;
	char lname[NIS_MAXNAMELEN];

	if (adddbm())
		return 1;

	sprintf(lname, "[%s],%s",
		(tt->clrsrch)?tt->clrsrch:"", ta_name);
	eres = nis_list(lname, MASTER_ONLY, deletecback, (void*)(tt->fetchdbm));
	if (eres->status != NIS_CBRESULTS &&
	    eres->status != NIS_NOTFOUND) {
		nis_perror(eres->status, "can't list table");
		exit(1);
	}

	nis_freeresult(eres);
	return 0;
}


main(argc, argv)
	int argc;
	char *argv[];
{
	char c, *defstr = 0, *ttype, *tname = 0, *ypdomain = 0, *ypmap = 0, *etcfile = 0;
	int op = OP_ADD;
	nis_result *tres, *rres;
	char rname[NIS_MAXNAMELEN];
	char dbmfile[MAXPATHLEN];

	while ((c = getopt(argc, argv, "D:PAMvarmdt:f:y:Y:")) != -1) {
		switch(c) {
		case 'D':
			defstr = optarg;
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
		case 'v':
			flags |= F_VERBOSE;
			break;
		case 'a':
			if (op)
				usage();
			op = OP_ADD;
			break;
		case 'r':
			if (op)
				usage();
			op = OP_REPLACE;
			break;
		case 'm':
			if (op)
				usage();
			op = OP_MERGE;
			break;
		case 'd':
			if (op)
				usage();
			op = OP_DUMP;
			break;
		case 't':
			tname = optarg;
			break;
		case 'f':
			if (ypmap || ypdomain)
				usage();
			etcfile = optarg;
			break;
		case 'y':
			if (etcfile)
				usage();
			ypdomain = optarg;
			break;
		case 'Y':
			if (etcfile)
				usage();
			ypmap = optarg;
			break;
		default:
			usage();
		}
	}

	if (ypmap && !ypdomain)
		usage();

        if ((op == OP_MERGE) && !ypdomain && !etcfile)
		usage();
	
	if (argc - optind < 1)
		usage();

	ttype = argv[optind++];

	for (tt = ttypelist; tt->ttype; tt++)
		if (strcmp(tt->ttype, ttype) == 0)
			break;
	if (tt->ttype == 0) {
		fprintf(stderr, "type %s not supported; supported types are:\n", ttype);
		for (tt = ttypelist; tt->ttype; tt++)
			fprintf(stderr, "\t%s\n", tt->ttype);
		exit(1);
	}

	if (ypdomain && !ypmap && !(tt->ypmap)) {
		fprintf(stderr, "yp map not known; specify with -Y\n");
		exit(1);
	}

	if (!tname && !(tt->nistbl)) {
		fprintf(stderr, "nis table not known; specify with -t\n");
		exit(1);
	}

	if (argc - optind > 0) {
		nisdomain = argv[optind++];
		if (nisdomain[strlen(nisdomain)-1] != '.') {
			fprintf(stderr,
				"nisdomain must be fully qualified.\n");
			exit(1);
		}
	} else
		nisdomain = nis_local_directory();

	if (argc - optind > 0)
		usage();

	if (!tname)
		tname = tt->nistbl;

	if (tname[strlen(tname)-1] != '.')
		sprintf(ta_name, "%s.%s", tname, nisdomain);

	tres = nis_lookup(ta_name, MASTER_ONLY|FOLLOW_LINKS);
	if (tres->status != NIS_SUCCESS) {
		nis_perror(tres->status, ta_name);
		exit(1);
	}
	ta_obj = tres->objects.objects_val;

	if (ta_obj->zo_data.zo_type != TABLE_OBJ) {
		fprintf(stderr, "%s is not a table!\n", ta_name);
		exit(1);
	}

	/*
	 * Check type of table
	 */
	if (tt->ta_type) {
		if (strcmp(ta_obj->zo_data.objdata_u.ta_data.ta_type,
			   tt->ta_type)) {
			fprintf(stderr, "%s is not of type %s!\n",
				ta_name, tt->ta_type);
			exit(1);
		}
	} else {
		/*
		 * key-value requires two column table
		 */
		if (ta_obj->zo_data.objdata_u.ta_data.ta_cols.ta_cols_len != 2) {
			fprintf(stderr, "%s is not a two column table!\n",
				ta_name);
			exit(1);
		}
	}
	strcpy(ta_type, ta_obj->zo_data.objdata_u.ta_data.ta_type);

	if (op == OP_DUMP) {
		dumptable();
		exit(0);
	}

	if (!nis_defaults_init(defstr))
		exit(1);

	if (nis_default_obj.zo_ttl > ta_obj->zo_ttl)
		nis_default_obj.zo_ttl = ta_obj->zo_ttl;

	if (ypdomain) {
		sprintf(dbmfile, "/var/yp/%s/%s", ypdomain,
			(ypmap)?ypmap:tt->ypmap);
		if ((dbmf = dbm_open(dbmfile, O_RDONLY, 0)) == 0) {
			fprintf(stderr, "can't open dbmfile %s\n", dbmfile);
			exit(1);
		}
	} else if (etcfile) {
		if ((etcf = fopen(etcfile, "r")) == 0) {
			fprintf(stderr, "can't open file %s\n", etcfile);
			exit(1);
		}
	} else {
		etcfile = "stdin";
		etcf = stdin;
	}

	if (flags & F_VERBOSE)
		switch (op) {
		case OP_MERGE:
			printf("merging %s into table %s\n",
			       (ypdomain)?dbmfile:etcfile, ta_name);
			break;
		case OP_REPLACE:
		case OP_ADD:
			printf("adding %s to table %s\n",
			       (ypdomain)?dbmfile:etcfile, ta_name);
			break;
		}

	switch (op) {
	case OP_REPLACE:
		if (flags & F_VERBOSE) {
			if (tt->clrsrch)
				printf("clearing table (%s) %s\n",
				       tt->clrsrch, ta_name);
			else
				printf("clearing table %s\n", ta_name);
		}

		sprintf(rname, "[%s],%s",
			(tt->clrsrch)?tt->clrsrch:"", ta_name);
		rres = nis_remove_entry(rname, 0, REM_MULTIPLE);
		switch (rres->status) {
		case NIS_NOTFOUND:
		case NIS_SUCCESS:
			break;
		default:
			nis_perror(rres->status, "can't clear table");
			exit(1);
		}
		nis_freeresult(rres);

		if (ypdomain)
			putdbm();
		else
			putfile();
		break;

	case OP_ADD:
		if (ypdomain)
			adddbm();
		else
			addfile();
		break;

	case OP_MERGE:
		if (ypdomain)
			mergedbm();
		else
			mergefile();
		break;
	}

	if (flags & F_VERBOSE) {
		printf("%d entries added/updated\n", nent_add);
		if (op == OP_MERGE)
			printf("%d entries removed\n", nent_del);
	}

	exit(0);
}
