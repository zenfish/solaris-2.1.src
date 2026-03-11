#ident "@(#)saver.c	1.7 91/04/17 OWLOGIN SMI"

#include "misc.h"
#include <pwd.h>

void NiceServer();

int screensaver_is_up;


#define CLIENT &screensaver_is_up


#ifndef DEBUGUI
static void
ScreenSaverDied()
{
    void ClearMessage();
    void owl_CleanupTmpAuthFile();
    void login_activate();

    NiceServer(GR.ServerNice);

    screensaver_is_up = False;

    xv_set(GR.helpframe, XV_SHOW, False, NULL);
    xv_set(GR.infoframe, XV_SHOW, False, NULL);
    login_activate();
    owl_CleanupTmpAuthFile();
    return;
}
#endif


void
StartScreenSaver()
{
#ifndef DEBUGUI
    int pid;
    char **argv;
#endif
    void SetUserAuthorization();
    void SetupUserEnv();
    char **parseArgs();


#ifndef DEBUGUI
    screensaver_is_up = True;
    owl_AllocateTmpAuthFile();

    switch(pid = fork()) {
	case 0:
	    argv = parseArgs((char **) NULL, GR.ScreenSaver);
	    SetupUserEnv((struct passwd *) NULL, True);
	    SetUserAuthorization();
	    execv(argv[0], argv);
	    LogWarning("exec of screen saver failed (%m)");
	    exit(-1);
	    break;
	case -1:
	    LogWarning("Couldn't fork screen saver (%m)");
	    break;
	default:
	    notify_set_wait3_func(CLIENT, ScreenSaverDied, pid);
	    NiceServer(10);
	    break;
    }
#endif
    return;
}
