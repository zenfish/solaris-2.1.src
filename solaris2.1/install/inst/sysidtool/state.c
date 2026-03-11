
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

/*
 * Deal with the state saved by the sysIDtool programs. This
 * state includes:
 *	if the system was in a configured state or not
 *	if the bootparams request for the system's configuration
 *		succeeded.
 *	if the system is being configured on a network
 *	if the system's name service (if any) was autobound
 *	if the system's network (if any) is subnetted
 *	the TERM type
 */

#pragma	ident	"@(#)state.c	1.14	92/06/17 SMI"

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/stat.h>
#include "admin/adm_fw.h"
#include "sysidtool.h"

/*
 * Local defines
 */
#define STATE_FILE	"/etc/.sysIDtool.state"
#define SET		'1'

/*
 * Local shared variables.
 */

static char *state_file_path = NULL;

/*
 * Function to remove last component in a pathname.
 * (Function taken from libadmutil.)
 */
static void 
remove_component(char *path)
{
	char *p;

	p = strrchr(path, '/'); 		/* find last '/' 	*/
	if (p == NULL) {
		*path = '\0';			/* set path to null str	*/
	} else {
		*p = '\0';			/* zap it 		*/
	}
}

/*
 * Function to traverse a symlink path to find the real file at the end of
 * the rainbow.
 * (Function taken from libadmutil.)
 */
static int
trav_link(char **path)
{
	static char newpath[MAXPATHLEN];
	char lastpath[MAXPATHLEN];
	int len;
	char *tp;

	strcpy(lastpath, *path);
	while ((len = readlink(*path, newpath, sizeof(newpath))) != -1) {
		newpath[len] = '\0';
		if (newpath[0] != '/') {
			tp = strdup(newpath);
			remove_component(lastpath);
			sprintf(newpath, "%s/%s", lastpath, tp);
			free(tp);
		}
		strcpy(lastpath, newpath);
		*path = newpath;
	}

	/*
	 * ENOENT or EINVAL is the normal exit case of the above loop.
	 */
	if ((errno == ENOENT) || (errno == EINVAL))
		return (0);
	else
		return (-1);
}

/*
 * Find the state file.
 */

static char *
find_state_file()
{
	char *path;

	if (state_file_path == NULL) {
		path = STATE_FILE;
		if (trav_link(&path) == 0) {
			state_file_path = strdup(path);
		} else {
			state_file_path = STATE_FILE;
		}
	}
	return(state_file_path);
}

/*
 * Read the state from the state file and return to caller.
 */
int
get_state( sys_configured, sys_bootparamed, sys_networked,
	   sys_autobound, sys_subnetted, sys_passwd, term_type, err_num )
int *sys_configured, *sys_bootparamed, *sys_networked;
int *sys_autobound, *sys_subnetted, *sys_passwd;
char *term_type;
int *err_num;
{
	FILE *fp;
	char tmp[MAXPATHLEN+1];
	int tlen;

	*sys_configured = FALSE;
	*sys_bootparamed = FALSE;
	*sys_networked = FALSE;
	*sys_autobound = FALSE;
	*sys_subnetted = FALSE;
	*sys_passwd = FALSE;
	*term_type = NULL;
	*err_num = 0;

        if((fp = fopen(find_state_file(),"r")) == NULL) {
#ifdef DEBUG
		printf("sysIDtool %s couldn't be opened: errno = %d\n",
			find_state_file(), errno);
		fflush(stdout);
#endif DEBUG
		*err_num = errno;
                return(ADM_FAILURE);
        }

#ifdef DEBUG
        printf("%s opened\n",find_state_file());
	fflush(stdout);
#endif DEBUG

	/* 
	 * Read each state component.
	 */
        if(fgets(tmp, MAXPATHLEN, fp) != NULL){

#ifdef DEBUG
		printf("read %s from %s\n",tmp, find_state_file());
		fflush(stdout);
#endif DEBUG
		if(tmp[0] == SET)
                	*sys_configured = TRUE;
        }
	else {
        	fclose(fp);
		return(ADM_FAILURE);
	}

        if(fgets(tmp, MAXPATHLEN, fp) != NULL){

#ifdef DEBUG
		printf("read %s from %s\n",tmp, find_state_file());
		fflush(stdout);
#endif DEBUG
		if(tmp[0] == SET)
                	*sys_bootparamed = TRUE;
        }
	else {
        	fclose(fp);
		return(ADM_FAILURE);
	}

        if(fgets(tmp, MAXPATHLEN, fp) != NULL){

#ifdef DEBUG
		printf("read %s from %s\n",tmp, find_state_file());
		fflush(stdout);
#endif DEBUG
		if(tmp[0] == SET) {
                	*sys_networked = TRUE;
		}
        }
	else {
        	fclose(fp);
		return(ADM_FAILURE);
	}

        if(fgets(tmp, MAXPATHLEN, fp) != NULL){

#ifdef DEBUG
		printf("read %s from %s\n",tmp, find_state_file());
		fflush(stdout);
#endif DEBUG
		if(tmp[0] == SET) {
                	*sys_autobound = TRUE;
		}
        }
	else {
        	fclose(fp);
		return(ADM_FAILURE);
	}

        if(fgets(tmp, MAXPATHLEN, fp) != NULL){

#ifdef DEBUG
		printf("read %s from %s\n",tmp, find_state_file());
		fflush(stdout);
#endif DEBUG
		if(tmp[0] == SET) {
                	*sys_subnetted = TRUE;
		}
        }
	else {
        	fclose(fp);
		return(ADM_FAILURE);
	}

	if(fgets(tmp, MAXPATHLEN, fp) != NULL){

#ifdef DEBUG
		printf("read %s from %s\n",tmp, find_state_file());
		fflush(stdout);
#endif DEBUG
		if(tmp[0] == SET) {
			*sys_passwd = TRUE;
		}
	}
	else {
		fclose(fp);
		return(ADM_FAILURE);
	}

        if(fgets(term_type, MAX_TERM + 1, fp) != NULL){

		tlen = strlen(term_type);
		if ((tlen > 0) && (*((char *)(term_type + tlen - 1)) == '\n')) {
			*((char *)(term_type + tlen - 1)) = NULL;
		}
#ifdef DEBUG
		printf("read %s from %s\n",term_type, find_state_file());
		fflush(stdout);
#endif DEBUG
        }
	else {
		*term_type = NULL;
        	fclose(fp);
		return(ADM_FAILURE);
	}

        fclose(fp);

	return(ADM_SUCCESS);
}


