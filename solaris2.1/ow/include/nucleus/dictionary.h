/*
 * @(#)dictionary.h 24.8 90/11/28
 */

/*
 * dictionary code and constants
 */

#ifndef _DICTIONARY_INCLUDE
#define _DICTIONARY_INCLUDE

/*
 * REMIND TEMPORARY BUILD JUNK
 */
#define nulldict 0

/*
 * The number of keys that an architecture can search for in the time that
 * it takes to hash into a dictionary (big on SPARC because of the cost
 * of doing a mod).
 *
 * Note that this define also will generate a space savings (the bigger, the
 * more space savings).  See define_object_in_dictionary().
 */
#ifdef sparc
#define LINEAR_SIZE_CUTOFF 32		/* sparc */
#else
#ifdef mc68000
#define LINEAR_SIZE_CUTOFF 8		/* 68K */
#else
#define LINEAR_SIZE_CUTOFF 6		/* i386 */
#endif
#endif



/*
 * Dictionary defs
 */

#define CONVERT_TO_GROWABLE_DICT 20     /* Number of key/value pairs */
/* REMIND Some experimentation shows that if the sys dict at this size
 * it 1) will not grow, 2) has a reduced collision rate, 3) has a
 * reasonable empty/full slot ratio. Use dict_stats for tuning.
 */
#define INITIAL_SYSTEMDICT_SIZE 1209
#define INITIAL_GROWABLE_SIZE 6		/* for other dictionaries */
#define DICT_MAX_USE_PERCENTAGE 80	/* At this % full,  grow the dict */
#define INFINITE_DICT_SIZE      5000	/* Well, practically infinite anyway */

/*
 * the amount to trim dictionaries.  TRIM_SLOP is the percentage slop
 * to pad the dict, and TRIM_SLOP_CONST is the minimum addition (always
 * added.
 */
#define TRIM_SLOP		10
#define TRIM_SLOP_CONST 3


/*
 * These are the different types of dictionary key/value pairs.  They are
 * used in a union in DICT (below).
 */
struct refdict {
    REF key;
    struct object value;
};

struct genericdict {
    struct object key;
    struct object value;
};


/*
 * Macros to handle some of the handlers.
 */
#define FindObjectInDict(key, dict)	(dict)->handler->find(key, (dict))
#define TrimDict(dict)			(dict)->handler->trim((dict))
#define DeleteObjectFromDict(key, dict) (dict)->handler->delete(key, (dict))

typedef struct _DictHandler {
    struct object *(*find)();	/* Find is first - reduces address arithmetic */
    void (*define[2])();	/* Which to use depends on key type */
    void (*delete)();
    void (*grow) ();
    void (*trim)();
} DictHandler;

extern DictHandler *FirstDictHandler;

/*
 * Dictionary quickhashing macros. Dict key lookups are implemented
 * by a 2 level hash: a cheap primary hash which determines if
 * a key is not in a dict and an expensive secondary (the old hash)
 * which determines for sure if the key is present/absent.
 * The primary hash uses a bit table, the idea was taken from csh.
 */
#define	QDHSHSIZ	128		/* in bits, power of 2 */
#define QDHSHMASK	(QDHSHSIZ - 1)
#define QDHSHMUL	243
#define qdhash(a)	(((a >> 2) * QDHSHMUL) & QDHSHMASK)
#define isqdbit(d, hv)	(d[(hv) >> 3] & 1 << ((hv) & 7))	/* bit test */
#define setqdbit(d, hv)	(d[(hv) >> 3] |= 1 << ((hv) & 7))	/* bit set */

/*
 * The dictionary structure. 
 */
struct dictionary {
    ENTITY_FIELDS			/* header and ref info */
    DictHandler *handler;		/* Do things to this dictionary */
    char qdhashtable[QDHSHSIZ/8];	/* Speed up stack lookups */
    unsigned short size;                /* Actual kv slots allocated */
    unsigned short used;                /* Actual slots used */
    unsigned short max_size;            /* Maximum dict size in kv pairs */
    unsigned short ispackage;
    short autoloading;
    union {				/* The dictionary kv pairs */
	struct refdict *refdict;
	struct genericdict *genericdict;
    } objects;
    IntBackPtr  *interest_backptr;      /* the interests that contain
					 * this dictionary */
};

typedef struct dictionary DICT;

#define dict_of(ref) ((DICT *)entity_addr(ref))
#define magicdict_table_of(ref) (magicdict_table[(int)((ref).type)])


#ifndef lint

#ifdef PROCEDURIZE_HASH
#define hash_object(hash, obj)  ((hash) = hash_object_proc(obj))
#else   /* PROCEDURIZE_HASH */
#define hash_object(hash,obj)                                   \
        ((hash) = ((object_word0(obj) & ValidObjectBits)        \
                                          ^ object_word1(obj)))
#define hash_index(hash,mod)                                    \
        ((hash) % (mod))
#endif  /* PROCEDURIZE_HASH */

#else   /* lint */

#define hash_object(hash, obj)  ((hash) = hash_object_proc(obj))

#endif  /* lint */


/*
 * Dictionary enumeration state.
 */
#define DictEnumNext(key, val, state) (state)->dictEnumHandler(key,val,(state))
typedef struct _DictEnumState {
    int (*dictEnumHandler)();		/* Function gets next key */
    DICT *dict;				/* The dictionary */
    int  index;				/* Index into dict objects */
} DictEnumState;
DictEnumState DictEnumInit();

#endif /* _DICTIONARY_INCLUDE */
