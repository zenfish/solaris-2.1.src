#ident "@(#)login.c	1.8 91/04/17 OWLOGIN SMI"


/*
 * routines that handle login functionality.  A good portion of this was
 * lifted from the SunOS 4.1 login source.
 */

/*
 * REMIND: This doesn't handle:
 *	- Auditing
 *	- Password aging.
 */

#include	<memory.h>
#include	"misc.h"
#include	<errno.h>
#include	<pwd.h>
#include	<grp.h>
#include	<utmp.h>
#include	<lastlog.h>
#include	<ttyent.h>
#include	<stdio.h>
#include	<string.h>
#include	<fcntl.h>
#include	<rpc/rpc.h>
#include	<rpc/key_prot.h>

#define PASSLENGTH 128

struct passwd *loginPW;
char thepasswd[8];

char *ttyname();



#define TTYGRPNAME      "tty"           /* name of group to own ttys */
#define TTYGID(gid)     tty_gid(gid)    /* gid that owns all ttys */



static char *
stypeof(ttyfd)
    int ttyfd;
{
    register struct ttyent *t;
    char *ttyid;

    ttyid = ttyname(ttyfd);
    ttyid = strrchr(ttyid, '/');
    ttyid++;

    if (ttyid == NULL || (t = getttynam(ttyid)) == NULL)
	return ("unknown");
    return (t->ty_type);
}



void
SetupUserEnv(pwd, ow_session)
    struct passwd *pwd;
    int ow_session;
{
    char path[1024];
    char ldpath[1024];
    void setenv();

    if (ow_session) {
	(void) sprintf(path, ":%s/bin:%s/bin/xview:/usr/ucb:/bin:/usr/bin",
	    GR.OpenWinHome, GR.OpenWinHome);
	(void) sprintf(ldpath, "%s/lib:/usr/lib", GR.OpenWinHome);
    } else {
	(void) sprintf(path, ":/usr/ucb:/bin:/usr/bin");
    }

    if (pwd) {
	setenv("HOME=", pwd->pw_dir, True);
	setenv("SHELL=", pwd->pw_shell, True);
	setenv("USER=", pwd->pw_name, True);
	setenv("LOGNAME=", pwd->pw_name, True);
    }
    setenv("TERM=", stypeof(0), False);
    setenv("PATH=", path, True);

    if (ow_session) {
	setenv("OPENWINHOME=", GR.OpenWinHome, True);
	setenv("LD_LIBRARY_PATH=", ldpath, True);
	setenv("DISPLAY=", GR.Display, True); 
    }

    /*
     * REMIND: temporary patch for a bug in V3 Beta
     */
    sprintf(path, "%s/lib/fonts", GR.OpenWinHome);
    setenv("FONTPATH=", path, TRUE);
    /* END REMIND */

    return;
}




static int
rootterm(tty)
    char *tty;
{
    register struct ttyent *t;

    if ((t = getttynam(tty)) != NULL) {
	if (t->ty_status & TTY_SECURE)
	return (True);
    }
    return (False);
}




int
TryToLogin(login, passwd)
    char *login, *passwd;
{
    struct passwd *pw;
    char salt[PASSLENGTH];
    char buffer[PASSLENGTH];
    char *cr;
    int loginOK;
    int fd;
    extern int loginAttempts;
    char *crypt();
    void SetMessage();


    (void) memset(salt, 0, PASSLENGTH);
    (void) memset(buffer, 0, PASSLENGTH);

    loginOK = False;
    pw = getpwnam(login);
    if (pw != NULL) {
	(void) memccpy(salt, pw->pw_passwd, '\0', PASSLENGTH);
	(void) memccpy(buffer, passwd, '\0', PASSLENGTH);
	cr = crypt(buffer, salt);
	loginOK = (!memcmp(cr, salt, strlen(cr)));
    }

    if (loginOK) {
	/*
	 * If this isn't the superuser logging in, check /etc/nologins
	 */
	if (pw->pw_uid != 0 && (fd = open("/etc/nologin", O_RDONLY)) >= 0) {
	    close(fd);
	    SetMessage(GR.NoLogins);
	    loginPW = (struct passwd *) 0;
	    return False;
	}

	/*
	 * If valid so far and root is logging in,
	 * see if root logins on this terminal are permitted.
	 */
	if (pw->pw_uid == 0 && !rootterm(GR.tty)) {
	    LogCrit("ROOT LOGIN REFUSED ON %s", GR.tty);
	    loginPW = (struct passwd *) 0;
	    return False;
	}

	loginPW = pw;
    } else {
	if (++loginAttempts >= 5) {
	    LogCrit("REPEATED LOGIN FAILURES ON %s, %s", GR.tty, login);
	    loginAttempts = 0;
	}
	loginPW = (struct passwd *) 0;
	SetMessage(GR.RejectLogin);
    }

    return loginOK;
}


