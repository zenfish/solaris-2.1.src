/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)get_kernel_rev.c	1.6	92/05/27 SMI"

/* 
 * 	Name:		get_kernel_rev.c
 *
 *	Input:  	none
 *
 *	Output:		kernel_rev
 *
 *	Requires:	ELF COMMENT SECTIONS MUST BE "PRUNED" PROPERLY
 *		 	AFTER BEING BUILT.  THIS CODE BREAKS ON THE CURRENT
 *			PATCHED KERNEL BECAUSE IT YIELDS 14K OF COMMENTS
 *
 *	Modifies:	none
 *
 *	Effects:	uses returns kernel revision from the ELF comment
 *			section of /unix
 */

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <libelf.h>
#include <fcntl.h>
#include <errno.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include <admin/adm_fw.h>
#include <libintl.h>

#define METHOD_NAME	SYS_GET_KERNEL_REV_MTHD
#define UNIX_LOCATION 	"/kernel/unix"
#define	SCCS_STR	"@(#)"
#define	BLANK_STR	"    "

main()
{
	char kernel_rev[4000];
	Elf *elf;
	int fd;
	char *name;
	Elf_Scn *scn;
	Elf32_Shdr *shdr;
	Elf32_Ehdr *ehdr;
	char *buf;
	char *cp;
	int i;
	

	adm_init();

	if ((fd = open(UNIX_LOCATION, O_RDONLY)) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB_2),
		    METHOD_NAME, "open",
		    UNIX_LOCATION, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	
	if (elf_version(EV_CURRENT) == EV_NONE)	{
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

	kernel_rev[0]='\0';

	while ((scn = elf_nextscn(elf, scn)) != 0) {
		name = NULL;
		if ((shdr = elf32_getshdr(scn)) != 0)
			name = elf_strptr(elf, ehdr->e_shstrndx, 
					  shdr->sh_name);

		if (!strcmp(name, ".comment")) {
			lseek(fd, (long)shdr->sh_offset, 0);
			buf = (char *)malloc(shdr->sh_size + 2);

			if (read(fd, buf, shdr->sh_size) != shdr->sh_size) {
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
				    METHOD_NAME,
				    "read", strerror(errno));
				close(fd);
				elf_end(elf);
				adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
				exit(ADM_FAILURE);
		        } else {
                                buf[shdr->sh_size] = '\0';
				for (cp = buf; cp < (buf + shdr->sh_size); 
				     cp++)
					if (*cp == '\0')
						*cp = '\n';
				cp = buf;
				while ((cp = strstr(cp, SCCS_STR)) 
				    != NULL)
					strncpy(cp, BLANK_STR, 
					    strlen(BLANK_STR));
			}
			break;
		}
	}
	*(buf+(shdr->sh_size - 1)) = '\0';  
	if (!strncmp(buf, SCCS_STR, strlen(SCCS_STR)))
		cp = buf + strlen(SCCS_STR);
	else
		cp = buf;
	while (isspace(*cp))
		++cp;

	adm_args_set(SYS_KERNEL_REV_PAR, ADM_STRING,
		     strlen(cp), cp); 
	elf_end(elf); 
	close(fd); 
	exit(ADM_SUCCESS);
}

	   
		



