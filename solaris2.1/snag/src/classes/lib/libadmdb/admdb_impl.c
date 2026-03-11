/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)admdb_impl.c	1.21	92/09/08 SMI"

#include <stdlib.h>
#include <stdarg.h>
#include <libintl.h>
#include <rpcsvc/nis.h>
#include <rpcsvc/ypclnt.h>
#include <rpcsvc/yp_prot.h>
#include <admdb.h>
#include <admdb_impl.h>
#include <admdb_msgs.h>

#define	DB_ERR_MSG_MAX	2048

#define	CASE_INSENSITIVE(obj, col) \
	((obj)->TA_data.ta_cols.ta_cols_val[col].tc_flags & TA_CASE)

#define	COLUMN_NUMBER(arg) (ttp->match_args.at[arg].colnum[DB_NISPLUS_INDEX])

#define	COLUMN_NAME(obj, col) ((obj)->TA_data.ta_cols.ta_cols_val[col].tc_name)

struct cb_data {
        char *fn;
        Db_error **db_err;
        struct tbl_trans_data *ttp;
	Row **rlp;
	int rl_size;
	Row *mr;
	int rows;
	int status;
	ulong_t flags;
};
        
void 
db_err_set(
	Db_error **db_err,
	ulong_t db_errno,
	ulong_t dirty_flag,
	...)
{
	va_list ap;
	char *fmt;
	
	if ((*db_err = (Db_error *) malloc(sizeof(Db_error))) == NULL)
		return;
	(*db_err)->errno = db_errno;
	(*db_err)->dirty = dirty_flag;
	if (((*db_err)->msg = (char *) malloc(DB_ERR_MSG_MAX + 1)) == NULL)
		return;
	fmt = ADMDB_MSGS(db_errno);
	va_start(ap, dirty_flag);
	(void) vsprintf((*db_err)->msg, fmt, ap);
	va_end(ap);
}

static void
add_srch_attr(
	char *buf,
	char *colname,
	char *colval)
{
	int len;
	
	if ((len = strlen(buf)) == 0)
		strcpy(buf, "[");
	else
		buf[(len - 1)] = ',';
	strcat(buf, colname);
	strcat(buf, "=");
	strcat(buf, colval);
	strcat(buf, "]");
}
     
static void 
build_nis_name(
	char *search,
	char *table,
	char *domain,
	char *buff)
{
	buff[0] = '\0';
	if ((search != NULL) && (strlen(search) != 0)) {
		strcat(buff, search);
		strcat(buff, ",");
	}
	strcat(buff, table);
	if ((domain != NULL) && (strlen(domain) != 0)) {
		strcat(buff, ".");
		if (strcmp(domain, "."))
			strcat(buff, domain);
	}
}

static int
do_nis_lookup(
	char *name,
	nis_result **resp,
	Db_error **db_err)
{
	*resp = nis_lookup(name, EXPAND_NAME|FOLLOW_LINKS);
	if ((NIS_RES_STATUS(*resp) != NIS_SUCCESS) && 
	    (NIS_RES_STATUS(*resp) != NIS_S_SUCCESS)) {
		db_err_set(db_err, DB_ERR_NISPLUS, ADM_FAILCLEAN, "nis_lookup", 
		    name, nis_sperrno(NIS_RES_STATUS(*resp)));
		return (-1);
	} else
		return (0);
}

/*
 * Comparison function for qsort(), normal NIS+ table formats, where first
 * column is primary key.
 */
int
compare_nisplus_col0(
	nis_object *aobj,
	nis_object *bobj)
{
	return (strcmp(ENTRY_VAL(aobj, 0), ENTRY_VAL(bobj, 0)));
}

/*
 * Comparison function for qsort(), normal NIS+ table formats, where first
 * column is primary key, and case-insensitive.
 */
int
compare_nisplus_col0_ci(
	nis_object *aobj,
	nis_object *bobj)
{
	return (strcasecmp(ENTRY_VAL(aobj, 0), ENTRY_VAL(bobj, 0)));
}

/*
 * Comparison function for qsort(), where second column is primary key, 
 * and case-insensitive.
 */
int
compare_nisplus_col1_ci(
	nis_object *aobj,
	nis_object *bobj)
{
	return (strcasecmp(ENTRY_VAL(aobj, 1), ENTRY_VAL(bobj, 1)));
}


/*
 * Comparison function for qsort().  This function ensures that the primary 
 * entry (the entry whose name == cname) is always before alias entries, which 
 * allows optimization in the coalesce loop in list_table_impl.
 */

int
compare_nisplus_aliased(
	nis_object *aobj,
	nis_object *bobj)
{
	int s;

	s = strcasecmp(ENTRY_VAL(aobj, 0), ENTRY_VAL(bobj, 0));
	if (s == 0) {
		if (!strcasecmp(ENTRY_VAL(aobj, 0), ENTRY_VAL(aobj, 1)))
			return (-1);
		else if (!strcasecmp(ENTRY_VAL(bobj, 0), ENTRY_VAL(bobj, 1)))
			return (1);
	}
	return (s);
}

/*
 * Function to do the special formatting of a netgroup member list for
 * the NIS+ table.
 */
static char *
construct_netgroup_member(nis_object *eobj)
{
	static char buff[NIS_MAXATTRVAL];

	if ((ENTRY_VAL(eobj, 1) != NULL) && (ENTRY_LEN(eobj, 1) != 0))
		return (ENTRY_VAL(eobj, 1));
	else {
		strcpy(buff, "(");
		if (ENTRY_VAL(eobj, 2) != NULL)
			strcat(buff, ENTRY_VAL(eobj, 2));
		strcat(buff, ",");
		if (ENTRY_VAL(eobj, 3) != NULL)
			strcat(buff, ENTRY_VAL(eobj, 3));
		strcat(buff, ",");
		if (ENTRY_VAL(eobj, 4) != NULL)
			strcat(buff, ENTRY_VAL(eobj, 4));
		strcat(buff, ")");
		return (buff);
	}
}

/*
 * Function to handle the per-entry callbacks from yp_all().
 */
static int 
yp_cb(
	int instatus,
	char *inkey,
	int inkeylen,
	char *inval,
	int invallen,
	struct cb_data *cbdp)
{
        Row *rp;
        int i;
        char *sp;
	int found = 0;

	if (instatus != YP_TRUE) {
		if ((cbdp->status = ypprot_err(instatus)) != YPERR_NOMORE) {
		        if (cbdp->status == YPERR_MAP)
		                db_err_set(cbdp->db_err, DB_ERR_NO_TABLE, 
				    ADM_FAILCLEAN, cbdp->fn, cbdp->ttp->tn.nis);
			else
			        db_err_set(cbdp->db_err, DB_ERR_IN_LIB, 
				    ADM_FAILCLEAN, cbdp->fn, "yp_all", 
				    yperr_string(cbdp->status));
			for (i = 0; i < cbdp->rows; ++i)
			        free_row(cbdp->rlp[i]);
			free(cbdp->rlp);
			cbdp->status = -1;
			return (1);
		} else {
			cbdp->status = 0;
			return (1);
		}
	}
	
	if (cbdp->ttp->fmts[DB_NIS_INDEX].special)
		sp = (char *)calloc((inkeylen + invallen + 2), sizeof(char));
	else
		sp = (char *)calloc((invallen + 1), sizeof(char));
	if (sp == NULL) {
		db_err_set(cbdp->db_err, DB_ERR_NO_MEMORY,
		    ADM_FAILCLEAN, "yp_cb");
		for (i = 0; i < cbdp->rows; ++i)
			free_row(cbdp->rlp[i]);
		free(cbdp->rlp);
		return (1);
	}
	if (cbdp->ttp->fmts[DB_NIS_INDEX].special) {
		strncpy(sp, inkey, inkeylen);
		strcat(sp, cbdp->ttp->tn.column_sep);
		strncat(sp, inval, invallen);
	} else {
		strncpy(sp, inval, invallen);
	}
	if ((cbdp->status = _parse_db_buffer(sp, &rp, 
	    cbdp->ttp->tn.column_sep, cbdp->ttp->tn.comment_sep, 
	    &cbdp->ttp->fmts[DB_NIS_INDEX], cbdp->ttp->type)) > 0) {
	    	if ((cbdp->flags & DB_LIST_SINGLE)) {
	    		if (_match_entry(cbdp->mr, rp, 
			    &cbdp->ttp->fmts[DB_NIS_INDEX]) == EXACT_MATCH) {
	    			found = 1;
	    		} else {
	    			free_row(rp);
	    		}
	    	} else
			found = 1;
		if (found && 
		    ((cbdp->rlp == NULL) || (cbdp->rows == cbdp->rl_size))) {
			cbdp->rl_size = cbdp->rl_size * 2;
			if ((cbdp->rlp = (Row **) realloc(cbdp->rlp,
			    (cbdp->rl_size * sizeof(Row *)))) == NULL) {
				db_err_set(cbdp->db_err, DB_ERR_NO_MEMORY, 
				    ADM_FAILCLEAN, "yp_cb");
				free(cbdp->rlp);
				free(sp);
				return (1);
			}
		}
		if (found)
			cbdp->rlp[cbdp->rows++] = rp;
		cbdp->status = 0;			        
	} else if (cbdp->status < 0) {
		db_err_set(cbdp->db_err, DB_ERR_NO_MEMORY, ADM_FAILCLEAN, 
		    "yp_cb");
		for (i = 0; i < cbdp->rows; ++i)
		        free_row(cbdp->rlp[i]);
		free(cbdp->rlp);
		free(sp);
		return (1);
	}
	free(sp);
	if ((cbdp->flags & DB_LIST_SINGLE) && found)
		return (1);
	else
		return (0);
}


