#ident "@(#)defaults.c	1.16 91/04/20 OWLOGIN SMI"


#include	<stdio.h>
#include	"misc.h"
#include	<X11/Xresource.h>
#include	<pwd.h>
#include	<string.h>

char **parseArgs();
void GetWorkstationInfo();

GlobalResources GR;

/*
 * Resource types
 */
#define TYPE_STRING	0
#define TYPE_INT	1
#define TYPE_BOOL	2
#define TYPE_FLOAT	3
#define TYPE_ENUM	4
#define TYPE_ARGV	5


/*
 * Resource Defaults
 */
#define CONFIGDEFAULT	"/usr/openwin/lib/Xdefaults"

struct {
    char	*name;			/* name of default */
    char	*class;			/* class of default */
    int		type;			/* type of default */
    void	*value;			/* pointer to storage */
    int		userdefault;		/* user changable default? */
    char	*default_value;		/* the default value */
} ResourceDefaults[] = {
/*
 *  User defaults
 */
"server",		"Server",
		TYPE_STRING,		(void *)&GR.Server,		True,
		"/usr/openwin/bin/xnews",
"serverArgs",		"ServerArgs",
		TYPE_STRING,		(void *)&GR.ServerArgs,		True,
		"-nobanner",
"display",		"Display",
		TYPE_STRING,		(void *)&GR.Display,		True,
		":0",
"workspaceColor",	"WorkspaceColor",
		TYPE_STRING, 		(void *)&GR.WorkspaceColor,	False,
		"#a0a0a0",
"windowColor",		"WindowColor",
		TYPE_STRING, 		(void *)&GR.WindowColor,	False,
		"#e0e0e0",
"bigTextFont",		"BigTextFont",
		TYPE_STRING,		(void *)&GR.BigTextFont,	False,
		"-b&h-lucida-bold-r-normal-sans-*-190-*-*-*-*-*-*",
"openWinHome",		"OpenWinHome",
		TYPE_STRING,		(void *)&GR.OpenWinHome,	True,
		"/usr/openwin",
"consoleLogSize",	"ConsoleLogSize",
		TYPE_INT,		(void *)&GR.ConsoleLogSize,	False,
		"32768",
"loginTimeout",		"LoginTimeout",
		TYPE_INT,		(void *)&GR.LoginTimeout,	False,
		"60",
"screenSaverTimeout",	"ScreenSaverTimeout",
		TYPE_INT,		(void *)&GR.ScreenSaverTimeout,	False,
		"120",
"screenSaver",		"ScreenSaver",
		TYPE_STRING,		(void *)&GR.ScreenSaver,	False,
		"/usr/openwin/bin/xlock -lock -mode life",
"serverNice",		"ServerNice",
		TYPE_INT,		(void *)&GR.ServerNice,		True,
		"0",
"logConsoleOutput",	"LogConsoleOutput",
		TYPE_BOOL,		(void *)&GR.LogConsoleOutput,	False,
		"True",
"authNames",		"AuthNames",
		TYPE_ARGV,		(void *)&GR.authNames,		False,
		"SUN-DES-1 MIT-MAGIC-COOKIE-1",
"harmlessUser",		"HarmlessUser",
		TYPE_STRING,		(void *)&GR.HarmlessUser,	False,
		"openwin",

/*
 * Messages and Prompts
 */
"welcome",		"Message",
		TYPE_STRING,		(void *)&GR.Welcome,		False,
		"Login",
"userNameMsg",		"Message",
		TYPE_STRING,		(void *)&GR.Login,		False,
		"Username:",
"passwordMsg",		"Message",
		TYPE_STRING,		(void *)&GR.Password,		False,
		"Password:",
"loginUsingMsg",	"Message",
		TYPE_STRING,		(void *)&GR.LoginUsingLabel,	False,
		"Login Using:",
"loginButtonMsg",	"Message",
		TYPE_STRING,		(void *)&GR.LoginButton,	False,
		"Login",
"cancelButtonMsg",	"Message",
		TYPE_STRING,		(void *)&GR.CancelButton,	False,
		"Cancel",
"helpButtonMsg",	"Message",
		TYPE_STRING,		(void *)&GR.HelpButton,		False,
		"Help...",
"infoButtonMsg",	"Message",
		TYPE_STRING,		(void *)&GR.InfoButton,		False,
		"WorkStation Info...",
"rejectLoginMsg",	"Message",
		TYPE_STRING,		(void *)&GR.RejectLogin,	False,
		"Login failed, please try again.",
"loginHelpMsg",		"Message",
		TYPE_STRING,		(void *)&GR.LoginHelp,		False,
		"Please enter User ID.",
"noLoginsMsg",		"Message",
		TYPE_STRING,		(void *)&GR.NoLogins,		False,
		"Logins are currently disabled.",
"loginTimeoutMsg",	"Message",
		TYPE_STRING,		(void *)&GR.Timeout,		False,
		"Login has timed out, try again.",
"infoWindowMsg",	"Message",
		TYPE_STRING,		(void *)&GR.InfoTitle,		False,
		"Workstation Information",
"motdMsg",		"Message",
		TYPE_STRING,		(void *)&GR.MotdMsg,		False,
		"Message of the day",
"consoleMsg",		"Message",
		TYPE_STRING,		(void *)&GR.ConsoleMsg,		False,
		"Console messages since last logout",
"infoWindowDoneMsg",	"Message",
		TYPE_STRING,		(void *)&GR.InfoDone,		False,
		"Return to login window...",
"wsNameInfo",		"Message",
		TYPE_STRING,		(void *)&GR.WSName,		False,
		"Workstation Name: ",
"wsTypeInfo",		"Message",
		TYPE_STRING,		(void *)&GR.WSType,		False,
		"Workstation Type: ",
"netDomainInfo",	"Message",
		TYPE_STRING,		(void *)&GR.NetDomain,		False,
		"Network Domain: ",
"inetAddrInfo",		"Message",
		TYPE_STRING,		(void *)&GR.InetAddr,		False,
		"Internet Address: ",
"hostIdInfo",		"Message",
		TYPE_STRING,		(void *)&GR.HostID,		False,
		"Host ID: ",
"opSysInfo",		"Message",
		TYPE_STRING,		(void *)&GR.OpSysName,		False,
		"Operating System: ",
"winSysInfo",		"Message",
		TYPE_STRING,		(void *)&GR.WinSysName,		False,
		"Window System: ",
};

