/*
 * Copyright (c) 1992 Sun Microsystems, Inc.
 */

/*
 * nispasswd.c
 *
 * Modify or view fields in the NIS+ password table (modify
 * password, login shell, home dir or gecos field or
 * view aging information).
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/param.h>
#include <time.h>
#include <rpc/rpc.h>
#include <rpcsvc/nis.h>
#include <pwd.h>
#include <shadow.h>
#include <errno.h>
#include <string.h>
#include <ctype.h>
#include <rpc/key_prot.h>
#include <unistd.h>
#include <nsswitch.h>
#include <sys/signal.h>


#define	PASSTABLE	"passwd.org_dir"
#define	PASSTABLELEN 14
#define	PKTABLE	"cred.org_dir"
#define	PKTABLELEN 12

#define	MINLENGTH	6	/* minimum length for passwords */
/* flags  indicate password attributes to be modified */

#define	F_PASS 0x100	/* change user's password */
#define	F_SHELL 0x200	/* change user's shell */
#define	F_GCOS 0x400	/* change user's full name */
#define	F_HOME 0x800	/* change user's home directory */

#define	F_LCK 0x001		/* lock user's password  */
#define	F_EXP 0x002		/* expire the user password */
#define	F_MIN 0x004
			/* set min field -- min # of days before change */
#define	F_MAX 0x008		/* set max field -- # of days passwd is valid */
#define	F_WARN 0x010	/* warn user to change passwd */

#define	F_DISP 0x020	/* display password attributes */
#define	F_ALL 0x040		/* display password attributes for all users */

#define	F_NONAGE	(F_PASS | F_SHELL | F_GCOS | F_HOME)
#define	F_AGE		(F_LCK | F_EXP | F_MIN | F_MAX | F_WARN)
#define	F_DISPALL	(F_DISP | F_ALL)
#define	F_MODIFY	(F_AGE | F_NONAGE)

/* exit  codes */
#define	SUCCESS	0	/* succeeded */
#define	NOPERM	1	/* No permission */
#define	BADOPT	2	/* Invalid combination of options */
#define	NISERR	3	/* Unexpected failure. NIS+ passwd table unchanged */
#define	NOTABLE	4	/* NIS+ passwd table missing */
#define	NISBUSY	5	/* NIS+ is busy. Try again later */
#define	BADARG	6	/* Invalid argument to option */
#define	BADAGE	7	/* Aging is disabled  */

/* define error messages */
#define	MSG_NP	"Permission denied"
#define	MSG_BS	"Invalid combination of options"
#define	MSG_FE	"Unexpected failure. NIS+ passwd table unchanged."
#define	MSG_FF	"Unexpected failure. NIS+ passwd table missing."
#define	MSG_FB	"NIS+ passwd table busy. Try again later."
#define	MSG_NV  "Invalid argument to option"
#define	MSG_AD	"Password aging is disabled"


#define	NUMCP	13	/* number of characters for valid password */

/* print password status */

#define	PRT_PWD(pwdp)	{\
	if (*pwdp == NULL) \
		fprintf(stdout, "NP  "); \
	else if ((int)strlen(pwdp) < NUMCP) \
		(void) fprintf(stdout, "LK  "); \
	else\
		(void) fprintf(stdout, "PS  "); \
}

#define	PRT_AGE(sp)	{\
	if (sp->sp_max != -1) { \
		if (sp->sp_lstchg) {\
			lstchg = sp->sp_lstchg * DAY; \
			tmp = gmtime(&lstchg); \
			(void) fprintf(stdout, "%.2d/%.2d/%.2d  ", \
(tmp->tm_mon + 1), tmp->tm_mday, tmp->tm_year); \
		} else\
			(void) fprintf(stdout, "00/00/00  "); \
		if ((sp->sp_min >= 0) && (sp->sp_warn > 0))\
			(void) fprintf(stdout, "%d  %d  %d ", \
				sp->sp_min, sp->sp_max, sp->sp_warn); \
		else if (sp->sp_min >= 0) \
			(void) fprintf(stdout, "%d  %d  ", \
sp->sp_min, sp->sp_max); \
		else if (sp->sp_warn > 0) \
			(void) fprintf(stdout, "    %d  %d ", \
sp->sp_max, sp->sp_warn); \
		else \
			(void) fprintf(stdout, "    %d  ", sp->sp_max); \
	}\
}

/*
 * This should be the first thing returned from a getloginshell()
 * but too many programs know that it is /bin/sh.
 */
#define	DEFSHELL "/bin/sh"
char	lkstring[] = "*LK*"; /*lock string  to lock user's password*/

char *progname, *username = NULL, *nisdomain = NULL;
int noreencrypt = 0;
int mindays = -1, maxdays = -1, warndays = -1, privileged = 0;

struct nis_result *tres = NULL;	/* passwd.org_dir nis_lookup result */
struct nis_result *passwd_res = NULL;	/* passwd entry nis_list result */
struct nis_result *cred_res = NULL;	/* cred entry nis_list result */

/*
 * Holds the old encrypted secret key obtained from the server.
 */
char curcryptsecret[HEXKEYBYTES+KEYCHECKSUMSIZE+1];
char *newcryptsecret = NULL;

/*
 * XXX: Currently, we rely on getting these functions from
 * the static version of the NIS+ switch backend, libnswnisplus.a.
 * In the future, the name service switch implementation may
 * change and these functions and the Makefile may have to
 * be modified.
 */
extern	struct spwd *nisplus_getspent();
extern	void nisplus_setspent(), nisplus_endspent();

char	*spskip(), *getnewpasswd(), *getloginshell();
char	*getfingerinfo(), *gethomedir();
void	populate_age();

char	*reencrypt_secret();
nis_error	nisplus_getpwinfo(), nisplus_getcredinfo();
nis_error	nis_pwmdfy();
nis_error	update_passwd_at_server(), update_cred_at_server();

int		ckargs();
void	niserrexit(), ck_privilege();

