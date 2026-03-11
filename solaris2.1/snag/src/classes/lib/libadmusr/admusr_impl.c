/*
 *  Copyright (c) 1991, 1992 Sun Microsystems, Inc.  All Rights Reserved.
 */

/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*	Copyright (c) 1987, 1988 Microsoft Corporation	*/
/*	  All Rights Reserved	*/

/*	This Module contains Proprietary Information of Microsoft  */
/*	Corporation and should be treated as Confidential.	   */

#ifndef _ADMUSR_IMPL_C
#define _ADMUSR_IMPL_C

#pragma	ident	"@(#)admusr_impl.c	1.11	92/10/12 SMI"

/*
 * admusr_impl - Internal routines used by the USER class methods.
 */

#include <malloc.h>
#include <string.h>
#include <errno.h>
#include <mp.h>
#include <time.h>
#include <crypt.h>
#include <unistd.h>
#include <stdlib.h>
#include <shadow.h>
#include <ctype.h>
#include <libintl.h>
#include <sys/types.h>
#include <rpc/rpc.h>
#include <rpc/key_prot.h>
#include <admin/adm_fw.h>
#include "cl_user_parms.h"
#include "cl_user_errs.h"
#include "admusr.h"
#include "admusr_impl.h"
#include "valid.h"

/*
 * Constants for generating netnames.
 */

#define _USR_NETNAME_PREFIX    "unix."
#define _USR_NETNAME_DOMAINSEP "@"

/*
 * _USR_U2A:    (Taken (more or less) from libadmapm)
 *
 *	Convert an unsigned integer to a string.  Zero pad the string
 *	if needed.
 */

void
_usr_u2a(u_int u, int min_len, char *p)
{
	/* Like itoa, but we use knowledge that u is positive */

	char temp[ADM_MAXINTLEN];
	int i = 0;
	int j;

	do {
		temp[i++] = (u % 10) + '0';
	} while ( (u /=10) > 0);

		/* If needed, pad the string with zeros */
	for (j = i; j < min_len; j++, p++)
		*p = '0';

		/* Digits are stored in temp in reverse order */
	for (i--; i >= 0; i--, p++)
		*p = temp[i];

	*p = NULL;
}

/*
 * _USR_STRSPLIT:
 *
 *	Split a string at a dividing character and return the
 *	two halves.
 */

int
_usr_strsplit(
	char *s,
	char *split,
	char *t1,
	char *t2
	)
{
	char *cp;

	for (cp = s; (*cp != NULL) && (*cp != *split); cp++) {
		*t1++ = *cp;
	}
	*t1 = NULL;
	if (*cp != *split) {
		return(1);
	}
	for (cp++; *cp != NULL; cp++) {
		*t2++ = *cp;
	}
	*t2 = NULL;

	return(2);
}

/*
 * _USR_SWITCH_SEP:
 *
 *	Switch the separator used to divide tokens in a list.
 *	The conversion is made "in place" in the specified string.
 */

void
_usr_switch_sep(
	char *s,
	char *original_sep,
	char *final_sep
	)
{
	char *sp;
	char *tp;
	char *bp;
	boolean_t is_previous_token;

	sp = s;
	tp = s;
	is_previous_token = B_FALSE;

	while (B_TRUE) {

		/* Skip over initial white space */

		while ((*sp != NULL) && (*sp == *original_sep)) {
			sp++;
		}
		if (*sp == NULL) {
			break;
		}

		/* Insert separator between tokens */

		if (is_previous_token) {
			*tp++ = *final_sep;
		}
		is_previous_token = B_TRUE;

		/* Copy next token in list */

		while ((*sp != NULL) && (*sp != *original_sep)) {
			*tp++ = *sp++;
		}
	}

	*tp = NULL;
	return;
}

/*
 * _USR_NS2CODE:
 *
 *	Generate the internal code number for the specified name service.
 */

int
_usr_ns2code(
	int *ecode,
	char **arg1,
	int *ns_code,
	char *ns
	)
{
	if (ns != NULL) {
		if (strcmp(ns, USR_VAL_NS_UFS) == 0) {
			*ns_code = USR_UFS;
		} else if (strcmp(ns, USR_VAL_NS_NIS) == 0) {
			*ns_code = USR_NIS;
		} else if (strcmp(ns, USR_VAL_NS_NIS_PLUS) == 0) {
			*ns_code = USR_NIS_PLUS;
		} else {
			*ecode = USR_ERR_BADNS;
			*arg1 = ns;
			return(ADM_FAILURE);
		}
	} else {
		*ns_code = USR_UNSPECIFIED;
	}

	return(ADM_SUCCESS);
}

