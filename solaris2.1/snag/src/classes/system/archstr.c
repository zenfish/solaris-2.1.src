#ident "@(#)archstr.c 1.23 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <string.h>
#include "string_op.h"
#include <admin/adm_fw.h>
#include <libintl.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"
#include "cl_install_parms.h"

static char thishost[SYS_NMLN];	/* for error messages */
/* could be pointer rather than array if we get hostname another way */

static void
get_hostname()
{
	static initialized = 0;

	if (! initialized) {
		/* get name of host we're running on for error messages */
		if (sysinfo(SI_HOSTNAME, thishost, sizeof(thishost)) <= 0)
			strcpy(thishost, "");
	}

	return;
}

int
get_arch_strings(
		char **instruction_set,
		char **implementation_arch,
		char **os_name,
		char **os_version
		)
{
	Adm_arg *argp;

	if (adm_args_geti(SYS_INSTRUCTION_SET_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		return (SYS_RET_NO_INSTRUCTION_SET);
	} else {
		*instruction_set = strlwr(strdup(argp->valuep));
	}
	if (adm_args_geti(SYS_IMPLEMENTATION_ARCH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		free(*instruction_set);
		return (SYS_RET_NO_IMPLEMENTATION_ARCH);
	} else {
		*implementation_arch = strlwr(strdup(argp->valuep));
	}
	if (adm_args_geti(SYS_OS_NAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		free(*instruction_set);
		free(*implementation_arch);
		return (SYS_RET_NO_OS_NAME);
	} else {
		*os_name = strdup(argp->valuep);
	}
	if (adm_args_geti(SYS_OS_VERSION_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		free(*instruction_set);
		free(*implementation_arch);
		free(*os_name);
		return (SYS_RET_NO_OS_VERSION);
	} else {
		*os_version = strdup(argp->valuep);
	}
	return (0);
}


char *
arch_xlate(int arch_err)
{
	switch (arch_err) {
	case SYS_RET_NO_INSTRUCTION_SET:
		return (SYS_INSTRUCTION_SET_PAR);
	case SYS_RET_NO_IMPLEMENTATION_ARCH:
		return (SYS_IMPLEMENTATION_ARCH_PAR);
	case SYS_RET_NO_OS_NAME:
		return (SYS_OS_NAME_PAR);
	case SYS_RET_NO_OS_VERSION:
		return (SYS_OS_VERSION_PAR);
	}
}


#define remove_trailing_slashes(string) {               \
	int len = strlen(string);                       \
	while ((len > 1) && ((string)[len-1] == '/')) { \
		(string)[len-1] = '\0';                 \
		--len;                                  \
	}                                               \
	}
/*
 * removing trailing slashes is not a big enough change
 * to the parameter to bother parroting the new value
 * back to the caller
 */

void
default_run_paths(char *method_name, char *hostname,
    char *instruction_set, char *implementation_arch,
    char *os_name, char *os_version,
    char **bootnamep,
    char **rootpathp, char **swappathp, char **dumppathp)
{
	char workbuffer[SYS_MAXLINELEN];
	char *oldmem = NULL;
	char *origswappath = "";
	char *hierarchyp = "/export";

	get_hostname();

	if (strlen(instruction_set) == 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    method_name, SYS_INSTRUCTION_SET_PAR);
		exit(ADM_FAILURE);
	}

	if (strlen(implementation_arch) == 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    method_name, SYS_IMPLEMENTATION_ARCH_PAR);
		exit(ADM_FAILURE);
	}

	if (strlen(os_name) == 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    method_name, SYS_OS_NAME_PAR);
		exit(ADM_FAILURE);
	}

	if (strlen(os_version) == 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    method_name, SYS_OS_VERSION_PAR);
		exit(ADM_FAILURE);
	}

	if (bootnamep) {
		if ((*bootnamep == NULL) || (strlen(*bootnamep) == 0)) {
			if ((strncmp(os_version, "4.", 2) == 0) &&
			    ((strncmp(instruction_set, "sun3", 4) == 0) ||
			    (strncmp(instruction_set, "sun4", 4) == 0))) 
				/* 4.x client, use 4.x format of boot prog name */
				sprintf(workbuffer, "%s.%s.%s.%s", SYS_BOOTPROG4X,
				    implementation_arch, os_name, os_version);
			else
				/* 5.x client, use 5.x format of boot prog name */
				sprintf(workbuffer, "inetboot.%s.%s.%s",
				    implementation_arch, os_name, os_version);
			*bootnamep = strdup(workbuffer);
			/*
			 * don't parrot possibly changed param back to invoker
			 * since it can never be overridden anyway
			 */
		}
	}

	if (rootpathp) {
		oldmem = NULL;
		if ((*rootpathp == NULL ) || (strlen(*rootpathp) == 0)) {
			sprintf(workbuffer, "root/%s", hostname); 
			*rootpathp = strdup(workbuffer);
			oldmem = *rootpathp;
		}
		remove_trailing_slashes(*rootpathp);
		if ((strlen(*rootpathp) != (size_t)0) &&
		    (strlen(*rootpathp) < (size_t)2)) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    method_name,
			    *rootpathp, SYS_ROOTPATH_PAR);
			exit(ADM_FAILURE);
		}
		if ((strlen(*rootpathp) != (size_t)0) &&
		    ((*rootpathp)[0] != '/')) {
			sprintf(workbuffer, "%s/%s", hierarchyp, *rootpathp);
			*rootpathp = strdup(workbuffer);
			if (oldmem)
				free (oldmem);
			adm_args_set(SYS_ROOTPATH_PAR, ADM_STRING, 
			    strlen(*rootpathp), *rootpathp);
		}
	}
		
	if (swappathp) {
		if (*swappathp != NULL)
			origswappath = *swappathp;
		oldmem = NULL;
		if ((*swappathp == NULL ) || (strlen(*swappathp) == 0)) {
			sprintf(workbuffer, "swap/%s", hostname); 
			*swappathp = strdup(workbuffer);
			oldmem = *swappathp;
		}
		remove_trailing_slashes(*swappathp);
		if ((strlen(*swappathp) != (size_t)0) &&
		    (strlen(*swappathp) < (size_t)2)) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    method_name,
			    *swappathp, SYS_SWAPPATH_PAR);
			exit(ADM_FAILURE);
		}
		if ((strlen(*swappathp) != (size_t)0) &&
		    ((*swappathp)[0] != '/')) {
			sprintf(workbuffer, "%s/%s", hierarchyp, *swappathp);
			*swappathp = strdup(workbuffer);
			if (oldmem)
				free (oldmem);
			adm_args_set(SYS_SWAPPATH_PAR, ADM_STRING, 
			    strlen(*swappathp), *swappathp);
		}
	}

	if (dumppathp) {
		if ((*dumppathp == NULL ) || (strlen(*dumppathp) == 0)) {
			*dumppathp = ""; 
		}
		if ((strcmp(*dumppathp, origswappath) == 0) || 
		    (strcmp(*dumppathp, *swappathp) == 0) ||
		    (strcmp(*dumppathp, hostname) == 0)) {
			/*
			 * dumppath same as swappath means 
			 * "place dump in swap space"
			 * Underlying methods expect this to be noted by
			 * passing in dumppath=""
			 * 
			 * We may inadvertently get dump path passed in 
			 * either "same literal value as swap" or the
			 * actual name of the client host.  Detect these
			 * args and change them to what they should
			 * have been.  
			 */
			*dumppathp = ""; 
		}
		remove_trailing_slashes(*dumppathp);
		if ((strlen(*dumppathp) != (size_t)0)
		    && ((*dumppathp)[0] != '/')) {
			sprintf(workbuffer, "%s/%s", hierarchyp, *dumppathp);
			*dumppathp = strdup(workbuffer);
			adm_args_set(SYS_DUMPPATH_PAR, ADM_STRING, 
			    strlen(*dumppathp), *dumppathp);
		}
	}
		
	return;
}

