/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)get_command_rev.c	1.7	92/05/27 SMI"

/* 
 * 	Name:		get_command_rev.c
 *
 *	Input:  	file
 *
 *	Output:		command_rev
 *			
 *	Requires:	file is executable (shell script or ELF file),
 *			file is a full pathname, &
 *			uses get_file_type
 *
 *	Modifies:	none
 *
 *	Effects:	determines and returns command rev from comments 
 *			section of ELF files and from SCCS id for shell
 *			scripts
 */

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <libelf.h>
#include <fcntl.h>
#include <cl_system_parms.h>
#include <cl_system_errs.h>
#include <admin/adm_fw.h>
#include <libintl.h>

#define METHOD_NAME	SYS_GET_COMMAND_REV_MTHD
#define	SCCS_STR	"@(#)"
#define	BLANK_STR	"    "

main()
{
	Adm_data *in_handle_p, *out_handle_p;
	Adm_error *errbuf;
	Adm_arg *arg_p;
	char *filename;
	char *file_type;
	char temp[1024];
	int i;
	FILE *fp;
	Elf *elf;
	int fd;
	char *name;
	Elf_Scn *scn;
	Elf32_Shdr *shdr;
	Elf32_Ehdr *ehdr;
	char *buf;
	char *cp;
	int buflen;
	
	adm_init();
	
	if (adm_args_geti(SYS_FILE_PAR, ADM_STRING, &arg_p)!=ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_FILE_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	} else
		filename=arg_p->valuep; 

	in_handle_p = adm_args_newh();
	adm_args_puta(in_handle_p, SYS_FILE_PAR, ADM_STRING,
		     strlen(filename), filename);
	
	if (adm_perf_method(SYS_GET_FILE_TYPE_MTHD, 
			    in_handle_p, &out_handle_p, &errbuf,
			    ADM_CLASS, SYS_CLASS, 
			    ADM_LOCAL_DISPATCH, B_TRUE,
			    ADM_ENDOPTS) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD),
		    METHOD_NAME, SYS_GET_FILE_TYPE_MTHD, errbuf->message);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	}		
		
	if (adm_args_geta(out_handle_p, SYS_FILE_TYPE_PAR, ADM_STRING,
			  &arg_p) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_FILE_TYPE),
		    METHOD_NAME, filename);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	}		
	file_type=arg_p->valuep;
	adm_args_set(SYS_FILE_TYPE_PAR, ADM_STRING, strlen(file_type),
	    file_type);
	
	if ( (strstr(file_type,"ELF") != NULL) && 
	     (strstr(file_type,"executable SPARC") != NULL)) {
		if ((fd = open(filename, O_RDONLY)) == -1) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB_2),
			    METHOD_NAME, "open",
			    filename, strerror(errno));
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}

		if (elf_version(EV_CURRENT) == EV_NONE) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_ELF_VERSION),
			    METHOD_NAME);
			close(fd);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}

		elf = elf_begin(fd, ELF_C_READ, NULL);
		ehdr = elf32_getehdr(elf);
		scn = 0;

		while ((scn = elf_nextscn(elf, scn)) != 0) {
			name = NULL;
			if ((shdr = elf32_getshdr(scn)) != 0)
				name = elf_strptr(elf, ehdr->e_shstrndx, 
						  shdr->sh_name);
			if (!strcmp(name, ".comment")) {
				lseek(fd, (long)shdr->sh_offset, 0);
				buflen = (shdr->sh_size > (sizeof(temp) - 2)) ? 
				    sizeof(temp) - 2 : shdr->sh_size;
				if (read(fd, temp, buflen) != buflen) {
					adm_err_setf(ADM_NOCATS,
					    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
					    METHOD_NAME,
					    "read");
					  
					adm_err_cleanup(ADM_NOCATS, 
					    ADM_FAILCLEAN);
					exit(ADM_FAILURE);
				} else {
					temp[buflen] = '\0';
					for (cp = temp; 
					     cp < (temp + buflen); 
					     cp++)
						if (*cp == '\0')
							*cp='\n';
					cp = temp;
					while ((cp = strstr(cp, SCCS_STR)) 
					    != NULL)
						strncpy(cp, BLANK_STR, 
						    strlen(BLANK_STR));
					    
				}
				break;
			}
		}
		temp[buflen - 1] = '\0';
		if (!strncmp(temp, SCCS_STR, strlen(SCCS_STR)))
		        cp = temp + strlen(SCCS_STR);
		else
		        cp = temp;
		while (isspace(*cp))
		        ++cp;
		adm_args_set(SYS_COMMAND_REV_PAR, ADM_STRING, 
		    strlen(cp), cp); 
		elf_end(elf); 
		close(fd); 
		exit(ADM_SUCCESS);
	} else if ((strstr(file_type,"commands text") != NULL) ||
            (strstr(file_type, "script") != NULL)) {

  	  	/* parse first few lines for SCCS string or such */

		if ((fp = fopen(filename,"r")) == NULL) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
			    METHOD_NAME, "fopen", strerror(errno));
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit (ADM_FAILURE);
		}

		while ((fgets(temp, sizeof(temp), fp) != NULL) && 
		    (temp[0] == '#')) {
			if ((buf = strstr(temp, SCCS_STR)) != NULL) {
			        buf += strlen(SCCS_STR);
			        if ((cp = strchr(buf, '"')) != NULL)
			                *cp = '\0';
				adm_args_set(SYS_COMMAND_REV_PAR, ADM_STRING, 
				    strlen(buf), buf);
				exit(ADM_SUCCESS);
			}
	      	}
	      	(void) fclose(fp);
	} else if (strstr(file_type, "executable") != NULL) {
		sprintf(temp, "/usr/ccs/bin/what %s", filename);
		if ((fp = popen(temp, "r")) == NULL) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
			    METHOD_NAME, "popen", strerror(errno));
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
		temp[0] = '\0';
		i = 0;
		buf = (char *) malloc(1024);
		while ((i < sizeof(temp)) &&
		       (fgets(buf, 1024, fp) != NULL)) {
		        if (strstr(buf, filename) != NULL)
		                continue;
			strcat(temp, buf);
			i += strlen(buf);
		}
		adm_args_set(SYS_COMMAND_REV_PAR, ADM_STRING,
			     strlen(temp), temp);
		exit(ADM_SUCCESS);
	}

	adm_err_setf(ADM_NOCATS,
	    SYS_CODE_AND_MSG(SYS_ERR_FILE_NOT_CMD),
	    METHOD_NAME, filename); 
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit (ADM_FAILURE);
}




