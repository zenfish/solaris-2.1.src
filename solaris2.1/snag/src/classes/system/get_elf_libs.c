/* 
 * 	Name:		get_elf_libs
 *
 *	Input:  	file 
 *			LD_LIBRARY_PATH
 *
 *	Output:		elf_lib
 *
 *	Requires:	`file` must be a full pathname
 *			`file` must be compiled and in ELF format
 *
 *	Modifies:	none
 *
 *	Effects:	returns 1 row for each dynamic ELF library used by
 *			`file`
 *
 */

#include<stdio.h>
#include<string.h>
#include<ctype.h>
#include<sys/types.h>
#include<sys/stat.h>
#include<errno.h>
#include<cl_system_parms.h>
#include<cl_system_errs.h>
#include<admin/adm_fw.h>
#include <libintl.h>

#define METHOD_NAME	GET_ELF_LIBS_MTHD

main()
{
	Adm_arg *arg_p;
	char *file;
	char *libs;
	char temp[80], env_var[80];
	FILE *fp, *popen();
	
	adm_init();
	
	if (adm_args_geti(SYS_FILE_PAR, ADM_STRING, &arg_p) != ADM_SUCCESS)
	{
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, "SYS_FILE_PAR");
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	}		
	file = arg_p->valuep;

	if (adm_args_geti(SYS_LD_LIBRARY_PATH_PAR, ADM_STRING, &arg_p) != 
	    ADM_SUCCESS)
	{
	}		
	else 
	{
		libs = arg_p->valuep;
		strcpy(env_var,"LD_LIBRARY_PATH=");
		strcat(env_var,libs);
		if (putenv(env_var) !=0) 
		{
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
			    METHOD_NAME, "putenv failed");
				     
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit (ADM_FAILURE);
		}		
	}

	temp[0]='\0';
	sprintf(temp,"/bin/ldd %s",file);

	if ((fp = popen(temp,"r")) == NULL )
	  {
		  adm_err_setf(ADM_NOCATS, SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
			       METHOD_NAME, "ldd failed");
		  adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		  exit (ADM_FAILURE);
          }

	while (fgets(temp, 80, fp) != NULL)
	  {
		  adm_args_set(SYS_ELF_LIB_PAR, ADM_STRING, 
			       strlen(temp), temp);
		  adm_args_markr();
	  }

	fflush(stdout);
	exit(ADM_SUCCESS);
}