main(argc, argv)
	char *argv[];
{
	char *cp;
	int flags = 0, retval;
	struct passwd newpw;
	struct spwd newsp;
	char oldpass[10], newpass[10];
	int nswerr, i;
	nis_error niserr;

	progname = argv[0];
	nisdomain = nis_local_directory();

	flags = ckargs(argc, argv);

	if (flags & F_ALL)
		exit(display(NULL));

	/*
	 * Find out if the caller owns the NIS+ passwd table and
	 * set the global "privileged" if so. This is not intended
	 * as a measure of security (the server would take care of it
	 * if we tried doing something nasty) but to rule out certain
	 * operations for the non-privileged right away. Also, do a few
	 * sundry things like caching the table object and name.
	 */
	(void) ck_privilege();

	/*
	 * Get the passwd and shadow information for the user from NIS+.
	 * It also sets the global passwd_res.
	 */
	if ((niserr = nisplus_getpwinfo(username)) != NIS_SUCCESS) {
		(void) fprintf(stderr, "%s: %s: unknown user.\n", progname,
			username);
		niserrexit(niserr);
	}

	if (flags & F_DISP)
		exit(display(NIS_RES_OBJECT(passwd_res)));

	/*
	 * Does aging allow the operation ?
	 */
	if (!privileged && (flags & F_MODIFY) &&
		(retval = ck_age(NIS_RES_OBJECT(passwd_res), &flags))
			!= SUCCESS) {
		aexit(retval, MSG_NP);
	}

	if (flags & F_PASS) {
		char tmpcryptsecret[HEXKEYBYTES+KEYCHECKSUMSIZE+1];
		/*
		 * We allow this operation only if we can look up both passwd
		 * and cred table information for the user in the specified
		 * domain. Since we cannot possibly find out and modify all
		 * instances of the password info for the user in various
		 * domains along with the cred info in his/her "home" domain,
		 * we take the approach of always modifying "the" cred info
		 * and "a" passwd info; thereby leaving the door open for
		 * a "stale" passwd entry.  In this case, we
		 * should allow the user to modify password only after
		 * warning about the possible consequences.
		 */
		if (((niserr = nisplus_getcredinfo()) != NIS_SUCCESS) &&
			!privileged) {
			(void) fprintf(stderr, "You do not have secure RPC \
credentials in NIS+ in domain %s\n", nisdomain);
			niserrexit(niserr);
		}
		(void) printf("Changing password for %s on NIS+ server.\n",
			username);
		newsp.sp_pwdp = getnewpasswd(oldpass, newpass);
		memcpy(tmpcryptsecret, curcryptsecret,
				HEXKEYBYTES+KEYCHECKSUMSIZE+1);
		if ((newcryptsecret = reencrypt_secret(tmpcryptsecret,
				oldpass, newpass)) == NULL) {
			char okeybuf[10];
		printf("The Old password you entered does not decrypt\n");
			printf("\tyour secure RPC credentials. In order\n");
		printf("\tto be able to reencrypt these crendentials\n");
			printf("\twith the New password, you must enter:\n");
			(void) strcpy(okeybuf,
				getpass("Old secure RPC password:"));
			if ((newcryptsecret = reencrypt_secret(curcryptsecret,
				okeybuf, newpass)) == NULL) {
			printf("\nThis password does not decrypt secure RPC\n");
		printf("\tcredentials either.. Do you want to go ahead\n");
		printf("\tand only modify the login password and leave\n");
			printf("\tit out of sync with keylogin password ?\n");
				printf("\nRisk the inconsistency ? [Y/N]:");
				fgets(okeybuf, 10, stdin);
				if ((*okeybuf != 'y') && (*okeybuf != 'Y')) {
					printf("Goodbye.\n");
					aexit(NOPERM, "");
				}
				noreencrypt++;
			}
		}
	}

	if (flags & F_GCOS) {
	(void) printf("Changing finger information for %s on NIS+ server.\n",
			username);
		newpw.pw_gecos = getfingerinfo();
	}

	if (flags & F_SHELL) {
		(void) printf("Changing login shell for %s on NIS+ server.\n",
			username);
		newpw.pw_shell = getloginshell();
	}

	if (flags & F_HOME) {
	(void) printf("Changing home directory for %s on NIS+ server.\n",
			username);
		newpw.pw_dir = gethomedir();
	}

	if (flags & F_LCK)
		(void) printf("Locking %s's password entry in NIS+\n",
				username);

	/* Clear the errno. It is set because SIGKILL can not be ignored. */
	for (i = 1; i < NSIG; i++)
		(void) sigset(i, SIG_IGN);

	niserr = update_passwd_at_server(flags, &newpw, &newsp);
	if (niserr != NIS_SUCCESS) {
		(void) fprintf(stderr, "%s: couldn't change password entry \
for %s (rpc call to NIS+ server failed)\n", argv[0], username);
		niserrexit(niserr);
	}

	(void) printf("NIS+ password information changed for %s\n", username);

	if (!(flags & F_PASS) || noreencrypt)
		exit(0);

	/* Update the NIS+ cred table */
	niserr = update_cred_at_server(oldpass, newpass);

	if (niserr != NIS_SUCCESS) {
		(void) fprintf(stdout,
		"\nSERIOUS WARNING: Could not reencrypt NIS+ \
credentials for %s; \n", username);
		(void) fprintf(stdout,
		"\tlogin and keylogin passwords may differ.\n", username);
		(void) fprintf(stdout,
		"\tUse NEW passwd for login and OLD passwd for keylogin.\n");
		(void) fprintf(stdout,
		"\tRecommend using \"%s %s\" again to \n",
			progname, username);
		(void) fprintf(stdout, "\trevert back to the old passwd\n");
		(void) fprintf(stdout,
		"\tOr, do \"nisaddcred des\" for %s with the NEW password\n\n",
			username);
		niserrexit(niserr);
	}
	(void) printf("NIS+ credential information changed for %s\n", username);

	exit(SUCCESS);
}

