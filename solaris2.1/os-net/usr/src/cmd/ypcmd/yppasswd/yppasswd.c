#pragma ident	"@(#)yppasswd.c	1.5	92/07/20 SMI" 

/*
 * Copyright (c) 1985 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <signal.h>
#include <pwd.h>
#include <rpc/rpc.h>
#include <rpc/key_prot.h>
#include <rpcsvc/ypclnt.h>
#include "yppasswd.h"
#include <sys/file.h>
#include <errno.h>
#include <netdir.h>
#include <netconfig.h>
#include <crypt.h>

#define PKMAP	"publickey.byname"

extern long time();

struct yppasswd *getyppw();
char *oldpass;
char *newpass;

char	*pw;
struct	passwd *pwd;
char	pwbuf[10];
char	pwbuf1[10];
struct yppasswd yppasswd;

main(argc, argv)	
	char **argv;
{
	int port, ok;
	enum clnt_stat ans;
	struct yppasswd *ypp;
	char *domain;
	char *master;
	struct netconfig *nconf;
	CLIENT *client;
	int fd;
	struct netbuf svcaddr;
	struct timeval timeout;

	ypp = getyppw(argc, argv);
#ifdef DEBUG
fprintf(stderr, "main: getyppw returned passwd %s\n", ypp->oldpass);
#endif
	/* this is first as yp calls are not required if problems in here */

	if (yp_get_default_domain(&domain) != 0) {
		(void)fprintf(stderr, "yppasswd: can't get domain\n");
		exit(1);
	}
	if (yp_master(domain, "passwd.byname", &master) != 0) {
		(void)fprintf(stderr, "yppasswd: can't get master for passwd file\n");
		exit(1);
	}
	if ((nconf = getnetconfigent("udp")) == NULL) {
		(void)fprintf(stderr, "yppasswd: transport not supported\n");
		exit(1);
	}
	client = clnt_create(master, YPPASSWDPROG, YPPASSWDVERS, "udp");
	if (client == NULL) {
		clnt_pcreateerror("yppasswd: Could not create client\n"); 
		exit(1);
	}
	(void) CLNT_CONTROL(client, CLGET_FD, (char *)&fd);
	(void) CLNT_CONTROL(client, CLGET_SVC_ADDR, (char *)&svcaddr);
/*
	if (netdir_options(nconf, ND_CHECK_RESERVEDPORT, fd, &svcaddr)) {
		(void)fprintf(stderr, "yppasswd: ", 
			"yppasswd daemon is not running on privileged port\n");
		exit(1);
	}
#ifdef DEBUG
fprintf(stderr, "main: daemon is running on privileged port\n");
#endif
*/
	timeout.tv_usec = 0;
	timeout.tv_sec = 10;
#ifdef DEBUG
fprintf(stderr, "main: client handle created, for passwd %s\n", yppasswd.oldpass);
#endif
	ans = CLNT_CALL(client, YPPASSWDPROC_UPDATE, xdr_yppasswd,
		(char *)&yppasswd, xdr_int, (char *)&ok, timeout); 
	if (ans != RPC_SUCCESS) {
		clnt_perror(client, "yppasswd: couldn't change passwd");
		exit(1);
	}
	(void) clnt_destroy(client);
	
	if (ok != 0) {
		(void)fprintf(stderr, "couldn't change passwd\n");
		exit(1);
	}
	(void)printf("yellow pages passwd changed on %s\n", master);
	reencrypt_secret(domain);
	exit(0);
	/* NOTREACHED */
}

/*
 * If the user has a secret key, reencrypt it.
 * Otherwise, be quiet.
 */