/*
 * _USR_GET_INPUT:
 *
 *	Retrieve the input arguments to a method.  Pointers to the
 *	input argument values are returned in the appropriate routine
 *	parameters.  A NULL pointer is returned for any missing arguments.
 *
 *	If an error occurs while retrieving the input, or if an
 *	argument is missing a value, an appropriate error code, message
 *	format string, and substitution arguments are returned.  The routine
 *	also returns an ADM_FAILURE indication.  Otherwise, the routine
 *	returns ADM_SUCCESS.
 */

int
_usr_get_input(
	int	 *err_code,
	char	**err_msg,
	char	**arg1,
	int	 *arg2,
	char	**ns,
	char	**domain,
	char	**db_server,
	char	**username,
	char	**gcos,
	char	**sp_passwd,
	char	**passwd,
	char	**epasswd,
	char	**uid,
	char	**gid,
	char	**groups,
	char	**shell,
	char	**min,
	char	**max,
	char	**warn,
	char	**inactive,
	char	**expire,
	char	**home_server,
	char	**home_path,
	char	**home_mode,
	char	**skel_path,
	char	**auto_home,
	char	**mail_server,
	char	**cred,
	char	**cuid,
	char	**cusername,
	char	**home_create,
	char	**delete_home,
	char	**delete_mbox,
	char	**root_update,
	char	**view,
	char	**publickey,
	char	**esecretkey
	)
{
	int stat;
	int ecode;
	char *aname;
	Adm_arg *argp;

	*ns		= NULL;
	*domain		= NULL;
	*db_server	= NULL;
	*username	= NULL;
	*gcos		= NULL;
	*sp_passwd	= NULL;
	*passwd		= NULL;
	*epasswd	= NULL;
	*uid		= NULL;
	*gid		= NULL;
	*groups		= NULL;
	*shell		= NULL;
	*min		= NULL;
	*max		= NULL;
	*warn		= NULL;
	*inactive	= NULL;
	*expire		= NULL;
	*home_server	= NULL;
	*home_path	= NULL;
	*home_mode	= NULL;
	*skel_path	= NULL;
	*auto_home	= NULL;
	*mail_server	= NULL;
	*cred		= NULL;
	*cuid		= NULL;
	*cusername	= NULL;
	*home_create	= NULL;
	*delete_home	= NULL;
	*delete_mbox	= NULL;
	*root_update	= NULL;
	*view		= NULL;
	*publickey	= NULL;
	*esecretkey	= NULL;

	/*
	 * Retrieve the arguments.
	 */

	while (B_TRUE) {

		/* Check if there is another argument */

		stat = adm_args_nexti(ADM_STRING, &argp);
		if (stat == ADM_ERR_ENDOFINPUTS) {
			break;
		}
		if (stat != ADM_SUCCESS) {
			*err_code = USR_ERR_FW;
			*err_msg  = CL_USER_ERRS(*err_code);
			*arg1     = "get_meth_input";
			*arg2     = stat;
			return(ADM_FAILURE);
		}

		/* Return the argument in the appropriate parameter */

		aname = argp->name;

		if (strcmp(aname, USR_NS_PAR) == 0) {
			*ns = argp->valuep;
			ecode = USR_ERR_BADNS;
		} else if (strcmp(aname, USR_DOMAIN_PAR) == 0) {
			*domain = argp->valuep;
			ecode = USR_ERR_BADDOMAIN;
		} else if (strcmp(aname, USR_DB_SERVER_PAR) == 0) {
			*db_server = argp->valuep;
			ecode = USR_ERR_BADDBSERVER;
		} else if (strcmp(aname, USR_USERNAME_PAR) == 0) {
			*username = argp->valuep;
			ecode = USR_ERR_BADUNAME;
		} else if (strcmp(aname, USR_GCOS_PAR) == 0) {
			*gcos = argp->valuep;
			ecode = USR_ERR_BADGCOS;
		} else if (strcmp(aname, USR_SPECIAL_PASSWD_PAR) == 0) {
			*sp_passwd = argp->valuep;
			ecode = USR_ERR_BADSPPASSWD;
		} else if (strcmp(aname, USR_NORMAL_PASSWD_PAR) == 0) {
			*passwd = argp->valuep;
			ecode = USR_ERR_BADPASSWD;
		} else if (strcmp(aname, USR_EPASSWD_PAR) == 0) {
			*epasswd = argp->valuep;
			ecode = USR_ERR_BADEPASSWD;
		} else if (strcmp(aname, USR_UID_PAR) == 0) {
			*uid = argp->valuep;
			ecode = USR_ERR_BADUID;
		} else if (strcmp(aname, USR_GID_PAR) == 0) {
			*gid = argp->valuep;
			ecode = USR_ERR_BADGID;
		} else if (strcmp(aname, USR_GROUPS_PAR) == 0) {
			*groups = argp->valuep;
			ecode = USR_ERR_BADGNAME;
		} else if (strcmp(aname, USR_SHELL_PAR) == 0) {
			*shell = argp->valuep;
			ecode = USR_ERR_BADSHELL;
		} else if (strcmp(aname, USR_MIN_PAR) == 0) {
			*min = argp->valuep;
			ecode = USR_ERR_BADMIN;
		} else if (strcmp(aname, USR_MAX_PAR) == 0) {
			*max = argp->valuep;
			ecode = USR_ERR_BADMAX;
		} else if (strcmp(aname, USR_WARN_PAR) == 0) {
			*warn = argp->valuep;
			ecode = USR_ERR_BADWARN;
		} else if (strcmp(aname, USR_INACTIVE_PAR) == 0) {
			*inactive = argp->valuep;
			ecode = USR_ERR_BADINACTIVE;
		} else if (strcmp(aname, USR_EXPIRE_PAR) == 0) {
			*expire = argp->valuep;
			ecode = USR_ERR_BADEXPIRE;
		} else if (strcmp(aname, USR_HOME_SERVER_PAR) == 0) {
			*home_server = argp->valuep;
			ecode = USR_ERR_BADHOMESERVER;
		} else if (strcmp(aname, USR_HOME_PATH_PAR) == 0) {
			*home_path = argp->valuep;
			ecode = USR_ERR_BADHOMEPATH;
		} else if (strcmp(aname, USR_HOME_MODE_PAR) == 0) {
			*home_mode = argp->valuep;
			ecode = USR_ERR_BADHOMEMODE;
		} else if (strcmp(aname, USR_SKEL_PATH_PAR) == 0) {
			*skel_path = argp->valuep;
			ecode = USR_ERR_BADSKELPATH;
		} else if (strcmp(aname, USR_AUTO_HOME_PAR) == 0) {
			*auto_home = argp->valuep;
			ecode = USR_ERR_BADAUTOHOME;
		} else if (strcmp(aname, USR_MAIL_SERVER_PAR) == 0) {
			*mail_server = argp->valuep;
			ecode = USR_ERR_BADMAILSERVER;
		} else if (strcmp(aname, USR_CRED_PAR) == 0) {
			*cred = argp->valuep;
			ecode = USR_ERR_BADCRED;
		} else if (strcmp(aname, USR_CURR_UID_PAR) == 0) {
			*cuid = argp->valuep;
			ecode = USR_ERR_BADCUID;
		} else if (strcmp(aname, USR_CURR_USERNAME_PAR) == 0) {
			*cusername = argp->valuep;
			ecode = USR_ERR_BADCUNAME;
		} else if (strcmp(aname, USR_HOME_CREATE_PAR) == 0) {
			*home_create = argp->valuep;
			ecode = USR_ERR_BADHOMECREATE;
		} else if (strcmp(aname, USR_DELETE_HOME_PAR) == 0) {
			*delete_home = argp->valuep;
			ecode = USR_ERR_BADDELHOME;
		} else if (strcmp(aname, USR_DELETE_MBOX_PAR) == 0) {
			*delete_mbox = argp->valuep;
			ecode = USR_ERR_BADDELMBOX;
		} else if (strcmp(aname, USR_ROOT_UPDATE_PAR) == 0) {
			*root_update = argp->valuep;
			ecode = USR_ERR_BADROOTUPDATE;
		} else if (strcmp(aname, USR_VIEW_PAR) == 0) {
			*view = argp->valuep;
			ecode = USR_ERR_BADVIEW;
		} else if (strcmp(aname, USR_PUBLICKEY_PAR) == 0) {
			*publickey = argp->valuep;
			ecode = USR_ERR_BADPUBLICKEY;
		} else if (strcmp(aname, USR_ESECRETKEY_PAR) == 0) {
			*esecretkey = argp->valuep;
			ecode = USR_ERR_BADESECRETKEY;
		} else {
			*err_code = USR_ERR_BADARG;
			*err_msg  = CL_USER_ERRS(*err_code);
			*arg1     = aname;
			*arg2     = 0;
			return(ADM_FAILURE);
		}

		/* Check that the argument has a value */

		if (argp->valuep == NULL) {
			*err_code = ecode;
			*err_msg  = CL_USER_ERRS(*err_code);
			*arg1     = ZVAL(argp->valuep);
			*arg2     = 0;
			return(ADM_FAILURE);
		}
	}

	return(ADM_SUCCESS);
}

