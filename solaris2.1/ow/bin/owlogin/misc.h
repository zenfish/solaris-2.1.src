#ident "@(#)misc.h	1.11 91/04/19 OWLOGIN SMI"


#include	<X11/Xlib.h>
#include	<xview/xview.h>
#include	<xview/notify.h>
#include	<X11/Xauth.h>


#define APPLICATION_NAME	"Login"

void	FatalError();
void	LogCrit(), LogWarning(), LogInfo(), LogNotice();

#ifndef NULL
#define NULL 0
#endif

#define DEFAULT_AUTH_FILE "/tmp/.xnews-authXXXXXX"

/*
 * Define the maximum number of characters in the login name
 */
#ifdef sun
#	include	<utmp.h>
	struct utmp	utmp;
#	define NMAX	sizeof(utmp.ut_name)
#else
#	define NMAX	8		/* a random, but reasonable number */
#endif





/*
 * Session config structures
 */
enum pty {
    true,
    false,
    trueifcsh
};

typedef struct {
    char		*name;
    char		*sessionlabel;
    char		*sessionstart;
    unsigned int	loginshell;
    enum pty		usepty;
    unsigned int	restartserveronstart;
    unsigned int	killserveronstart;
} Session, *SessionPtr;


/* 
 * Generic config structures
 */
typedef struct {
    /*
     * User configurable resources
     */
    char		*Server;
    char		*ServerArgs;
    char		*Display;
    char		*ConfigFile;
    char		*WorkspaceColor;
    char		*WindowColor;
    char		*BigTextFont;
    char		*OpenWinHome;
    int			ConsoleLogSize;
    int			LoginTimeout;
    int			ScreenSaverTimeout;
    char		*ScreenSaver;
    int			ServerNice;
    unsigned int	LogConsoleOutput;
    char		**authNames;
    char		*HarmlessUser;

    /*
     * session configuration information
     */
    SessionPtr		SessionList;
    int			SessionCount;
    int			DefaultSession;

    /*
     * Messages and other strings
     */
    char		*Welcome;
    char		*Login;
    char		*Password;
    char		*LoginUsingLabel;
    char		*LoginButton;
    char		*CancelButton;
    char		*HelpButton;
    char		*InfoButton;
    char		*RejectLogin;
    char		*LoginHelp;
    char		*NoLogins;
    char		*Timeout;
    char		*InfoTitle;
    char		*MotdMsg;
    char		*ConsoleMsg;
    char		*InfoDone;
    char		*WSName;
    char		*WSType;
    char		*NetDomain;
    char		*InetAddr;
    char		*HostID;
    char		*OpSysName;
    char		*WinSysName;


    /*
     * End of user definable attributes
     */

    /*
     * host information
     */
    char		*hostname;
    char		*domainname;
    char		*osrelease;
    char		*workstationtype;
    char		*inetaddr;
    char		*motd;
    char		*windowsystem;
    long		hostid;

    /*
     * misc cached stuff
     */
    char		*tty;
    int			serverUID;
    int			serverGID;
    Xv_opaque		loginframe;
    Xv_opaque		infoframe;
    Xv_opaque		helpframe;
    Xv_opaque		console_log;
    Xv_opaque		bigfont;
    char		*consolelogfile;

    /*
     * Authentification stuff
     */
    Xauth		**authorizations;	/* authorization data */
    int			authNum;	/* number of authorization structs */
    int			*authNameLens;	/* authorization protocol name len */
    int			authNameNum;	/* number of authorization names */
    char		*authFile;	/* file to store authorization in */
    char		*tmpAuthFile;	/* user auth file, if not in $HOME */
    char		*userAuthDir;	/* backup directory for tickets */

} GlobalResources;

extern GlobalResources GR;
extern Notify_client client;
