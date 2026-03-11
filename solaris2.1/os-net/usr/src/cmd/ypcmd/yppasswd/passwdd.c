#pragma ident	"@(#)passwdd.c	1.3	92/07/20 SMI" 

/*
 * Copyright (c) 1985 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <errno.h>
#include <signal.h>
#include <rpc/rpc.h>
#include <netconfig.h>
#include <netdir.h>
#include <pwd.h>
#include "yppasswd.h"
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <sys/resource.h>
#include <ctype.h>
#include <string.h>
#include <syslog.h>
#include <unistd.h>
#include <crypt.h>
#include <termios.h>

#define	pwmatch(name, line, cnt) \
	(line[cnt] == ':' && strncmp(name, line, cnt) == 0)

char *file;			/* file in which passwd's are found */
char	temp[96];		/* lockfile for modifying 'file' */

extern char *crypt();
extern int errno;
static void boilerplate();
static struct passwd *getpnam();
int Argc;
char **Argv;

/* must match sizes in passwd */
#define	STRSIZE 100
#define	PWBUFSIZE 10

#define	PWSIZE (PWBUFSIZE - 1)
#define	CRYPTPWSIZE 13
#define	FINGERSIZE (4 * STRSIZE - 4)
#define	SHELLSIZE (STRSIZE - 2)

int Mstart;
int Single = 0;
int nogecos = 0;
int mflag = 0;			/* do a make */
int noshell = 0;
int nopw = 0;

main(argc, argv)
	int argc;
	char **argv;
{
	SVCXPRT *transp;
	int s;
	char	*cp;	/* Temporary for building the temp file name */
	int i;

	struct netconfig *nconf;
	int fd;

	(void) signal(SIGCHLD, SIG_IGN); /* replaces earlier wait3 */
	Argc = argc;
	Argv = argv;
	if (argc < 2) {
		(void)fprintf(stderr,
			"usage: %s file [-nosingle] [-nopw] [-nogecos] [-noshell] [-m arg1 arg2 ...]\n",
			argv[0]);
		exit(1);
	}
	file = argv[1];
	if (access(file, W_OK) < 0) {
		(void)fprintf(stderr, "yppasswdd: can't write %s\n", file);
		exit(1);
	}
	if (argc > 2) {
		for (i = 2; i < argc; i++) {
			if (strcmp(argv[i], "-m") == 0) {
				mflag = 1;
				Mstart = i + 1;
				break;
			} else if (strcmp(argv[i], "-single") == 0)
				Single = 1;
			else if (strcmp(argv[i], "-nosingle") == 0)
				Single = 0;
			else if (strcmp(argv[i], "-nogecos") == 0)
				nogecos = 1;
			else if (strcmp(argv[i], "-nopw") == 0)
				nopw = 1;
			else if (strcmp(argv[i], "-noshell") == 0)
				noshell = 1;
			else
				(void)fprintf(stderr,
				    "yppasswdd: unknown option %s ignored\n",
				argv[i]);
		}
	}

	if (chdir("/var/yp") < 0) {
		(void)fprintf(stderr, "yppasswdd: can't chdir to /var/yp\n");
		exit(1);
	}

	/* make a temp file in the same dir as the passwd file */
	(void)strcpy(temp, file);

	/* find end of the path ... */
	for (cp = &(temp[strlen(temp)]); (cp != temp) && (*cp != '/'); cp--)
		;
	if (*cp == '/')
		(void)strcat(cp+1, ".ptmp");
	else
		(void)strcat(cp, ".ptmp");
	/* temp now has either '.ptmp' or 'filepath/.ptmp' in it */

#ifndef DEBUG
	if (fork())
		exit(0);
	{
		int t;
		struct rlimit rlp;
		(void) getrlimit(RLIMIT_NOFILE, &rlp);
		t = rlp.rlim_cur - 1;
		for (; t >= 0; t--)
			(void) close(t);
	}
	(void) open("/dev/null", O_RDWR);
	(void) dup2(0, 1);
	(void) dup2(0, 2);
	{
		int tt = open("/dev/tty", O_RDWR);
		if (tt > 0) {
			(void)ioctl(tt, TIOCNOTTY, 0);
			(void)close(tt);
		}
	}
#endif
	openlog("yppasswdd", LOG_CONS| LOG_PID, LOG_AUTH);
	unlimit(RLIMIT_CPU);
	unlimit(RLIMIT_FSIZE);
	
	if ((nconf = getnetconfigent("udp")) == NULL) {
		syslog(LOG_ERR, "yppasswdd: transport not supported\n");
		exit(1);
	}
	if ((fd = t_open(nconf->nc_device, O_RDWR, NULL)) == -1) {
		syslog(LOG_ERR, "yppasswdd: svcudp_create: could not open connection\n");
		exit(1);
	}
/*
	if (netdir_options(nconf, ND_SET_RESERVEDPORT, fd, NULL)) {	
		syslog(LOG_ERR,
			"yppasswdd: can't bind to a privileged port\n");
		exit(1);
	}	
*/
	transp = svc_tli_create(fd, nconf, (struct t_bind *)NULL, 8800,
		8800);
	if (transp == NULL) {
		syslog(LOG_ERR, "yppasswdd: couldn't create an RPC server\n");
		exit(1);
	}
	(void) rpcb_unset((u_long)YPPASSWDPROG, (u_long)YPPASSWDVERS,
			nconf);
	if (svc_reg(transp, (u_long)YPPASSWDPROG, (u_long)YPPASSWDVERS,
		boilerplate, nconf) == FALSE) {
		syslog(LOG_ERR, "yppasswdd: couldn't register yppasswdd\n");
		exit(1);
	}
	
	svc_run();
	syslog(LOG_ERR, "yppasswdd: svc_run shouldn't have returned\n");
	exit(1);
	/* NOTREACHED */
}

