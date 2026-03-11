/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)showrev.c	1.11	92/08/19 SMI"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <unistd.h>
#include <cl_system_parms.h>
#include <admin/adm_fw.h>
#include <sys/param.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>

#define	NO_ERR		0
#define	MTHD_ERR	1
#define	ARG_ERR		2
#define	LIB_ERR		3

#define	MTHD_ERR_MSG	"%1$s: %3$s\n"
#define	ARG_ERR_MSG	"%1$s: Error retrieving parameter %2$s: %3$s\n"
#define	ENV_VAR_MSG	"%1$s: Unable to retrieve value for environment variable %2$s\n"
#define	NOT_SET_MSG	"\n%1$s is not set in the current environment\n"
#define	NOT_IN_MSG	"\n%1$s not found in current %2$s\n"
#define	VAR_IS_MSG	"\n%1$s is:\n%2$s\n"
#define	ITEM_MSG	"%1$s: %2$s\n"
#define	NO_PATCHES	"No patches are installed\n"
#define	PATCH_FMT	"Patch: %s  Obsoletes: %s  Packages: %s\n"

#define	PATH_VAR	"PATH"
#define	LD_LIBRARY_PATH_VAR	"LD_LIBRARY_PATH"
#define	PWD_VAR		"PWD"
#define	HOSTNAME_STR	"Hostname"
#define	HOSTID_STR	"Hostid"
#define	RELEASE_STR	"Release"
#define	KERNARCH_STR	"Kernel architecture"
#define	APPARCH_STR	"Application architecture"
#define	HWPROV_STR	"Hardware provider"
#define	DOMAIN_STR	"Domain"
#define	KERNVERS_STR	"Kernel version"
#define	OWVERS_STR	"OpenWindows version"
#define	FILETYPE_STR	"File type"
#define	CMDVERS_STR	"Command version"
#define	MODE_STR	"File mode"
#define	OWNER_STR	"User owning file"
#define	GROUP_STR	"Group owning file"
#define	LIB_STR		"Library information"
#define	SUM_STR		"Sum"
#define	FILE_STR	"File"
#define	ELF_STR		"ELF"

Adm_data *in_handle_p;
Adm_error *errbuf;
int elf=FALSE;
char *hostname;
char *myname;

/*
 * do_sys - call the get_sysinfo method to get most of the system config.
 */