/*
 * _USR_VALIDATE_INPUT:
 *
 *	Validate the input to a method.  The specified values are
 *	checked for valid syntax.  In addition, the name service
 *	specification is converted to an internal code.
 *
 *	Missing values (those passed as NULL pointers) are not checked
 *	for validity.  However, the "flags" parameter can be used to
 *	specify the sets of required arguments to the method.  Multiple
 *	sets may be specified by ORing the appropriate flags:
 *
 *		USR_FSCOPE_REQ	- Name service must be specified along
 *				  with domain or database server.
 *		USR_LSCOPE_REQ	- Like USR_FSCOPE_REQ, except that NIS
 *				  is not accepted as the name service.
 *		USR_CID_REQ	- The UID and/or login name of a current
 *				  user must be specified.
 *		USR_NID_REQ	- The username, UID, GCOS, and password of a
 *				  new user must be specified.
 *
 *	If any error occurs while validating the input or checking for
 *	required arguments, an appropriate error code, message format
 *	string, and substitution arguments are returned.  The routine
 *	also returns an ADM_FAILURE indication.  Otherwise, the routine
 *	returns ADM_SUCCESS.
 */

/* Macro for handlng invalid input arguments */

#define USR_GEN_ERROR(code, val) *err_code = code;			\
				 *err_msg  = CL_USER_ERRS(*err_code);	\
				 *arg1     = val;			\
				 *arg2     = 0;				\
				 return(ADM_FAILURE);