static void
boilerplate(rqstp, transp)
	struct svc_req *rqstp;
	SVCXPRT *transp;
{
#ifdef DEBUG
	syslog(LOG_ERR, "server received a request\n");
#endif
	switch (rqstp->rq_proc) {
		case NULLPROC:
			if (!svc_sendreply(transp, xdr_void, (char *)0))
				syslog(LOG_WARNING,
				    "yppasswdd: couldn't reply to RPC call\n");
			break;
		case YPPASSWDPROC_UPDATE:
			changepasswd(rqstp, transp);
			break;
	}
}

/*ARGSUSED*/
changepasswd(rqstp, transp)
	struct svc_req *rqstp;
	SVCXPRT *transp;
{
	int tempfd, i, len, pid;
	static int ans;
	FILE *tempfp, *filefp;
	char buf[256], *p;
	char cmdbuf[BUFSIZ];
	void (*f1)(), (*f2)(), (*f3)();
	struct passwd *oldpw, *newpw;
	struct yppasswd yppasswd;
	int *status;
	char *ptr;
	char str1[224];
	char str2[224];
	int changedpw = 0;
	int changedsh = 0;
	int changedgecos = 0;
	char *cp;

#ifdef EXTRA_PARANOID
	struct netbuf *caller;
	struct netconfig *nconf;

	if ((nconf = getnetconfigent("udp")) == NULL) {
		(void)syslog(LOG_ERR, "yppasswdd: transport not supported\n");
		exit(1);
	}
	caller = svc_getrpccaller(transp);
	if (netdir_options(nconf, ND_CHECK_RESERVEDPORT, 0, caller) != 0) {
		(void)syslog(LOG_ERR, "yppasswdd: ", 
			"yppasswd client is not running on privileged port\n");
		exit(1);
	}
#endif

	memset((char *)&yppasswd, 0, sizeof (yppasswd));
	if (!svc_getargs(transp, (xdrproc_t)xdr_yppasswd, (char *)&yppasswd)) {
		svcerr_decode(transp);
		return;
	}

	if ((! validstr(yppasswd.oldpass, PWSIZE)) ||
	    (! validstr(yppasswd.newpw.pw_passwd, CRYPTPWSIZE)) ||
	    (! validstr(yppasswd.newpw.pw_gecos, FINGERSIZE)) ||
	    (! validstr(yppasswd.newpw.pw_shell, SHELLSIZE))) {
		svcerr_decode(transp);
		return;
	}

	/*
	 * Clean up from previous changepasswd() call
	 */

	newpw = &yppasswd.newpw;
	ans = 2;

	if ((oldpw = getpnam(newpw->pw_name)) == NULL) {
		syslog(LOG_NOTICE, "yppasswdd: no passwd for %s\n",
		    newpw->pw_name);
		goto done;
	}
	/*
	 * the order in which changes in gecos, shell and passwd are 
	 * checked to enforce Single is specific here to always ensure
	 * that executing yppasswd at a client would change "passwd"
	 * even if the client's + entry has different gecos and sh
	 * fields to override NIS entry.
	 */
	if ((!nogecos) && (strcmp(oldpw->pw_gecos, newpw->pw_gecos) != 0))
		changedgecos = 1;

	if ((!noshell) &&
		(strcmp(oldpw->pw_shell, newpw->pw_shell) != 0)){
		if (Single) changedgecos = 0;
			changedsh = 1;
	}

	if ((!nopw) &&
		(strcmp(oldpw->pw_passwd, newpw->pw_passwd) != 0)){
		if (Single){
			changedgecos = 0;
			changedsh = 0;
		}
		changedpw = 1;
	}

	if (!(changedpw + changedgecos + changedsh)) {
		syslog(LOG_NOTICE, "yppasswdd: no change for %s\n",
		    newpw->pw_name);
		    ans = 3;
		    goto done;
	}

	if (/*changedpw && */oldpw->pw_passwd && *oldpw->pw_passwd &&
		strcmp(crypt(yppasswd.oldpass, oldpw->pw_passwd),
		oldpw->pw_passwd) != 0) {
			syslog(LOG_NOTICE,
				"%s: password incorrect\n", newpw->pw_name);
			ans = 7;
			goto done;
	}
	(void)printf("%d %d %d\n", changedgecos, changedsh, changedpw);
	(void)printf("%s %s %s\n", yppasswd.newpw.pw_gecos,
			yppasswd.newpw.pw_shell, yppasswd.newpw.pw_passwd);
	(void)printf("%s %s %s\n", oldpw->pw_gecos, oldpw->pw_shell,
			oldpw->pw_passwd);
	/*
	if (changedsh && !validloginshell(oldpw, yppasswd.newpw.pw_shell)) {
		goto done;
	}
	*/

	(void) umask(0);

	f1 = signal(SIGHUP, SIG_IGN);
	f2 = signal(SIGINT, SIG_IGN);
	f3 = signal(SIGQUIT, SIG_IGN);

changeothers:
	(void)strcpy(temp, file);
	/* find end of the path ... */
	for (cp = &(temp[strlen(temp)]); (cp != temp) && (*cp != '/'); cp--)
		;
	if (*cp == '/')
		(void)strcat(cp + 1, ".ptmp");
	else
		(void)strcat(cp, ".ptmp");
	/* temp now has either '.ptmp' or 'filepath/.ptmp' in it */

	tempfd = open(temp, O_WRONLY|O_CREAT|O_EXCL, 0644);
	if (tempfd < 0) {
		if (errno == EEXIST){
			syslog(LOG_WARNING,
				"password file busy - try again.\n");
			ans = 8;
		} else {
			ans = 9;
			syslog(LOG_ERR,
				"password temp file open bug %s %m.\n", temp);
			perror(temp);
		}
		goto cleanup;
	}
	(void)signal(SIGTSTP, SIG_IGN);
	if ((tempfp = fdopen(tempfd, "w")) == NULL) {
		syslog(LOG_ERR, "yppasswdd: %s fdopen failed\n", temp);
		ans = 10;
		goto cleanup;
	}
	/*
	 * Copy passwd to temp, replacing matching lines
	 * with new password.
	 */
	if ((filefp = fopen(file, "r")) == NULL) {
		syslog(LOG_CRIT, "fopen of %s failed %m\n",
		    file);
		ans = 12;
		goto cleanup;
	}
	len = strlen(newpw->pw_name);
	/*
	 * This fixes a really bogus security hole, basically anyone can
	 * call the rpc passwd daemon, give them their own passwd and a
	 * new one that consists of ':0:0:Im root now:/:/bin/csh^J' and
	 * give themselves root access. With this code it will simply make
	 * it impossible for them to login again, and as a bonus leave
	 * a cookie for the always vigilant system administrator to ferret
	 * them out.
	 */
	for (p = newpw->pw_name; (*p != '\0'); p++)
		if ((*p == ':') || !(isprint(*p)))
			*p = '$';	/* you lose buckwheat */
	for (p = newpw->pw_passwd; (*p != '\0'); p++)
		if ((*p == ':') || !(isprint(*p)))
			*p = '$';	/* you lose buckwheat */

	while (fgets(buf, sizeof (buf), filefp)) {
		p = strchr(buf, ':');
		if (p && p - buf == len &&
		    strncmp(newpw->pw_name, buf, p - buf) == 0) {
			(void)fprintf(tempfp, "%s:%s:%d:%d:%s:%s:%s\n",
			    oldpw->pw_name,
			    (changedpw ?
				newpw->pw_passwd: oldpw->pw_passwd),
			    oldpw->pw_uid,
			    oldpw->pw_gid,
			    (changedgecos ?
				newpw->pw_gecos : oldpw->pw_gecos),
			    oldpw->pw_dir,
			    (changedsh ?
				newpw->pw_shell  : oldpw->pw_shell));
		} else {
			if (fputs(buf, tempfp) == EOF) {
				syslog(LOG_CRIT, "%s: write error\n", "passwd");
				ans = 13;
				goto cleanup;
			}
		}
		if (ferror(tempfp)) {
			syslog(LOG_CRIT, "%s: write ferror set.\n", "passwd");
			ans = 14;
			goto cleanup;
		}
	}
	(void)fclose(filefp);
	(void)fflush(tempfp);
	if (ferror(tempfp)) {
		syslog(LOG_CRIT, "%s: fflush ferror set.\n", "passwd");
		ans = 15;
		goto cleanup;
	}
	(void)fclose(tempfp);
	tempfp = (FILE *) NULL;
	if (rename(temp, file) < 0) {
		syslog(LOG_CRIT, "yppasswdd: "); perror("rename");
		(void)unlink(temp);
		ans = 17;
		goto cleanup;
	}
	if (changedpw && (changedsh || changedgecos)) {
		(void)printf("changed both pw and %s %s\n",
				changedsh?"shell":"", changedgecos?" gecos":"");
		changedpw = 0;	/* already changed it */
		goto changeothers;
	}
	ans = 0;
	if (mflag && ((pid = fork()) == 0)) {
		int ret;
		(void)strcpy(cmdbuf, "make");
		for (i = Mstart; i < Argc; i++) {
			(void)strcat(cmdbuf, " ");
			(void)strcat(cmdbuf, Argv[i]);
		}
		ret = system(cmdbuf);
		if (ret != 0)
			syslog(LOG_ERR, "yppasswdd: failed %s\n", cmdbuf);
		else
			syslog(LOG_ERR, "yppasswdd: executed %s\n", cmdbuf);
		exit(0);
	}
#ifdef DEBUG
	if (mflag)
		(void)printf("forked a child %d for make\n", pid);
#endif
cleanup:
	if (tempfp)
		(void)fclose(tempfp);
	(void)signal(SIGHUP, f1);
	(void)signal(SIGINT, f2);
	(void)signal(SIGQUIT, f3);
done:
	if (!svc_sendreply(transp, xdr_int, (char *)&ans))
		syslog(LOG_WARNING, "yppasswdd: couldnt reply to RPC call\n");
}

