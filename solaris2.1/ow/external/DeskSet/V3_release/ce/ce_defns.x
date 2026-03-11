%
%
%/* This file was created from "ce_defns.x" by RPCGEN. Only "ce_defns.x"
% * should be modified
% */
%

#ifdef RPC_HDR

%#ifndef	ce_defns_h
%#define	ce_defns_h
%
%#include	<rpc/rpc.h>
%
%#include 	<sys/types.h>
%#include	"ce_err.h"
%#define	BOOLEAN unsigned char

#endif	RPC_HDR

/* Attribute defn struct */
struct CE_ATTR {
	string		a_name<>;        	/* attribute name */
	int		a_id;             	/* attribute id */
	short		db_id;			/* database id */
	u_int		flags;			/* update flags */
	struct CE_ATTR 	*next_attr;		/* ptr to next attribute */
};
typedef struct	CE_ATTR *attr_list;		/* list of attributes */

#ifdef RPC_HDR
%typedef struct old_info {
%	char		*old_val;
%	char		*old_type;
%} OLD_INFO;
%bool_t xdr_OLD_INFO ();
#endif RPC_HDR

/* Attribute Value pair */
struct CE_AV {
	string 		a_id<>;	             	/* attribute id */
	string		a_type<>;		/* attribute type */
	int 		a_size;	             	/* attribute value size in bytes */
	string		a_val<>;             	/* ptr to attribute value */
	u_int		flags;			/* update flags */
	OLD_INFO	*old_info;		/* ptr to hold old name and type */
	struct CE_AV	*next_av;		/* ptr to next av */
};
typedef struct 	CE_AV	*av_list;		/* list of avs */

/* Name Space table entry */
struct CE_ENT {
	int 		ent_id;		     	/* entry id */
	short		db_id;			/* database id */
	av_list  	avs;	             	/* list of attribute values */
	int 		match_size;          	/* size of match info */
	opaque		match_vals<>;	   	/* match values */
	u_int		flags;			/* update flags */
	struct CE_ENT	*next_entry;		/* ptr to next entry */
};
typedef struct 	CE_ENT 	*entry_list;		/* list of entries */

/* define structure that will hold name space manager function ptrs
 */
#ifdef 	RPC_HDR
%typedef struct ns_mgr_struct {
%	char		*shared_lib_name;	/* name of shared lib with NS mgr code */
%	void		*ns_mgr_handle;		/* NS manager handle - from dlopen ()  */
%	int		(*init_ns_mgr) ();	/* ptr to ns manager init routine - from dlsym */
%	int		(*build_func) ();	/* ptr to build func  */
%	int		(*match_func) ();	/* ptr to compile func */
%	int		(*get_entry_cookie) ();	/* ptr to get cookie function */
%	int		(*match_entry_cookie) (); /* ptr to cookie match function */
%} NS_MGR_INFO;
%bool_t	xdr_NS_MGR_INFO ();
#endif RPC_HDR

/* Entry in table of Name Space tables */
struct CE_NS {
	string		ns_name<>;		/* namespace name */
	short		db_id;			/* run time database id */
	int 		num_attrs;		/* number of attributes */
   	attr_list	attr_def;    		/* Attribute definition list */
	attr_list	rt_list;		/* run-time attr definition list */
	int		num_ents;		/* number of entries */
	entry_list 	entries;      		/* entry list */
	NS_MGR_INFO	*ns_mgr_ptr;		/* ptr to name space mgr info */
	u_int		flags;			/* update flags */
	struct	CE_NS	*next_ns;		/* ptr to next namespace */
};
typedef struct CE_NS	*ns_list;

/* The Classing Engine database table */
struct CE_DB {
	string		db_name<>;		/* database name */
	string		db_path<>;		/* run-time database pathname */
	int		dd;			/* database descriptor */
	int		num_ns;			/* number of namespaces */
  	ns_list		namespaces;		/* all the info on namespaces */
};

typedef CE_DB *ce_db_p;			/* only to get XDR definition */

#ifdef RPC_HDR
%#endif ce_defns_h
%#define is_new(flag)		(flag&0x00000001)
%#define is_deleted(flag)	(flag&0x00000002)
%#define is_modified(flag)	(flag&0x00000004)
%#define is_last(flag)		(flag&0x00000008)
%#define is_ns_entry(flag)	(flag&0x00000010)
%#define is_alloced(flag)	(flag&0x00000020)
%#define is_added(flag)		(flag&0x00000040)
%#define is_connected(flag)	(flag&0x00000080)
%#define is_chained_to(flag)	(flag&0x00000100)
%
%#define set_new(flag)		flag = (flag|0x00000001)
%#define unset_new(flag)	flag = (flag&0xfffffffe)
%#define set_deleted(flag)	flag = (flag|0x00000002)
%#define unset_deleted(flag)   	flag = (flag&0xfffffffd)
%#define set_modified(flag)	flag = (flag|0x00000004)
%#define unset_modified(flag)	flag = (flag&0xfffffffb)
%#define set_last(flag)		flag = (flag|0x00000008)
%#define unset_last(flag)	flag = (flag&0xfffffff7)
%#define set_ns_entry(flag)	flag = (flag|0x00000010)
%#define set_alloced(flag)	flag = (flag|0x00000020)
%#define unset_alloced(flag)	flag = (flag&0xffffffdf)
%#define set_added(flag)	flag = (flag|0x00000040)
%#define unset_added(flag)	flag = (flag&0xffffffbf)
%#define set_connected(flag)	flag = (flag|0x00000080)
%#define unset_connected(flag)	flag = (flag&0xffffff7f)
%#define set_chained_to(flag)	flag = (flag|0x00000100)
%#define unset_chained_to(flag)	flag = (flag&0xfffffeff)
%
%static char user_db_name [] = "user";
%static char system_db_name [] = "system";
%static char network_db_name [] = "network";
%static char ns_mgr_name [] = "NS_MANAGER";
%static char chained_to_attr [] = "CHAINED_TO";
%static char chained_to_type [] = "entry_cookie";
%static char ns_entry_cookie [] = "NS_ENTRY";
%static char ce_database_magic [] = "Classing Engine Data File ";
%static char ce_database_version [] = "Version 1.0aaa\n";
%
%typedef struct db_struct	{
%	int	num_db;
%	time_t  *db_mtimes;
%	char	**db_names;
%	char	**db_paths;
%	CE_DB	**ce_db_ptrs;
%	CE_DB	*master_db_list;
%} MASTER_DB;
%
%#define USER_DB 	0
%#define SYSTEM_DB	1
%#define NETWORK_DB	2
%
%#define WRITE_DB	0
%#define READ_DB	1
%#define UNLOCK_DB	3
%#define OPEN_DB_FOR_READ	4
%#define OPEN_DB_FOR_WRITE	5
%#define TEST_OK_TO_READ	6
%#define TEST_OK_TO_WRITE	7
%#define CLOSE_DB		8
%#define SET_DB_FILENAME	9
%/* CE API flags */
%#define	CE_FLAG_TEST_ALL		0
%#define	CE_FLAG_TEST_PERMISSIONS	1
#endif RPC_HDR