#define _USR_2ATOU(cp)   (((*(cp) - '0') * 10) + (*((cp) + 1) - '0'))

int
_usr_validate_input(
	int	  flags,
	int	 *err_code,
	char	**err_msg,
	char	**arg1,
	int	 *arg2,
	int	 *ns_code,
	char	 *ns,
	char	 *domain,
	char	 *db_server,
	char	 *username,
	char	 *gcos,
	char	 *sp_passwd,
	char	 *passwd,
	char	 *uid,
	char	 *gid,
	char	 *groups,
	char	 *shell,
	char	 *min,
	char	 *max,
	char	 *warn,
	char	 *inactive,
	char	 *expire,
	char	 *home_server,
	char	 *home_path,
	char	 *home_mode,
	char	 *skel_path,
	char	 *auto_home,
	char	 *mail_server,
	char	 *cred,
	char 	 *cuid,
	char 	 *cusername,
	char	 *home_create,
	char 	 *delete_home,
	char 	 *delete_mbox,
	char	 *root_update,
	char 	 *view
	)
{
	char *sup_groups;
	char *gp;
	int ecode;
	char *a1;
	int stat;
	int i;

	/*
	 * Validate the name service arguments.
	 */

	stat = _usr_ns2code(&ecode,
			&a1,
			ns_code,
			ns);
	if (stat != ADM_SUCCESS) {
		USR_GEN_ERROR(ecode, a1);
	}

	if ((domain != NULL) && (*ns_code == USR_NIS_PLUS)) {
		if (!valid_domainname(domain)) {
			USR_GEN_ERROR(USR_ERR_BADDOMAIN, domain);
		}
	}

	if ((db_server != NULL) && (*ns_code == USR_UFS)) {
		if (!valid_hostname(db_server)) {
			USR_GEN_ERROR(USR_ERR_BADDBSERVER, db_server);
		}
	}

	/*
	 * Validate the user attribute arguments.
	 */

	if (username != NULL) {
		if (!valid_uname(username)) {
			USR_GEN_ERROR(USR_ERR_BADUNAME, username);
		}
	}

	if (gcos != NULL) {
		if (!valid_gcos(gcos)) {
			USR_GEN_ERROR(USR_ERR_BADGCOS, gcos);
		}
	}

	if (uid != NULL) {
		if (!valid_uid(uid)) {
			USR_GEN_ERROR(USR_ERR_BADUID, uid);
		}
	}

	if (gid != NULL) {
		if ((!valid_gid(gid)) && (!valid_gname(gid))) {
			USR_GEN_ERROR(USR_ERR_BADGID, gid);
		}
	}

	if (sp_passwd != NULL) {
		if ((strcmp(sp_passwd, USR_VAL_PASSWD_BLANK) != 0) &&
		    (strcmp(sp_passwd, USR_VAL_PASSWD_NONE) != 0) &&
		    (strcmp(sp_passwd, USR_VAL_PASSWD_LOCKED) != 0)) {
			USR_GEN_ERROR(USR_ERR_BADSPPASSWD, sp_passwd);
		}
	}

	if (groups != NULL) {
		sup_groups = strdup(groups);
		gp = strtok(sup_groups, USR_GROUP_SEPS);
		while (gp != NULL) {
			if ((!valid_gid(gp)) && (!valid_gname(gp))) {
				USR_GEN_ERROR(USR_ERR_BADGNAME, gp);
			}
			gp = strtok(NULL, USR_GROUP_SEPS);
		}
	}

	if (shell != NULL) {
		if (!valid_shell(shell)) {
			USR_GEN_ERROR(USR_ERR_BADSHELL, shell);
		}
	}

	if (min != NULL) {
		if ((strcmp(min, USR_VAL_NONE) != 0) &&
		    (!valid_int(min))) {
			USR_GEN_ERROR(USR_ERR_BADMIN, min);
		}
	}

	if (max != NULL) {
		if ((strcmp(max, USR_VAL_NONE) != 0) &&
		    (!valid_int(max))) {
			USR_GEN_ERROR(USR_ERR_BADMAX, max);
		}
	}

	if (warn != NULL) {
		if ((strcmp(warn, USR_VAL_NONE) != 0) &&
		    (!valid_int(warn))) {
			USR_GEN_ERROR(USR_ERR_BADWARN, warn);
		}
	}

	if (inactive != NULL) {
		if ((strcmp(inactive, USR_VAL_NONE) != 0) &&
		    (!valid_int(inactive))) {
			USR_GEN_ERROR(USR_ERR_BADINACTIVE, inactive);
		}
	}

	if (expire != NULL) {
		if (strcmp(expire, USR_VAL_NONE) != 0) {
			for (i = 0; expire[i] != NULL; i++) {
			    if (!isdigit((int)expire[i])) {
				USR_GEN_ERROR(USR_ERR_BADEXPIRE, expire);
			    }
			}
			if ((i != 8) ||
			    (_USR_2ATOU(expire) < 1) ||
			    (_USR_2ATOU((char *)(expire + 2)) < 1) ||
			    (atoi((char *)(expire + 4)) < 1970)) {
				USR_GEN_ERROR(USR_ERR_BADEXPIRE, expire);
			}
		}
	}

	if (ZSTRCMP(home_server, "") > 0) {
		if (!valid_hostname(home_server)) {
			USR_GEN_ERROR(USR_ERR_BADHOMESERVER, home_server);
		}
	}

	if (home_path != NULL) {
		if (!valid_home_path(home_path)) {
			USR_GEN_ERROR(USR_ERR_BADHOMEPATH, home_path);
		}
	}

	if (home_mode != NULL) {
		if (!valid_int(home_mode)) {
			USR_GEN_ERROR(USR_ERR_BADHOMEMODE, home_mode);
		}
	}

	if (skel_path != NULL) {
		if (!valid_path(skel_path)) {
			USR_GEN_ERROR(USR_ERR_BADSKELPATH, skel_path);
		}
	}

	if (auto_home != NULL) {
		if ((strcmp(auto_home, USR_VAL_YES) != 0) &&
		    (strcmp(auto_home, USR_VAL_NO) != 0)) {
			USR_GEN_ERROR(USR_ERR_BADAUTOHOME, auto_home);
		}
	}

	if (mail_server != NULL) {
		if ((ZSTRCMP(mail_server, USR_VAL_NONE) != 0) &&
		    (!valid_hostname(mail_server))) {
			USR_GEN_ERROR(USR_ERR_BADMAILSERVER, mail_server);
		}
	}

	if (cred != NULL) {
		if ((strcmp(cred, USR_VAL_YES) != 0) &&
		    (strcmp(cred, USR_VAL_NO) != 0)) {
			USR_GEN_ERROR(USR_ERR_BADCRED, cred);
		}
	}

	/* Validate existing user specification arguments */

	if (cuid != NULL) {
		if (!valid_uid(cuid)) {
			USR_GEN_ERROR(USR_ERR_BADCUID, cuid);
		}
	}

	if (cusername != NULL) {
		if (!valid_uname(cusername)) {
			USR_GEN_ERROR(USR_ERR_BADCUNAME, cusername);
		}
	}

	/* Validate flag arguments */

	if (home_create != NULL) {
		if ((strcmp(home_create, USR_VAL_YES) != 0) &&
		    (strcmp(home_create, USR_VAL_NO) != 0)) {
			USR_GEN_ERROR(USR_ERR_BADHOMECREATE, home_create);
		}
	}

	if (delete_home != NULL) {
		if ((strcmp(delete_home, USR_VAL_YES) != 0) &&
		    (strcmp(delete_home, USR_VAL_NO) != 0)) {
			USR_GEN_ERROR(USR_ERR_BADDELHOME, delete_home);
		}
	}

	if (delete_mbox != NULL) {
		if ((strcmp(delete_mbox, USR_VAL_YES) != 0) &&
		    (strcmp(delete_mbox, USR_VAL_NO) != 0)) {
			USR_GEN_ERROR(USR_ERR_BADDELMBOX, delete_mbox);
		}
	}

	if (root_update != NULL) {
		if ((strcmp(root_update, USR_VAL_YES) != 0) &&
		    (strcmp(root_update, USR_VAL_NO) != 0)) {
			USR_GEN_ERROR(USR_ERR_BADROOTUPDATE, root_update);
		}
	}

	if (view != NULL) {
		if ((strcmp(view, USR_VAL_VIEW_BASIC) != 0) &&
		    (strcmp(view, USR_VAL_VIEW_MINIMAL) != 0) &&
		    (strcmp(view, USR_VAL_VIEW_ALL) != 0)) {
			USR_GEN_ERROR(USR_ERR_BADVIEW, view);
		}
	}

	/* Check for required arguments */

	if ((ZSTRCMP(home_path, USR_VAL_NONE) > 0) &&
	    ((ZSTRCMP(auto_home, USR_VAL_YES) == 0) ||
	     (ZSTRCMP(home_create, USR_VAL_YES) == 0))) {
		if (ZSTRCMP(home_server, "") <= 0) {
			USR_GEN_ERROR(USR_ERR_REQHOMESERVER, NULL);
		}
	}

	if ((flags & (USR_FSCOPE_REQ | USR_LSCOPE_REQ)) != 0) {
		if (*ns_code == USR_UNSPECIFIED) {
			USR_GEN_ERROR(USR_ERR_REQNS, USR_NS_PAR);
		}
		if ((*ns_code == USR_UFS) && (db_server == NULL)) {
			USR_GEN_ERROR(USR_ERR_REQDBSERVER, USR_DB_SERVER_PAR);
		}
		if ((*ns_code == USR_NIS_PLUS) && (domain == NULL)) {
			USR_GEN_ERROR(USR_ERR_REQDOMAIN, USR_DOMAIN_PAR);
		}
	}

	if ((flags & USR_LSCOPE_REQ) != 0) {
		if (*ns_code == USR_NIS) {
			USR_GEN_ERROR(USR_ERR_NAPNS, ns);
		}
	}

	if ((flags & USR_CID_REQ) != 0) {
		if ((cuid == NULL) && (cusername == NULL)) {
			USR_GEN_ERROR(USR_ERR_REQCID, USR_CURR_UID_PAR ", "
						      USR_CURR_USERNAME_PAR);
		}
	}

	if ((flags & USR_NID_REQ) != 0) {
		if ((username == NULL) ||
		    (gcos == NULL) ||
		    ((passwd == NULL) && (sp_passwd == NULL))) {
			USR_GEN_ERROR(USR_ERR_REQNID, USR_USERNAME_PAR ", "
						      USR_UID_PAR ", "
						      USR_GCOS_PAR ", "
						      USR_NORMAL_PASSWD_PAR ", "
						      USR_SPECIAL_PASSWD_PAR);
		}
	}

	return(ADM_SUCCESS);
}