static char *install_rootpath = "uninitialized";
static char *install_bootprog = "uninitialized";

static int
get_install_os_pathnames(char *method_name, char *install_servername,
    char *hierarchy,
    char *instruction_set, char *implementation_arch,
    char *os_name, char *os_version)
{
	static char *obtained_instruction_set = "";
	static char *obtained_implementation_arch = "";
	static char *obtained_os_name = "";
	static char *obtained_os_version = "";
	Adm_data *inargs, *outargs;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;

	get_hostname();

	/*
	 * if called multiple times with different architecture parameters,
	 * will always function correctly and will always perform
	 * reasonably quickly
	 * however will not necessarily perform as fast as possible,
	 * since only the most recently returned values are remembered
	 */
	if ((strcmp(instruction_set, obtained_instruction_set) == 0)
	    && (strcmp(implementation_arch, obtained_implementation_arch) == 0)
	    && (strcmp(os_name, obtained_os_name) == 0)
	    && (strcmp(os_version, obtained_os_version) == 0))
		return(0);

	inargs = adm_args_newh();
	adm_args_puta(inargs, INST_INST_SET_ARCH_PAR, ADM_STRING,
			strlen(instruction_set), instruction_set);
	adm_args_puta(inargs, INST_IMP_ARCH_PAR, ADM_STRING,
			strlen(implementation_arch), implementation_arch);
	adm_args_puta(inargs, INST_OS_PROD_PAR, ADM_STRING,
			strlen(os_name), os_name);
	adm_args_puta(inargs, INST_OS_VERSION_PAR, ADM_STRING,
			strlen(os_version), os_version);
	adm_args_puta(inargs, INST_DIRPATH_PAR, ADM_STRING,
			strlen(hierarchy), hierarchy);

	err = adm_perf_method(INST_GET_OS_PATHNAMES_MTHD,
	    inargs, &outargs, &errbuf,
	    ADM_CLASS, INST_CLASS,
	    ADM_HOST, install_servername,
	    ADM_ENDOPTS);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD_ON_HOST,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
		    method_name,
		    INST_GET_OS_PATHNAMES_MTHD, install_servername, errbuf->message);
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
		exit(ADM_FAILURE);
	}

	adm_err_freeh(errbuf);

	if ((adm_args_htype(outargs) & ADM_FORMATTED) == 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_ARCH_NOT_SERVED),
		    method_name, install_servername,
		    instruction_set, implementation_arch,
		    os_name, os_version);
		adm_args_freeh(outargs);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	adm_args_reset(outargs);	/* reset output handle */

	adm_args_geta(outargs, INST_ROOT_PATH_PAR, ADM_STRING, &argp);
	install_rootpath = strdup(argp->valuep);
	adm_args_geta(outargs, INST_BOOT_PROG_PAR, ADM_STRING, &argp);
	install_bootprog = strdup(argp->valuep);

	adm_args_freeh(outargs);	/* free output args */

	/*
	 * if called multiple times with different architecture parameters,
	 * may "lose" the handles to some malloc()ed memory rather
	 * than freeing it up
	 * it will all get freed at process exit time anyway
	 */
	obtained_instruction_set = strdup(instruction_set);
	obtained_implementation_arch = strdup(implementation_arch);
	obtained_os_name = strdup(os_name);
	obtained_os_version = strdup(os_version);

	return(0);
}