int
ckargs(argc, argv)
	int argc;
	char **argv;
{
	int c, flags = 0;
	char *char_p;

	while ((c = getopt(argc, argv, "D:ghsdaln:x:w:f")) != EOF) {

		switch (c) {

		case 'D':	/* override the domainname */
			if (!optarg || (int)strlen(optarg)  <= 0) {
				(void) fprintf(stderr,
					"%s\n", progname, MSG_BS);
				usage(BADOPT);
			}
			nisdomain = optarg;
			break;

		case 'g':	/* update finger information */
			if (flags & (F_GCOS | F_DISPALL | F_AGE)) {
				(void) fprintf(stderr, "%s\n", MSG_BS);
				usage(BADOPT);
			}
			flags |= F_GCOS;
			break;

		case 's':	/* change shell */
			if (flags & (F_SHELL | F_DISPALL | F_AGE)) {
				(void) fprintf(stderr, "%s\n", MSG_BS);
				usage(BADOPT);
			}
			flags |= F_SHELL;
			break;

		case 'h':	/* change home diretory */
			if (flags & (F_HOME | F_DISPALL | F_AGE)) {
				(void) fprintf(stderr, "%s\n", MSG_BS);
				usage(BADOPT);
			}
			flags |= F_HOME;
			break;

		case 'd':	/* display password attributes */
			if (flags & (F_DISPALL | F_NONAGE | F_AGE)) {
				(void) fprintf(stderr, "%s\n", MSG_BS);
				usage(BADOPT);
			}
			flags |= F_DISP;
			break;

		case 'a':
			/* display password attributes for all entries */
			if (flags & (F_DISPALL | F_NONAGE | F_AGE)) {
				(void) fprintf(stderr, "%s\n", MSG_BS);
				usage(BADOPT);
			}
			flags |= F_ALL;
			break;

		case 'l':	/* lock password informaton */
			if (flags & (F_LCK | F_NONAGE | F_DISPALL)) {
				(void) fprintf(stderr, "%s\n", MSG_BS);
				usage(BADOPT);
			}
			flags |= F_LCK;
			break;

		case 'n':	/* set minimum field */
			if (flags & (F_MIN | F_NONAGE | F_DISPALL)) {
				(void) fprintf(stderr, "%s\n", MSG_BS);
				usage(BADOPT);
			}
			flags |= F_MIN;
			if ((mindays =
				(int) strtol(optarg, &char_p, 10)) < -1 ||
				*char_p != '\0' || (int)strlen(optarg)  <= 0) {
				(void) fprintf(stderr,
					"%s: %s -n\n", progname, MSG_NV);
				usage(BADOPT);
			}
			break;

		case 'x':	/* set maximum field */
			if (flags & (F_MAX | F_NONAGE | F_DISPALL)) {
				(void) fprintf(stderr, "%s\n", MSG_BS);
				usage(BADOPT);
			}
			flags |= F_MAX;
			if ((maxdays =
				(int) strtol(optarg, &char_p, 10)) < -1 ||
				*char_p != '\0' || (int)strlen(optarg)  <= 0) {
				(void) fprintf(stderr,
					    "%s: %s -x\n", progname, MSG_NV);
				usage(BADOPT);
			}
			break;

		case 'w':	/* set warn field */
			if (flags & (F_WARN | F_NONAGE | F_DISPALL)) {
				(void) fprintf(stderr, "%s\n", MSG_BS);
				usage(BADOPT);
			}
			flags |= F_WARN;
			if ((warndays =
				(int) strtol(optarg, &char_p, 10)) < -1 ||
				*char_p != '\0' || (int)strlen(optarg)  <= 0) {
				(void) fprintf(stderr,
					    "%s: %s -w\n", progname, MSG_NV);
				usage(BADOPT);
			}
			break;

		case 'f':	/* expire password */
			if (flags & (F_EXP | F_NONAGE | F_DISPALL)) {
				(void) fprintf(stderr, "%s\n", MSG_BS);
				usage(BADOPT);
			}
			flags |= F_EXP;
			break;

		case '?':
			/* getopt() printed an error message */
			usage(BADOPT);
		}
	}

	if (!flags)
		flags |= F_PASS;

	/* get user name */
	switch (argc - optind) {

	case 0:
		if (flags & F_AGE) {
			(void) fprintf(stderr,
		"Must specify \"username\" to modify aging info\n");
			usage(BADARG);
		}
		break;

	case 1:		/* user name is provided */
		username = argv[optind];
		break;

	default:		/* too many names or weird error */
		usage(BADARG);
		break;
	}

	if (username == NULL) {
		char *up;

		if (((up = cuserid(NULL)) == NULL) && !(flags & F_ALL)) {
			(void) fprintf(stderr,
				    "%s: you don't have a login name\n",
			    progname);
			(void) fprintf(stderr,
					"\tSpecify \"username\" explicitly\n");
			aexit(NOPERM, "");
		}
		if (!(flags & F_ALL) && (username = strdup(up)) == NULL) {
			/* cuserid gives a static area */
			(void) fprintf(stderr,
				"%s: system (not enough memory) error\n",
			    progname);
			aexit(NISERR, "");
		}
	}
	return (flags);
}

void
ck_privilege(flags)
int	flags;
{
	char    buf[NIS_MAXNAMELEN+1];

	if ((PASSTABLELEN + strlen(nisdomain)) >
		(size_t) NIS_MAXNAMELEN) {
		(void) fprintf(stderr,
			"%s: not enough internal memory\n", progname);
		aexit(NISERR, MSG_FE);
	}

	sprintf(buf, "%s.%s", PASSTABLE, nisdomain);
	if (buf[strlen(buf) - 1] != '.')
		strcat(buf, ".");

	/*
	 * Get the table object using links magic.
	 */
	tres = nis_lookup(buf, FOLLOW_LINKS);
	if (tres->status != NIS_SUCCESS) {
		nis_perror(tres->status, "can't find table");
		aexit(NOTABLE, MSG_FF);
	}

	/*
	 * Make sure it's a table object.
	 */
	if (tres->objects.objects_val[0].zo_data.zo_type != TABLE_OBJ) {
		fprintf(stderr, "%s is not a table !\n",
			tres->objects.objects_val[0].zo_name);
		aexit(NOTABLE, MSG_FF);
	}

	if (strcasecmp(tres->objects.objects_val[0].zo_owner,
			nis_local_principal()) == 0)
		privileged++;
	return;
}

/*
 * Sets the global passwd_res
 */