/*
 * _USR_SUPPLY_DEFAULTS:
 *
 *	Supply defaults for any missing argument values for which defaults
 *	can be supplied.  A missing argument is indicated by a pointer
 *	to a NULL value.  The NULL value is replaced by a pointer to the
 *	default value.
 */

#define _USR_CSET_DEFAULT(attr_pp, attr_val)			\
								\
		if ((attr_pp != NULL) && (*attr_pp == NULL)) {	\
			*attr_pp = attr_val;			\
		}

int
_usr_supply_defaults(
	int	 ns_code,
	char	  *def_view,
	char	 **ns,
	char	 **domain,
	char	 **db_server,
	char	 **username,
	char	 **gcos,
	char	 **sp_passwd,
	char	 **passwd,
	char	 **uid,
	char	 **gid,
	char	 **groups,
	char	 **shell,
	char	 **min,
	char	 **max,
	char	 **warn,
	char	 **inactive,
	char	 **expire,
	char	 **home_server,
	char	 **home_path,
	char	 **home_mode,
	char	 **skel_path,
	char	 **auto_home,
	char	 **mail_server,
	char	 **cred,
	char 	 **cuid,
	char 	 **cusername,
	char	 **home_create,
	char 	 **delete_home,
	char 	 **delete_mbox,
	char	 **root_update,
	char 	 **view
	)
{
	_USR_CSET_DEFAULT(gid,         USR_DEF_GID);
	_USR_CSET_DEFAULT(groups,      USR_DEF_GROUPS);
	_USR_CSET_DEFAULT(shell,       USR_DEF_SHELL);
	_USR_CSET_DEFAULT(min,         USR_DEF_MIN);
	_USR_CSET_DEFAULT(max,         USR_DEF_MAX);
	_USR_CSET_DEFAULT(warn,        USR_DEF_WARN);
	_USR_CSET_DEFAULT(inactive,    USR_DEF_INACTIVE);
	_USR_CSET_DEFAULT(expire,      USR_DEF_EXPIRE);
	_USR_CSET_DEFAULT(home_mode,   USR_DEF_HOME_MODE);
	_USR_CSET_DEFAULT(skel_path,   USR_DEF_SKEL_PATH);
	_USR_CSET_DEFAULT(auto_home,   USR_DEF_AUTO_HOME);
	_USR_CSET_DEFAULT(home_create, USR_DEF_HOME_CREATE);
	_USR_CSET_DEFAULT(delete_home, USR_DEF_DELETE_HOME);
	_USR_CSET_DEFAULT(delete_mbox, USR_DEF_DELETE_MBOX);
	_USR_CSET_DEFAULT(root_update, USR_DEF_ROOT_UPDATE);
	_USR_CSET_DEFAULT(view,        def_view);

	if ((passwd != NULL) && (sp_passwd != NULL)) {
		if ((*passwd == NULL) && (*sp_passwd == NULL)) {
			*sp_passwd = USR_DEF_PASSWD;
		}
	}

	if ((home_server != NULL) && (*home_server == NULL)) {
		if (ns_code == USR_UFS) {
			*home_server = *db_server;
		}
	}

	if ((home_path != NULL) && (*home_path == NULL) && (username != NULL)) {
		*home_path = malloc(sizeof(USR_DEF_HOME_PREFIX) +
				    strlen(*username) + 1);
		strcpy(*home_path, USR_DEF_HOME_PREFIX);
		strcpy((*home_path) + sizeof(USR_DEF_HOME_PREFIX) - 1, *username);
	}

	if ((mail_server != NULL) && (*mail_server == NULL)) {
		if (home_path != NULL) {
			if (ZSTRCMP(*home_path, USR_VAL_NONE) == 0) {
				if (ns_code == USR_UFS) {
					*mail_server = *db_server;
				}
			} else {
				*mail_server = *home_server;
			}
		}
	}

	if (ns_code == USR_NIS_PLUS) {
		_USR_CSET_DEFAULT(cred, USR_DEF_CRED);
	}

	return(ADM_SUCCESS);
}

