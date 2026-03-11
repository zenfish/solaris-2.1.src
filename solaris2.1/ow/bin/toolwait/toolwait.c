#include <X11/Xlib.h>
#include <X11/X.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/time.h>
#include <signal.h>
#ifdef SYSV
#include <unistd.h>
#endif

#define TRUE 1
#define FALSE 0

static Display * dpy;
extern int errno;

Usage(str)
char * str;
{
   fprintf(stderr, "%s\n", str);
   fprintf(stderr, "Usage: toolwait [options] command \n");
   fprintf(stderr, "options:\n");
   fprintf(stderr, "   -timeout [timeout in seconds]\n");
   fprintf(stderr, "   -diplay display-name\n");
   fprintf(stderr, "   -help (This Message)\n");
   exit(1);
}

myalarm()
{
   XCloseDisplay(dpy);
   exit(2);
}

child_handler()
{
  int status;

  wait(&status);
  exit(status);
}

start_tool(tool)
char ** tool;
{
  pid_t pid;

  if ((pid = fork()) == 0) {
     /*  Child  */
     execvp(tool[0], tool);
     fprintf(stderr, "toolwait - Could not start %s: ", tool[0]);
     perror(NULL);
     exit(-1);
  } else {
     /*  toolwait  */
     if (pid == -1) {
        fprintf(stderr, "toolwait - Could not start %s: ", tool[0]);
        perror(NULL);
        exit(-1);
     }
     signal(SIGCHLD, (void(*)())child_handler);
  }   
}
 
main(argc, argv)
int argc;
char ** argv;

{

 Window root, parent, * children;
 unsigned int done, * nchildren, *orig;
 char * display;
 XWindowAttributes attrs;
 int i, command, timeout, screen, numscreens, newchild;
 extern int toolwait_error();
 struct timeval sleeptime;

 timeout = 15;
 display = (char *) getenv("DISPLAY");
 if ( display == NULL ) display = "None";
 command = FALSE;

 if (argc < 2) 
    Usage("Too few arguements");

 for (i=1; i<argc; i++) {
     char * s = argv[i];
     int n = strlen(s);

     if (!strncmp("-timeout", s, strlen("-timeout")))
        if (++i < argc)
           timeout = atoi(argv[i]);
        else
           Usage("Timeout is a value in seconds");
     else if (!strncmp("-display", s, strlen("-display")))
        if (++i < argc)
           display = argv[i];
        else
           Usage("display is a valid display name");
     else if (!strncmp("-help", s, strlen("-help"))) {
        Usage("");
	}
     else if (!strncmp("--", s, strlen("--"))) {
           i++;
	   if (argv[i] != NULL)
              command = TRUE;
           break;
        }
     else {
        command = TRUE;
        break;
        }
 }

 if (!command)
    Usage("Must specify a command");

 if((dpy = XOpenDisplay(display)) == NULL) {
   fprintf(stderr, "%s: Couldn't open display: %s\n", argv[0], display);
   fprintf(stderr, "Trying to start %s anyway.\n", argv[i]);
   start_tool(&argv[i]);
   exit(-1);
 }

 XSetErrorHandler(toolwait_error);

 numscreens = ScreenCount(dpy);
 nchildren = (unsigned int *) malloc(numscreens*sizeof(unsigned int *));
 if (nchildren == NULL) {
    fprintf(stderr, "%s: Can't malloc memory.\n", argv[0]);
    fprintf(stderr, "Trying to start %s anyway.\n", argv[i]);
    start_tool(&argv[i]);
    exit(-1);
 }

 orig = (unsigned int *) malloc(numscreens*sizeof(unsigned int *));
 if (orig == NULL) {
    fprintf(stderr, "%s: Can't malloc memory.\n", argv[0]);
    fprintf(stderr, "Trying to start %s anyway.\n", argv[i]);
    start_tool(&argv[i]);
    exit(-1);
 }


 for (screen=0; screen < numscreens; screen++) {
     if (!XQueryTree(dpy, RootWindow(dpy, screen), &root, &parent, 
                     &children, &orig[screen])) {
         fprintf(stderr, "%s: Couldn't query the window tree.\n", argv[0]);
         fprintf(stderr, "Trying to start %s anyway.\n", argv[i]);
         start_tool(&argv[i]);
         exit(-1);
     }
 }


 start_tool(&argv[i]);
 signal(SIGALRM, (void (*)())myalarm);
 alarm(timeout);
 sleeptime.tv_sec = 0;
 sleeptime.tv_usec = 500000;

 done = 0;
 while (!done) {
    select(0, NULL, NULL, NULL, &sleeptime);
    for (screen=0; screen < numscreens; screen++) {
        if (!XQueryTree(dpy, RootWindow(dpy, screen), &root, &parent, 
                        &children, &nchildren[screen])) {
            fprintf(stderr, "%s: Couldn't query the window tree.\n", argv[0]);
            break;
        } 
        if (nchildren[screen] != orig[screen]) {
           for (i=orig[screen]; i < nchildren[screen]; i++) {
               XGetWindowAttributes(dpy, XmuClientWindow(dpy, children[i]),
                                    &attrs);
               if (attrs.map_state == IsViewable) {
                  done = 1;
                  break;
               }
           }
           if (done) break;
        }
        XFree((caddr_t)children);
    }  /* for loop */

 }
 free(nchildren);
 free(orig);
}

int toolwait_error(dpy, err)
Display * dpy;
XErrorEvent * err;

{
 XCloseDisplay(dpy);
 exit(0);
}