/*
 * Function to list a table whose data appears as multiple NIS+ entries because 
 * of aliasing.
 */

int
list_table_impl(
	ulong_t ns_mask,
	char *host,
	char *domain,
	ulong_t flags,
	Db_error **db_err,
	Table *tbl,
	char **iargs,
	char ***oargs,
	struct tbl_trans_data *ttp,
	int action,
	uid_t *uidp)
{
	int status;
	Row *rp, *srp = NULL;
	Column *cp;
	u_int i, j, k;
	nis_object *eobj, *tobj, *nobj;
	nis_result *tres, *eres;
	char zname[NIS_MAXNAMELEN], zbuf[NIS_MAXNAMELEN];
	struct tbl_fmt *tfp;
	struct cb_data cbd;
	struct ypall_callback ypa_cb;
	char *sp = NULL;
	Table *stbl = NULL;
	extern struct tbl_trans_data shadow_trans;
        int (*null_fun)() = NULL;
	int cn, alias_search = 0;
	char *xargs[9];
	
	if (!(flags & DB_LIST_SINGLE))
		free_tdh(tbl);
	
	if ((ns_mask & DB_NS_UFS)) {
		if ((ttp->tn.ufs == NULL) && (ns_mask == DB_NS_UFS)) {
			db_err_set(db_err, DB_ERR_BAD_NAMESERVICE,
			    ADM_FAILCLEAN, "list_table_impl", "UFS");
			return (-1);
		}

	        /*
	         * Retrieve the data, then go through each row & change each 
		 * column from numbered to named.
	         */
		if ((tbl->type == DB_PASSWD_TBL) && (flags & DB_LIST_SHADOW))
			flags |= DB_SORT_LIST;
	        if (list_ufs_db(flags, db_err, tbl, iargs, oargs, ttp) != 0) {
			if (ns_mask == DB_NS_UFS)
		                return (-1);
			else {
				db_err_free(db_err);
				goto nis;
			}
		}
		if ((tbl->type == DB_PASSWD_TBL) && (flags & DB_LIST_SHADOW)) {
			stbl = table_of_type(DB_SHADOW_TBL);
			if ((flags & DB_LIST_SINGLE)) {
				if (list_table(DB_NS_UFS, host, domain, flags, db_err, 
				    stbl, *oargs[0], &xargs[0], &xargs[1], &xargs[2], 
				    &xargs[3], &xargs[4], &xargs[5], &xargs[6], 
				    &xargs[7], &xargs[8]) < 0) {
					free_table(stbl);
					if (ns_mask == DB_NS_UFS)
						return (-1);
					else {
						db_err_free(db_err);
						goto nis;
					}
				}
			} else {
				if (list_table(DB_NS_UFS, host, domain, flags,
				    db_err, stbl) < 0) {
					free_table(stbl);
					return (-1);
				}
			}
			if ((flags & DB_LIST_SINGLE)) {
				if (oargs[1] != NULL)
					*oargs[1] = xargs[1];
				for (i = 2; i < 9; ++i)
					if (oargs[(i + 5)] != NULL)
						*oargs[(i + 5)] = xargs[i];
			} else
				srp = stbl->tdh->start;
		}
		if ((flags & DB_LIST_SINGLE))
			return (0);
		else if (tbl->tdh == NULL)
			return (0);
		for (rp = tbl->tdh->start; rp != NULL; rp = rp->next) {
			for (cp = rp->start; cp != NULL; cp = cp->next) {
			        if ((tbl->type == DB_SERVICES_TBL) &&
			            (cp->up->num == 1)) {
					if ((sp = strchr(cp->val, '/')) != NULL)
						*sp++ = '\0';
				}
				cp->name = ttp->fmts[DB_UFS_INDEX].data_cols[cp->up->num].param;
				free(cp->up);
				cp->up = NULL;
			}
			if (sp != NULL) {
				if (set_out_val(rp, DB_PROTOCOL_NAME_PAR, sp) 
				    != 0) {
					db_err_set(db_err, DB_ERR_NO_MEMORY, 
					    ADM_FAILCLEAN, "list_table_impl");
					free_tdh(tbl);
					return (-1);
				}
				sp = NULL;
			}
			if ((tbl->type == DB_PASSWD_TBL) && 
			    (flags & DB_LIST_SHADOW)) {
				while ((srp != NULL) && ((status = 
				    strcmp(rp->start->val, srp->start->val)) 
				    > 0))
					srp = srp->next;
				if ((srp != NULL) && (status == 0)) {
					free_column(srp, srp->start);
					rp->end->next = srp->start;
					srp->start->prev = rp->end;
					rp->end = srp->end;
					srp = srp->next;
				}
			}
		}
		if (stbl != NULL) {
			stbl->tdh->start = stbl->tdh->end = NULL;
			free_table(stbl);
		}
		
	}
nis:
	if ((ns_mask & DB_NS_NIS)) {
		if ((ttp->tn.nis == NULL) && (ns_mask == DB_NS_NIS)) {
			db_err_set(db_err, DB_ERR_BAD_NAMESERVICE,
			    ADM_FAILCLEAN, "list_table_impl", "NIS");
			return (-1);
		}

	        /*
	         * Get the domain if not supplied.
	         */
		if (((domain == NULL) || !strlen(domain)) && 
		    ((status = yp_get_default_domain(&domain)) != 0)) {
			db_err_set(db_err, DB_ERR_IN_LIB, ADM_FAILCLEAN, 
			    "list_table_impl", "yp_get_default_domain", 
			    yperr_string(status));
			return (-1);
		}
		/*
		 * Set up & call yp_all to do the data retrieval
		 */
		cbd.fn = "list_table_impl";
		cbd.db_err = db_err;
		cbd.ttp = ttp;
		cbd.rlp = NULL;
		cbd.rl_size = 500;
		cbd.rows = cbd.status = 0;
		cbd.flags = flags;
		ypa_cb.foreach = &yp_cb;
		ypa_cb.data = (char *)&cbd;
		if ((flags & DB_LIST_SINGLE)) {
			if ((cbd.mr = new_row()) == NULL) {
				db_err_set(db_err, DB_ERR_NO_MEMORY,
				    ADM_FAILCLEAN, "list_table_impl");
				return (-1);
			}
			for (i = 0; i < ttp->match_args.cnt; ++i) {
				if ((iargs[i] == NULL) || !strlen(iargs[i]))
					continue;
				if ((tbl->type == DB_SERVICES_TBL) &&
				    (i == 1)) {
					if ((sp = (char *)malloc((strlen(iargs[1]) + strlen(iargs[2]) + 2))) == NULL) {
						db_err_set(db_err, 
						    DB_ERR_NO_MEMORY, 
						    ADM_FAILCLEAN,
						    "list_table_impl");
						free_row(cbd.mr);
						return(-1);
					}
					sprintf(sp, "%s/%s", iargs[1], 
					    iargs[2]);
					iargs[1] = sp;
					iargs[2] = NULL;
				}
				cn = ttp->match_args.at[i].colnum[DB_NIS_INDEX];
				if (new_numbered_column(cbd.mr, cn, NULL,
				    iargs[i], 
				    ttp->fmts[DB_NIS_INDEX].data_cols[cn].case_flag) 
				    == NULL) {
					db_err_set(db_err, DB_ERR_NO_MEMORY, 
					    ADM_FAILCLEAN, "list_table_impl");
					free_row(cbd.mr);
					return (-1);
				}
			}
		} else
			cbd.mr = NULL;
		if ((status = yp_all(domain, ttp->tn.nis, &ypa_cb)) != 0) {
			db_err_set(db_err, DB_ERR_IN_LIB, ADM_FAILCLEAN, 
			    "list_table_impl", "yp_all", yperr_string(status));
			return (-1);
		} else if (cbd.status != 0) {
			if (ns_mask == DB_NS_NIS)
			        return (cbd.status);
			else {
				db_err_free(db_err);
				goto nisplus;
			}
		}
		/*
		 * Sort the data if requested, then stuff rows into table 
		 * structure, changing columns from numbered to named 
		 * along the way.
		 */
		if ((flags & DB_LIST_SINGLE) && (cbd.rlp == NULL)) {
			if (ns_mask != DB_NS_NIS)
				goto nisplus;
			for (i = 0; i < ttp->match_args.cnt; ++i)
				if ((iargs[i] != NULL) && strlen(iargs[i]))
					break;
			db_err_set(db_err, DB_ERR_NO_ENTRY, ADM_FAILCLEAN, 
			    "list_table_impl", iargs[i], ttp->tn.nis);
			free_row(cbd.mr);
			return (-1);
		}

		if ((flags & DB_SORT_LIST))
		        qsort(cbd.rlp, cbd.rows, sizeof(Row *), 
		            ttp->fmts[DB_NIS_INDEX].sort_function);

		for (i = 0; i < cbd.rows; ++i) {
			if (!(flags & DB_LIST_SINGLE) && 
			    (append_row(tbl, cbd.rlp[i]) != 0)) {
				db_err_set(db_err, DB_ERR_NO_MEMORY, 
				    ADM_FAILCLEAN, "list_table_impl");
				for (j = 0; j < cbd.rows; ++j)
				        free_row(cbd.rlp[j]);
				free(cbd.rlp);
				free_tdh(tbl);
				return (-1);
			}
			for (cp = cbd.rlp[i]->start; cp != NULL; cp = cp->next) {
			        if ((tbl->type == DB_SERVICES_TBL) &&
			            (cp->up->num == 1)) {
					if ((sp = strchr(cp->val, '/')) != NULL)
						*sp++ = '\0';
				}
				cp->name = ttp->fmts[DB_NIS_INDEX].data_cols[cp->up->num].param;
				free(cp->up);
				cp->up = NULL;
			}
			if (sp != NULL) {
				if (set_out_val(cbd.rlp[i], 
				    DB_PROTOCOL_NAME_PAR, sp) != 0) {
					    db_err_set(db_err, DB_ERR_NO_MEMORY,
						ADM_FAILCLEAN, "list_table_impl");
					for (j = 0; j < cbd.rows; ++j)
						free_row(cbd.rlp[j]);
					free(cbd.rlp);
					free_tdh(tbl);
					return (-1);
				}
				sp = NULL;
			}
		}
		if ((flags & DB_LIST_SINGLE)) {
			for (cp = cbd.rlp[0]->start; cp != NULL; cp = cp->next)
				for (i = 0; i < ttp->io_args.cnt; ++i)
					if ((oargs[i] != NULL) && 
					    (cp->name != NULL) &&
					    !strcmp(cp->name, 
					    ttp->io_args.at[i].name)) 
						*oargs[i] = strdup(cp->val);
			free(cbd.rlp);
			return (0);
		} else {
			free(cbd.rlp);
		}
	}
nisplus:
	if ((ns_mask & DB_NS_NISPLUS)) {
		if (ttp->tn.nisplus == NULL) {
			if (ns_mask != DB_NS_NISPLUS)
				goto end;
			db_err_set(db_err, DB_ERR_BAD_NAMESERVICE,
			    ADM_FAILCLEAN, "list_table_impl", "NIS+");
			return (-1);
		}

		/*
		 * If we are being run as a method, we need to set-uid to the
		 * client in order to allow the NIS+ security to do its stuff.
		 */
		if (uidp != NULL)
			setuid(*uidp);

	        tfp = &ttp->fmts[DB_NISPLUS_INDEX];
	        
		build_nis_name(NULL, tbl->tn.nisplus, domain, zname);
		/*
		 * Get the table object using expand name magic.
		 */
		if (do_nis_lookup(zname, &tres, db_err) != 0)
		        return (-1);

		tobj = NIS_RES_OBJECT(tres);

		zbuf[0] = '\0';
		if ((flags & DB_LIST_SINGLE))
			for (i = 0; i < ttp->match_args.cnt; ++i) 
				if ((iargs[i] != NULL) &&
				    strlen(iargs[i])) {
					sp = iargs[i];
					cn = COLUMN_NUMBER(i);
					if (cn == tfp->alias_col)
						alias_search = 1;
					add_srch_attr(zbuf, 
					    COLUMN_NAME(tobj, cn), iargs[i]);
				}
		/*
		 * Construct the name for the table that we found.
		 */
		do_nis_list:
		build_nis_name(zbuf, tobj->zo_name, tobj->zo_domain, zname);
#ifdef PERF_DEBUG
timestamp("Started nis_list", "", TS_NOELAPSED);
#endif
		eres = nis_list(zname, FOLLOW_LINKS|EXPAND_NAME, null_fun, 
			     (void *) NULL);
		if ((NIS_RES_STATUS(eres) != NIS_NOTFOUND) &&
		(NIS_RES_STATUS(eres) != NIS_SUCCESS) &&
		(NIS_RES_STATUS(eres) != NIS_S_SUCCESS)) {
			db_err_set(db_err, DB_ERR_NISPLUS, ADM_FAILCLEAN, 
			    "nis_list", zname, 
			    nis_sperrno(NIS_RES_STATUS(eres)));
			return (-1);
		} else if ((NIS_RES_STATUS(eres) == NIS_NOTFOUND) &&
		    (flags & DB_LIST_SINGLE)) {
			db_err_set(db_err, DB_ERR_NO_ENTRY, ADM_FAILCLEAN,
			    "list_table_impl", sp, tobj->zo_name);
			return (-1);
		}
#ifdef PERF_DEBUG
timestamp("Completed nis_list", "", TS_NOELAPSED);
#endif
		/*
		 * If we're doing a single list & the first search was on an alias,
		 * now search on the real thing.
		 */
		if ((flags & DB_LIST_SINGLE) && alias_search) {
			zbuf[0] = '\0';
			for (i = 0; i < ttp->match_args.cnt; ++i) {
				if ((iargs[i] != NULL) &&
				    strlen(iargs[i])) {
					cn = COLUMN_NUMBER(i);
					if (cn == tfp->alias_col)
						add_srch_attr(zbuf, COLUMN_NAME(tobj, 0), 
						    ENTRY_VAL(NIS_RES_OBJECT(eres), 0));
					else
						add_srch_attr(zbuf, 
						    COLUMN_NAME(tobj, cn), iargs[i]);
				}
			}
			nis_freeresult(eres);
			alias_search = 0;
			goto do_nis_list;
		}
			
		eobj = NIS_RES_OBJECT(eres);
		if (tfp->special || (flags & DB_SORT_LIST)) {
			qsort(eobj, NIS_RES_NUMOBJ(eres), sizeof(nis_object), 
			    ttp->fmts[DB_NISPLUS_INDEX].sort_function);
#ifdef PERF_DEBUG
timestamp("Completed quicksort", "", TS_NOELAPSED);
#endif
		}
		i = 0;
		while (i < NIS_RES_NUMOBJ(eres)) {
			if ((rp = new_row()) == NULL) {
				db_err_set(db_err, DB_ERR_NO_MEMORY, 
				    ADM_FAILCLEAN, "list_table_impl");
				nis_freeresult(eres);
				nis_freeresult(tres);
				free_tdh(tbl);
				return (-1);
			}
			if (tbl->type == DB_NETGROUP_TBL) {
				if (set_out_val(rp, tfp->data_cols[0].param,
				    ENTRY_VAL(eobj, 0)) != 0) {
					db_err_set(db_err, DB_ERR_NO_MEMORY, 
					    ADM_FAILCLEAN, "list_table_impl");
					nis_freeresult(eres);
					nis_freeresult(tres);
					free_tdh(tbl);
					return (-1);
				}
				if (set_out_val(rp, tfp->data_cols[1].param,
				    construct_netgroup_member(eobj)) != 0) {
					db_err_set(db_err, DB_ERR_NO_MEMORY, 
					    ADM_FAILCLEAN, "list_table_impl");
					nis_freeresult(eres);
					nis_freeresult(tres);
					free_tdh(tbl);
					return (-1);
				}
				if (set_out_val(rp, 
				    tfp->data_cols[tfp->comment_col].param, 
				    ENTRY_VAL(eobj, tfp->comment_col)) != 0) {
					db_err_set(db_err, DB_ERR_NO_MEMORY, 
					    ADM_FAILCLEAN, "list_table_impl");
					nis_freeresult(eres);
					nis_freeresult(tres);
					free_tdh(tbl);
					return (-1);
				}
			} else for (k = 0; k < tfp->cnt; ++k) {
				if (k == tfp->alias_col)
					continue;
				if ((tbl->type == DB_PASSWD_TBL) && (k == 7)) {
					/* Handle shadow column specially */
					if ((flags & DB_LIST_SHADOW)) {
						if (ENTRY_VAL(eobj, k) == NULL)
							continue;
						if (_parse_db_buffer(
						    ENTRY_VAL(eobj, k),
						    &srp, ":", NULL, 
						    &shadow_trans.fmts[DB_NISPLUS_INDEX],
						    shadow_trans.type)
						    < 0) {
						    	db_err_set(db_err, 
						    	    DB_ERR_NO_MEMORY,
						    	    ADM_FAILCLEAN, 
						    	    "list_table_impl");
							nis_freeresult(eres);
							nis_freeresult(tres);
							free_tdh(tbl);
							return (-1);
						}
						for (cp = srp->start; 
						    cp != NULL;
						    cp = cp->next) {
							cp->name = shadow_trans.fmts[DB_NISPLUS_INDEX].data_cols[cp->up->num].param;
							free(cp->up);
							cp->up = NULL;
						}
						rp->end->next = srp->start;
						srp->start->prev = rp->end;
						rp->end = srp->end;
						free(srp);
						srp = NULL;
					} else
						continue;
				}
				if (set_out_val(rp, tfp->data_cols[k].param,
				    ENTRY_VAL(eobj, k)) != 0) {
					db_err_set(db_err, DB_ERR_NO_MEMORY, 
					    ADM_FAILCLEAN, "list_table_impl");
					nis_freeresult(eres);
					nis_freeresult(tres);
					free_tdh(tbl);
					return (-1);
				}
			}

			for ((nobj = eobj + 1), (j = i + 1);
			    (tfp->special && (j < NIS_RES_NUMOBJ(eres)));
			    ++j, ++nobj) {
				for (k = 0; k < tfp->cnt; ++k)
				        if (tfp->data_cols[k].key) {
						if (CASE_INSENSITIVE(tobj, k) &&
						    strcasecmp(
						      ENTRY_VAL(eobj, k), 
					              ENTRY_VAL(nobj, k)))
							break;
						else if (strcmp(
						    ENTRY_VAL(eobj, k), 
					            ENTRY_VAL(nobj, k)))
							break;
					}
				if (k != tfp->cnt)
				        break;
				if (tbl->type == DB_NETGROUP_TBL) {
					if (set_out_val(rp, 
					    tfp->data_cols[1].param,
					    construct_netgroup_member(nobj)) 
					    != 0) {
						db_err_set(db_err, 
						    DB_ERR_NO_MEMORY, 
						    ADM_FAILCLEAN, 
						    "list_table_impl");
						nis_freeresult(eres);
						nis_freeresult(tres);
						free_tdh(tbl);
						return (-1);
					}
				} else for (k = 0; k < tfp->cnt; ++k) {
					if (k == tfp->comment_col)
						continue;
					else if (tfp->data_cols[k].key)
						continue;
					else if (set_out_val(rp, 
					    tfp->data_cols[k].param,
					    ENTRY_VAL(nobj, k)) != 0) {
						db_err_set(db_err, 
						    DB_ERR_NO_MEMORY,
						    ADM_FAILCLEAN, 
						    "list_table_impl");
						nis_freeresult(eres);
						nis_freeresult(tres);
						free_tdh(tbl);
						return (-1);
					}
				}
			}
			if ((flags & DB_LIST_SINGLE)) {
				for (i = 0; i < ttp->io_args.cnt; ++i) {
					if (oargs[i] != NULL) {
						for (cp = rp->start; cp != NULL;
						    cp = cp->next) {
							if (!strcmp(cp->name, 
							    ttp->io_args.at[i].name)) {
								*oargs[i] = strdup(cp->val);
								break;
							}
						}
					}
				}
				free_row(rp);
				break;
			}
			if (append_row(tbl, rp) != 0) {
				db_err_set(db_err, DB_ERR_NO_MEMORY, 
				    ADM_FAILCLEAN, "list_table_impl");
				nis_freeresult(eres);
				nis_freeresult(tres);
				free_tdh(tbl);
				return (-1);
			}
			i = j;
			eobj = nobj;
		}
		
		nis_freeresult(eres);
		nis_freeresult(tres);
#ifdef PERF_DEBUG
timestamp("Completed coalesce & arg return", "", TS_NOELAPSED);
#endif
	}
end:
	if ((flags & DB_LIST_SINGLE)) {
		return (0);
	} else if (tbl->tdh == NULL)
		return (0);
	else
		return (tbl->tdh->rows);
}