/*
 * _USR_GEN_CRED:
 *
 *	Generate the NIS+ principle name and netname for a user.
 */

int
_usr_gen_cred(
	int *err,
	char *cname,
	char *netname,
	char *username,
	char *uid,
	char *domain
	)
{
	char *ip;
	char *op;

	/* Generate NIS+ principle name */

	for (ip = username, op = cname; *ip != NULL; ip++, op++) *op = *ip;
	*op++ = USR_DOT;
	for (ip = domain; *ip != NULL; ip++, op++) *op = *ip;
	if (*(op - 1) != USR_DOT) *op++ = USR_DOT;
	*op++ = NULL;

	/* Generate netname */

	for (ip = _USR_NETNAME_PREFIX, op = netname; *ip != NULL; ip++, op++)
		*op = *ip;
	for (ip = uid; *ip != NULL; ip++, op++) *op = *ip;
	for (ip = _USR_NETNAME_DOMAINSEP; *ip != NULL; ip++, op++) *op = *ip;
	for (ip = domain; *ip != NULL; ip++, op++) *op = *ip;
	*op = NULL;
	while ((op > netname) && (*(op - 1) == USR_DOT)) *(--op) = NULL;

	return(ADM_SUCCESS);
}

/*
 * _USR_ENCRPYT_PASSWORD:
 *
 *	Encrypt a user password.
 */