nis_error
nisplus_getpwinfo(user)
	char *user;
{
	char	buf[NIS_MAXNAMELEN+1];

	if ((9 + strlen(username) + strlen(nisdomain) + PASSTABLELEN) >
		(size_t) NIS_MAXNAMELEN) {
		(void) fprintf(stderr,
			"%s: not enough internal memory\n", progname);
		aexit (NISERR, MSG_FE);
	}

	sprintf(buf, "[name=%s],%s.%s", username, PASSTABLE, nisdomain);
	if (buf[strlen(buf) - 1] != '.')
		strcat(buf, ".");

	/*
	 * We must use an authenticated handle to get the cred
	 * table information for the user we want to modify the
	 * cred info for. If we can't even read that info, we
	 * definitely wouldn't have modify permission. Well..
	 */
	passwd_res = nis_list(buf, USE_DGRAM+FOLLOW_LINKS+FOLLOW_PATH,
		NULL, NULL);
	return (passwd_res->status);
}

/*
 * Sets the global variables, cred_res and curcryptsecret.
 */
nis_error
nisplus_getcredinfo()
{
	char	buf[NIS_MAXNAMELEN+1];

	if ((27 + strlen(username) + 2*strlen(nisdomain) + PKTABLELEN) >
		(size_t) NIS_MAXNAMELEN) {
		(void) fprintf(stderr,
			"%s: not enough internal memory\n", progname);
		aexit (NISERR, MSG_FE);
	}

	sprintf(buf, "[cname=%s.%s,auth_type=DES], %s.%s",
		username, nisdomain, PKTABLE, nisdomain);
	if (buf[strlen(buf) - 1] != '.')
		strcat(buf, ".");

	/*
	 * We must use an authenticated handle to get the cred
	 * table information for the user we want to modify the
	 * cred info for. If we can't even read that info, we
	 * definitely wouldn't have modify permission. Well..
	 */
	cred_res = nis_list(buf, USE_DGRAM+FOLLOW_LINKS+FOLLOW_PATH,
		NULL, NULL);
	if (cred_res->status != NIS_SUCCESS)
		return (cred_res->status);
	strncpy(curcryptsecret, ENTRY_VAL(cred_res->objects.objects_val, 4),
		ENTRY_LEN(cred_res->objects.objects_val, 4));
	return (NIS_SUCCESS);
}

/*
 * update(): updates the NIS+ passwd table.
 * It takes "flag" as an argument to determine which
 * password attributes to modify. It returns 0 for success
 * and  > 0 for failure. It also sets the new aging information
 * in the shadow structure if any args were given to the
 * -x, -n, -w, -f and -l options, if any.
 */

nis_error
update_passwd_at_server(flag, newpw, newsp)
	int flag;
	struct passwd *newpw;
	struct spwd *newsp;
{
	nis_error nerr;

	/*
	 * Obtain the old aging information. And modify, if need be, on top.
	 */
	populate_age(NIS_RES_OBJECT(passwd_res), newsp);

	/*
	 * F_LCK should be checked before F_EXP.
	 * F_EXP clears the sp_lstchg field. We do not
	 * want sp_lstchg field to be set if one execute
	 * passwd -e name or passwd -l name.
	 */

	/*
	 * Lock the password.
	 */

	if (flag & F_LCK) {
		newsp->sp_pwdp = &lkstring[0];
		newsp->sp_lstchg = DAY_NOW;
	}

	/*
	 * Expire password.
	 */

	if (flag & F_EXP)
		newsp->sp_lstchg = (long) 0;

	/*
	 * Set Max age on password.
	 */

	if (flag & F_MAX)  {
		if (!(flag & F_MIN) && newsp->sp_min == -1)
			newsp->sp_min = 0;
		if (maxdays == -1) {	/* turn off aging */
			newsp->sp_min = -1;
			newsp->sp_warn = -1;
		} else if (newsp->sp_max == -1)
			newsp->sp_lstchg = 0;
		newsp->sp_max = maxdays;
	}

	/*
	 * Set Min age on password.
	 */

	if (flag & F_MIN) {
		if (newsp->sp_max == -1 && mindays != -1) {
			(void) fprintf(stderr, "%s\n", MSG_AD);
			return (BADAGE);
		}
		newsp->sp_min = mindays;
	}

	/*
	 * Enable warning mechanism.
	 */

	if (flag & F_WARN) {
		if (newsp->sp_max == -1 && warndays != -1) {
			(void) fprintf(stderr, "%s\n", MSG_AD);
			return (BADAGE);
		}
		newsp->sp_warn = warndays;
	}

	/*
	 * Set appropriate aging if the password is being modified.
	 */

	if (flag & F_PASS)  {
		newsp->sp_lstchg = DAY_NOW;
		if (newsp->sp_max == 0) {   /* turn off aging */
			newsp->sp_max = -1;
			newsp->sp_min = -1;
		}
	}

	/*
	 * Do the real update.
	 */

	nerr = nis_pwmdfy(flag, newpw, newsp);
	return (nerr);
}

/*
 * Update the user's entry in passwd.org_dir.
 */
