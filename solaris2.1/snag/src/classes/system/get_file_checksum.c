/* 
 * 	Name:		get_file_checksum.c
 *
 *	Input:  	file
 *
 *	Output:		checksum 
 *			blocks 
 *
 *	Requires:	`file` must be a full pathname
 *
 *	Modifies:	none
 *
 *	Effects:	checksum and number of blocks for the given file as
 *			determined by the SVr4 'sum' command.  Values 
 *                      returned through passed pointer arguments.
 *			Special cases:  - directories show size 0
 *					- invalid addresses yield null results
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

#define METHOD_NAME	GET_FILE_CHECKSUM_MTHD

main()
{
	Adm_arg *arg_p;
	char *path;
	char temp[40];
	FILE *fp, *popen();
	char checksum[20], blocks[20];
	int cond;
	char errmsg[80];
	
	adm_init();
	
	if (cond=adm_args_geti(SYS_FILE_PAR, ADM_STRING, &arg_p)!=ADM_SUCCESS)
	{
		errmsg[0]='\0';
		sprintf(errmsg,"%d",cond);
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, "SYS_FILE_PAR ",errmsg);
		
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	}		
	path = arg_p->valuep;

	temp[0]='\0';
	sprintf(temp,"sum %s",path);
	
	if ((fp = popen(temp,"r")) == NULL )
	{
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "sum failed");
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	}

	path[0]='\0';
	
	fscanf(fp, "%s %s %s",checksum, blocks, path);

	adm_args_set(SYS_CHECKSUM_PAR, ADM_STRING, strlen(checksum),checksum);
	adm_args_set(SYS_BLOCKS_PAR, ADM_STRING, strlen(blocks), blocks);
	
	exit(ADM_SUCCESS);
}