char *
install_bootprog_location(char *method_name, char *install_servername,
    char *hierarchy,
    char *instruction_set, char *implementation_arch,
    char *os_name, char *os_version)
{
	get_hostname();

	if (get_install_os_pathnames(method_name, install_servername,
	    hierarchy,
	    instruction_set, implementation_arch,
	    os_name, os_version) == 0)
		return(strdup(install_bootprog));
	else
		return(NULL);
}

void
default_install_paths(char *method_name, char *install_servername, 
    char *instruction_set, char *implementation_arch,
    char *os_name, char *os_version,
    char **hierarchyp, char **bootnamep, char **rootpathp)
{
	char workbuffer[SYS_MAXLINELEN];

	get_hostname();

	if (strlen(instruction_set) == 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    method_name, SYS_INSTRUCTION_SET_PAR);
		exit(ADM_FAILURE);
	}

	if (strlen(implementation_arch) == 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    method_name, SYS_IMPLEMENTATION_ARCH_PAR);
		exit(ADM_FAILURE);
	}

	if (strlen(os_name) == 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    method_name, SYS_OS_NAME_PAR);
		exit(ADM_FAILURE);
	}

	if (strlen(os_version) == 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    method_name, SYS_OS_VERSION_PAR);
		exit(ADM_FAILURE);
	}


	if (hierarchyp) {
		if ((*hierarchyp == NULL ) || (strlen(*hierarchyp) == 0)) {
			sprintf(workbuffer, "/export/install");
			*hierarchyp = strdup(workbuffer);
			adm_args_set(SYS_INSTALL_HIERARCHY_PAR, ADM_STRING, 
			    strlen(*hierarchyp), *hierarchyp);
		}
		remove_trailing_slashes(*hierarchyp);
		if ((*hierarchyp)[0] != '/') {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    method_name,
			    *hierarchyp, SYS_INSTALL_HIERARCHY_PAR);
			exit(ADM_FAILURE);
		}
	}

	if (bootnamep) {
		if ((*bootnamep == NULL) || (strlen(*bootnamep) == 0)) {
			/*
			 * Can only be 5.x client:
			 * use 5.x format of boot prog name
			 */
			sprintf(workbuffer, "inetboot.%s.%s.%s",
			    implementation_arch, os_name, os_version);
			*bootnamep = strdup(workbuffer);
			/*
			 * don't parrot possibly changed param back to invoker
			 * since it can never be overridden anyway
			 */
		}
	}

	if (rootpathp) {
		if (*rootpathp == NULL)
			*rootpathp = "";
		remove_trailing_slashes(*rootpathp);
		if (strlen(*rootpathp) == 0) {
			get_install_os_pathnames(method_name,
			    install_servername, *hierarchyp,
			    instruction_set, implementation_arch,
			    os_name, os_version);
			*rootpathp = strdup(install_rootpath);
			adm_args_set(SYS_ROOTPATH_PAR, ADM_STRING, 
			    strlen(*rootpathp), *rootpathp);
		}
		if ((*rootpathp)[0] != '/') {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    method_name,
			    *rootpathp, SYS_ROOTPATH_PAR);
			exit(ADM_FAILURE);
		}
	}
	return;
}