/*
 * Macro to set the value of an NIS+ table column.
 */
#define	set_col_val(e, cn, val) {						\
	e->EN_data.en_cols.en_cols_val[cn].ec_value.ec_value_val = val;		\
	e->EN_data.en_cols.en_cols_val[cn].ec_value.ec_value_len =		\
	    strlen(val) + 1;							\
}

static void
set_netgroup_val(
	nis_object *eobj,
	char *sp)
{
	char *cp;

	if (*sp != '(') {	/* recursive entry */
		set_col_val(eobj, 1, sp);
	} else {	/* regular host, user, domain triple */
		cp = strrchr(sp, ')');
		*cp = '\0';
		cp = strrchr(sp, ',');
		set_col_val(eobj, 4, (cp + 1));
		*cp = '\0';
		cp = strrchr(sp, ',');
		set_col_val(eobj, 3, (cp + 1));
		*cp = '\0';
		cp = sp + 1;
		set_col_val(eobj, 2, cp);
	}
}

/* 
 * Hack to avoid compiler warnings due to missing declaration in string.h
 * Remove when bug 1098475 is fixed.
 */
extern int strcasecmp(const char *, const char *);

/*
 * Function to do comparison of an entry to match criteria.
 */
static int 
same_keys(
	struct tbl_trans_data *ttp,
	char **iargs,
	char ***rargs)
{
	int i, j;
	int cn;
	int (*cmp)(const char *, const char *);
	int index = DB_UFS_INDEX;

	for (i = 0; i < ttp->match_args.cnt; ++i) {
		if (iargs[i] == NULL)
			continue;
		if ((ttp->type == DB_SERVICES_TBL) && (i == 2))
			index = DB_NISPLUS_INDEX;
		cn = ttp->match_args.at[i].colnum[index];
		for (j = 0; j < ttp->io_args.cnt; ++j) {
			if ((rargs[j] != NULL) && (*rargs[j] != NULL) &&
			    !strcmp(ttp->fmts[index].data_cols[cn].param, 
			    ttp->io_args.at[j].name)) {
			    	if (ttp->fmts[index].data_cols[cn].case_flag)
			    		cmp = strcasecmp;
			    	else
			    		cmp = strcmp;
			    	if ((*cmp)(iargs[i], *rargs[j]))
			    		return (0);
			}
		}
	}
	return (1);
}