/*
 * Do generic login stuff that has to be done whether or not the user
 * is going to start the window system.
 */
void
DoLoginStuff(pwd, session)
    struct passwd *pwd;
    SessionPtr session;
{
    extern int runAsRoot;
    char tty[1024];
    extern int errno;
    void TerminateSession();


    strcpy(tty, "/dev/");
    strcat(tty, GR.tty);

    if (runAsRoot && session->loginshell) {
	struct lastlog newll;
	int t, f;
	struct utmp utmp;

	memset(&utmp, '\0', sizeof(utmp));
	strncpy(utmp.ut_name, pwd->pw_name, sizeof(utmp.ut_name));
	(void)time(&utmp.ut_time);

	t = ttyslot();
	strncpy(utmp.ut_line, GR.tty, sizeof(utmp.ut_line));
	if (t > 0 && (f = open("/etc/utmp", O_WRONLY)) >= 0) {
	    (void)lseek(f, (long)(t*sizeof (utmp)), 0);
	    (void)write(f, (char *)&utmp, sizeof (utmp));
	    (void)close(f);
	}
	if (t > 0 && (f = open("/var/adm/wtmp", O_WRONLY|O_APPEND)) >= 0) {
	    (void)write(f, (char *)&utmp, sizeof (utmp));
	    (void)close(f);
	}
	if ((f = open("/var/adm/lastlog", O_RDWR)) >= 0) {
	    (void)lseek(f, (long)pwd->pw_uid * sizeof (struct lastlog), 0);
	    (void)time(&newll.ll_time);
	    strncpy(newll.ll_line, GR.tty, sizeof(newll.ll_line));
	    strncpy(newll.ll_host, utmp.ut_host, sizeof(newll.ll_host));
	    (void)write(f, (char *) &newll, sizeof newll);
	    (void)close(f);
	}
    }

    /*
     * Set framebuffer and tty attributes
     */
    (void) set_fb_attrs(tty, pwd->pw_uid, pwd->pw_gid);
    (void)chown(tty, pwd->pw_uid, TTYGID(pwd->pw_gid));
    (void)chmod(tty, 0620);

    /*
     * Set user id
     */
    if (runAsRoot && setregid(pwd->pw_gid, pwd->pw_gid) == -1) {
	LogWarning("Couldn't set session gid (%m)");
	TerminateSession();
	exit(-1);
    }
    if (runAsRoot && initgroups(pwd->pw_name, pwd->pw_gid) == -1) {
	LogWarning("Couldn't set session supplementary group ID's (%m)\n");
	TerminateSession();
	exit(-1);
    }
    if (runAsRoot && setreuid(pwd->pw_uid, pwd->pw_uid) == -1) {
	LogWarning("Couldn't set session user ID (%m)\n");
	TerminateSession();
	exit(-1);
    }

    setsecretkey(thepasswd);

    if (chdir(pwd->pw_dir) < 0) {
	if (errno != ENOENT)
	    perror(pwd->pw_dir);
	if (chdir("/") < 0) {
	    LogCrit("Cannot change directory to /");
	    LogCrit("No directory!\n");
	    exit(1);
	} else {
	    LogInfo("No directory!  Logging in with home=/\n");
	    pwd->pw_dir = "/";
	}
    }
    (void)umask(issecure() ? 077 : 022);

    if (pwd->pw_uid == 0)
	LogNotice("ROOT LOGIN %s", GR.tty);

    return;
}


/*
 * The user has choosen to not start the window system, and instead
 * wants a normal login.  Do it.
 */