int
_usr_encrypt_password(
	char *sp_passwd,
	char *passwd,
	char *epasswd
	)
{
	time_t salt;
	char saltc[2];
	char *e_pw;
	int i;
	int m;

	if (ZSTRCMP(sp_passwd, "") >= 0) {
		ZSTRCPY(epasswd, sp_passwd);
	} else if (ZSTRCMP(passwd, "") > 0) {
		time((time_t *)&salt);
		salt += (long)getpid();
		saltc[0] = salt & 077;
		saltc[1] = (salt >> 6) & 077;
		for (i = 0; i < 2; i++) {
			m = saltc[i] + '.';
			if (m > '9') m += 7;
			if (m > 'Z') m += 6;
			saltc[i] = m;
		}
		e_pw = crypt(passwd, saltc);
		strcpy(epasswd, e_pw);
	} else {
		ZSTRCPY(epasswd, passwd);
	}

	return(ADM_SUCCESS);
}

/*
 * _USR_TODAYDAYS:
 *
 *	Return today's date in number of days since 01-January-1970 UTC.
 */

int
_usr_todaydays(
	int *err,
	char *ndays
	)
{
	time_t nsecs;
	u_int days;

	/* Get number of seconds since 01-January-1970 UTC */

	nsecs = time(NULL);
	if (nsecs == (time_t)-1) {
		*err = errno;
		return(ADM_FAILURE);
	}

	/* Days = Seconds / Seconds-per-Day */

	days = nsecs / DAY;
	_usr_u2a(days, -1, ndays);

	return(ADM_SUCCESS);
}