/*
 * Function to compare a NIS+ entry object to match criteria.
 */
static int
same_nisplus_keys(
	struct tbl_trans_data *ttp,
	char **iargs,
	nis_result *tres,
	nis_result *eres)
{
	int i;
	int (*cmp)(const char *, const char *);
	
	for (i = 0; i < ttp->match_args.cnt; ++i) {
		if (iargs[i] == NULL)
			continue;
		if (CASE_INSENSITIVE(NIS_RES_OBJECT(tres), COLUMN_NUMBER(i)))
			cmp = strcasecmp;
		else
			cmp = strcmp;
			
		if ((*cmp)(ENTRY_VAL(NIS_RES_OBJECT(eres), COLUMN_NUMBER(i)), iargs[i]))
			return (0);
	}
	return (1);
}

int
set_table_impl(
	ulong_t ns_mask,
	char *host,
	char *domain,
	ulong_t flags,
	Db_error **db_err,
	Table *tbl,
	char **iargs,
	char ***oargs,
	struct tbl_trans_data *ttp,
	int action,
	uid_t *uidp)
{
	int status;
	Table *stbl;
	int dirty_bit;
	struct tbl_fmt *tfp;
	char zname[NIS_MAXNAMELEN], zbuf[NIS_MAXNAMELEN], dbuf[NIS_MAXNAMELEN];
	nis_result *tres, *eres;
	nis_object *eobj, *tobj;
	int i, j, cn;
	char *sp, *ap, *as;
	int alias_search, alias_cnt;
	int (*null_fun)() = NULL;
	char **margs = NULL;
	char ***rargs = NULL;
	char *targs[MAX_ARGS];
	
	if (ns_mask == DB_NS_NIS) {
		db_err_set(db_err, DB_ERR_WRITING_NIS, ADM_FAILCLEAN, "set_table_impl");
		return (-1);
	}
	if ((ns_mask & DB_NS_UFS)) {
		if (ttp->tn.ufs == NULL) {
			db_err_set(db_err, DB_ERR_BAD_NAMESERVICE,
			    ADM_FAILCLEAN, "set_table_impl", "UFS");
			return (-1);
		}
		tfp = &ttp->fmts[DB_UFS_INDEX];
		/*
		 * First we have to verify that new data isn't a duplicate of a
		 * different entry in the table.  Walk table's list of columns,
		 * for each key column that must be unique, call list function to
		 * check for a match against the new data we want to place in that
		 * column.  If we get a match, and it doesn't completely match the
		 * match criteria we were passed, then error.
		 */
		margs = (char **) calloc(ttp->match_args.cnt, sizeof(char *));
		if (margs == NULL) {
			db_err_set(db_err, DB_ERR_NO_MEMORY, ADM_FAILCLEAN, "set_table_impl");
			return (-1);
		}
	
		rargs = (char ***) calloc(ttp->io_args.cnt, sizeof(char **));
		if (rargs == NULL) {
			db_err_set(db_err, DB_ERR_NO_MEMORY, ADM_FAILCLEAN,
			    "set_table_impl");
			free(margs);
			return (-1);
		}
		for (i = 0; i < ttp->io_args.cnt; ++i)
			rargs[i] = &targs[i];
			
		for (i = 0; i < ttp->match_args.cnt; ++i) {
			cn = ttp->match_args.at[i].colnum[DB_UFS_INDEX];
			if (tfp->data_cols[cn].key && tfp->data_cols[cn].unique) {
				for (j = 0; j < ttp->io_args.cnt; ++j) {
					if ((oargs[j] != NULL) && (*oargs[j] != NULL) &&
					    !strcmp(ttp->io_args.at[j].name, 
					    tfp->data_cols[cn].param)) {
						margs[i] = *oargs[j];
						status = list_ufs_db(DB_LIST_SINGLE, 
						    db_err, tbl, margs,
						    rargs, ttp);
						if (status != 0) {
							if (((*db_err)->errno == 
							    DB_ERR_NO_ENTRY) || 
							    ((*db_err)->errno == 
							    DB_ERR_NO_TABLE))
								break;
							else {
								free(margs);
								free(rargs);
								return (-1);
							}
						} else {
							if (same_keys(ttp, iargs, rargs))
								break;
							else {
								db_err_set(db_err, 
								    DB_ERR_ENTRY_EXISTS,
								    ADM_FAILCLEAN,
								    "set_table_impl",
								    margs[i],
								    tbl->tn.ufs);
								free(margs);
								free(rargs);
								return (-1);
							}
						}
					}
				}
			}
			margs[i] = NULL;
		}					    
		free(margs);
		free(rargs);
		/*
		 * Call function which actually does all the work for UFS.
		 */
		if (set_ufs_db(flags, db_err, tbl, iargs, oargs, action, ttp) != 0)
			return (-1);
		/*
		 * Because the passwd table is tied to the shadow table, we
		 * do a call which will end up coming back through here to handle
		 * the shadow table.  Any failures at this point are dirty.
		 */
		if (tbl->type == DB_PASSWD_TBL) {
			stbl = table_of_type(DB_SHADOW_TBL);
			status = set_table_entry(DB_NS_UFS, host, domain, 
			    flags, db_err, stbl, iargs[0], oargs[0], 
			    oargs[1], oargs[7], oargs[8], oargs[9], 
			    oargs[10], oargs[11], oargs[12], oargs[13]);
			free_table(stbl);
			if (status != 0) {
				(*db_err)->dirty = ADM_FAILDIRTY;
				return (-1);
			}
		}
	}
	if ((ns_mask & DB_NS_NISPLUS)) {
		dirty_bit = (ns_mask == DB_NS_NISPLUS) ? ADM_FAILCLEAN:ADM_FAILDIRTY;
		if (ttp->tn.nisplus == NULL) {
			db_err_set(db_err, DB_ERR_BAD_NAMESERVICE,
			    dirty_bit, "set_table_impl", "NIS+");
			return (-1);
		}
		
		/*
		 * If we are being run as a method, we need to set-uid to the
		 * client in order to allow the NIS+ security to do its stuff.
		 */
		if (uidp != NULL)
			setuid(*uidp);

	        tfp = &ttp->fmts[DB_NISPLUS_INDEX];
	        
		build_nis_name(NULL, tbl->tn.nisplus, domain, zname);
		/*
		 * Get the table object using expand name magic.
		 */
		if (do_nis_lookup(zname, &tres, db_err) != 0)
		        return (-1);

		tobj = NIS_RES_OBJECT(tres);

		zbuf[0] = '\0';
		
		/*
		 * Now construct the NIS+ indexed name for the match
		 * arguments we were passed.
		 */
		for (i = 0; i < ttp->match_args.cnt; ++i) {
			if ((iargs[i] != NULL) &&
			    strlen(iargs[i])) {
				sp = iargs[i];
				cn = COLUMN_NUMBER(i);
				add_srch_attr(zbuf, 
				    COLUMN_NAME(tobj, cn), iargs[i]);
			}
		}
		build_nis_name(zbuf, tobj->zo_name, tobj->zo_domain, zname);
		/*
		 * If this is an "aliased" table (multiple entries equal one of
		 * our Rows), we have to do a lookup to find the canonical name
		 * which links these entries together and reconstruct the indexed
		 * name so we can do the right thing below.
		 */
		if (tfp->alias_col >= 0) {
			eres = nis_list(zname, FOLLOW_LINKS, null_fun, (void *) NULL);
			if ((NIS_RES_STATUS(eres) != NIS_SUCCESS) &&
			    (NIS_RES_STATUS(eres) != NIS_S_SUCCESS)) {
				if (((flags & DB_ADD_MODIFY) == DB_MODIFY) &&
				    (NIS_RES_STATUS(eres) == NIS_NOTFOUND)) {
					db_err_set(db_err, DB_ERR_NO_ENTRY,
					    dirty_bit, "set_table_impl",
					    sp, tobj->zo_name);
					nis_freeresult(tres);
					nis_freeresult(eres);
					return (-1);
				}
			} else if ((flags & DB_ADD_MODIFY) == DB_ADD) {
			    	db_err_set(db_err, DB_ERR_ENTRY_EXISTS, dirty_bit,
			    	    "set_table_impl", sp, tobj->zo_name);
				nis_freeresult(tres);
				nis_freeresult(eres);
				return (-1);
			} else {
				zbuf[0] = '\0';
				for (i = 0; i < ttp->match_args.cnt; ++i) {
					if ((iargs[i] != NULL) &&
					    strlen(iargs[i])) {
					    	sp = iargs[i];
						cn = COLUMN_NUMBER(i);
						if (cn == tfp->alias_col)
							add_srch_attr(zbuf, 
							    COLUMN_NAME(tobj, 0), 
							    ENTRY_VAL(
							    NIS_RES_OBJECT(eres), 0));
						else
							add_srch_attr(zbuf, 
							    COLUMN_NAME(tobj, 
							    cn), iargs[i]);
					}
				}
			}
			nis_freeresult(eres);
		}
		
		/*
		 * Now check for duplicates of new data.
		 */
		for (i = 0; i < tfp->cnt; ++i) {
			dbuf[0] = '\0';
			if (tfp->data_cols[i].key && tfp->data_cols[i].unique) {
				for (j = 0; j < ttp->io_args.cnt; ++j) {
					if ((oargs[j] != NULL) && (*oargs[j] != NULL) &&
					    !strcmp(ttp->io_args.at[j].name, 
					    tfp->data_cols[i].param)) {
					    	add_srch_attr(dbuf, COLUMN_NAME(tobj, i),
					    	    *oargs[j]);
						build_nis_name(dbuf, tobj->zo_name,
						    tobj->zo_domain, zname);
						eres = nis_list(zname, FOLLOW_LINKS,
						    null_fun, (void *)NULL);
						if (NIS_RES_STATUS(eres) == NIS_NOTFOUND) {
							nis_freeresult(eres);
							break;
						} else if ((NIS_RES_STATUS(eres) == 
						    NIS_SUCCESS) || 
						    (NIS_RES_STATUS(eres) == NIS_S_SUCCESS)) {
							if (same_nisplus_keys(ttp, iargs, 
							    tres, eres)) {
							    	break;
							} else {
								db_err_set(db_err, 
								    DB_ERR_ENTRY_EXISTS,
								    dirty_bit, 
								    "set_table_impl",
								    *oargs[j], tobj->zo_name);
								nis_freeresult(eres);
								nis_freeresult(tres);
								return (-1);
							}
						} else {
							db_err_set(db_err, DB_ERR_NISPLUS,
							   dirty_bit, "nis_list", zname,
							   nis_sperrno(NIS_RES_STATUS(eres)));
							nis_freeresult(eres);
							nis_freeresult(tres);
							return (-1);
						}
					}
				}
			}
		}
		/*
		 * If doing a modify, we remove the old data
		 * first.
		 */
		if ((flags & DB_MODIFY)) {
			build_nis_name(zbuf, tobj->zo_name, tobj->zo_domain, 
			    zname);
			eres = nis_remove_entry(zname, NULL, REM_MULTIPLE);
			if ((NIS_RES_STATUS(eres) != NIS_SUCCESS) &&
			    (NIS_RES_STATUS(eres) != NIS_S_SUCCESS) &&
			    ((flags & DB_ADD_MODIFY) == DB_MODIFY)) {
				if (NIS_RES_STATUS(eres) == NIS_NOTFOUND)
					db_err_set(db_err, DB_ERR_NO_ENTRY,
					    dirty_bit, "set_table_impl", sp,
					    tobj->zo_name);
				else
					db_err_set(db_err, DB_ERR_NISPLUS,
					    dirty_bit, "nis_remove_entry",
					    zname, nis_sperrno(NIS_RES_STATUS(eres)));
				nis_freeresult(tres);
				nis_freeresult(eres);
				return (-1);
			}
			nis_freeresult(eres);
		}
		
		build_nis_name(NULL, tobj->zo_name, tobj->zo_domain, zname);
		/*
		 * If this table is "aliased" and we have aliases, then
		 * set flags so we can deal with this later.
		 */
		ap = NULL;
		alias_cnt = 0;
		alias_search = 0;
		if (tfp->alias_col >= 0) {
			alias_search = 1;
			for (i = 0; i < ttp->io_args.cnt; ++i) {
				if ((oargs[i] == NULL) || (*oargs[i] == NULL))
					continue;
				else if (!strcmp(ttp->io_args.at[i].name,
				    tfp->data_cols[tfp->alias_col].param)) {
					ap = *oargs[i];
					break;
				}
			}
		}

		/*
		 * Now add each entry to the table.  Only one will be done
		 * unless the table is aliased, in which case we have to 
		 * grab each alias out of the list they were passed in and
		 * add an entry for each, where the only variant part is the
		 * alias column.
		 */
		do {
			if (alias_search) {
				if ((alias_cnt == 0) && 
				    (tbl->type != DB_NETGROUP_TBL)) {
					if (tbl->type == DB_HOSTS_TBL) {
						as = *oargs[1];
					} else {
						as = *oargs[0];
					}
				} else {
					as = strtok(ap, " ");
					if (ap != NULL)
						ap = NULL;
				}
				if (as == NULL) {
					alias_search = 0;
					continue;
				}
				++alias_cnt;
			}
			/*
			 * Initialize object.  The passwd table entries get special
			 * ownership so that users can use nispasswd to change their
			 * own password & gcos info.
			 */
			eobj = (nis_object *) malloc(sizeof(nis_object));
			if (tbl->type == DB_PASSWD_TBL) {
				eobj->zo_owner = strdup(*oargs[0]);
				if (domain == NULL)
					domain = nis_local_directory();
				eobj->zo_owner = 
				    (char *)realloc(eobj->zo_owner,
				    (strlen(eobj->zo_owner) + strlen(domain) + 3));
				strcat(eobj->zo_owner, ".");
				strcat(eobj->zo_owner, domain);
				if (domain[strlen(domain)-1] != '.')
					strcat(eobj->zo_owner, ".");
			} else
				eobj->zo_owner = nis_local_principal();
			eobj->zo_group = tobj->zo_group;
			eobj->zo_domain = tobj->zo_domain;
			eobj->zo_access = tobj->zo_access;
			eobj->zo_ttl = tobj->zo_ttl;
			eobj->zo_data.zo_type = ENTRY_OBJ;
			eobj->EN_data.en_type = tobj->TA_data.ta_type;
			eobj->EN_data.en_cols.en_cols_val = 
			    (entry_col *)calloc(tobj->TA_data.ta_maxcol, 
			    sizeof(entry_col));
			eobj->EN_data.en_cols.en_cols_len = tobj->TA_data.ta_maxcol;
			zbuf[0] = '\0';
			/*
			 * Walk argument list and stuff each into the
			 * appropriate column.  Passwd table gets special
			 * handling 'cause the shadow arguments all end up in
			 * one column.  Netgroup table gets special handling to
			 * stuff the right things in the right columns, as
			 * different columns get filled in depending on the
			 * format of the data.
			 */
			for (i = 0; i < ttp->io_args.cnt; ++i) {
				if ((tbl->type == DB_PASSWD_TBL) &&
				    (i >= 7)) {
					if ((oargs[i] != NULL) &&
					    (*oargs[i] != NULL))
						strcat(zbuf, *oargs[i]);
					if (i != (ttp->io_args.cnt - 1)) {
						strcat(zbuf, tbl->tn.column_sep);
					}
					continue;
				}
				for (j = 0; j < tfp->cnt; ++j) {
					if (!strcmp(ttp->io_args.at[i].name, 
					    tfp->data_cols[j].param)) {
						if (j == tfp->alias_col) {
							if (tbl->type ==
							    DB_NETGROUP_TBL) {
								    set_netgroup_val(
									eobj, as);
								break;
							}
							set_col_val(eobj, j, as);
						} else if ((oargs[i] != NULL) &&
						    (*oargs[i] != NULL)) {
							set_col_val(eobj, j, 
							    *oargs[i]);
						}
						if (tfp->data_cols[j].key && 
						    tfp->data_cols[j].unique)
							sp = *oargs[i];
						break;
					}
				}
			}
			if (tbl->type == DB_PASSWD_TBL) {
				set_col_val(eobj, 7, zbuf);
			}
			eres = nis_add_entry(zname, eobj, 0);
			if (NIS_RES_STATUS(eres) != NIS_SUCCESS) {
				if ((flags & DB_ADD_MODIFY) ==
				    DB_MODIFY)
					dirty_bit = ADM_FAILDIRTY;
				if (NIS_RES_STATUS(eres) == NIS_NAMEEXISTS)
					db_err_set(db_err, DB_ERR_ENTRY_EXISTS,
					    dirty_bit, "set_table_impl",
					    sp, tobj->zo_name);
				else
					db_err_set(db_err, DB_ERR_NISPLUS, dirty_bit,
					    "nis_add_entry", zname,
						nis_sperrno(NIS_RES_STATUS(eres)));
				nis_freeresult(eres);
				nis_freeresult(tres);
				free(eobj->EN_data.en_cols.en_cols_val);
				free(eobj);
				return (-1);
			}
			free(eobj->EN_data.en_cols.en_cols_val);
			free(eobj);
		} while (alias_search);

		nis_freeresult(eres);
		nis_freeresult(tres);
	}
	return (0);
}

