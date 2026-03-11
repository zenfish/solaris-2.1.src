/*	static  char sccsid[] = "@(#)agent.x 2.1 90/06/27 Copyr 1989 Sun Micro";
	agent.x

#ifdef RPC_XDR
%#include "rtable.h"
#endif

*/

%extern u_long transient;

enum Register_Status {
	register_succeeded=0,
	register_failed=1, de_registered=2,
	register_confused=3
};

enum Update_Status {
	update_succeeded=0,
	update_failed=1
};

%extern Register_Status request_deregistation();

%extern Register_Status request_registration();

%extern void init_agent();

%extern void destroy_agent();

/*	The AGENTPROG actually isn't used for callback.
	A transient number will be generated instead.  It's
	just declared here as a "syntax" holder for rpcgen
*/
program AGENTPROG {
        version AGENTVERS {
                Update_Status update_callback(Table_Res) = 1;
        }=1;
}=00;