static char *
pwskip(p)
	register char *p;
{
	while (*p && *p != ':' && *p != '\n')
		++p;
	if (*p) *p++ = 0;
	return (p);
}

static struct passwd *
getpnam(name)
	char *name;
{
	FILE *pwf;
	int cnt;
	char *p;
	static char line[BUFSIZ+1];
	static struct passwd passwd;

	pwf = fopen(file, "r");
	if (pwf == NULL)
		return (NULL);
	cnt = strlen(name);
	while ((p = fgets(line, BUFSIZ, pwf)) && !pwmatch(name, line, cnt))
		;
	if (p) {
		passwd.pw_name = p;
		p = pwskip(p);
		passwd.pw_passwd = p;
		p = pwskip(p);
		passwd.pw_uid = atoi(p);
		p = pwskip(p);
		passwd.pw_gid = atoi(p);
		p = pwskip(p);
		passwd.pw_gecos = p;
		p = pwskip(p);
		passwd.pw_dir = p;
		p = pwskip(p);
		passwd.pw_shell = p;
		while (*p && *p != '\n') p++;
		*p = '\0';
		(void)fclose(pwf);
		return (&passwd);
	} else {
		(void)fclose(pwf);
		return (NULL);
	}
}

validstr(str, size)
	char *str;
	int size;
{
	char c;

	if (str == NULL || (int)strlen(str) > size || strchr(str, ':'))
		return (0);
	while (c = *str++) {
		if (iscntrl(c))
			return (0);
	}
	return (1);
}


#ifdef EXTRA_PARANOID
/*ARGSUSED*/
int
yp_valid_client(a)
	unsigned long a;
{
	return (TRUE);
}
#endif

unlimit(lim)
{
	struct rlimit rlim;
	rlim.rlim_cur = rlim.rlim_max = RLIM_INFINITY;
	(void) setrlimit(lim, &rlim);
}