int
remove_table_impl(
	ulong_t ns_mask,
	char *host,
	char *domain,
	ulong_t flags,
	Db_error **db_err,
	Table *tbl,
	char **iargs,
	char ***oargs,
	struct tbl_trans_data *ttp,
	int action,
	uid_t *uidp)
{
	int status;
	Table *stbl;
	int dirty_bit;
	struct tbl_fmt *tfp;
	char zname[NIS_MAXNAMELEN], zbuf[NIS_MAXNAMELEN];
	nis_result *tres, *eres;
	nis_object *eobj, *tobj;
	int i, j, cn;
	char *sp, *ap, *as;
	int alias_search, alias_cnt;
	int (*null_fun)() = NULL;
	
	if (ns_mask == DB_NS_NIS) {
		db_err_set(db_err, DB_ERR_WRITING_NIS, ADM_FAILCLEAN, "remove_table_impl");
		return (-1);
	}
	if ((ns_mask & DB_NS_UFS)) {
		if (ttp->tn.ufs == NULL) {
			db_err_set(db_err, DB_ERR_BAD_NAMESERVICE,
			    ADM_FAILCLEAN, "remove_table_impl", "UFS");
			return (-1);
		}
		tfp = &ttp->fmts[DB_UFS_INDEX];
		/*
		 * Call function which actually does all the work for UFS.
		 */
		if (set_ufs_db(flags, db_err, tbl, iargs, oargs, action, ttp) != 0)
			return (-1);
		/*
		 * Because the passwd table is tied to the shadow table, we
		 * do a call which will end up coming back through here to handle
		 * the shadow table.  Any failures at this point are dirty.
		 */
		if (tbl->type == DB_PASSWD_TBL) {
			stbl = table_of_type(DB_SHADOW_TBL);
			status = remove_table_entry(DB_NS_UFS, host, domain,
			    flags, db_err, stbl, iargs[0]);
			free_table(stbl);
			if (status != 0) {
				(*db_err)->dirty = ADM_FAILDIRTY;
				return (-1);
			}
		}
	}
	if ((ns_mask & DB_NS_NISPLUS)) {
		dirty_bit = (ns_mask == DB_NS_NISPLUS) ? ADM_FAILCLEAN:ADM_FAILDIRTY;
		if (ttp->tn.nisplus == NULL) {
			db_err_set(db_err, DB_ERR_BAD_NAMESERVICE,
			    dirty_bit, "remove_table_impl", "NIS+");
			return (-1);
		}
		
		/*
		 * If we are being run as a method, we need to set-uid to the
		 * client in order to allow the NIS+ security to do its stuff.
		 */
		if (uidp != NULL)
			setuid(*uidp);

	        tfp = &ttp->fmts[DB_NISPLUS_INDEX];
	        
		build_nis_name(NULL, tbl->tn.nisplus, domain, zname);
		/*
		 * Get the table object using expand name magic.
		 */
		if (do_nis_lookup(zname, &tres, db_err) != 0)
		        return (-1);

		tobj = NIS_RES_OBJECT(tres);

		zbuf[0] = '\0';
		/*
		 * Now construct the NIS+ indexed name for the match
		 * arguments we were passed.
		 */
		for (i = 0; i < ttp->match_args.cnt; ++i) 
			if ((iargs[i] != NULL) &&
			    strlen(iargs[i])) {
				sp = iargs[i];
				cn = COLUMN_NUMBER(i);
				if (cn == tfp->alias_col)
					alias_search = 1;
				add_srch_attr(zbuf, 
				    COLUMN_NAME(tobj, cn), iargs[i]);
			}
		build_nis_name(zbuf, tobj->zo_name, tobj->zo_domain, zname);
		/*
		 * If this is an "aliased" table (multiple entries equal one of
		 * our Rows), we have to do a lookup to find the canonical name
		 * which links these entries together and reconstruct the indexed
		 * name so we can do the right thing below.
		 */
		if (alias_search) {
			eres = nis_list(zname, FOLLOW_LINKS|EXPAND_NAME, null_fun, 
			    (void *) NULL);
			if ((NIS_RES_STATUS(eres) != NIS_SUCCESS) &&
			    (NIS_RES_STATUS(eres) != NIS_S_SUCCESS)) {
				if (NIS_RES_STATUS(eres) == NIS_NOTFOUND)
					db_err_set(db_err, DB_ERR_NO_ENTRY, 
					    dirty_bit, "remove_table_impl",
					    sp, tobj->zo_name);
				else
					db_err_set(db_err, DB_ERR_NISPLUS,
					    dirty_bit, "nis_list", zname,
					    nis_sperrno(NIS_RES_STATUS(eres)));
				nis_freeresult(tres);
				nis_freeresult(eres);
				return (-1);
			} else {
				zbuf[0] = '\0';
				for (i = 0; i < ttp->match_args.cnt; ++i) {
					if ((iargs[i] != NULL) &&
					    strlen(iargs[i])) {
					    	sp = iargs[i];
						cn = COLUMN_NUMBER(i);
						if (cn == tfp->alias_col)
							add_srch_attr(zbuf, 
							    COLUMN_NAME(tobj, 0), 
							    ENTRY_VAL(
							    NIS_RES_OBJECT(eres), 0));
						else
							add_srch_attr(zbuf, 
							    COLUMN_NAME(tobj, 
							    cn), iargs[i]);
					}
				}
			}
			nis_freeresult(eres);
			build_nis_name(zbuf, tobj->zo_name, tobj->zo_domain, 
			    zname);
		}
		
		/*
		 * Now do the remove 
		 */
		eres = nis_remove_entry(zname, NULL, REM_MULTIPLE);
		if ((NIS_RES_STATUS(eres) != NIS_SUCCESS) &&
		    (NIS_RES_STATUS(eres) != NIS_S_SUCCESS) &&
		    ((action == DB_REMOVE) || ((action == DB_SET) && 
		    ((flags & DB_ADD_MODIFY) == DB_MODIFY)))) {
			if (NIS_RES_STATUS(eres) == NIS_NOTFOUND)
				db_err_set(db_err, DB_ERR_NO_ENTRY,
				    dirty_bit, "set_table_impl", sp,
				    tobj->zo_name);
			else
				db_err_set(db_err, DB_ERR_NISPLUS,
				    dirty_bit, "nis_remove_entry",
				    zname, nis_sperrno(NIS_RES_STATUS(eres)));
			nis_freeresult(tres);
			nis_freeresult(eres);
			return (-1);
		}
		nis_freeresult(eres);
		nis_freeresult(tres);
	}
	return (0);
}

