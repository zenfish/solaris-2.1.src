/*
 * @(#)nucleus.h 24.4 91/05/15 SMI
 */


/*
 * Copyright (c) 1988-1990 by Sun Microsystems, Inc.
 */


#ifndef	_nucleus_h
#define _nucleus_h


/*
 * Definitions for nucleus level of the system.  Primarily
 * related to server interpreter processing
 */

/*
 * getref ( struct object *object_addr )
 *	Given the address of an object structure, access the
 *	REF fields that are the first set of fields in that
 *	structure.
 */
#define getref(object_addr)	(*(REF *)(object_addr))

#define MAX_OPERATOR_DEFS	600
#define MAX_MAGIC_DEFS		200

/*
 * struct operator_def
 * 	The definition descriptor of a built-in operator
 */
struct operator_def {
    int             (*function)(); /* The function implementing this primitive */
    int             (*real_function)();
    struct object breakpoint_bypass;
    struct name_data *name;
    unsigned short    pack_index;  /* If != 0, it's packable in exec. arrays */
};

struct magic_def {
    enum error_type (*function)(); /* The function implementing this mv */
    struct name_data *name;
    unsigned short    magic_index; /* Selector for magic variables */
};

/* 
 * Keyword name are represented by 16 bits of length followed by
 * the name character string.
 */
struct name_data {
	unsigned short namelen;		/* Name string length */
	char name[1];			/* 1st element of the name string */
};

#define MAX_NAME_LEN	65535		/* # chars that can fit in name_data */

struct name_hash_table {
	struct name_data *name;		/* Pointer to string data */
};

extern struct name_hash_table *name_hash_table;	/* Hash table base */
extern unsigned int name_hash_table_size;	/* Current hash table size */

struct name_hash_table *rehash(/*
	unsigned oldsize,	struct name_hash_table *oldtable,
	unsigned newsize,	struct name_hash_table *newtable */);

/*
 * Name hash generator. Hash is the return value.
 * CAVEATS: macro effects: name is set to the end of the string, 
 * length is set to -1 and initial hash value must be zero. 
 */

#define name_hash_generator(hash,c) ((hash << 5) - hash + c)

#define hash_name(hash,length,name)					\
{									\
    while(--length >= 0) {						\
        hash = name_hash_generator(hash, *name++);			\
    }									\
}

extern struct object new_name_from_str(/* char *name */);
extern struct object new_name_from_buf(/* char *name, int len */);
extern struct object get_name_from_str(/* char *name */);
extern struct object get_name_from_buf(/* char *name, int len */);

#define define_object(dict,name,obj)					\
{									\
    struct object n;							\
    n = new_name_from_str(name);					\
    define_object_in_dictionary(n, obj, dict, (ENTITY *) 0);		\
}

/* 
 * Macros used to call get and/or set functions for magic variables.
 */
#define	GET_MAGIC(ix)		(((ix)<<1)|0)
#define	SET_MAGIC(ix)		(((ix)<<1)|1)
#define	IS_SET_MAGIC(ix)	(ix&1)

/* 
 * system_dictionary:	pointer to the system dictionary
 * stdout_file:		%stdout psfile
 * stderr_file:		%stderr psfile, same psiofile as stdout in outbuf
 * stdin_file:		%stdin psfile, same fd, new psiofile in inbuf
 * dict_table:		
 */
extern DICT *system_dictionary;		/* The system dictionary */
extern struct corpus *stdout_file;	/* Used for stdout output */
extern struct corpus *stderr_file;	/* Used for stderr output */
extern struct corpus *stdin_file;	/* Used for stdin input */
extern DICT *magicdict_table[]; 	/* Maps types to corresponding 
					 * "magic" dictionaries */
extern DICT *debugdict;			/* debugging dictionary */


/* 
 * For masks that can be greater than 32 bits:  
 */
extern void	add_selectable_file( /* fd, read_flag */ );
extern void	remove_selectable_file( /* fd, read_flag */ );

/*
 * Dictionary monitoring tools: operators in objects.c 
 *
 * REMIND: the operators need to be put in a debug file.
 */
#ifdef DICT_TRACE
/* Dictionary monitoring */
extern int dict_trace_fd;
extern int dict_stats_fd;
extern int dict_trace_flg;
extern int dict_stats_flg;

#define DICT_TRACE_REPORT(old, new, s)  if(dict_trace_flg)\
                                                dict_trace_report(old, new, s)
#define DICT_STAT_REPORT(type, d, v)    if(dict_stats_flg)\
                                                dict_stats_report(type, d, v)
#define ZERO_COLLIDE()	collide = 0
#define DECLARE_COLLIDE	int ZERO_COLLIDE();
#define INCR_COLLIDE()  ++collide
enum dict_stat_type {
        ds_null_type,
        ds_active_type,
        ds_print_type,
        ds_collide_type,
        ds_create_type,
        ds_statchange_type,
        ds_systemdict_type,
        ds_free_type
};
#else
#define DICT_TRACE_REPORT(old, new, s)
#define DICT_STAT_REPORT(type, d, v)
#define DECLARE_COLLIDE
#define INCR_COLLIDE()
#define ZERO_COLLIDE()
#endif	/* DICT_TRACE */


extern enum error_type get_magic_variable();
extern enum error_type set_magic_variable();


#endif	/* #ifndef _nucleus_h */