/*
 * _USR_DATE2DAYS:
 *
 *	Convert a date specified in the form DDMMYYYY to the
 *	number of days since 01-January-1970 UTC.
 */

int
_usr_date2days(
	int *err,
	char *cdate,
	char *ndays
	)
{
	u_int days;
	struct tm tm_cdate;
	time_t nsecs;

	/* Convert date to number of seconds since 01-Jan-1970 UTC */

	tm_cdate.tm_sec  = 1;
	tm_cdate.tm_min  = 0;
	tm_cdate.tm_hour = 0;
	tm_cdate.tm_mday = _USR_2ATOU(cdate);
	tm_cdate.tm_mon  = _USR_2ATOU(cdate + 2) - 1;
	tm_cdate.tm_year = ((_USR_2ATOU(cdate + 4) * 100)
			 +   _USR_2ATOU(cdate + 6))
			 - 1900;
	tm_cdate.tm_isdst = -1;

	nsecs = mktime(&tm_cdate);
	if (nsecs == (time_t) -1) {
		*err = errno;
		return(-1);
	}

	/* Days = Seconds / Seconds-per-Day */

	days = nsecs / DAY;
	_usr_u2a(days, -1, ndays);

	return(days);
}

/*
 * _USR_DAYS2DATE
 *
 *	Convert a date specified in number of days since 01-January-1970
 *	to the form DDMMYYYY.
 */

int
_usr_days2date(
	int *err,
	char *ndays,
	char *cdate
	)
{
	int days;
	char *ptr;
	struct tm *tm_p;
	time_t nsecs;

	tzset();

	days = strtol(ndays, &ptr, 10);
	if ((ptr == ndays) || (*ptr != NULL)) {
		*err = 0;
		return(-1);
	}

	/* Convert days to number of seconds since 01-Jan-1970. *
	/* Correct for timezone offset from GMT. */

	nsecs = (days * DAY) + 1;
	if (timezone < 0) {
		nsecs += DAY;
	}
	nsecs += timezone;

	/* Generate local date */

	tm_p = localtime(&nsecs);
	if (tm_p == NULL) {
		*err = errno;
		return(-1);
	}

	_usr_u2a(tm_p->tm_mday,        2, cdate);
	_usr_u2a(tm_p->tm_mon + 1,     2, (char *)(cdate + 2));
	_usr_u2a(tm_p->tm_year + 1900, 4, (char *)(cdate + 4));

	return(days);
}

#endif	/* !_ADMUSR_IMPL_C */