/*
 * Callback structure used by the NIS/NIS+ group mgt routines.
 */
struct group_cb_data {
	char *uname;
	char **glist;
	char *group_list;
	char *gid_list;
	ulong_t action;
	Db_error **db_err;
	int status;
	u_int dirty;
	struct tbl_trans_data *ttp;
};

/*
 * Callback for NIS+ group mgt
 */
static int
nis_group_cb(
	nis_name zname,
	nis_object *eobj,
	struct group_cb_data *cbdp)
{
	char **gp;
	char *cp;
	int found = 0, modified = 0;
	int action = DB_REMOVE;
	char *buf = NULL;
	char *tok;
	nis_result *eres;
	nis_object *cobj;
	
	/*
	 * See if this one's on the list of those to make user a member of.
	 */
	for (gp = cbdp->glist; *gp != NULL; ++gp)	{
		if (!strcmp(*gp, ENTRY_VAL(eobj, 0)) ||
		    !strcmp(*gp, ENTRY_VAL(eobj, 2))) {
			action = DB_SET;
			break;
		}
	}
	/*
	 * Make working copies so we don't mess up existing things.
	 */
	if ((cp = strdup(ENTRY_VAL(eobj, 3))) == NULL) {
		db_err_set(cbdp->db_err, DB_ERR_NO_MEMORY, cbdp->dirty, "group_cb");
		cbdp->status = -1;
		return (1);
	}
	if (cbdp->action != DB_LIST) {
		if ((buf = (char *)malloc((ENTRY_LEN(eobj, 3) + strlen(cbdp->uname) + 2))) 
		    == NULL) {	
			db_err_set(cbdp->db_err, DB_ERR_NO_MEMORY, cbdp->dirty, "group_cb");
			free(cp);
			cbdp->status = -1;
			return (1);
		}
		*buf = '\0';
	}
	/*
	 * Search for user in members list.  Copy each member into new buffer as we go,
	 * and skip this user if he isn't supposed to be a member anymore.  If he's
	 * already in it and supposed to be there, we'll end up doing nothing.
	 */
	for (tok = strtok(cp, ","); tok != NULL; tok = strtok(NULL, ",")) {
		if (!strcmp(tok, cbdp->uname)) {
			found = 1;
			if ((action == DB_REMOVE) && (cbdp->action != DB_LIST)) {
				modified = 1;
				continue;
			} else
				break;
		} else if (cbdp->action != DB_LIST) {
			if (*buf != '\0')
				strcat(buf, ",");
			strcat(buf, tok);
		}
	}
	/*
	 * Add him if we're supposed to and didn't find him.
	 */
	if (!found && (action == DB_SET) && (cbdp->action == DB_SET)) {
		if (*buf != '\0')
			strcat(buf, ",");
		strcat(buf, cbdp->uname);
		modified = 1;
		found = 1;
	}
	/*
	 * If we've changed the members list at all, update the nameservice.
	 */
	if (modified && (cbdp->action != DB_LIST)) {
		cobj = nis_clone_object(eobj, NULL);
		tok = ENTRY_VAL(cobj, 3);
		ENTRY_VAL(cobj, 3) = buf;
		ENTRY_LEN(cobj, 3) = strlen(buf) + 1;
		cobj->EN_data.en_cols.en_cols_val[3].ec_flags |= EN_MODIFIED;
		eres = nis_modify_entry(zname, cobj, MOD_SAMEOBJ);
		ENTRY_VAL(cobj, 3) = tok;
		ENTRY_LEN(cobj, 3) = strlen(tok) + 1;
		nis_destroy_object(cobj);
		if ((NIS_RES_STATUS(eres) != NIS_SUCCESS) &&
		    (NIS_RES_STATUS(eres) != NIS_S_SUCCESS)) {
		    	db_err_set(cbdp->db_err, DB_ERR_NISPLUS, cbdp->dirty,
		    	    "nis_modify_entry", zname, nis_sperrno(NIS_RES_STATUS(eres)));    
			free(cp);
			free(buf);
			cbdp->status = -1;
			return (1);
		}
		cbdp->dirty = ADM_FAILDIRTY;
	}
	/*
	 * Cross this one off the list if we've made sure he's now a member.  Just
	 * move successor members of the array down to overwrite it.  Then add to
	 * the list of memberships we'll return to caller if he's asked for it by
	 * providing a buffer.
	 */
	if (found && ((cbdp->action == DB_LIST) || (action != DB_REMOVE))) {
		while (*gp != NULL) {
			*gp = *(gp + 1);
			++gp;
		}
		if (cbdp->gid_list != NULL) {
			if (cbdp->gid_list[0] != '\0')
				strcat(cbdp->gid_list, " ");
			strcat(cbdp->gid_list, ENTRY_VAL(eobj, 2));
		}
		if ((cbdp->action == DB_LIST) && (cbdp->group_list != NULL)) {
			if (cbdp->group_list[0] != '\0')
				strcat(cbdp->group_list, " ");
			strcat(cbdp->group_list, ENTRY_VAL(eobj, 0));
		}
	}
	free(cp);
	free(buf);
	return (0);
}
		
