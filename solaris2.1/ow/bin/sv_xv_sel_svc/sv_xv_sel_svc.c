#include <stdio.h>
#include <errno.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <xview/notify.h>
#include <X11/Xlib.h>
#include "seln_svc.h"

#ifdef SYSV
#ifndef bzero
#define bzero(a,b) memset(a,0,b)
#endif
#endif

#define SOCKET_NAME "/tmp/.sv_xv_sel_svc"	/* Name of the socket */
#define LOCK_NAME "/tmp/.sv_xv_sel_svc.lock"	/* Name of the lock */
#define RECONNECT "Reconnect to server"
#define DELAY 5

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

int   fd;						/* socket */
int   debugging;                                /* Debugging */
FILE  *err_fd;

int   connect_error = 0;                        /* flag to ignore certain
						   errors */
void  SignalHandler();

void HandleSig();

main(argc, argv)
int             argc;
char          **argv;
{
        int    ntfyClient,			
	       IOErrorHandler(),
	       connected = FALSE;

	struct sockaddr_un	selSvc;
	static Notify_value ConnectionHandler();

	if ((argc > 1) && strcmp(argv[1], "-d") == 0)
		debugging = 1;

	if ( debugging ) {
	    err_fd = fopen( "/tmp/sel", "w" );
	    if (err_fd == NULL) {
		fprintf(stderr,
			"Cannot open error file /tmp/sel.  Using stderr...\n");
		err_fd = stderr;
	    }
	}

	if ((fd = socket(AF_UNIX, SOCK_STREAM, 0)) < 0) {
		fprintf(stderr, "%s: Unable to create socket.\n", argv[0]);
                exit(1);
        }

        selSvc.sun_family = AF_UNIX;
        strcpy(selSvc.sun_path, SOCKET_NAME);

			 /* Prevent more than one sv_xv_sel_svc from running */
	if (open(LOCK_NAME, O_EXCL | O_CREAT, 0777) < 0) {
		switch (errno) {
		case EEXIST:	/* Another sv_xv_sel_svc is starting up at   */
				/* the same time we are.  We                 */
			       	/* will delay DELAY seconds and then try to  */
			       	/* rendezvous with the new sv_xv_sel_svc.    */
			       	/* If it doesn't respond, we will assume the */
			       	/* lock was bogus, and we will becme the new */
			       	/* sv_xv_sel_svc.			     */
			sleep (DELAY);
				/* If ConnectToSelSvc returns, it means, we  */
				/* must now become the sel svc.  If it does  */
				/* not return, it means we encountered an    */
				/* error or we were able to rendezvous with  */
				/* a slow to respond sv_sv_sel_svc.          */
			ConnectToSelSvc(fd, selSvc);
			connected = TRUE;
			break;
		default:
			fprintf(stderr,
			    "sv_xv_sel_svc: Unable to create lock file ``%s''",
			    					     LOCK_NAME);
			perror("open");
			exit(1);
		}
	} 
		
	if (!connected) {
		ConnectToSelSvc(fd, selSvc);
		/* the connect call might have messed up the fd for the 
		   bind(), so get the socket again. */
		if ((fd = socket(AF_UNIX, SOCK_STREAM, 0)) < 0) {
		    fprintf(stderr, "%s: Unable to create socket.\n", argv[0]);
		    exit(1);
		}
        }

        /* Old sv_xv_sel_svc did not exist, so now I become the new sel svc. */
        /* Bind the socket to a name for use with future connections
	   If bind fails, still continue to run, but don't listen() */
	if (bind (fd, (struct sockaddr *)&selSvc,
		  sizeof(struct sockaddr_un)) < 0) {
	    perror("sv_xv_sel_svc warning: binding stream socket");
	    connect_error = True;
	}
		
	unlink(LOCK_NAME); 		               /* Remove the lock. */
	if (!connect_error) {
	    listen(fd, 5);
	    (void) notify_set_input_func((Notify_client)&ntfyClient,
					 ConnectionHandler, fd);
	}

	XSetIOErrorHandler (IOErrorHandler);  /* Catch the server close down */

	seln_init_service(argc, argv, debugging);

	/* Normally XSetIOErrorHandler should be able to take care of these
	 * signals. Because of notifier usage, we need to catch the following
	 * signals through notifier.
	 */
	(void)notify_set_signal_func((Notify_client)&ntfyClient,
				     (Notify_func)SignalHandler,
				     SIGHUP, NOTIFY_ASYNC );
	(void)notify_set_signal_func((Notify_client)&ntfyClient,
				     (Notify_func)SignalHandler,
			             SIGINT, NOTIFY_ASYNC );
	(void)notify_set_signal_func((Notify_client)&ntfyClient,
				     (Notify_func)SignalHandler,
			       	     SIGQUIT, NOTIFY_ASYNC );
	(void)notify_set_signal_func((Notify_client)&ntfyClient,
				     (Notify_func)SignalHandler,
			       	     SIGABRT, NOTIFY_ASYNC );

	if ( debugging )  {
		fprintf( err_fd,"main: Entering notify_start..\n");
		fflush( err_fd );
	}

	(void) notify_start();
	
	if ( debugging ) {
		fprintf(err_fd,"Exited notify_start.\nunlinking /tmp files.\n");
		fflush( err_fd );
	}

	close(fd);
	unlink(SOCKET_NAME);
	exit(0);
}

