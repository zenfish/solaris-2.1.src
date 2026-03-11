/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	 "@(#)cl_install_parms.h 1.5     91/11/05 SMI"

#ifndef		_cl_install_parms_h
#define		_cl_install_parms_h

/*
 * This header defines all the constant strings used as parameters and method
 * names by the install class methods
 *
 * This header file was supplied to SNAG by the 'install' group so we could
 * compile in calls to some of their methods.  
 * WC version number is: #ident	 "@(#)cl_install_parms.h 1.7     91/08/08 SMI"
 */

#define	INST_CLASS				"install"

/*
 * Method names
 */
#define	INST_CREATE_ROOT_MTHD			"create_root"
#define	INST_GET_OS_PATHNAMES_MTHD		"get_os_pathnames"
#define	INST_GET_ROOT_PKG_SIZE_MTHD		"get_root_pkg_size"
#define	INST_GET_USR_PATHNAMES_MTHD		"get_usr_pathnames"
#define	INST_LIST_SUPPORTED_ARCHS_MTHD		"list_supported_archs"

/*
 * Parameters
 */

#define	INST_BOOT_PROG_PAR		"boot_prog"
#define	INST_CLIENT_ROOT_PATH_PAR	"client_root_path"
#define	INST_DIRPATH_PAR		"dirpath"
#define	INST_IMP_ARCH_PAR		"imp_arch"
#define	INST_INST_SET_ARCH_PAR		"inst_set_arch"
#define	INST_KVM_PATH_PAR		"kvm_path"
#define	INST_OS_PROD_PAR		"os_prod"
#define	INST_OS_VERSION_PAR		"os_version"
#define	INST_ROOT_PATH_PAR		"root_path"
#define	INST_ROOT_SIZE_PAR		"root_size"
#define	INST_SWAP_PATH_PAR		"swap_path"
#define	INST_USR_PATH_PAR		"usr_path"
#define	INST_SHARE_PATH_PAR		"share_path"

#define	INST_CLIENTFLAG_PAR		"clientflag"  /* See below for values */
/*
 * The clientflag input parameter can have one of two values: "INSTALL",
 * "DISKLESS", or "DATALESS". The "ID" values are for use with the
 * field_lookup routine.
 */
#define	INST_CLIENT_INSTALL_STR		"INSTALL"
#define	INST_CLIENT_INSTALL_ID		0

#define	INST_CLIENT_DISKLESS_STR	"DISKLESS"
#define	INST_CLIENT_DISKLESS_ID		1

#define	INST_CLIENT_DATALESS_STR	"DATALESS"
#define	INST_CLIENT_DATALESS_ID		2

#define	INST_CLIENT_MAX_ID		2	/* Largest ID used */

/*
 * Parameters and method names for set_disk_props and get_disk_props
 */
#define	INST_GET_DISK_PROPS_MTHD		"get_disk_props"
#define	INST_SET_DISK_PROPS_MTHD		"set_disk_props"

#define	INST_ID_PAR			"id"
#define	INST_DISK_PART_PAR		"disk_part"
#define	INST_OP_PAR			"op"		/* See values below */

/*
 * The DISK_PART parameter can be set to the special value "ALL" to indicate
 * special generic operations
 */
#define	INST_PART_ALL_VAL		"all"

/*
 * The "OP" parameter to get_disk_props can take on any of the following
 * values, or it can be any of the keywords found in a partinfo file. The
 * partinfo keyword strings are found in the "partition.h" include file.
 * We only define a couple of unique ID strings, because most of the keywords
 * get passed directly to the put and get value routines.
 */

#define	INST_OP_NOTHING_ID			0
#define	INST_OP_ROOT_VAL		"root"
#define	INST_OP_ROOT_ID				1
#define	INST_OP_ALLPROPS_VAL		"allprops"
#define	INST_OP_ALLPROPS_ID			2
#define	INST_OP_DISKPROPS_VAL		"diskprops"
#define	INST_OP_DISKPROPS_ID			3
#define	INST_OP_PARTPROPS_VAL		"partprops"
#define	INST_OP_PARTPROPS_ID			4
#define	INST_OP_AVAIL_BLOCKS_VAL	"avail_blocks"
#define	INST_OP_AVAIL_BLOCKS_ID			5

/*
 * The partinfo file has two types of keywords: those that appear once per
 * disk, and those that appear once per partition. We differentiate between
 * these two cases, and the "parition" keyword is treated as a special case
 * in set_disk_props.
 */
#define	INST_OP_PART_PARTITION_ID		6

/*
 * INST_OP_DISK_ATT_ID is used for those attributes that occur once per disk:
 *
 *	PI_DISK_NAME, PI_DISK_PATH, PI_LABEL_SRC, PI_FREE_HOG, PI_IS_HOT,
 *	PI_NCYL, PI_ACYL, PI_PCYL, PI_BCYL, PI_NHEAD, PI_NSECT, PI_INTRLV,
 *	PI_APC, and PI_RPM
 */
#define	INST_OP_DISK_ATT_ID			7

/*
 * INST_OP_PART_ATT_ID is used for those that occur once per partition:
 *
 *	PI_PART_START_CYL, PI_PART_BLOCKS, PI_PART_BLOCKS_SHORTFALL,
 *	PI_PART_MOUNT_PT, PI_PART_PRESERVED, PI_PART_RESERVED, PI_PART_MIN_SIZE,
 *	PI_PART_OVERHEAD, PI_PART_FREE_SPACE_BLOCKS, PI_PART_FREE_SPACE_PERCENT,
 *	PI_PART_BASE_FIXED, PI_PART_START_CYL_ORIG, PI_PART_BLOCKS_ORIG
 */
#define	INST_OP_PART_ATT_ID			8

#endif		/* ! _cl_install_parms_h */