reencrypt_secret(domain)
	char *domain;
{
	char who[MAXNETNAMELEN+1];
	char secret[HEXKEYBYTES+1];
	char public[HEXKEYBYTES+1];
	char crypt[HEXKEYBYTES + KEYCHECKSUMSIZE + 1];
	char pkent[sizeof(crypt) + sizeof(public) + 1];
	char *master;

	getnetname(who);
	if (!getsecretkey(who, secret, oldpass)) {
		/*
		 * Quiet: net is not running secure RPC
		 */
		return;
	}
	if (secret[0] == 0) {
		/*
		 * Quiet: user has no secret key
		 */
		return;
	}
	if (!getpublickey(who, public)) {
		(void)fprintf(stderr, 
			      "Warning: can't find public key for %s.\n", who);
		return;
	}
	memcpy(crypt, secret, HEXKEYBYTES); 
	memcpy(crypt + HEXKEYBYTES, secret, KEYCHECKSUMSIZE); 
	crypt[HEXKEYBYTES + KEYCHECKSUMSIZE] = 0; 
	xencrypt(crypt, newpass); 
	(void)sprintf(pkent, "%s:%s", public, crypt);
	if (yp_update(domain, PKMAP, YPOP_STORE,
	              who, strlen(who), pkent, strlen(pkent)) != 0) {

		(void)fprintf(stderr, 
			      "Warning: couldn't reencrypt secret key for %s\n",
			      who);
		return;
	}
	if (yp_master(domain, PKMAP, &master) != 0) {
		master = "yp master";	/* should never happen */
	}
	(void)printf("secret key reencrypted for %s on %s\n", who, master);
}

char	*getpass();
char	*getlogin();
char	hostname[256];
extern	int errno;

static struct yppasswd *
getyppw(argc, argv)
	char *argv[];
{
	char *p;
	int i;
	char saltc[2];
	long salt;
	int u;
	int insist;
	int ok, flags;
	int c, pwlen;
	char *usrname;

	insist = 0;
	usrname = NULL;
	if (argc > 1)
		usrname = argv[1];
	if (usrname == NULL) {
		if ((usrname = getlogin()) == NULL) {
			struct passwd *pass = getpwuid(getuid());
			if (pass != NULL)
				usrname = pass->pw_name;
			else {
				(void)fprintf(stderr,
				    "you don't have a login name\n");
				exit(1);
			}
		}
		(void)gethostname(hostname, sizeof(hostname));
		(void)printf("Changing NIS password for %s\n", usrname);
	}

	pwd = getpwnam(usrname);
	u = getuid();
	if (pwd == NULL) {
		(void)printf("Not in passwd file.\n");
		exit(1);
	}
	if (u != 0 && u != pwd->pw_uid) {
		(void)printf("Permission denied.\n");
		exit(1);
	}
	(void)strcpy(pwbuf1, getpass("Old yp password:"));
	oldpass = pwbuf1;
tryagain:
	(void)strcpy(pwbuf, getpass("New password:"));
	newpass = pwbuf;
	pwlen = strlen(pwbuf);
	if (pwlen == 0) {
		(void)printf("Password unchanged.\n");
		exit(1);
	}
	/*
	 * Insure password is of reasonable length and
	 * composition.  If we really wanted to make things
	 * sticky, we could check the dictionary for common
	 * words, but then things would really be slow.
	 */
	ok = 0;
	flags = 0;
	p = pwbuf;
	while (c = *p++) {
		if (c >= 'a' && c <= 'z')
			flags |= 2;
		else if (c >= 'A' && c <= 'Z')
			flags |= 4;
		else if (c >= '0' && c <= '9')
			flags |= 1;
		else
			flags |= 8;
	}
	if (flags >= 7 && pwlen >= 4)
		ok = 1;
	if ((flags == 2 || flags == 4) && pwlen >= 6)
		ok = 1;
	if ((flags == 3 || flags == 5 || flags == 6) && pwlen >= 5)
		ok = 1;
	if (!ok && insist < 2) {
		(void)printf("Please use %s.\n", flags == 1 ?
			"at least one non-numeric character" :
			"a longer password");
		insist++;
		goto tryagain;
	}
	if (strcmp(pwbuf, getpass("Retype new password:")) != 0) {
		(void)printf("Mismatch - password unchanged.\n");
		exit(1);
	}
	(void)time(&salt);
	salt = 9 * getpid();
	saltc[0] = salt & 077;
	saltc[1] = (salt>>6) & 077;
	for (i = 0; i < 2; i++) {
		c = saltc[i] + '.';
		if (c > '9')
			c += 7;
		if (c > 'Z')
			c += 6;
		saltc[i] = c;
	}
	pw = crypt(pwbuf, saltc);
	yppasswd.oldpass = pwbuf1;
	pwd->pw_passwd = pw;
	yppasswd.newpw = *pwd;
	return (&yppasswd);
}