int
do_sys()
{
	Adm_data *out_handle_p = NULL;
	Adm_arg *arg_p;
	
        if (adm_perf_method(SYS_GET_SYSINFO_MTHD,
			    in_handle_p, &out_handle_p, &errbuf,
			    ADM_CLASS,SYS_CLASS,ADM_HOST,hostname,
			    ADM_ENDOPTS) != ADM_SUCCESS) {
		fprintf(stderr, MTHD_ERR_MSG, myname, SYS_GET_SYSINFO_MTHD,
		    errbuf->message);	
		adm_args_freeh(out_handle_p);
		return (MTHD_ERR);
	}

	if (adm_args_geta(out_handle_p, SYS_HOSTNAME_PAR, ADM_STRING,
			  &arg_p) != ADM_SUCCESS) {
		fprintf(stderr, ARG_ERR_MSG, myname, SYS_HOSTNAME_PAR,
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		return (ARG_ERR);
	}
	printf(ITEM_MSG, HOSTNAME_STR, arg_p->valuep);
	
	if (adm_args_geta(out_handle_p, SYS_HW_SERIAL_PAR, ADM_STRING,
			  &arg_p) != ADM_SUCCESS) {
		fprintf(stderr, ARG_ERR_MSG, myname, SYS_HW_SERIAL_PAR,
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		return (ARG_ERR);
	}
	printf(ITEM_MSG, HOSTID_STR, arg_p->valuep);


	if (adm_args_geta(out_handle_p, SYS_RELEASE_PAR, ADM_STRING,
			  &arg_p) != ADM_SUCCESS) {
		fprintf(stderr, ARG_ERR_MSG, myname, SYS_RELEASE_PAR,
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		return (ARG_ERR);
	}
	printf(ITEM_MSG, RELEASE_STR, arg_p->valuep);

	if (adm_args_geta(out_handle_p, SYS_MACHINE_PAR, ADM_STRING,
			  &arg_p) != ADM_SUCCESS) {
		fprintf(stderr, ARG_ERR_MSG, myname, SYS_MACHINE_PAR,
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		return (ARG_ERR);
	}
	printf(ITEM_MSG, KERNARCH_STR, arg_p->valuep);
	
	if (adm_args_geta(out_handle_p, SYS_ARCHITECTURE_PAR, ADM_STRING,
			  &arg_p) != ADM_SUCCESS) {
		fprintf(stderr, ARG_ERR_MSG, myname, SYS_ARCHITECTURE_PAR,
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		return (ARG_ERR);
	}
	printf(ITEM_MSG, APPARCH_STR, arg_p->valuep);
	
	if (adm_args_geta(out_handle_p, SYS_HW_PROVIDER_PAR, ADM_STRING,
			  &arg_p) != ADM_SUCCESS) {
		fprintf(stderr, ARG_ERR_MSG, myname, SYS_HW_PROVIDER_PAR,
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		return (ARG_ERR);
	}
	printf(ITEM_MSG, HWPROV_STR, arg_p->valuep);
	
	if (adm_args_geta(out_handle_p, SYS_DOMAIN_PAR, ADM_STRING,
			  &arg_p) != ADM_SUCCESS) {
		fprintf(stderr, ARG_ERR_MSG, myname, SYS_DOMAIN_PAR,
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		return (ARG_ERR);
	}
	printf(ITEM_MSG, DOMAIN_STR, arg_p->valuep);

	adm_args_freeh(out_handle_p);
	return (NO_ERR);
}

int
do_kernel()
{
	Adm_data *out_handle_p = NULL;
	Adm_arg *arg_p;

        if (adm_perf_method(SYS_GET_KERNEL_REV_MTHD,
			    in_handle_p, &out_handle_p, &errbuf,
			    ADM_CLASS,SYS_CLASS,ADM_HOST,hostname,
			    ADM_ENDOPTS) != ADM_SUCCESS) {	
		fprintf(stderr, MTHD_ERR_MSG, myname, SYS_GET_KERNEL_REV_MTHD,
		    errbuf->message);	
		adm_args_freeh(out_handle_p);
		return (MTHD_ERR);
	}

	if (adm_args_geta(out_handle_p, SYS_KERNEL_REV_PAR, ADM_STRING,
			  &arg_p) != ADM_SUCCESS) {
		fprintf(stderr, ARG_ERR_MSG, myname, SYS_KERNEL_REV_PAR,
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		return (ARG_ERR);
	}

	printf(ITEM_MSG, KERNVERS_STR, arg_p->valuep);
	adm_args_freeh(out_handle_p);
	return (NO_ERR);
}

int
do_window()
{
	Adm_data *out_handle_p = NULL;
	Adm_arg *arg_p;
	char *openwin_rev;
	
        if (adm_perf_method(SYS_GET_OPENWIN_REV_MTHD,
			    in_handle_p, &out_handle_p, &errbuf,
			    ADM_CLASS,SYS_CLASS,ADM_HOST,hostname,
			    ADM_ENDOPTS) != ADM_SUCCESS) {	
		fprintf(stderr, MTHD_ERR_MSG, myname, SYS_GET_OPENWIN_REV_MTHD,
		    errbuf->message);	
		adm_args_freeh(out_handle_p);
		return (MTHD_ERR);
	}

	if (adm_args_geta(out_handle_p, SYS_OPENWIN_REV_PAR, ADM_STRING,
			  &arg_p) != ADM_SUCCESS) {
		fprintf(stderr, ARG_ERR_MSG, myname, SYS_OPENWIN_REV_PAR,
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		return (ARG_ERR);
	}
	openwin_rev=arg_p->valuep;

	printf("\n");
	printf(ITEM_MSG, OWVERS_STR, "");
	printf("%s\n",openwin_rev);
	adm_args_freeh(out_handle_p);
	return (NO_ERR);	
}

int
do_file_type()
{
	char *filetype;
	Adm_data *out_handle_p = NULL;
	Adm_arg *arg_p;

        if (adm_perf_method(SYS_GET_FILE_TYPE_MTHD,
			    in_handle_p, &out_handle_p, &errbuf,
			    ADM_CLASS,SYS_CLASS,ADM_HOST,hostname,
			    ADM_ENDOPTS) != ADM_SUCCESS) {	
		fprintf(stderr, MTHD_ERR_MSG, myname, SYS_GET_FILE_TYPE_MTHD,
		    errbuf->message);	
		adm_args_freeh(out_handle_p);
		return (MTHD_ERR);
	}
	
	if (adm_args_geta(out_handle_p, SYS_FILE_TYPE_PAR, 
	    ADM_STRING, &arg_p) != ADM_SUCCESS) {
		fprintf(stderr, ARG_ERR_MSG, myname, SYS_FILE_TYPE_PAR,
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		return (ARG_ERR);
	}
	
	filetype=arg_p->valuep;
	if (strstr(filetype, ELF_STR)!=NULL)
		elf=TRUE;
	else
		elf=FALSE;

	printf(ITEM_MSG, FILETYPE_STR, filetype);
	adm_args_freeh(out_handle_p);
	return (NO_ERR);
}

int
do_command_rev()
{
	char *filetype;
	char *com_rev;
	Adm_data *out_handle_p = NULL;
	Adm_arg *arg_p;

        if (adm_perf_method(SYS_GET_COMMAND_REV_MTHD,
			    in_handle_p, &out_handle_p, &errbuf,
			    ADM_CLASS,SYS_CLASS,ADM_HOST,hostname,
			    ADM_ENDOPTS) != ADM_SUCCESS) {	
		fprintf(stderr, MTHD_ERR_MSG, myname, SYS_GET_COMMAND_REV_MTHD,
		    errbuf->message);	
		adm_args_freeh(out_handle_p);
		return (MTHD_ERR);
	}
	
	if (adm_args_geta(out_handle_p, SYS_FILE_TYPE_PAR, 
	    ADM_STRING, &arg_p) != ADM_SUCCESS) {
		fprintf(stderr, ARG_ERR_MSG, myname, SYS_FILE_TYPE_PAR,
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		return (ARG_ERR);
	}
	
	filetype=arg_p->valuep;
	if (strstr(filetype, "ELF")!=NULL)
		elf=TRUE;
	else
		elf=FALSE;

	printf(ITEM_MSG, FILETYPE_STR, filetype);

	if (adm_args_geta(out_handle_p, SYS_COMMAND_REV_PAR, 
				  ADM_STRING, &arg_p) != ADM_SUCCESS) {
		fprintf(stderr, ARG_ERR_MSG, myname, SYS_COMMAND_REV_PAR,
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		return (ARG_ERR);
	}
	com_rev=arg_p->valuep;
	printf(ITEM_MSG, CMDVERS_STR, com_rev);
	adm_args_freeh(out_handle_p);
	return (NO_ERR);
}

int
do_file_perms()
{
	char *mode, *owner, *group;
	Adm_data *out_handle_p = NULL;
	Adm_arg *arg_p;

        if (adm_perf_method(SYS_GET_FILE_PERMISSIONS_MTHD,
			    in_handle_p, &out_handle_p, &errbuf,
			    ADM_CLASS,SYS_CLASS,ADM_HOST,hostname,
			    ADM_ENDOPTS) != ADM_SUCCESS) {	
		fprintf(stderr, MTHD_ERR_MSG, myname, SYS_GET_FILE_PERMISSIONS_MTHD,
		    errbuf->message);	
		adm_args_freeh(out_handle_p);
		return (MTHD_ERR);
	}
	
	if (adm_args_geta(out_handle_p, SYS_OWNER_PAR, 
				  ADM_STRING, &arg_p) != ADM_SUCCESS) {
		fprintf(stderr, ARG_ERR_MSG, myname, SYS_OWNER_PAR,
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		return (ARG_ERR);
	}
	owner=arg_p->valuep;

	if (adm_args_geta(out_handle_p, SYS_GROUP_PAR, 
				  ADM_STRING, &arg_p) != ADM_SUCCESS) {
		fprintf(stderr, ARG_ERR_MSG, myname, SYS_GROUP_PAR,
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		return (ARG_ERR);
	}
	group=arg_p->valuep;

	if (adm_args_geta(out_handle_p, SYS_MODE_PAR, 
				  ADM_STRING, &arg_p) != ADM_SUCCESS) {
		fprintf(stderr, ARG_ERR_MSG, myname, SYS_MODE_PAR,
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		return (ARG_ERR);
	}
	mode=arg_p->valuep;

	printf(ITEM_MSG, MODE_STR, mode);
	printf(ITEM_MSG, OWNER_STR, owner);
	printf(ITEM_MSG, GROUP_STR, group);
	adm_args_freeh(out_handle_p);
	return (NO_ERR);
}

int
do_elf()
{
	char *elf_libs;
	Adm_data *out_handle_p = NULL;	
	Adm_arg *arg_p;

	printf(ITEM_MSG, LIB_STR, "");
	
        if (adm_perf_method(SYS_GET_ELF_LIBS_MTHD,
			    in_handle_p, &out_handle_p, &errbuf,
			    ADM_CLASS,SYS_CLASS,ADM_HOST,hostname,
			    ADM_ENDOPTS) != ADM_SUCCESS) {
		fprintf(stderr, MTHD_ERR_MSG, myname, SYS_GET_ELF_LIBS_MTHD,
		    errbuf->message);	
		adm_args_freeh(out_handle_p);
		return (MTHD_ERR);
	}

	if (adm_args_geta(out_handle_p, SYS_ELF_LIB_PAR, 
			  ADM_STRING, &arg_p) != ADM_SUCCESS) {
		printf("No ELF dynamic libraries\n");
		adm_args_freeh(out_handle_p);
		return (NO_ERR);
	}
	
	for (;;) {
		elf_libs=arg_p->valuep;
		printf("%s", elf_libs);

		if ((adm_args_nextr(out_handle_p) != ADM_SUCCESS) ||
		    (adm_args_geta(out_handle_p, SYS_ELF_LIB_PAR, 
				  ADM_STRING, &arg_p) != ADM_SUCCESS)) {
			adm_args_freeh(out_handle_p);
			return (NO_ERR);
		}

	}

}

int
do_checksum()
{
	char *checksum;
	Adm_data *out_handle_p = NULL;	
	Adm_arg *arg_p;

        if (adm_perf_method(SYS_GET_FILE_CHECKSUM_MTHD,
			    in_handle_p, &out_handle_p, &errbuf,
			    ADM_CLASS,SYS_CLASS,ADM_HOST,hostname,
			    ADM_ENDOPTS) != ADM_SUCCESS) {
		fprintf(stderr, MTHD_ERR_MSG, myname, SYS_GET_FILE_CHECKSUM_MTHD,
		    errbuf->message);	
		adm_args_freeh(out_handle_p);
		return (MTHD_ERR);
	}
	
	if (adm_args_geta(out_handle_p, SYS_CHECKSUM_PAR, 
				  ADM_STRING, &arg_p) != ADM_SUCCESS) {
		fprintf(stderr, ARG_ERR_MSG, myname, SYS_CHECKSUM_PAR,
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		return (ARG_ERR);
	}
	checksum = arg_p->valuep;
	printf(ITEM_MSG, SUM_STR, checksum);
	adm_args_freeh(out_handle_p);
	return (NO_ERR);
}

int
do_c(char *filename)
{
	Adm_data *out_handle_p = NULL;
	Adm_arg *arg_p;
	char *command_rev;
	char *filepath;
	char *path;
	char *ld_library_path;
	char *cwd;
	char underline[40], scrub[50];
	int status;
	int i;
	
	adm_args_puta(in_handle_p, SYS_FILE_PAR, ADM_STRING,
		      strlen(filename), filename);

	if ((path = getenv(PATH_VAR)) == NULL) {
		fprintf(stderr, ENV_VAR_MSG, myname, PATH_VAR);
		return (LIB_ERR);
	} else {
		printf(VAR_IS_MSG, PATH_VAR, path);
		adm_args_puta(in_handle_p, SYS_PATH_PAR, ADM_STRING,
		      strlen(path), path);
	}

	if ((cwd = getcwd(NULL, (MAXPATHLEN + 1))) == NULL) {
		sprintf(scrub, "%s: %s", myname, "getcwd");
		perror(scrub);
		return (LIB_ERR);
	} else {
		printf(VAR_IS_MSG, PWD_VAR, cwd);
		adm_args_puta(in_handle_p, SYS_CURR_PATH_PAR,
			      ADM_STRING, strlen(cwd), cwd);
	}

	if ((ld_library_path = getenv(LD_LIBRARY_PATH_VAR)) != NULL) {
		printf(VAR_IS_MSG, LD_LIBRARY_PATH_VAR, ld_library_path);
		adm_args_puta(in_handle_p, SYS_LD_LIBRARY_PATH_PAR, ADM_STRING,
			      strlen(ld_library_path), ld_library_path);
	} else 
		printf(NOT_SET_MSG, LD_LIBRARY_PATH_VAR);
	
        if (adm_perf_method(SYS_FIND_FILE_IN_PATH_MTHD,
			    in_handle_p, &out_handle_p, &errbuf,
			    ADM_CLASS,SYS_CLASS,ADM_HOST,hostname,
			    ADM_ENDOPTS) != ADM_SUCCESS) {	
		fprintf(stderr, MTHD_ERR_MSG, myname, SYS_FIND_FILE_IN_PATH_MTHD,
		    errbuf->message);	
		adm_args_freeh(out_handle_p);
		return (MTHD_ERR);
	}
	
	if (adm_args_geta(out_handle_p, SYS_FULL_PATH_PAR, 
			  ADM_STRING, &arg_p) != ADM_SUCCESS) {
		printf(NOT_IN_MSG, filename, PATH_VAR);
		adm_args_freeh(out_handle_p);
		return (NO_ERR);
	}

	strcpy(underline,"========================================");
	
	for(;;)	{
		filepath=arg_p->valuep;
		for (i = 0; i < 72; ++i)
		        putchar('_');
		putchar('\n');
		putchar('\n');
		printf(ITEM_MSG, FILE_STR, filepath);
		for (i = 0; i < (int)(strlen(filepath) + strlen(FILE_STR) + 2); ++i)
		        putchar('=');
		putchar('\n');

		adm_args_puta(in_handle_p, SYS_FILE_PAR, ADM_STRING,
			      strlen(filepath), filepath);

		if ((status = do_command_rev()) != NO_ERR)
		        return (status);
		if ((status = do_file_perms()) != NO_ERR)
		        return (status);
		if (elf && ((status = do_elf()) != NO_ERR))
		        return (status);
					
		if ((status = do_checksum()) != NO_ERR)
		        return (status);

		if ((adm_args_nextr(out_handle_p) != ADM_SUCCESS) ||
		    (adm_args_geta(out_handle_p, SYS_FULL_PATH_PAR, 
		    ADM_STRING, &arg_p) != ADM_SUCCESS)) {
			for (i = 0; i < 72; ++i)
				putchar('_');
			putchar('\n');
			adm_args_freeh(out_handle_p);
			return (NO_ERR);
		}
	}
}


int
do_patch()
{
	Adm_data *out_handle_p = NULL;
	Adm_arg *arg_p;
	char *id, *ob, *pkgs;
	int cnt = 0, status;

        if (adm_perf_method(SYS_LIST_PATCHES_MTHD,
			    in_handle_p, &out_handle_p, &errbuf,
			    ADM_CLASS, SYS_CLASS, ADM_HOST, hostname,
			    ADM_ENDOPTS) != ADM_SUCCESS) {	
		fprintf(stderr, MTHD_ERR_MSG, myname, SYS_LIST_PATCHES_MTHD,
		    errbuf->message);	
		adm_args_freeh(out_handle_p);
		return (MTHD_ERR);
	}
	for (cnt = 0, status = ADM_SUCCESS; status == ADM_SUCCESS; 
	    status = adm_args_nextr(out_handle_p)) {
		if (adm_args_geta(out_handle_p, SYS_PATCHID_PAR, 
		    ADM_STRING, &arg_p) == ADM_SUCCESS) {
			id = arg_p->valuep;
			++cnt;
		} else
			continue;
		if (adm_args_geta(out_handle_p, SYS_OBSOLETES_PAR, 
		    ADM_STRING, &arg_p) == ADM_SUCCESS)
			ob = arg_p->valuep;
		else
			ob = "";
		if (adm_args_geta(out_handle_p, SYS_PKGS_PAR, 
		    ADM_STRING, &arg_p) == ADM_SUCCESS)
			pkgs = arg_p->valuep;
		else
			pkgs = "";		
		printf(PATCH_FMT, id, ob, pkgs);
	}
	adm_args_freeh(out_handle_p);
	if (cnt == 0)
		printf(NO_PATCHES);
	return (NO_ERR);
}

main(int argc, char **argv)
{
	int c;
	extern char *optarg;
	extern int optind;
	int status = 0;
	int aflg = 0;
	int wflg = 0;
	int cflg = 0;
	int pflg = 0;
	int errflg = 0;
	char *command = NULL;

	in_handle_p=adm_args_newh();
	
	hostname=NULL;
	myname = argv[0];

	while ((c = getopt(argc, argv, "ac:ps:w")) != EOF)
		switch (c) {
		case 's':	
			hostname = optarg;
			break;
		case 'a':
		        ++aflg;
		        ++wflg;
		        ++pflg;
			break;
		case 'w':	
		        ++wflg;
			break;
		case 'c':	
			command = optarg;
			++cflg;
			break;
		case 'p':
		        ++pflg;
		        break;
		case '?':
			errflg++;
		}
	if (errflg) {
		fprintf(stderr,
		    "usage: showrev [-s <system>] [-c <command>] [-w] [-p] [-a]\n");
		exit (1);
        }
	
	if (aflg || (!cflg && !wflg && !pflg))
	        if (!(status = do_sys()))
	        	status = do_kernel();
	if (!status && wflg)
	        status = do_window();
	if (!status && pflg)
	        status = do_patch();
	if (!status && cflg)
		status = do_c(command);
	fflush(stdout);
	exit(status);
	
}