nis_error
nis_pwmdfy(flags, pw, sp)
	int flags;
	struct passwd *pw;
	struct spwd *sp;
{
	entry_col ecol[8];
	nis_object *eobj;
	nis_result *mres;
	char mname[NIS_MAXNAMELEN];
	char shadow[80];

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof (ecol));

	/*
	 * passwd (col 1)
	 */

	if ((flags & F_PASS) || (flags & F_LCK)) {
		ecol[1].ec_value.ec_value_val = sp->sp_pwdp;
		ecol[1].ec_value.ec_value_len = strlen(sp->sp_pwdp) + 1;
		ecol[1].ec_flags = EN_CRYPT|EN_MODIFIED;

		/* the following code would pick this up */
		flags |= F_AGE;
	}

	/*
	 * gecos (col 4)
	 */

	if (flags & F_GCOS) {
		ecol[4].ec_value.ec_value_val = pw->pw_gecos;
		ecol[4].ec_value.ec_value_len = strlen(pw->pw_gecos) + 1;
		ecol[4].ec_flags = EN_MODIFIED;
	}

	/*
	 * homedir (col 5)
	 */

	if (flags & F_HOME) {
		ecol[5].ec_value.ec_value_val = pw->pw_dir;
		ecol[5].ec_value.ec_value_len = strlen(pw->pw_dir) + 1;
		ecol[5].ec_flags = EN_MODIFIED;
	}

	/*
	 * shell (col 6)
	 */

	if (flags & F_SHELL) {
		ecol[6].ec_value.ec_value_val = pw->pw_shell;
		ecol[6].ec_value.ec_value_len = strlen(pw->pw_shell) + 1;
		ecol[6].ec_flags = EN_MODIFIED;
	}

	/*
	 * shadow (col 7)
	 */

	if (flags & F_AGE) {
		sprintf(shadow, "%ld:%ld:%ld:%ld:%ld:%ld:%lu",
			sp->sp_lstchg,
			sp->sp_min,
			sp->sp_max,
			sp->sp_warn,
			sp->sp_inact,
			sp->sp_expire,
			sp->sp_flag);
		ecol[7].ec_value.ec_value_val = shadow;
		ecol[7].ec_value.ec_value_len = strlen(shadow) + 1;
		ecol[7].ec_flags = EN_CRYPT|EN_MODIFIED;
	}

	/*
	 * build entry based on the one we got back from the server
	 */
	eobj = nis_clone_object(NIS_RES_OBJECT(passwd_res), NULL);
	eobj->EN_data.en_cols.en_cols_val = ecol;
	eobj->EN_data.en_cols.en_cols_len = 8;

	sprintf(mname, "[name=%s],passwd.%s", username,
		NIS_RES_OBJECT(passwd_res)->zo_domain);

	mres = nis_modify_entry(mname, eobj, 0);
	/*
	 * It is possible that we have permission to modify the
	 * encrypted password but not the shadow column in the
	 * NIS+ table. In this case, we should try updating only
	 * the password field and not the aging stuff (lstchg).
	 * With the current NIS+ passwd table format, this would
	 * be the case most of the times.
	 */
	if ((mres->status == NIS_PERMISSION) && (flags & F_PASS)) {
		ecol[7].ec_flags = 0;
		mres = nis_modify_entry(mname, eobj, 0);
		if (mres->status == NIS_SUCCESS) {
			printf("WARNING: Could not update aging information \
associated with the password.\n");
			printf("\tUpdated only the password\n");
		}
	}
	return (mres->status);
}

/*
 * Update the user's secretkey in cred.org_dir table.
 */

nis_error
update_cred_at_server(oldpass, newpass)
	char *oldpass, *newpass;
{
	entry_col ecol[5];
	nis_object *eobj;
	nis_result *mres;
	char mname[NIS_MAXNAMELEN];

	/*
	 * clear column data
	 */
	memset((char*)ecol, 0, sizeof (ecol));

	if (!cred_res || !cred_res->objects.objects_val)
		return (NIS_PERMISSION);

	/*
	 * secretkey (col 4)
	 */

	ecol[4].ec_value.ec_value_val = newcryptsecret;
	ecol[4].ec_value.ec_value_len = strlen(newcryptsecret) + 1;
	ecol[4].ec_flags = EN_MODIFIED|EN_CRYPT;

	/*
	 * build entry based on the one we got back from the server
	 */
	eobj = nis_clone_object(NIS_RES_OBJECT(cred_res), NULL);
	eobj->EN_data.en_cols.en_cols_val = ecol;
	eobj->EN_data.en_cols.en_cols_len = 5;

	/*
	 * Now, if one were stupid enough to run nispasswd as/for root
	 * on some machine, it would have looked up and modified
	 * the password entry for "root" in passwd.org_dir. Now,
	 * should we really apply this new password to the cred
	 * entry for "<machinename>.<domainname>" ?
	 *
	 * POLICY: NO. We have no way of identifying a root user in
	 * NIS+ passwd table for each root@machinename. We do not
	 * allow the one password for [name=root], passwd.org_dir
	 * to apply to all "<machinename>.<domainname>" principals.
	 * If somebody let a root entry in passwd table, it probably
	 * has modify permissions for a distinguished NIS+ principal
	 * which we let be associated only with NIS+ principal
	 * root.<domainname>. Does this make any sense ?
	 */
	sprintf(mname, "[cname=%s.%s,auth_type=DES],cred.%s", username,
		nisdomain, NIS_RES_OBJECT(passwd_res)->zo_domain);

	mres = nis_modify_entry(mname, eobj, 0);
	return (mres->status);
}

/*
 * Return reencrypted secret key.
 */
char *
reencrypt_secret(oldsecret, oldpass, newpass)
	char *oldsecret, *oldpass, *newpass;
{
	static char crypt[HEXKEYBYTES + KEYCHECKSUMSIZE + 1];

	if (xdecrypt(oldsecret, oldpass) == 0)
		return (NULL); /* cbc_crypt failed */

	if (memcmp(oldsecret, &(oldsecret[HEXKEYBYTES]), KEYCHECKSUMSIZE) != 0)
		return (NULL); /* didn't really decrypt */

	memcpy(crypt, oldsecret, HEXKEYBYTES);
	memcpy(crypt + HEXKEYBYTES, oldsecret, KEYCHECKSUMSIZE);
	crypt[HEXKEYBYTES + KEYCHECKSUMSIZE] = 0;

	if (xencrypt(crypt, newpass) == 0)
		return (NULL); /* cbc_crypt encryption failed */

	return (crypt);
}

