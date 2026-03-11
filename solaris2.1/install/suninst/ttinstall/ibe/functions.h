/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
        Government is subject to restrictions as set forth in subparagraph
        (c)(1)(ii) of the Rights in Technical Data and Computer Software
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and
        NASA FAR Supplement.
 */

#ident	"@(#)functions.h 1.2 92/07/15"

#include "software.h"
#include "disk.h"
#include "filesys.h"

int add_pkg (Package_def * cur_pkg, REQ_PROPS * pkg_params, char * pkgdir);
int admin_write(char *filename, Admin_file * admin);
char * admin_file(char *filename);
int bld_bdir(char ** ret_basedir, char * bdir, Package_def * pkg, Arch * arch);
void bld_client_bdir(char ** root_bdir, char ** usr_bdir, char ** kvm_bdir, Product * prod) ;
int build_admin( Admin_file * admin);
void setup_admin_file(Admin_file * admin);
void setup_pkg_params(REQ_PROPS * pkg_params);
void set_basedir(Admin_file * admin, char * basedir);
void write_copyright(Product * cur_prod);
int create_dir(char *pathname);
void exit_to_sh();
void write_status(char * s1, char * s2);
int fiodio(char *fs_path, u_long set);
int ibe_sm(Product *product_def, Arch *arch, struct disk * disks, 
			ClientFS * cfs, int cleanup);
int install_prod( Product * product_def, REQ_PROPS * pkg_parms, 
	      Arch * architectures, Admin_file * admin);
int install_pkgs (Product * product, REQ_PROPS * pkg_parms, 
				Admin_file * admin);
int get_arch(char machine[], char arch[]);
int arch_cmp(Package_def * pkg, char * machine_arch, char * machine_impl);
int write_release(Product * prod);
int lock_prog(char *program);
int mount_fs(char *from_target, char *mnt_pt, char *fstype);
int create_mount_fs(mount_list_t *mount_list, char * basedir, int fiodio_on, 
			FILE *restart_fp);
mount_list_t * find_mnt_pt(char *mnt_pt, mount_list_t *mount_list[]);
int setup_vfstab(mount_list_t *mount_list[]);
static int add_vfs_ent(FILE *fp, mount_list_t *mp, int fsck_pass, 
	    char *automount, char *mnt_opts);
void unmount_all(mount_list_t * mount_list, char *basedir);
void free_mount_list(mount_list_t * mount_list);
int create_mount_list(struct disk *disks, ClientFS * cfs, 
		  mount_list_t mount_list[]);
static int mount_sort(const mount_list_t **part1, const mount_list_t **part2);
int opensoft(Product * prod);
void print_pkg_info(Package_def *p, char *prod);
void print_results(Product *pd, int exit_code);
int setup_bootblock(mount_list_t * mount_list[], char * prod_basedir);
int setup_etc_hosts(ClientFS cfs[]);
void si_installation();
int create_pkg_list(Node * package);
short open_status_file(char * file_name, FILE *restart_fp);
void close_status_file();
void swap_add(struct disk *disks, FILE *restart_fp);
int write_softinfo(Product * prod, Package_def * root_pkgs, Package_def * usr_pkgs, Package_def * kvm_pkgs) ;
char * get_inst_bdir();
void  set_inst_bdir(char* bdir);
int cleanup_from_prev_inst();