#define NUM_RESOURCES (sizeof(ResourceDefaults) / sizeof(ResourceDefaults[0]))




char *ApplicationName = APPLICATION_NAME;


/*
 * Get a give resource out of the DB, and convert it to the specified
 * type.
 */
static int
GetResource(database, name, class, valueType, def, valuep)
    XrmDatabase database;
    char       *name,
               *class;
    int         valueType;
    char       *def;
    caddr_t    *valuep;		/* RETURN */
{
    char       *type;
    XrmValue    value;
    char       *string;
    char        buffer[BUFSIZ];
    int         len;
    void XmuCopyISOLatin1Lowered();

    if (XrmGetResource(database, name, class, &type, &value)) {
	string = value.addr;
	len = value.size;
    } else if (def) {
	string = def;
	len = strlen(string);
    } else
	return False;

    (void) strncpy(buffer, string, sizeof(buffer));
    buffer[sizeof(buffer) - 1] = '\0';

    switch (valueType) {
    case TYPE_STRING:
	{
	    char       *s = (char *) malloc((unsigned) len + 1);
	    if (s == (char *) NULL)
		FatalError("GetResource - couldn't allocate memory");
	    (void) strncpy(s, string, len);
	    s[len] = '\0';
	    if (*valuep)
		free(*valuep);
	    *((char **) valuep) = s;
	}
	break;
    case TYPE_ENUM:
	XmuCopyISOLatin1Lowered(buffer, buffer);
	if (!strcmp(buffer, "trueifcsh") ||
		strcmp(buffer, "onifcsh") ||
		strcmp(buffer, "yesifcsh") ||
		strcmp(buffer, "enabledifcsh")) {
	    *((enum pty *) valuep) = trueifcsh;
	} else if (!strcmp(buffer, "true") ||
		strcmp(buffer, "on") ||
		strcmp(buffer, "enabled") ||
		strcmp(buffer, "yes")) {
	    *((enum pty *) valuep) = true;
	} else if (!strcmp(buffer, "false") ||
		strcmp(buffer, "off") ||
		strcmp(buffer, "disabled") ||
		strcmp(buffer, "no")) {
	    *((enum pty *) valuep) = false;
	} else {
	    return False;
	}
	break;
    case TYPE_BOOL:
	XmuCopyISOLatin1Lowered(buffer, buffer);
	*((unsigned int *) valuep) =(!strcmp(buffer, "true") ||
				     !strcmp(buffer, "on") ||
				     !strcmp(buffer, "enabled") ||
				     !strcmp(buffer, "yes")) ? True : False;
	break;
    case TYPE_INT:
	*((int *) valuep) = atoi(buffer);
	break;
    case TYPE_FLOAT:
	*((float *) valuep) = (float) atof(buffer);
	break;
    case TYPE_ARGV:
	*((char ***) valuep) = parseArgs(0, buffer);
	break;
    }

    return True;
}