char *
getnewpasswd(oldpass, newpass)
	char *oldpass, *newpass; /* populate and pass back */
{
	char saltc[2];
	long salt;
	int i, j, k, insist = 0, count = 0, flags, tmpflag;
	int c, pwlen, opwlen;
	static char pwbuf[10], opwbuf[10], rebuf[10];
	char *_crypt(), *pw, *p, *o, *pswd;

	/*
	 * passwd (col 1)
	 */
	p = ENTRY_VAL(NIS_RES_OBJECT(passwd_res), 1);

	(void) strcpy(opwbuf, getpass("Old login password:"));
	opwlen = (int)strlen(opwbuf);
	pw = _crypt(opwbuf, p);
	/*
	 * At this poing only check if the password matches the
	 * one in passwd table. If it doesn't, don't even bother
	 * about seeing if it can decrypt the secretkey in cred table.
	 */
	if ((strcmp(pw, p) != 0)) {
		(void) printf("Sorry.\n");
		aexit(NOPERM, MSG_NP);
	} else
		strcpy(oldpass, opwbuf);

tryagn:
	if (insist >= 3) {
		/* three chances to meet triviality standard */
		(void) fprintf(stderr,
			"Too many failures - try later\n", progname);
		aexit(NOPERM, MSG_NP);
	}
	(void) strcpy(pwbuf, getpass("New password:"));
	pwlen = (int)strlen(pwbuf);
	if (pwlen == 0) {
		(void) printf("Password unchanged.\n");
		aexit(NOPERM, "");
	}


	/* Make sure new password is long enough */

	if (!privileged && (pwlen < MINLENGTH)) {
		(void) fprintf(stderr,
	"Password is too short - must be at least MINLENGTH characters\n");
		insist++;
		goto tryagn;
	}

	/* Check the circular shift of the logonid */

	if (!privileged && circ(username, pwbuf)) {
		(void) fprintf(stderr,
			"Password cannot be circular shift of logonid\n");
		insist++;
		goto tryagn;
	}

	/* Insure passwords contain at least two alpha characters */
	/* and one numeric or special character */

	flags = 0;
	tmpflag = 0;
	p = pwbuf;
	if (!privileged) {
		while (c = *p++) {
			if (isalpha(c) && tmpflag)
				    flags |= 1;
			else if (isalpha(c) && !tmpflag) {
				flags |= 2;
				tmpflag = 1;
			} else if (isdigit(c))
				flags |= 4;
			else
				flags |= 8;
		}

		/*
		 *	7 = lca, lca, num
		 *	7 = lca, uca, num
		 *	7 = uca, uca, num
		 *	11 = lca, lca, spec
		 *	11 = lca, uca, spec
		 *	11 = uca, uca, spec
		 *	15 = spec, num, alpha, alpha
		 */

		if (flags != 7 && flags != 11 && flags != 15) {
			(void) fprintf(stderr,
		"must contain at least two alphabetic characters and\n");
			(void) fprintf(stderr,
		"least one numeric or special character.\n");
			insist++;
			goto tryagn;
		}
		p = pwbuf;
		o = opwbuf;
		if (pwlen >= opwlen) {
			i = pwlen;
			k = pwlen - opwlen;
		} else {
			i = opwlen;
			k = opwlen - pwlen;
		}
		for (j = 1; j  <= i; j++)
			if (*p++ != *o++)
				k++;
		if (k  <  3) {
			(void) fprintf(stderr,
	"Passwords must differ by at least 3 positions\n");
			insist++;
			goto tryagn;
		}
	}

	/* Ensure password was typed correctly, user gets three chances */

	if ((pswd = getpass("Re-enter new  password:")) == NULL) {
		(void) fprintf(stderr, "Sorry.\n");
		aexit(NOPERM, "");
	} else {
		(void) strcpy (rebuf, pswd);
	}
	if (strcmp (rebuf, pwbuf)) {
		if (++count > 2) {
			(void) fprintf(stderr,
				"%s: Too many tries; try again later\n",
				progname);
			aexit(NOPERM, "");
		} else
			(void) fprintf(stderr,
				"They don't match; try again.\n");
		goto tryagn;
	}

	/* Construct salt, then encrypt the new password */

	(void) time((time_t *)&salt);
	salt += (long)getpid();

	saltc[0] = salt & 077;
	saltc[1] = (salt >> 6) & 077;
	for (i = 0; i < 2; i++) {
		c = saltc[i] + '.';
		if (c > '9') c += 7;
		if (c > 'Z') c += 6;
		saltc[i] = c;
	}
	strcpy(newpass, pwbuf);
	return (_crypt(pwbuf, saltc));
}

circ(s, t)
	char *s, *t;
{
	char c, *p, *o, *r, buff[25], ubuff[25], pubuff[25];
	int i, j, k, l, m;

	m = 2;
	i = (int)strlen(s);
	o = &ubuff[0];
	for (p = s; c = *p++; *o++ = c)
		if (islower(c))
			    c = toupper(c);
	*o = '\0';
	o = &pubuff[0];
	for (p = t; c = *p++; *o++ = c)
		if (islower(c))
			c = toupper(c);

	*o = '\0';

	p = &ubuff[0];
	while (m--) {
		for (k = 0; k  <=  i; k++) {
			c = *p++;
			o = p;
			l = i;
			r = &buff[0];
			while (--l)
				*r++ = *o++;
			*r++ = c;
			*r = '\0';
			p = &buff[0];
			if (strcmp(p, pubuff) == 0)
				return (1);
		}
		p = p + i;
		r = &ubuff[0];
		j = i;
		while (j--)
			*--p = *r++;
	}
	return (SUCCESS);
}


/*
 * ck_age():  Check password aging information to verify that
 * user is authorized to change password.
 * Note that this is at best "fake security". The server can only
 * enforce the owner's access rights and not the aging info. Somebody
 * could as well make an appropriate RPC call to the server and do
 * something this routine does not allow.
 */

int
ck_age(nobj, flagp)
	nis_object *nobj;
	int *flagp;
{
	long now;
	struct spwd sp;

	populate_age(nobj, &sp);

	/* aging on and password has been changed before */
	if (sp.sp_max != -1 && sp.sp_lstchg != 0) {
		now  =  DAY_NOW;
		if (sp.sp_lstchg <= now) {
			if (!privileged &&
				(now < sp.sp_lstchg  + sp.sp_min)) {
				(void) fprintf(stderr,
		"%s:  Sorry: < %ld days since the last change\n",
		progname, sp.sp_min);
				return (NOPERM);
			}
			if (sp.sp_min > sp.sp_max && !privileged) {
				(void) fprintf(stderr,
		"%s: You may not change this password\n", progname);
				return (NOPERM);
			}
		}
	/*
	 * password hasn't been set or expired
	 * but aging allows it; go for it !
	 */
	} else if (sp.sp_lstchg == 0 && sp.sp_max > 0 ||
				sp.sp_min > 0) {
			return (SUCCESS);
	}
	/*
	 * else {
	 * Aging is not turned on and the password may or may
	 * not have been set before. Would like to enforce the
	 * default aging values which turn out to be "no aging".
	 */
	return (SUCCESS);
}


#define	STRSIZE	100