int
_user_groups_nis(
	char *domain,		/* Nameservice domain */
	Db_error **db_err,	/* Error return structure */
	char *uname,	 	/* Name of user */
	char *group_list,	/* List of group names or gids to make a member of */
	char *gid_list,		/* List of gids we put user in */
	struct tbl_trans_data *ttp, /* Format data for table */
	ulong_t action)		/* Which action we're taking */
{
	struct group_cb_data cbd;
	char zname[NIS_MAXNAMELEN];
	nis_result *eres;
	nis_object *tobj;
	char *cp = NULL, *tok;
	int i;
	
	/*
	 * Initialize data structure for callback routine.
	 */
	cbd.uname = uname;
	cbd.gid_list = gid_list;
	if (cbd.gid_list != NULL)
		cbd.gid_list[0] = '\0';
	if (group_list != NULL)
		cbd.group_list = group_list;
	else
		cbd.group_list = NULL;
	cbd.db_err = db_err;
	cbd.action = action;
	cbd.status = 0;
	cbd.dirty = ADM_FAILCLEAN;
	cbd.glist = NULL;
	if (group_list != NULL) {
		if ((cp = strdup(group_list)) == NULL) {
			db_err_set(db_err, DB_ERR_NO_MEMORY, ADM_FAILCLEAN, 
			    "_user_groups_nis");
			return (-1);
		}
		for (i = 0, tok = strtok(cp, " \t"); ; ++i, tok = strtok(NULL, " \t")) {
			if ((cbd.glist = realloc(cbd.glist, ((i+1) * sizeof(char *)))) 
			    == NULL) {
				db_err_set(db_err, DB_ERR_NO_MEMORY, ADM_FAILCLEAN, 
				    "_user_groups_nis");
				free(cbd.glist);
				free(cp);
				return (-1);
			}
			cbd.glist[i] = tok;
			if (tok == NULL)
				break;
		}
	} else {
		if ((cbd.glist = realloc(cbd.glist, sizeof(char *))) 
		    == NULL) {
			db_err_set(db_err, DB_ERR_NO_MEMORY, ADM_FAILCLEAN, 
			    "_user_groups_nis");
			free(cp);
			return (-1);
		}
		cbd.glist[0] = NULL;
	}
	build_nis_name(NULL, ttp->tn.nisplus, domain, zname);
	/*
	 * Get the table object using expand name magic.
	 */
	if (do_nis_lookup(zname, &eres, db_err) != 0)
		return (-1);

	tobj = NIS_RES_OBJECT(eres);
	build_nis_name(NULL, tobj->zo_name, tobj->zo_domain, zname);
	/*
	 * Now do the list function to retrieve the data.  Callback routine
	 * does all the work.
	 */
	eres = nis_list(zname, 0, 
	    (int (*)(nis_name, nis_object *, void *))nis_group_cb, &cbd);
	/*
	 * A not found just means the table's empty.  If we were supposed to remove
	 * the user from all groups then this is not an error, otherwise we just
	 * spit back the list of groups he's supposed to be in as the error set.
	 */
	if (NIS_RES_STATUS(eres) == NIS_NOTFOUND) {
		if (cbd.glist[0] != NULL) {
			db_err_set(db_err, DB_ERR_NO_GROUP, cbd.dirty,
			    "_user_groups_nis", uname, group_list);
			free(cbd.glist);
			free(cp);
			return (-1);
		} else {
			free(cbd.glist);
			free(cp);
			return (0);
		}
	} else if (NIS_RES_STATUS(eres) != NIS_CBRESULTS) {
	    	db_err_set(db_err, DB_ERR_NISPLUS, cbd.dirty, "nis_list",
	    	    ttp->tn.nisplus, nis_sperrno(NIS_RES_STATUS(eres)));
		free(cbd.glist);
		free(cp);
		return (-1);
	} else {
		if (cbd.status == 0) {
			if (cbd.glist[0] != NULL) {
				zname[0] = '\0';
				for (i = 0; cbd.glist[i] != NULL; ++i) {
					if (i)
						strcat(zname, " ");
					strcat(zname, cbd.glist[i]);
				}
				db_err_set(db_err, DB_ERR_NO_GROUP, cbd.dirty,
				    "_user_groups_nis", uname, zname);
				free(cbd.glist);
				free(cp);
				return (-1);
			} else {
				free(cbd.glist);
				free(cp);
				return (0);
			}
		} else {	
			free(cbd.glist);
			free(cp);
			return (cbd.status);
		}
	}
}