/* Another sv_xv_sel_svc has been started, It is sending us a message to   */
/* reconnect to the server.  Currently we just read its request and ignore */
/* it.  The next version should be smart enough to reconnect to a server.  */

static Notify_value
ConnectionHandler(client, fd)
Notify_client   client;
int             fd;
{
        int  msgfd, rval;
        char buf[1024];
 
        /* Accept a connection from the new sv_xv_sel_svc. */
        msgfd = accept(fd, (struct sockaddr *)0, (int *)0);
        if (msgfd == -1)
                perror("sv_xv_sel_svc: accept failed");
        else do {
                bzero (buf, sizeof buf);
                if ((rval = read(msgfd, buf, 1024)) < 0)
                        perror("sv_xv_sel_svc: reading stream message");
                else if (rval == 0)
			/* End of Connection, don't do anything */
			;
                else if (strcmp(RECONNECT, buf) == 0) {
                	/*      client = ConnectToServer(0, NULL);  */
			;
		}
        } while (rval > 0);
        close (msgfd);
        return (NOTIFY_DONE);
}

int ConnectToSelSvc(fd, selSvc)
int fd;
struct sockaddr_un	selSvc;
{

        /* Try to connect up to an already running sel svc */
        if (connect (fd, (struct sockaddr *)&selSvc,
                                        sizeof(struct sockaddr_un)) < 0) {
		switch (errno) {
                case ECONNREFUSED:  /* looks like the sel svc is not around. */
		case EPERM:         /* died, but socket not cleaned up */
                        if (unlink(SOCKET_NAME) < 0) {
				fprintf (stderr,
				      "sv_xv_sel_svc: Unable to remove ``%s''",
								   SOCKET_NAME);
                                perror("unlink");
				connect_error = True;
                                /* exit(1); */
                        }
                case ENOENT:
                        break;
                default:
                        perror("sv_xv_sel_svc warning: connecting to stream socket");
			unlink(LOCK_NAME);
			connect_error = True;
                        /* exit (1); */
                }
        } else {                        /* Was able to connect. */
                if (write (fd, RECONNECT, sizeof(RECONNECT)) < 0) {
                        perror("sv_xv_sel_svc: writing on stream socket");
                        exit(1);
                }

		/* Since a sel svc is already running, just exit */
                fprintf (stderr,
			       "sv_xv_sel_svc: Exiting... detected a version ");
		fprintf (stderr,
			       "of sv_xv_sel_svc (SunView to XView\n");
		fprintf (stderr, "selection service) already running.\n");

		unlink(LOCK_NAME);
                exit(0);
        }
}

int
IOErrorHandler(display)
Display display;
{
	/* Clean up and exit. */
	if ( debugging )  {
		fprintf(err_fd,"IOErrorHandler: Socket_NAME %s\n",SOCKET_NAME);
		fflush( err_fd );
	}
	close(fd);
	unlink(SOCKET_NAME);
	exit(0);
}


void
SignalHandler( seln_svc, signal, when )
Notify_client       seln_svc;
int                 signal;
Notify_signal_mode  when;
{
	/* Clean up and exit. */
	if ( debugging )  {
		fprintf( err_fd,"SignalHandle: signal %d\n", signal );
		fflush( err_fd );
	}
	pmap_unset(seln_svc_program, SELN_VERSION);
	close(fd);
	unlink(SOCKET_NAME);
	exit(0);
}