char *
getloginshell()
{
	static char newshell[STRSIZE];
	char *cp, *valid, *getusershell(), *oldshell;

	/*
	 * shell (col 6)
	 */
	oldshell = ENTRY_VAL(NIS_RES_OBJECT(passwd_res), 6);

	if (oldshell == 0 || *oldshell == '\0')
		oldshell = DEFSHELL;
	if (!privileged) {
		for (valid = getusershell(); valid; valid = getusershell())
			if (strcmp(oldshell, valid) == 0)
				break;
		if (valid == NULL) {
			(void) printf("Cannot change from \
restricted shell %s\n", oldshell);
			aexit(NOPERM, MSG_NP);
		}
	}
	(void) printf("Old shell: %s\nNew shell: ", oldshell);
	(void) fgets(newshell, sizeof (newshell) - 1, stdin);
	cp = strchr(newshell, '\n');
	if (cp)
		*cp = '\0';
	if (newshell[0] == '\0' || strcmp(newshell, oldshell) == 0) {
		(void) printf("Login shell unchanged.\n");
		aexit(NOPERM, "");
	}
	/*
	 * Allow user to give shell name w/o preceding pathname.
	 */
	if (privileged) {
		valid = newshell;
	} else {
		setusershell();
		/*
		 * XXX:
		 * Keep in mind that, for whatever this validation is worth,
		 * a root on a machine can edit /etc/shells and get any shell
		 * accepted as a valid shell in the NIS+ table.
		 */
		for (valid = getusershell(); valid; valid = getusershell()) {
			if (newshell[0] == '/') {
				cp = valid;
			} else {
				cp = strrchr(valid, '/');
				if (cp == 0)
					cp = valid;
				else
					cp++;
			}
			if (strcmp(newshell, cp) == 0)
				break;
		}
	}
	if (valid == 0) {
		(void) printf("%s is unacceptable as a new shell.\n",
		    newshell);
		aexit(NOPERM, MSG_NP);
	}
	if (access(valid, X_OK) < 0) {
		(void) fprintf(stderr,
			"warning: %s is unavailable on this machine.\n", valid);
	}
	return (valid);
}

/*
 * Get name.
 */
char *
getfingerinfo()
{
	char in_str[STRSIZE];
	static char answer[4*STRSIZE];
	char *old_gecos;

	/*
	 * gecos (col 4)
	 */
	old_gecos = ENTRY_VAL(NIS_RES_OBJECT(passwd_res), 4);

	answer[0] = '\0';
	(void) printf("Default values are printed inside of '[]'.\n");
	(void) printf("To accept the default, type <return>.\n");
	(void) printf("To have a blank entry, type the word 'none'.\n");
	/*
	 * Get name.
	 */
	do {
		(void) printf("\nName [%s]: ", old_gecos);
		(void) fgets(in_str, STRSIZE, stdin);
		if (special_case(in_str, old_gecos))
			break;
	} while (illegal_input(in_str));
	(void) strcpy(answer, in_str);
	if (strcmp(answer, old_gecos) == 0) {
		(void) printf("Finger information unchanged.\n");
		aexit(NOPERM, "");
	}
	return (answer);
}

/*
 * Get Home Dir.
 */
char *
gethomedir()
{
	char in_str[STRSIZE];
	static char answer[4*STRSIZE];
	char *olddir;

	/*
	 * homedir (col 5)
	 */
	olddir = ENTRY_VAL(NIS_RES_OBJECT(passwd_res), 5);

	answer[0] = '\0';
	(void) printf("Default values are printed inside of '[]'.\n");
	(void) printf("To accept the default, type <return>.\n");
	(void) printf("To have a blank entry, type the word 'none'.\n");
	do {
		(void) printf("\nHome Directory [%s]: ", olddir);
		(void) fgets(in_str, STRSIZE, stdin);
		if (special_case(in_str, olddir))
			break;
	} while (illegal_input(in_str));
	(void) strcpy(answer, in_str);
	if (strcmp(answer, olddir) == 0) {
		(void) printf("Homedir information unchanged.\n");
		aexit(NOPERM, "");
	}
	return (answer);
}

/*
 * Prints an error message if a ':' or a newline is found in the string.
 * A message is also printed if the input string is too long.
 * The password sources use :'s as seperators, and are not allowed in the "gcos"
 * field.  Newlines serve as delimiters between users in the password source,
 * and so, those too, are checked for.  (I don't think that it is possible to
 * type them in, but better safe than sorry)
 *
 * Returns '1' if a colon or newline is found or the input line is too long.
 */
illegal_input(input_str)
	char *input_str;
{
	char *ptr;
	int error_flag = 0;
	int length = (int)strlen(input_str);

	if (strchr(input_str, ':')) {
		(void) printf("':' is not allowed.\n");
		error_flag = 1;
	}
	if (input_str[length-1] != '\n') {
		/* the newline and the '\0' eat up two characters */
		(void) printf("Maximum number of characters allowed is %d\n",
			STRSIZE-2);
		/* flush the rest of the input line */
		while (getchar() != '\n')
			/* void */;
		error_flag = 1;
	}
	/*
	 * Delete newline by shortening string by 1.
	 */
	input_str[length-1] = '\0';
	/*
	 * Don't allow control characters, etc in input string.
	 */
	for (ptr = input_str; *ptr != '\0'; ptr++) {
		if ((int) *ptr < 040) {
			(void) printf("Control characters are not allowed.\n");
			error_flag = 1;
			break;
		}
	}
	return (error_flag);
}



/*
 *  special_case returns true when either the default is accepted
 *  (str = '\n'), or when 'none' is typed.  'none' is accepted in
 *  either upper or lower case (or any combination).  'str' is modified
 *  in these two cases.
 */