static int
yp_group_cb(
	int instatus,
	char *inkey,
	int inkeylen,
	char *inval,
	int invallen,
	struct group_cb_data *cbdp)
{
	Row *rp;
	Column *colp, *colp2;
	char *sp, *tok;
	
	if (instatus != YP_TRUE) {
		if ((cbdp->status = ypprot_err(instatus)) != YPERR_NOMORE) {
		        if (cbdp->status == YPERR_MAP)
		                db_err_set(cbdp->db_err, DB_ERR_NO_TABLE, 
				    ADM_FAILCLEAN, "_list_groups_yp", cbdp->ttp->tn.nis);
			else
			        db_err_set(cbdp->db_err, DB_ERR_IN_LIB, 
				    ADM_FAILCLEAN, "_list_groups_yp", "yp_all", 
				    yperr_string(cbdp->status));
			cbdp->status = -1;
			return (1);
		} else {
			cbdp->status = 0;
			return (1);
		}
	}
	if (cbdp->ttp->fmts[DB_NIS_INDEX].special)
		sp = (char *)calloc((inkeylen + invallen + 2), sizeof(char));
	else
		sp = (char *)calloc((invallen + 1), sizeof(char));
	if (sp == NULL) {
		db_err_set(cbdp->db_err, DB_ERR_NO_MEMORY,
		    ADM_FAILCLEAN, "yp_group_cb");
		return (1);
	}
	if (cbdp->ttp->fmts[DB_NIS_INDEX].special) {
		strncpy(sp, inkey, inkeylen);
		strcat(sp, cbdp->ttp->tn.column_sep);
		strncat(sp, inval, invallen);
	} else {
		strncpy(sp, inval, invallen);
	}
	if ((cbdp->status = _parse_db_buffer(sp, &rp, 
	    cbdp->ttp->tn.column_sep, cbdp->ttp->tn.comment_sep, 
	    &cbdp->ttp->fmts[DB_NIS_INDEX], cbdp->ttp->type)) > 0) {
		colp = column_num_in_row(rp, 3);
		if (colp != NULL) {
			for (tok = strtok(colp->val, ","); tok != NULL;
			    tok = strtok(NULL, ",")) {
				if (!strcmp(tok, cbdp->uname)) {
					if (cbdp->group_list != NULL) {
						if (*(cbdp->group_list) != '\0')
							strcat(cbdp->group_list, " ");
						colp2 = column_num_in_row(rp, 0);
						if (colp2 != NULL)
							strcat(cbdp->group_list, 
							    colp2->val);
						else
							continue;
					}
					if (cbdp->gid_list != NULL) {
						if (*(cbdp->gid_list) != '\0')
							strcat(cbdp->gid_list, " ");
						colp2 = column_num_in_row(rp, 2);
						if (colp2 != NULL)
							strcat(cbdp->gid_list, colp2->val);
						else
							continue;
					}
					break;
				}
			}
		}
	} else if (cbdp->status < 0) {
		db_err_set(cbdp->db_err, DB_ERR_NO_MEMORY, ADM_FAILCLEAN, 
		    "yp_group_cb");
		free(sp);
		return (1);
	}
	free(sp);
	return (0);
}
	
int
_list_groups_yp(
	char *domain,		/* Nameservice domain */
	Db_error **db_err,	/* Error return structure */
	char *uname,	 	/* Name of user */
	char *group_list,	/* List of group names user is in */
	char *gid_list,		/* List of gids user is in */
	struct tbl_trans_data *ttp) /* Format data for table */
{
	struct group_cb_data cbd;
	char *cp = NULL, *tok;
	int i;
	struct ypall_callback ypa_cb;
	int status;

	/*
	 * Initialize structures for callback routine, which really does all
	 * the work.
	 */
	cbd.uname = uname;
	cbd.gid_list = gid_list;
	if (cbd.gid_list != NULL)
		cbd.gid_list[0] = '\0';
	cbd.group_list = group_list;
	if (cbd.group_list != NULL)
		cbd.group_list[0] = '\0';
	cbd.db_err = db_err;
	cbd.status = 0;
	cbd.dirty = ADM_FAILCLEAN;
	cbd.glist = NULL;
	cbd.ttp = ttp;
	
	ypa_cb.foreach = &yp_group_cb;
	ypa_cb.data = (char *)&cbd;
	/*
	 * Get the domain if not supplied.
	 */
	if (((domain == NULL) || !strlen(domain)) && 
	    ((status = yp_get_default_domain(&domain)) != 0)) {
		db_err_set(db_err, DB_ERR_IN_LIB, ADM_FAILCLEAN, 
		    "_list_groups_yp", "yp_get_default_domain", 
		    yperr_string(status));
		return (-1);
	}

	if ((status = yp_all(domain, ttp->tn.nis, &ypa_cb)) != 0) {
		db_err_set(db_err, DB_ERR_IN_LIB, ADM_FAILCLEAN, 
		    "_list_groups_yp", "yp_all", yperr_string(status));
		return (-1);
	} else
		return (cbd.status);
}
