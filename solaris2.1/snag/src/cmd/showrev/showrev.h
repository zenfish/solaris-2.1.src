/* showrev.h */

#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include<ctype.h>
#include<sys/types.h>
#include<sys/stat.h>
#include<errno.h>
#include<cl_system_parms.h>
#include<cl_system_errs.h>
#include<admin/adm_fw.h>
#include<sys/param.h>
#include<sys/utsname.h>
#include<sys/systeminfo.h>

/* headers */
void do_kernel();
void do_window();
void do_file_type();
void do_command_rev();
void do_file_perms();
void do_elf();
void do_checksum();
void do_c(char *filename);