void
DoNormalLogin(session)
    SessionPtr session;
{
    char *shell;
    char *minusname;

    SetupUserEnv(loginPW, FALSE);
    DoLoginStuff(loginPW, session);

    if (!loginPW->pw_shell)
	loginPW->pw_shell = "/bin/sh";

    if ((shell = strrchr(loginPW->pw_shell, '/')) == NULL)
	shell = loginPW->pw_shell;
    else
	shell++;
    minusname = malloc(strlen(shell) + 2);
    strcpy(minusname, "-");
    strcat(minusname, shell);

    (void) execlp (loginPW->pw_shell, minusname, (char *)0);
    perror("execlp");
    LogWarning("User %s, no shell", loginPW->pw_name);
    exit(0);
}


void
CleanupLoginStuff()
{
    char tty[1024];

    strcpy(tty, "/dev/");
    strcat(tty, GR.tty);
    set_fb_attrs(tty, 0, 0);
}





/*
 * If network is running secure rpc, decrypt this user's key and
 * have it stored away.
 */
setsecretkey(passwd)
    char *passwd;
{
    char fullname[MAXNETNAMELEN + 1];
    char secret[HEXKEYBYTES + 1];

    if (passwd == NULL) {
	return;
    }
    (void)getnetname(fullname);
    if (!getsecretkey(fullname, secret, passwd)) {
	/*
	 * quiet: network does not run secure authentication
	 */
	return;
    }
    if (secret[0] == 0) {
	LogWarning("Password does not decrypt secret key for %s.\r\n",fullname);
	return;
    }
    if (key_setsecret(secret) < 0) {
	LogWarning(
	    "Could not set %s's secret key: is the keyserv daemon running?\n",
	    fullname);
	return;
    }
}



tty_gid(default_gid)
    int default_gid;
{
    struct group *getgrnam(), *gr;
    int gid = default_gid;

    gr = getgrnam(TTYGRPNAME);
    if (gr != (struct group *) 0)
	gid = gr->gr_gid;

    endgrent();

    return (gid);
}



/*
 * set_fb_attrs -- change owner/group/permissions of framebuffers
 *		   listed in /etc/fbtab.
 *
 * Note:
 * Exiting from set_fb_attrs upon error is not advisable
 * since it would disable logins on console devices.
 *
 * File format:
 * console mode device_name[:device_name ...]
 * # begins a comment and may appear anywhere on a line.
 *
 * Example:
 * /dev/console 0660 /dev/fb:/dev/cgtwo0:/dev/bwtwo0
 * /dev/console 0660 /dev/gpone0a:/dev/gpone0b
 *
 * Description:
 * The example above sets the owner/group/permissions of the listed
 * devices to uid/gid/0660 if ttyn is /dev/console
 */

#define	FIELD_DELIMS 	" \t\n"
#define	COLON 		":"
#define	MAX_LINELEN 	256
#define	FBTAB 		"/etc/fbtab"

set_fb_attrs(ttyn, uid, gid)
	char *ttyn;
	int uid;
	int gid;
{
	char line[MAX_LINELEN];
	char *console;
	char *mode_str;
	char *dev_list;
	char *device;
	char *ptr;
	int  mode;
	long strtol();
	FILE *fp;

	if ((fp = fopen(FBTAB, "r")) == NULL)
		return;
	while (fgets(line, MAX_LINELEN, fp)) {
		if ((ptr = strchr(line, '#')) != NULL)
			*ptr = '\0';	/* handle comments */
		if ((console = strtok(line, FIELD_DELIMS)) == NULL)
			continue;	/* ignore blank lines */
		if (strcmp(console, ttyn) != 0)
			continue;	/* ignore non-consoles */
		mode_str = strtok((char *)NULL, FIELD_DELIMS);
		if (mode_str == NULL) {
			LogWarning("%s: invalid entry -- %s\n", FBTAB, line);
			continue;
		}
		/* convert string to octal value */
		mode = (int) strtol(mode_str, (char **)NULL, 8);
		if (mode < 0 || mode > 0777) {
			LogWarning("%s: invalid mode -- %s\n", FBTAB, mode_str);
			continue;
		}
		dev_list = strtok((char *)NULL, FIELD_DELIMS);
		if (dev_list == NULL) {
			LogWarning("%s: %s -- empty device list\n",
				FBTAB, console);
			continue;
		}
		device = strtok(dev_list, COLON);
		while (device) {
			(void) chown(device, uid, gid);
			(void) chmod(device, mode);
			device = strtok((char *)NULL, COLON);
		}
	}
	(void) fclose(fp);
}