special_case(str, default_str)
	char *str, *default_str;
{
	static char word[] = "none\n";
	char *ptr, *wordptr;

	/*
	 *  If the default is accepted, then change the old string do the
	 *  default string.
	 */
	if (*str == '\n') {
		(void) strcpy(str, default_str);
		return (1);
	}
	/*
	 *  Check to see if str is 'none'.  (It is questionable if case
	 *  insensitivity is worth the hair).
	 */
	wordptr = word - 1;
	for (ptr = str; *ptr != '\0'; ++ptr) {
		++wordptr;
		if (*wordptr == '\0')	/* then words are different sizes */
			return (0);
		if (*ptr == *wordptr)
			continue;
		if (isupper(*ptr) && (tolower(*ptr) == *wordptr))
			continue;
		/*
		 * At this point we have a mismatch, so we return
		 */
		return (0);
	}
	/*
	 * Make sure that words are the same length.
	 */
	if (*(wordptr+1) != '\0')
		return (0);
	/*
	 * Change 'str' to be the null string
	 */
	*str = '\0';
	return (1);
}

void
populate_age(enobj, sp)
	struct nis_object *enobj;
	struct spwd *sp;
{
	char *oldage, *p, *end;
	long x;

	/*
	 * shadow (col 7)
	 */

	oldage = strdup(ENTRY_VAL(enobj, 7));
	sp->sp_lstchg = -1;
	sp->sp_min = -1;
	sp->sp_max = -1;
	sp->sp_warn = -1;
	sp->sp_inact = -1;
	sp->sp_expire = -1;
	sp->sp_flag = 0;
	if (!oldage)
		return;

	p = oldage;

	x = strtol(p, &end, 10);
	if (end != memchr(p, ':', strlen(p)))
		return;
	if (end != p)
		sp->sp_lstchg = x;

	p = spskip(p);
	x = strtol(p, &end, 10);
	if (end != memchr(p, ':', strlen(p)))
		return;
	if (end != p)
		sp->sp_min = x;

	p = spskip(p);
	x = strtol(p, &end, 10);
	if (end != memchr(p, ':', strlen(p)))
		return;
	if (end != p)
		sp->sp_max = x;

	p = spskip(p);
	x = strtol(p, &end, 10);
	if (end != memchr(p, ':', strlen(p)))
		return;
	if (end != p)
		sp->sp_warn = x;

	p = spskip(p);
	x = strtol(p, &end, 10);
	if (end != memchr(p, ':', strlen(p)))
		return;
	if (end != p)
		sp->sp_inact = x;

	p = spskip(p);
	x = strtol(p, &end, 10);
	if (end != memchr(p, ':', strlen(p)))
		return;
	if (end != p)
		sp->sp_expire = x;

	p = spskip(p);
	x = strtol(p, &end, 10);
	if ((end != memchr(p, ':', strlen(p))) &&
	    (end != memchr(p, '\n', strlen(p))))
		return;
	if (end != p)
		sp->sp_flag = x;

	free(oldage);
	return;
}

static char *
spskip(p)
register char *p;
{
	while (*p && *p != ':' && *p != '\n')
		++p;
	if (*p == '\n')
		*p = '\0';
	else if (*p)
		*p++ = '\0';
	return (p);
}

void
niserrexit(nerr)
	nis_error nerr;
{
	switch (nerr) {

	case NIS_SUCCESS:
	case NIS_S_SUCCESS:
		exit(SUCCESS);
	case NIS_TRYAGAIN:
		fprintf(stderr, "%s\n", nis_sperrno(nerr));
		aexit(NISBUSY, "");
	case NIS_PERMISSION:
	case NIS_NOTOWNER:
		fprintf(stderr, "%s\n", nis_sperrno(nerr));
		aexit(NISBUSY, "");
	case NIS_NOTFOUND:
	case NIS_NAMEUNREACHABLE:
	case NIS_NOSUCHNAME:
	case NIS_NOSUCHTABLE:
		fprintf(stderr, "%s\n", nis_sperrno(nerr));
		aexit(NISBUSY, "");
	default:
		fprintf(stderr, "%s\n", nis_sperrno(nerr));
		aexit(NISBUSY, "");
	}
}

/*
 *  display():  displays password attributes.
 *  It takes the corresponding NIS+ entry as a parameter. If
 *  it is NULL then it displays password attributes
 *  for all entries in the NIS+ passwd table. It returns
 *  an appropriate exit code.
 */

int
display(nobj)
nis_object *nobj;
{
	register int found = 0;
	time_t lstchg;
	struct tm *tmp;
	int nswerr = 0;
	struct spwd sp, *psp;

	if (nobj != NULL) {

		sp.sp_namp = ENTRY_VAL(nobj, 0);
		(void) fprintf(stdout, "%s  ", sp.sp_namp);
		sp.sp_pwdp = ENTRY_VAL(nobj, 1);
		PRT_PWD(sp.sp_pwdp);
		psp = &sp;
		populate_age(nobj, psp);
		PRT_AGE(psp);
		(void) fprintf(stdout, "\n");
		return (SUCCESS);
	}

	/*
	 * Cat the table using nisplus_getspent() from libnswnisplus.a.
	 */

	nisplus_setspent(&nswerr);
	if (nswerr != __NSW_SUCCESS) {
		(void) fprintf(stderr, "%s: %s\n", progname, MSG_FE);
		return (NISERR);
	}

	while ((psp = nisplus_getspent(&nswerr)) != NULL) {
		found++;
		(void) fprintf(stdout, "%s  ", psp->sp_namp);
		PRT_PWD(psp->sp_pwdp);
		PRT_AGE(psp);
		(void) fprintf(stdout, "\n");
	}
	nisplus_endspent(&nswerr);

	/*
	 * If password table does not have any entries or is missing,
	 * return fatal error.
	 */
	if (found == 0) {
		(void) fprintf(stderr, "%s: %s\n", progname, MSG_FE);
		return (NOTABLE);
	}
	return (SUCCESS);
}

usage(error)
	int	error;
{

	(void) fprintf(stderr,
		"Usage: \tnispasswd [ -ghs ] [ -D domainname ] [username]\n\
\tnispasswd [ -a ] [ -D domainname ] [ -d [username] ]\n\
\tnispasswd [ -l ] [ -f ] [-n min ] [-x max ] [ -w warn] \
[ -D domainname ] username\n");
	aexit(error, MSG_BS);
}

/*
 * Generate an audit record before exiting
 */
aexit(rc, msg)
	int		rc;
	char		*msg;
{
/*
 * XXX
	(void) audit_text(AU_ADMIN, rc, rc, 1, &username);
 */
	fprintf(stderr, "%s\n", msg);
	exit(rc);
}