/*
 * Cruise through the resources, initializing the defaults
 *
 * First try loading the ApplicationName.MachineName.resource, then
 * ApplicationName.resource
 */
static void
LoadDefaults(db, userdefaults)
    XrmDatabase db;
    int userdefaults;
{
    int i;
    char name[BUFSIZ], class[BUFSIZ];

    for (i = 0; i < NUM_RESOURCES; i++) {
	if (userdefaults && !ResourceDefaults[i].userdefault)
	    continue;

	(void) sprintf(class,
	    "%s.%s", ApplicationName, ResourceDefaults[i].class);
	(void) sprintf(name,
	    "%s.%s.%s", ApplicationName, GR.hostname, ResourceDefaults[i].name);

	if (!GetResource(db, name, class, ResourceDefaults[i].type,
		(char *) NULL, (caddr_t *) ResourceDefaults[i].value)) {
	    (void) sprintf(name,
		"%s.%s", ApplicationName, ResourceDefaults[i].name);
	    /*
	     * If userdefaults is true, we don't want to clobber the
	     * already existing configuration information
	     */
	    if (userdefaults) {
		GetResource(db, name, class, ResourceDefaults[i].type,
		    (char *) NULL,
		    (caddr_t *) ResourceDefaults[i].value);
	    } else {
		GetResource(db, name, class, ResourceDefaults[i].type,
		    ResourceDefaults[i].default_value,
		    (caddr_t *) ResourceDefaults[i].value);
	    }
	}
    }
    return;
}



#define DEFAULT_SESSION_NAMES "OW SH"
#define DEFAULT_SESSION_INFO "\
Login.OW.sessionLabel: OpenWindows\n\
Login.OW.sessionStart: exec /usr/openwin/lib/owsession\n\
Login.SH.sessionLabel: Console Shell\n\
Login.SH.sessionStart:\n\
Login.SH.killServerOnStart: true\n\
"

Session session_buf;

struct {
    char	*name;			/* name of default */
    int		type;			/* type of default */
    char	*offset;		/* pointer to storage */
    char	*default_value;		/* the default value */
} SessionDefaults[] = {
/*
 * Session defaults
 */
"sessionLabel",
    TYPE_STRING,(char *) &session_buf.sessionlabel,		NULL,
"sessionStart",
    TYPE_STRING,(char *) &session_buf.sessionstart,		NULL,
"loginShell",
    TYPE_BOOL,	(char *) &session_buf.loginshell,		"true",
"usePty",
    TYPE_ENUM,	(char *) &session_buf.usepty,			"trueifcsh",
"restartServerOnStart",
    TYPE_BOOL,	(char *) &session_buf.restartserveronstart,	"false",
"killServerOnStart",
    TYPE_BOOL,	(char *) &session_buf.killserveronstart,	"false",
};

#define NUM_SESSION_DEFAULTS (sizeof(SessionDefaults) / sizeof(SessionDefaults[0]))


static void
InitSessionDefaults()
{
    int i;
    char *off;

    for (i = 0; i < NUM_SESSION_DEFAULTS; i++) {
	off = SessionDefaults[i].offset;
	off = (char *) (off - (char *) &session_buf);
	SessionDefaults[i].offset = off;
    }
    return;
}



/*
 * Load a given session name into specified session
 */
int
LoadSessionInfo(db, name, session)
    XrmDatabase db;
    char *name;
    SessionPtr session;
{
    int i;
    char fullname[BUFSIZ];

    bzero(session, sizeof(Session));
    for (i = 0; i < NUM_SESSION_DEFAULTS; i++) {
	(void) sprintf(fullname, "%s.%s.%s.%s",
		ApplicationName, GR.hostname, name, SessionDefaults[i].name);

	if (!GetResource(db, fullname, (char *) NULL,
		SessionDefaults[i].type, (char *) NULL,
		(caddr_t *) ((char *)session+(int)SessionDefaults[i].offset))) {

	    (void) sprintf(fullname, "%s.%s.%s",
		ApplicationName, name, SessionDefaults[i].name);

	    if (!GetResource(db, fullname, (char *) NULL,
		SessionDefaults[i].type, SessionDefaults[i].default_value,
		(caddr_t *)((char *)session+(int)SessionDefaults[i].offset))) {
		return FALSE;
	    }
	}
    }
    return TRUE;
}


static void
ApplyExclusivityRules(session)
    SessionPtr session;
{
    if (session->killserveronstart) {
	session->restartserveronstart = False;
    }
    return;
}


/*
 * Load all session configurations specified in the defaults file
 */