/*
 * Write the state into the state file.
 */
int
put_state( sys_configured, sys_bootparamed, sys_networked,
	   sys_autobound, sys_subnetted, sys_passwd, term_type )
int sys_configured, sys_bootparamed, sys_networked;
int sys_autobound, sys_subnetted, sys_passwd;
char *term_type;
{
	mode_t cmask;	/* Current umask */
	FILE *fp;

	cmask = umask((mode_t) 022);
        fp = fopen(find_state_file(),"w");
	umask(cmask);

        if(fp == NULL) {
#ifdef DEBUG
		printf("sysIDtool %s couldn't be opened: errno = %d\n",
			find_state_file(), errno);
		fflush(stdout);
#endif DEBUG
                return(ADM_FAILURE);
        }

#ifdef DEBUG
        printf("%s opened\n",find_state_file());
	fflush(stdout);
#endif DEBUG

	/* 
	 * Write each state component.
	 */
        fprintf(fp, "%d\t%s\n", sys_configured, MSG(PRE_CONFIG));

#ifdef DEBUG
	printf("wrote %d to %s\n",sys_configured, find_state_file());
	fflush(stdout);
#endif DEBUG

        fprintf(fp, "%d\t%s\n", sys_bootparamed, MSG(BOOTPARAMED));

#ifdef DEBUG
	printf("wrote %d to %s\n",sys_bootparamed, find_state_file());
	fflush(stdout);
#endif DEBUG

        fprintf(fp, "%d\t%s\n", sys_networked, MSG(ON_NETWORK));

#ifdef DEBUG
	printf("wrote %d to %s\n",sys_networked, find_state_file());
	fflush(stdout);
#endif DEBUG

        fprintf(fp, "%d\t%s\n", sys_autobound, MSG(AUTOBOUND));

#ifdef DEBUG
	printf("wrote %d to %s\n",sys_autobound, find_state_file());
	fflush(stdout);
#endif DEBUG

        fprintf(fp, "%d\t%s\n", sys_subnetted, MSG(SUBNETS));

#ifdef DEBUG
	printf("wrote %d to %s\n",sys_subnetted, find_state_file());
	fflush(stdout);
#endif DEBUG

	fprintf(fp, "%d\t%s\n", sys_passwd, MSG(SYSPASSWD));

#ifdef DEBUG
	printf("wrote %d to %s\n",sys_passwd, find_state_file());
	fflush(stdout);
#endif DEBUG

        fprintf(fp, "%s\n", term_type);

#ifdef DEBUG
	printf("wrote %s to %s\n",term_type, find_state_file());
	fflush(stdout);
#endif DEBUG

        fclose(fp);
	sync();
	sync();
	return(ADM_SUCCESS);
}