static void
SetSessionConfig(db, sessionnames)
    XrmDatabase db;
    char **sessionnames;
{
    SessionPtr p;
    char **s;
    int count, i;
    char *sname;

    s = sessionnames;
    count = 0;
    while (*s) {
	count++;
	s++;
    }

    GR.DefaultSession = 0;
    GR.SessionList = (SessionPtr) malloc(count * sizeof(Session));
    p = GR.SessionList;
    bzero(p, count * sizeof(Session));

    s = sessionnames;
    count = 0;
    while (*s) {
	/*
	 * index will probably return NULL for the last name (not
	 * comma terminated)
	 */
	i = strlen(*s);
	sname = (char *) malloc((i + 1) * sizeof(char));
	strncpy(sname, *s, i);
	sname[i] = '\0';

	if (!LoadSessionInfo(db, sname, &p[count])) {
	    /* some kind of an error - clean up this session */
	    free(sname);
	    if (p[count].sessionlabel)
		free(p[count].sessionlabel);
	    if (p[count].sessionstart)
		free(p[count].sessionstart);
	} else {
	    p[count].name = sname;
	    ApplyExclusivityRules(&p[count]);
	    count++;
	}
	s++;
    }
    GR.SessionCount = count;
}



static void
LoadSessionConfig(db)
    XrmDatabase db;
{
    char name[BUFSIZ], class[BUFSIZ];
    char **sessionnames;

    (void) sprintf(class, "%s.%s", ApplicationName, "Sessions");
    (void) sprintf(name, "%s.%s.%s", ApplicationName, GR.hostname, "sessions");

    sessionnames = (char **) NULL;
    if (GetResource(db, name, class, TYPE_ARGV,
			(char *) NULL, (caddr_t *) &sessionnames)
		&& (sessionnames != NULL)) {
	SetSessionConfig(db, sessionnames);
    } else {
	(void) sprintf(name, "%s.%s", ApplicationName, "sessions");
    	if (GetResource(db, name, class, TYPE_ARGV,
			(char *) NULL, (caddr_t *) &sessionnames)
		&& (sessionnames != NULL)) {
	    SetSessionConfig(db, sessionnames);
	} else {
	    XrmDatabase newdb;
	    sessionnames = parseArgs(NULL, DEFAULT_SESSION_NAMES);
	    newdb = XrmGetStringDatabase(DEFAULT_SESSION_INFO);
	    XrmMergeDatabases(newdb, &db);
	    SetSessionConfig(db, sessionnames);
	}
    }
    return;
}







/*
 * build the resource DB.
 */
void
InitResources()
{
    XrmDatabase newDB;
    char *config;

    XrmInitialize();
    GetWorkstationInfo();

    InitSessionDefaults();

    newDB = NULL;
    config = GR.ConfigFile;
    if (config) {
	newDB = XrmGetFileDatabase(config);
	if (!newDB)
	    LogWarning("Can't open configuration file %s\n", config);
    }
    if (!newDB) {
	config = GR.ConfigFile = CONFIGDEFAULT;
	newDB = XrmGetFileDatabase(config);
    }
    LoadDefaults(newDB, False);
    LoadSessionConfig(newDB);
    XrmDestroyDatabase(newDB);
    return;
}


/*
 * figure out other defaults that the user can't specify explicitly
 */
void
DeriveOtherDefaults()
{
    struct passwd *pwd;

    pwd = 0;
    if (GR.HarmlessUser)
	pwd = getpwnam(GR.HarmlessUser);
    if (!pwd) {
	LogWarning("User \'%s\' not found, security is non-optimal", GR.HarmlessUser);
	GR.HarmlessUser = "nobody";
	pwd = getpwnam(GR.HarmlessUser);
	if (!pwd)
	    FatalError("User nobody not found.");
    }
    GR.serverUID = pwd->pw_uid;
    GR.serverGID = pwd->pw_gid;

    return;
}



/*
 *
 */
void
LoadUserDefaults()
{
    XrmDatabase newDB;
    extern struct passwd *loginPW;
    char path[BUFSIZ];

    strcpy(path, loginPW->pw_dir);
    strcat(path, "/.Xdefaults");
    newDB = XrmGetFileDatabase(path);
    if (newDB) {
	LoadDefaults(newDB, True);
	XrmDestroyDatabase(newDB);
    }
    return;
}


/*
 * parse the command line
 */
InitCommandLine(argc, argv)
    int argc;
    char **argv;
{
    int i;

    i = 0;
    while (++i < argc) {
	if (!strcmp(argv[i], "-config")) {
	    i++;
	    GR.ConfigFile = argv[i];
	} else if (argv[i][0] != '-') {
	    GR.tty = argv[i];
	} else {		/* bogus argument */
	    /* can't use logging yet! */
	    fprintf(stderr, "owlogin: Bogus argument (%s)\n", argv[i]);
	}
    }
    if (!GR.tty)
	GR.tty = "console";
}
