#ident "@(#)keyboard.c	1.31 92/02/25 LIBNUCLEUS SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#ifdef LINT
#define const 
#endif

#ifdef BUG_ALERTS
/*************************************************
	- Since kb_acknowledge was changed to NOT terminate,
	  all calls must be checked to ensure that data is
	  good (e.g., result of strtok is not NULL) before
	  continuing.  Or, some sort of resync is necessary.
*************************************************/
#endif /* BUG_ALERT */

#ifdef ENHANCEMENTS
/*************************************************
	- Could save memory by creating our own lookup table
	  for keysyms rather than including ks_tables.h

	- curKeySyms, modifierKeyMap, LedMap, autorepeatKeyMap
	  should be per-keyboard data structures

*************************************************/
#endif	/* ENHANCEMENTS */


/*
 * code to initialize keyboard data structures
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>

#ifndef KB_STANDALONE_DEBUG
#include <server/osi.h>
#else
#define MESSAGE_ERROR	1
#endif  KB_STANDALONE_DEBUG

#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdarg.h>

#if defined(SYSV) && defined(sun)
# include <sys/kbd.h>
# include <sys/kbio.h>
#else
# include <sundev/kbd.h>
# include <sundev/kbio.h>
#endif

#include <X11/X.h>
#include <X11/Xproto.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <X11server/windowstr.h>
#include <X11server/input.h>
#include <NeWS/PostScript.h>
#include <NeWS/environ.h>
#include <nucleus/keyboard.h>

typedef unsigned long	Signature;

#define NEEDKTABLE
#ifdef KB_DEBUG
#define NEEDVTABLE
#endif /* KB_DEBUG */

#include <X11/ks_tables.h>

#ifndef DEFAULT_OPENWINHOME
#define DEFAULT_OPENWINHOME	"/usr/openwin"
#endif

#define MAXLINELEN	133
#define MAXPATHLEN	512

#define COMMENTCHAR	'#'
#define DBCOMMENTCHAR	'!'

typedef enum {
    NO_ERROR                                    = 0,
    CANT_GET_KEYBOARD_TYPE,
    CANT_GET_KEYBOARD_LAYOUT,
    OPENWINHOME_NOT_SET,
    CANT_OPEN_KEYSYMDB,
    MISSING_KEYSYMDB_VALUE,
    OUT_OF_MEMORY_LOADING_KEYSYMDB,
    CANT_OPEN_KEYTABLEMAP,
    INVALID_KEYTABLEMAP_ENTRY,
    UNKNOWN_KEYBOARD_LAYOUT,
    CANT_OPEN_KEYTABLEFILE,
    UNEXPECTED_END_OF_KEYTABLEFILE,
    KEYBOARD_NOT_INITIALIZED,
    MISSING_MODMAP_KEYWORD,
    INVALID_KEYTABLEFILE_ENTRY,
    MISSING_KEYSYMMAP_KEYWORD,
    UNRECOGNIZED_KEYTABLEFILE_ENTRY,
    MISSING_MAXKEYSPERMODIFIER_KEYWORD,
    MISSING_EXPECTED_VALUE_FOR_KEYWORD,
    VALUE_OUT_OF_RANGE,
    OUT_OF_MEMORY_LOADING_KEYTABLE,
    MISSING_END_KEYWORD,
    MISSING_MINSCANCODE_KEYWORD,
    MISSING_MAXSCANCODE_KEYWORD,
    TOO_MANY_PSEUDOLOCK_KEYS,
    MISSING_MAXLED_KEYWORD,
    ESCAPE_SEQUENCE_TOO_LONG
} KB_InitError;

#define TABLE_SIZE_INCREMENT		256
typedef struct ksdb_table {
    const char  *name;
    KeySym keysym;
} KSDB_TABLE;

KSDB_TABLE		*keysymdb_table;
static int		keysymdb_entries = 0;

/****** REMIND: these should be per-keyboard structures ******/
KeySymsRec		curKeySyms;
CARD16			keyModifiersList[MAP_LENGTH];
CARD16			maxKeysPerModifier;
KeyCode			*modifierKeyMap;
CARD8			autorepeatKeyMap[32];
KeySym			pseudolock_keysyms[MAX_LOCK_KEYS];
int			n_pseudolock_keysyms;
LOCK_KEY		lock_keys[MAX_LOCK_KEYS];
int			num_lock_keys;
KeySym			LEDmap[MAXLEDS+1];

Atom			SUN_XA_LEDMAP = 0;

static int		global_lineno;

int                     escape_sequence[ESCAPE_SEQUENCE_MAX+1];
int                     escape_sequence_length;

static KeySym		getkeysym(/* char *key */);
static char	       *getnextline(/* char *line,
				    int   maxlinelen,
				    char  commentchar,
				    FILE *fp */);
static char		*skipwhite(/* char *s */);
static int		ksdb_compare_names(/* KSDB_TABLE *s1, KSDB_TABLE *s2 */);

extern char		*bsearch();
extern char		*getenv();
extern int 		qsort();

#if defined(KB_DEBUG) || defined(KB_STANDALONE_DEBUG)
#  ifdef Printf
#    undef Printf
#  endif
#  define Printf (void) printf
#endif

#ifdef KB_STANDALONE_DEBUG

#define palloc(p1, p2)			malloc(p2)
#define prealloc(p1, p2)		realloc(p1, p2)
#define pfree(p1)			free(p1)

#define osi_server_message		sa_osi_server_message
#define osi_server_shutdown		sa_osi_server_shutdown
void sa_osi_server_message(unsigned int priority, char *fmt, DOTDOTDOT);
void sa_osi_server_shutdown(unsigned int flags, const char *reason, const char *fromwhere);

int keybd_type;
int keybd_layout;

char			*openwinhome;
int			nodev;

#else

extern char		*openwinhome;
extern int		nodev;

#endif /* KB_STANDALONE_DEBUG */


void
kb_acknowledge_error(errcode, lineno)
    KB_InitError errcode;
    int lineno;
{
    const char *errmsg;
    char buf[MAXLINELEN+1];

    /*
     * kb_acknowledge_error was constructed to save on the number of strings
     * in the server (since a few of the messages appear a number
     * of times)
     */

    switch (errcode) {
	case CANT_GET_KEYBOARD_TYPE:
	    errmsg="can't get keyboard type";
	    break;

	case CANT_GET_KEYBOARD_LAYOUT:
	    errmsg="can't get keyboard type";
	    break;

	case OPENWINHOME_NOT_SET:
	    errmsg="OPENWINHOME environment variable not set";
	    break;

	case CANT_OPEN_KEYSYMDB:
	    errmsg="can't open XKeysymDB; verify OpenWindows installation";
	    break;

	case MISSING_KEYSYMDB_VALUE:
	    errmsg="missing expected value in XKeysymDB";
	    break;

	case OUT_OF_MEMORY_LOADING_KEYSYMDB:
	    errmsg="out of memory; loading XKeysymDB";
	    break;

	case CANT_OPEN_KEYTABLEMAP:
	    errmsg="can't open keytable.map; verify OPENWINHOME";
	    break;

	case INVALID_KEYTABLEMAP_ENTRY:
	    errmsg="invalid entry in keytable.map";
	    break;

	case UNKNOWN_KEYBOARD_LAYOUT:
	    errmsg="unknown layout; check keyboard DIP switch; trying default";
	    break;

	case CANT_OPEN_KEYTABLEFILE:
	    errmsg="can't open keytable file; verify installation";
	    break;

	case UNEXPECTED_END_OF_KEYTABLEFILE:
	    errmsg="unexpected end of keytable file";
	    break;

	case KEYBOARD_NOT_INITIALIZED:
	    errmsg="keyboard not initialized; verify OpenWindows installation";
	    break;

	case MISSING_MODMAP_KEYWORD:
	    errmsg="missing expected MODMAP keyword";
	    break;

	case INVALID_KEYTABLEFILE_ENTRY:
	    errmsg="invalid entry in keytable file";
	    break;

	case MISSING_KEYSYMMAP_KEYWORD:
	    errmsg="missing expected KEYSYMMAP keyword";
	    break;

	case UNRECOGNIZED_KEYTABLEFILE_ENTRY:
	    errmsg="unrecognized entry in keytable";
	    break;

	case MISSING_MAXKEYSPERMODIFIER_KEYWORD:
	    errmsg="missing expected MAXKEYSPERMODIFIER keyword";
	    break;

	case MISSING_EXPECTED_VALUE_FOR_KEYWORD:
	    errmsg="missing expected value for keyword";
	    break;

	case VALUE_OUT_OF_RANGE:
	    errmsg="value out of range";
	    break;

	case OUT_OF_MEMORY_LOADING_KEYTABLE:
	    errmsg="out of memory; loading keytable";
	    break;

	case MISSING_END_KEYWORD:
	    errmsg="missing END keyword";
	    break;

	case MISSING_MINSCANCODE_KEYWORD:
	    errmsg="missing expected MINSCANCODE keyword";
	    break;

	case MISSING_MAXSCANCODE_KEYWORD:
	    errmsg="missing expected MAXSCANCODE keyword";
	    break;

	case TOO_MANY_PSEUDOLOCK_KEYS:
	    errmsg="too many pseudolock keys";
	    break;

	case MISSING_MAXLED_KEYWORD:
	    errmsg="missing expected MAXLED keyword";
	    break;

	case ESCAPE_SEQUENCE_TOO_LONG:
	    errmsg="too many keys in escape sequence";
	    break;

	default:
	    errmsg="unknown error in keyboard initialization";
    }

    if (lineno != 0)
	(void)sprintf(buf, "%s, line %d", errmsg, global_lineno);
    else
	(void)sprintf(buf, "%s", errmsg);

    (void)osi_server_message(MESSAGE_ERROR, "initialize_keyboard: %s\n", buf);
    (void)osi_server_message(MESSAGE_ERROR,
	    "Press <RETURN> to continue or <CTRL-C> to abort: ");
    (void)fgets(buf, MAXLINELEN, stdin);
}


/* initialize_keyboard --
	called from apply_initialization in xnews/initialize.c
*/

initialize_keyboard()
{
    int kb_type;
    int kb_layout;
    char keytable_file[MAXPATHLEN+1];

#ifdef NEWSPLATE
/* Will not be turned on when KBD_STANDALONE_DEBUG is, so no conflict */
    extern int recorddev;

    if (nodev || recorddev)
#else
    if (nodev)
#endif /* NEWSPLATE */
	return 0;

    if (openwinhome == (char *)NULL) {
	kb_acknowledge_error(OPENWINHOME_NOT_SET, 0);
	openwinhome = DEFAULT_OPENWINHOME;
    }

#ifdef KB_STANDALONE_DEBUG
    kb_type = keybd_type;
    kb_layout = keybd_layout;

    if (kb_type == 0) {
	kb_type = 4;
	kb_layout = 0;
        Printf("Type 4 US keyboard assumed\n");
    }
#else  /* KB_STANDALONE_DEBUG */

    if ((kb_type = osi_keyboardtype()) < 0) 
	kb_acknowledge_error(CANT_GET_KEYBOARD_TYPE, 0);
    if ((kb_layout = osi_keyboardlayout()) < 0) 
	kb_acknowledge_error(CANT_GET_KEYBOARD_LAYOUT, 0);

    /* Can't get keyboard type or layout -- type 4 US assumed */
    if (kb_type < 0 || kb_layout < 0) {
	kb_type = 4;
	kb_layout = 0;
    }
#endif /* KB_STANDALONE_DEBUG */

    n_pseudolock_keysyms = 0;

    /*
     * find_keytable and load_keytable should be able to be called on
     * the fly so don't put find_keytable inside of load_keytable
     */
    (void)find_keytable(kb_type, kb_layout, keytable_file);
    (void)load_keytable(keytable_file);

    if (keytable_file[0] == '\0') {
	kb_acknowledge_error(KEYBOARD_NOT_INITIALIZED, 0);
	return(1);
    }
    return 0;
}


find_keytable(kb_type, kb_layout, keytable_file)
    int kb_type, kb_layout;
    char *keytable_file;
{
    char keytable_dir[MAXPATHLEN+1];
    char keytable_map[MAXPATHLEN+1];
    char line[MAXLINELEN+1], *key, *home, *type, *layout, *filename;
    FILE *fp, *fopen();
    struct stat buf;
    int found_error, found_keytable;

    keytable_file[0] = '\0';

    /* check for private .keytable file is user's home directory */
    if ((home = (char *)getenv("HOME")) != NULL) {
        (void)sprintf(keytable_file, "%s/.keytable", home);
        if (stat(keytable_file, &buf) != 0)
	    keytable_file[0] = '\0';
    }

    /* if no private .keytable, lookup keytable name in keytable.map */
    if (keytable_file[0] == '\0') {
	(void)sprintf(keytable_dir, "%s/etc/keytables", openwinhome);
	(void)sprintf(keytable_map, "%s/keytable.map", keytable_dir);

	if ((fp = fopen(keytable_map, "r")) == NULL) {
	    kb_acknowledge_error(CANT_OPEN_KEYTABLEMAP, 0);
	} else {
	    global_lineno = 0;
            found_error = 0;
	    found_keytable = 0;
	    while (getnextline(line, MAXLINELEN, COMMENTCHAR, fp)) {
	        if ((type=strtok(line, " \t\n")) == NULL)
		    found_error = 1;
	        if ((layout=strtok((char *)NULL, " \t\n")) == NULL)
		    found_error = 1;
	        if ((filename=strtok((char *)NULL, " \t\n")) == NULL)
		    found_error = 1;
    
	        if (found_error) {
		    kb_acknowledge_error(INVALID_KEYTABLEMAP_ENTRY, global_lineno);
	            found_error = 0;
		    continue;
	        }
    
	        /* record default entry when found */
	        if (atoi(type) == 0 && atoi(layout) == 0)
	            (void)sprintf(keytable_file, "%s/%s", keytable_dir, filename);
    
	        if (atoi(type) == kb_type && atoi(layout) == kb_layout) {
	            /* override default entry if type, layout match keyboard */
	            (void)sprintf(keytable_file, "%s/%s", keytable_dir, filename);
		    found_keytable = 1;
	            break;
	        }
	    }
	    (void)fclose(fp);
    
            if (! found_keytable)
	        kb_acknowledge_error(UNKNOWN_KEYBOARD_LAYOUT, 0);
        }
    }

#ifdef KB_DEBUG
    Printf("keytable=%s\n", keytable_file);
#endif KB_DEBUG
}


load_keytable(keytable_file)
    char *keytable_file;
{
    char line[MAXLINELEN+1], *key;
    FILE *fp, *fopen();
    int kc, ks, i, j;

    (void)load_keysymdb();

    /* open the keytable file */
    if ((fp=fopen(keytable_file, "r")) == NULL) {
	kb_acknowledge_error(CANT_OPEN_KEYTABLEFILE, 0);
	return;
    }

    global_lineno = 0;

    /* first, load the modifier map */
    (void)getnextline(line, MAXLINELEN, COMMENTCHAR, fp);
    if ((key = strtok(line, " \t\n")) == NULL)
	kb_acknowledge_error(UNEXPECTED_END_OF_KEYTABLEFILE, global_lineno);
    if (strcmp(key, "MODMAP") != 0)
	kb_acknowledge_error(MISSING_MODMAP_KEYWORD, global_lineno);
    (void)load_modmap(fp);

    /* then, load the keysym map */
    (void)getnextline(line, MAXLINELEN, COMMENTCHAR, fp);
    if ((key = strtok(line, " \t\n")) == NULL)
	kb_acknowledge_error(UNEXPECTED_END_OF_KEYTABLEFILE, global_lineno);
    if (strcmp(key, "KEYSYMMAP") != 0)
	kb_acknowledge_error(MISSING_KEYSYMMAP_KEYWORD, global_lineno);
    (void)load_keysymmap(fp);

    /* then, (optionally) load other keyboard information */
    while (getnextline(line, MAXLINELEN, COMMENTCHAR, fp)) {
        if ((key = strtok(line, " \t\n")) == NULL)
	    kb_acknowledge_error(UNEXPECTED_END_OF_KEYTABLEFILE, global_lineno);
        if (strcmp(key, "LEDMAP") == 0)
            (void)load_ledmap(fp);
        else if (strcmp(key, "ESCSEQUENCE") == 0)
	    (void)load_escsequence(fp);
        else
	    kb_acknowledge_error(UNRECOGNIZED_KEYTABLEFILE_ENTRY, global_lineno);
    }

    (void)fclose(fp);

    /* adjust the keycodes in the modifier map */
    for (i=MAXMODIFIERS * maxKeysPerModifier; --i >= 0; ) {
	if (modifierKeyMap[i] > 0)
	    modifierKeyMap[i] += KEYCODE_ADJUST;
    }
 
    /* adjust the keycodes in the escape sequence */
    for (i=escape_sequence_length; --i >= 0; ) {
        if (escape_sequence[i] > 0)
            escape_sequence[i] += DEVIDKBD;
    }

    /* initialize keyModifiersList */
    (void)memset((char *)keyModifiersList, 0, MAXMAPLENGTH * sizeof(CARD16));
    for (i=MAXMODIFIERS * maxKeysPerModifier; --i >= 0; ) {
	if ((j=modifierKeyMap[i]) != NoSymbol)
	    keyModifiersList[j] |= (1 << (i / (int)maxKeysPerModifier));
    }

    /* initialize lock_keys */
    init_lock_keys();
    for (kc=(int)curKeySyms.minKeyCode; kc < (int)curKeySyms.maxKeyCode; kc++) {
	if (is_pseudolockkey(kc)) {
	    ks = curKeySyms.map[(kc-curKeySyms.minKeyCode)*curKeySyms.mapWidth];
	    if (add_lock_key((KeyCode)kc, (KeySym)ks) < 0)
		kb_acknowledge_error(TOO_MANY_PSEUDOLOCK_KEYS, 0);
	}
    }

    free_keysymdb();
}

 
/* load_modmap -- load the modifier map
*/

load_modmap(fp)
    FILE *fp;
{
    char  line[MAXLINELEN+1], *key, *val;
    int   offset, row, col, nbytes, kc, maxkeys;

    /* find first key: MAXKEYSPERMODIFIER */
    (void)getnextline(line, MAXLINELEN, COMMENTCHAR, fp);
    if ((key = strtok(line, " \t\n")) == NULL)
	kb_acknowledge_error(UNEXPECTED_END_OF_KEYTABLEFILE, global_lineno);
    if (strcmp(key, "MAXKEYSPERMODIFIER") != 0)
	kb_acknowledge_error(MISSING_MAXKEYSPERMODIFIER_KEYWORD, global_lineno);
    if ((val=strtok((char *)NULL, " \t\n")) == NULL)
	kb_acknowledge_error(MISSING_EXPECTED_VALUE_FOR_KEYWORD, global_lineno);
    maxkeys = atoi(val);
    if (maxkeys < 1 || maxkeys > 64)
	kb_acknowledge_error(VALUE_OUT_OF_RANGE, global_lineno);
    maxKeysPerModifier = maxkeys;

    /* allocate and initialize modifierKeyMap */
    nbytes = MAXMODIFIERS * maxKeysPerModifier;
    modifierKeyMap = (KeyCode *) palloc(X_server_pool, (unsigned)nbytes);
    if (modifierKeyMap == NULL)
	kb_acknowledge_error(OUT_OF_MEMORY_LOADING_KEYTABLE, global_lineno);

    (void)memset((char *) modifierKeyMap, 0, nbytes);

    /* load modifierKeyMap */
    while (getnextline(line, MAXLINELEN, COMMENTCHAR, fp)) {
        key = strtok(line, " \t\n");	/* getnextline guarantees that */
					/* key is not NULL */
	if (strcmp(key, "END") == 0) {
#ifdef KB_DEBUG
	    print_modmap();
#endif /* KB_DEBUG */
	    return;
	}
	else if (strcmp(key, "shift") == 0)
	    row = 0;
	else if (strcmp(key, "lock") == 0)
	    row = 1;
	else if (strcmp(key, "control") == 0)
	    row = 2;
	else if (strcmp(key, "mod1") == 0)
	    row = 3;
	else if (strcmp(key, "mod2") == 0)
	    row = 4;
	else if (strcmp(key, "mod3") == 0)
	    row = 5;
	else if (strcmp(key, "mod4") == 0)
	    row = 6;
	else if (strcmp(key, "mod5") == 0)
	    row = 7;
	else
	    kb_acknowledge_error(INVALID_KEYTABLEFILE_ENTRY, global_lineno);

	offset = row * maxKeysPerModifier;
	for (col=0; col < (int)maxKeysPerModifier; col++) {
 	    if ((val=strtok((char *)NULL, " \t\n")) == NULL)
		break;
	    kc = atoi(val);
	    if (kc < 0)
	        kb_acknowledge_error(INVALID_KEYTABLEFILE_ENTRY, global_lineno);
	    modifierKeyMap[offset+col] = kc;
	}
    }

    kb_acknowledge_error(MISSING_END_KEYWORD, global_lineno);
}


/* load_keysymmap -- load the keysym map
*/

load_keysymmap(fp)
    FILE *fp;
{
    char line[MAXLINELEN+1], *key, *val;
    int keycode, keysym, offset, column, nbytes, i;
    int minkeycode, maxkeycode, mapwidth;
    int is_pseudolock_key;

    /* find first key: MINSCANCODE */
    (void)getnextline(line, MAXLINELEN, COMMENTCHAR, fp);
    if ((key = strtok(line, " \t\n")) == NULL)
	kb_acknowledge_error(UNEXPECTED_END_OF_KEYTABLEFILE, global_lineno);
    if (strcmp(key, "MINSCANCODE") != 0)
	kb_acknowledge_error(MISSING_MINSCANCODE_KEYWORD, global_lineno);
    if ((val=strtok((char *)NULL, " \t\n")) == NULL)
	kb_acknowledge_error(MISSING_EXPECTED_VALUE_FOR_KEYWORD, global_lineno);
    minkeycode = atoi(val);

    /* validate, please */
    if (minkeycode < 0 || minkeycode > MAXKEYCODE)
	kb_acknowledge_error(VALUE_OUT_OF_RANGE, global_lineno);

    /* adjust minkeycode to MINKEYCODE */
    minkeycode += KEYCODE_ADJUST;

    /* find second key: MAXSCANCODE */
    (void)getnextline(line, MAXLINELEN, COMMENTCHAR, fp);
    if ((key = strtok(line, " \t\n")) == NULL)
	kb_acknowledge_error(UNEXPECTED_END_OF_KEYTABLEFILE, global_lineno);
    if (strcmp(key, "MAXSCANCODE") != 0)
	kb_acknowledge_error(MISSING_MAXSCANCODE_KEYWORD, global_lineno);
    if ((val=strtok((char *)NULL, " \t\n")) == NULL)
	kb_acknowledge_error(MISSING_EXPECTED_VALUE_FOR_KEYWORD, global_lineno);
    maxkeycode = atoi(val);

    /* adjust maxkeycode */
    maxkeycode += KEYCODE_ADJUST;

    /* validate, please */
    if (maxkeycode < minkeycode || maxkeycode > MAXKEYCODE)
	kb_acknowledge_error(VALUE_OUT_OF_RANGE, global_lineno);

    curKeySyms.minKeyCode = minkeycode;
    curKeySyms.maxKeyCode = maxkeycode;

    /* set map width */
    curKeySyms.mapWidth = 4;

    /* check for optional MAPWIDTH override */
    (void)getnextline(line, MAXLINELEN, COMMENTCHAR, fp);

    if ((key = strtok(line, " \t\n")) == NULL)
	kb_acknowledge_error(UNEXPECTED_END_OF_KEYTABLEFILE, global_lineno);
    if (strcmp(key, "MAPWIDTH") == 0) {
        if ((val=strtok((char *)NULL, " \t\n")) == NULL)
	    kb_acknowledge_error(MISSING_EXPECTED_VALUE_FOR_KEYWORD, global_lineno);
	mapwidth = atoi(val);
	if (mapwidth < 1 || mapwidth > MAXMAPWIDTH)
	    kb_acknowledge_error(VALUE_OUT_OF_RANGE, global_lineno);
	curKeySyms.mapWidth = mapwidth;

        (void)getnextline(line, MAXLINELEN, COMMENTCHAR, fp);
        if ((key = strtok(line, " \t\n")) == NULL)
	    kb_acknowledge_error(UNEXPECTED_END_OF_KEYTABLEFILE, global_lineno);
    }

    /* now, allocate and initialize curKeySyms.map */
    nbytes = (maxkeycode - minkeycode + 1) *
	     curKeySyms.mapWidth * sizeof(KeySym);

    curKeySyms.map = (KeySym *) palloc(X_server_pool, (unsigned)nbytes);
    if (curKeySyms.map == NULL)
	kb_acknowledge_error(OUT_OF_MEMORY_LOADING_KEYTABLE, global_lineno);
    (void)memset((char *)curKeySyms.map, 0, nbytes);

    /* load keycode data */
    while (key != NULL) {
	if (strcmp(key, "END") == 0) {

#ifdef KB_DEBUG
	    print_pseudolock_keysyms();
	    print_keysymmap();
	    Printf("keysymmap requires %d bytes\n", nbytes);
#endif /* KB_DEBUG */

	    return;   /* since END seen */
	} else {
	    /* get keycode (scancode + adjust) */
	    keycode = atoi(key) + KEYCODE_ADJUST;
	    if (keycode < minkeycode || keycode > maxkeycode)
	        kb_acknowledge_error(INVALID_KEYTABLEFILE_ENTRY, global_lineno);

	    /* get repeatkey, pseudolockkey attributes */
            if ((key=strtok((char *)NULL, " \t\n")) == NULL)
	        kb_acknowledge_error(INVALID_KEYTABLEFILE_ENTRY, global_lineno);
            if (strlen(key) != 2)
	        kb_acknowledge_error(INVALID_KEYTABLEFILE_ENTRY, global_lineno);

	    if (key[0] == 'R' || key[0] == 'r')
	    	autorepeatKeyMap[keycode/8] |= (1 << (keycode % 8));
	    else if (key[0] == 'N' || key[0] == 'n')
	        autorepeatKeyMap[keycode/8] &= ~(1 << (keycode % 8));
	    else
	        kb_acknowledge_error(INVALID_KEYTABLEFILE_ENTRY, global_lineno);

	    if (key[1] == 'P' || key[0] == 'p') {
		is_pseudolock_key = 1;
	    } else if (key[1] == 'N' || key[0] == 'n') {
		is_pseudolock_key = 0;
	    } else {
	        kb_acknowledge_error(INVALID_KEYTABLEFILE_ENTRY, global_lineno);
	    }

	    /* get keysyms associated with this key */
	    if ((key=strtok((char *)NULL, " \t\n")) == NULL)
	        kb_acknowledge_error(MISSING_EXPECTED_VALUE_FOR_KEYWORD, global_lineno);

	    offset = (keycode - minkeycode) * curKeySyms.mapWidth;
	    for (column=0; column < curKeySyms.mapWidth && key; column++) {
	        keysym = getkeysym(key);
		curKeySyms.map[offset+column] = keysym;
		if (is_pseudolock_key) {
		    pseudolock_keysyms[n_pseudolock_keysyms++] = keysym;
		}
	        key = strtok((char *)NULL, " ,\t\n");
	    }
	    if (column >= curKeySyms.mapWidth && key != NULL)
	        kb_acknowledge_error(INVALID_KEYTABLEFILE_ENTRY, global_lineno);
	}

	/* warning: don't move this to top of loop */
        (void)getnextline(line, MAXLINELEN, COMMENTCHAR, fp);
	key = strtok(line, " ,\t\n");
    }

    kb_acknowledge_error(MISSING_END_KEYWORD, global_lineno);
}


/* load_ledmap -- load the keysym map
*/


load_ledmap(fp)
    FILE *fp;
{
    char line[MAXLINELEN+1], *key, *val;
    int led, maxled;
    KeySym keysym;

    /* find first key: MAXLED */
    (void)getnextline(line, MAXLINELEN, COMMENTCHAR, fp);
    if ((key = strtok(line, " \t\n")) == NULL)
	kb_acknowledge_error(UNEXPECTED_END_OF_KEYTABLEFILE, global_lineno);
    if (strcmp(key, "MAXLED") != 0)
	kb_acknowledge_error(MISSING_MAXLED_KEYWORD, global_lineno);
    if ((val=strtok((char *)NULL, " \t\n")) == NULL)
	kb_acknowledge_error(MISSING_EXPECTED_VALUE_FOR_KEYWORD, global_lineno);
    maxled = atoi(val);
    if (maxled < 0 || maxled > MAXLEDS)
	kb_acknowledge_error(VALUE_OUT_OF_RANGE, global_lineno);

    /* initialize LEDmap */
    (void)memset((char *) LEDmap, 0, (maxled+1) * sizeof(KeySym));

    /* LEDmap[0] contains the number of leds available */
    LEDmap[0] = maxled;

    while (getnextline(line, MAXLINELEN, COMMENTCHAR, fp)) {
        key = strtok(line, " \t\n");
	if (strcmp(key, "END") == 0) {

#ifdef KB_DEBUG
	    print_ledmap();
#endif /* KB_DEBUG */

	    return;
	}

        if ((val=strtok((char *)NULL, " \t\n")) == NULL)
	    kb_acknowledge_error(MISSING_EXPECTED_VALUE_FOR_KEYWORD, global_lineno);
	keysym = getkeysym(key);
	led = atoi(val);
	if (led < 1 || led > maxled)
	    kb_acknowledge_error(VALUE_OUT_OF_RANGE, global_lineno);
	LEDmap[led] = keysym;
    }

    kb_acknowledge_error(MISSING_END_KEYWORD, global_lineno);
}

/* load_escsequence -- load the escape sequence
*/
 
load_escsequence(fp)
    FILE *fp;
{
    char line[MAXLINELEN+1], *key, *val;
 
    /* clear escape_sequence but not the ESCAPE_FLAG */
    (void)memset((char*)escape_sequence, 0, sizeof(int)*ESCAPE_SEQUENCE_MAX);
 
    escape_sequence_length = 0;
    while (getnextline(line, MAXLINELEN, COMMENTCHAR, fp)) {
        key = strtok(line, " \t\n");
        if (strcmp(key, "END") == 0) {

#ifdef KB_DEBUG
	    print_escsequence();
#endif /* KB_DEBUG */

            return;
	}
        if (escape_sequence_length >= ESCAPE_SEQUENCE_MAX)
	    kb_acknowledge_error(ESCAPE_SEQUENCE_TOO_LONG, global_lineno);
	else
            escape_sequence[escape_sequence_length++] = atoi(key);
    }
    kb_acknowledge_error(MISSING_END_KEYWORD, global_lineno);
}
 

static KeySym
getkeysym(char *key)
{
    KeySym keysym;
    char *p;

    /*
     * Should handle XK_Keysym, Keysym, VendorXK_Keysym, VendorKeysym,
     * [0-9][0-9]*, \[0-7][0-7][0-7], 0x[0-9A-FaF][[0-9A-Fa-f] 
     * (e.g., XK_Undo, Undo, SunXK_Undo, SunUndo, 1092, \033, 0x1005ff9a)
     */

    keysym = (KeySym)NoSymbol;

    if ((p=strstr(key, "XK_"))) {
        if ((keysym = (KeySym) XStringToKeysym(key)) == (KeySym)NoSymbol) {
	    strcpy(p, p+3);
            keysym = (KeySym) XStringToKeysym(key);
	}
    } else if (strchr("0123456789\\", key[0])) {
        if (key[0] == '0' && key[1] == 'x')		/* hex */
	    sscanf(key+2, "%x", &keysym);
        else if (key[0] == '\\')			/* octal */
	    sscanf(key+1, "%o", &keysym);
	else						/* decimal */
	    sscanf(key, "%d", &keysym);
    } else
        keysym = (KeySym) XStringToKeysym(key);

    return(keysym);
}


/* load_keysymdb -- load keysym data base
*/

load_keysymdb()
{
    char keysymdb_path[MAXPATHLEN+1];
    char line[MAXLINELEN+1];
    char *key, *val;
    int nentries, maxentries;
    KSDB_TABLE *new_table;
    FILE *fp;

    global_lineno = 0;
    (void)sprintf(keysymdb_path, "%s/lib/XKeysymDB", openwinhome);

    maxentries = TABLE_SIZE_INCREMENT;		/* default */
    keysymdb_table = (KSDB_TABLE *)palloc(X_server_pool,
		       (unsigned int)(maxentries * sizeof(KSDB_TABLE)));
    if (keysymdb_table == (KSDB_TABLE *)0)
	kb_acknowledge_error(OUT_OF_MEMORY_LOADING_KEYSYMDB, global_lineno);
    if ((fp=fopen(keysymdb_path, "r")) == NULL) {
	(void)pfree((char *)keysymdb_table);
	kb_acknowledge_error(CANT_OPEN_KEYSYMDB, global_lineno);
	return;
    }

    nentries = 0;
    while (getnextline(line, MAXLINELEN, DBCOMMENTCHAR, fp)) {
	key = strtok(line, " :\t\n");
	if (strlen(key) > 3) {
	    if (nentries >= maxentries - 1) {
		maxentries += TABLE_SIZE_INCREMENT;
		new_table = (KSDB_TABLE *)prealloc((char *)keysymdb_table,
			    (unsigned int)(maxentries * sizeof(KSDB_TABLE)));
		if (new_table == (KSDB_TABLE *)0)
		    kb_acknowledge_error(OUT_OF_MEMORY_LOADING_KEYSYMDB, 0);
		keysymdb_table = new_table;
	    }
	    keysymdb_table[nentries].name = (char *)strdup(key);
	    if ((val=strtok((char *)NULL, " :\t\n")) == NULL)
		kb_acknowledge_error(MISSING_KEYSYMDB_VALUE, global_lineno);

	    (void)sscanf(val, "%x", &(keysymdb_table[nentries].keysym));
	    nentries++;
	}
    }

    (void)fclose(fp);
    keysymdb_entries = nentries;

    qsort((char *)keysymdb_table, keysymdb_entries,
	  sizeof(KSDB_TABLE), ksdb_compare_names);

#ifdef KB_DEBUG
    print_keysymdb();
#endif /* KB_DEBUG */
}


int
free_keysymdb()
{
    int i;

    for (i = 0; i < keysymdb_entries; i++)
	(void)pfree(keysymdb_table[i].name);
    (void)pfree((char *)keysymdb_table);
}



KeySym
XStringToKeysym(s)
    const char *s;
{
    int i, n;
    int h;
    Signature sig = 0;
    const char *p = s;
    int c;
    int idx;
    const unsigned char *entry;
    unsigned char sig1, sig2;
    KSDB_TABLE match;
    KSDB_TABLE *ptr;
    KeySym ks;

    while ((c = *p++) != '\0')
	sig = (sig << 1) + c;
    i = sig % KTABLESIZE;
    h = i + 1;
    sig1 = (sig >> 8) & 0xff;
    sig2 = sig & 0xff;
    n = KMAXHASH;
    while ((idx = hashString[i]) != '\0')
    {
	entry = &__XkeyTable[idx];
	if ((entry[0] == sig1) && (entry[1] == sig2) &&
	    !strcmp(s, (char *)entry + 4))
	{
	    ks = (entry[2] << 8) | entry[3];
	    if (!ks)
		ks = XK_VoidSymbol;
	    return(ks);
	}
	if (!--n)
	    break;
	i += h;
	if (i >= KTABLESIZE)
	    i -= KTABLESIZE;
    }

    ks = NoSymbol;

    match.name = s;
    ptr = (KSDB_TABLE *)bsearch((char *)&match, (char *)keysymdb_table,
		  (unsigned)keysymdb_entries, (unsigned)sizeof(KSDB_TABLE),
		  ksdb_compare_names);
    if (ptr)
	ks = ptr->keysym;

    return (ks);
}


static int
ksdb_compare_names(s1, s2)
    KSDB_TABLE *s1, *s2;
{
    return(strcmp(s1->name, s2->name));
}


static char *
getnextline(line, maxlinelen, commentchar, fp)
    char *line;
    int maxlinelen;
    char commentchar;
    FILE *fp;
{
    char *ptr;

    /* get next non-comment, non-blank line */

    while ((ptr = fgets(line, maxlinelen, fp)) != NULL) {
	global_lineno++;
#ifdef KB_DEBUG
	Printf("%3d: %s", global_lineno, line);
#endif /* KB_DEBUG */
	if ((ptr=strchr(line, commentchar)) != NULL)
	    *ptr = '\0';		/* nuke any substring comment */
	if (line[0] == '\0')
	    continue;
	ptr = (char *)skipwhite(line);
	if (*ptr)
	    break;
    }

    return(ptr);
}


static char *
skipwhite(s)
    char *s;
{
    while (*s == ' ' || *s == '\t' || *s == '\n')
	s++;
    return(s);
}


int
is_autorepeatkey(keycode)
    KeyCode keycode;
{
    if (autorepeatKeyMap[keycode / 8] & (1 << (keycode % 8)))
        return(1);
    else
        return(0);
}


int
is_pseudolockkey(keycode)
    KeyCode keycode;
{   
    KeySym ks;
    int offset, i,j;

    offset = curKeySyms.mapWidth * (keycode - MINKEYCODE);
    for (i = 0; i < curKeySyms.mapWidth; i++) {
        ks = curKeySyms.map[offset+i];
	if (ks) {
    	    for (j = 0; j <= n_pseudolock_keysyms; j++) {
                if (ks == pseudolock_keysyms[j])
                    return(1);
	    }
	}
    }

    return(0);
}


#ifdef KB_DEBUG

/************************** KB_DEBUG ROUTINES **************************/


char *
XKeysymToString(ks)
    KeySym ks;
{
    int i, n;
    int h;
    int idx;
    const unsigned char *entry;
    unsigned char val1, val2;

    if (!ks)
	return ((char *)NULL);
    if (ks == XK_VoidSymbol)
	ks = 0;
    if (ks <= 0xffff)
    {
	val1 = ks >> 8;
	val2 = ks & 0xff;
	i = ks % VTABLESIZE;
	h = i + 1;
	n = VMAXHASH;
	while ((idx = hashKeysym[i]) != '\0')
	{
	    entry = &__XkeyTable[idx];
	    if ((entry[0] == val1) && (entry[1] == val2))
		return ((char *)entry + 2);
	    if (!--n)
		break;
	    i += h;
	    if (i >= VTABLESIZE)
		i -= VTABLESIZE;
	}
    }

    for (i = 0; i < keysymdb_entries; i++) {
	if (keysymdb_table[i].keysym == ks)
	    return((char *)keysymdb_table[i].name);
    }

    return ((char *) NULL);
}


print_keysymdb()
{
    int i;

    for (i=0; i < keysymdb_entries; i++) {
        Printf("%-25s: 0x%04x\n",
	       keysymdb_table[i].name,
	       keysymdb_table[i].keysym);
    }
}

print_pseudolock_keysyms()
{
    int i;
    char *s;

    Printf("\nPSEUDOLOCK KEYSYMS (n_pseudolock_keysyms=%d)\n", n_pseudolock_keysyms);
    for (i=0; i < n_pseudolock_keysyms; i++) {
	 s = (char *)XKeysymToString(pseudolock_keysyms[i]);
	if (s)
	    Printf("%s\n", s);
	else
	    Printf("%s\n", "NoSymbol");
    }
}

print_modmap()
{
    int row, col, offset;

    Printf("\nMODMAP (maxKeysPerModifier=%d)\n", maxKeysPerModifier);
    for (row=0; row < MAXMODIFIERS; row++) {
        offset = row * maxKeysPerModifier;
        Printf("%d: ", row);
        for (col=0; col < (int)maxKeysPerModifier; col++)
	    Printf("%4d", modifierKeyMap[offset+col]);
        Printf("\n");
    }
}


print_keysymmap()
{
    int i, j, offset, maxrow;
    char *s;

    Printf("\nKEYSYMMAP (MINSCANCODE=%d, MAXSCANCODE=%d, MAPWIDTH=%d)\n",
        curKeySyms.minKeyCode - KEYCODE_ADJUST,
	curKeySyms.maxKeyCode - KEYCODE_ADJUST,
	curKeySyms.mapWidth);

    maxrow = curKeySyms.maxKeyCode - curKeySyms.minKeyCode;
    for (i=0; i <= maxrow; i++) {
        offset = i * curKeySyms.mapWidth;
	if (curKeySyms.map[offset] == 0)	/* NULL entry */
	    continue;

        Printf("%3d:", i + MINKEYCODE - KEYCODE_ADJUST);
        for (j=0; j < curKeySyms.mapWidth; j++) {
	    s = (char *)XKeysymToString(curKeySyms.map[offset+j]);
	    if (s)
	        Printf(" %15s", s);
	    else
	        Printf(" %15s", "NoSymbol");
	}
        Printf("\n");
    }
}

print_ledmap()
{
    int led;
    char *s;

    Printf("\nLEDMAP (maxled=%d)\n", LEDmap[0]);
    for (led=1; led <= LEDmap[0]; led++) {
        s = XKeysymToString(LEDmap[led]);
        if (s == (char *)NULL)
            Printf("%2d: %s\n", led, "NoSymbol");
        else
            Printf("%2d: %s\n", led, s);
    }
}


print_escsequence()
{
    int code, len;
    char *s;

    Printf("ESCSEQUENCE (length=%d)\n", escape_sequence_length);
    for (code=0; code < escape_sequence_length; code++) {
        Printf("%2d: %d\n", code, escape_sequence[code]);
    }
    Printf("\n");
}
#endif KB_DEBUG


/*
 * PROVIDE A LOCK_KEYS INTERFACE HERE SO IT CAN BE CHANGED/REMOVED EASILY
 */

init_lock_keys()
{
    int	     i;

    for (i = 0; i < MAX_LOCK_KEYS; i++) {
	lock_keys[i].keycode = 0;
	lock_keys[i].led_mask = 0;
	lock_keys[i].state = LOCK_KEY_UP;
    }
    num_lock_keys = 0;
}


int
add_lock_key(keycode, keysym)
    KeyCode keycode;
    KeySym  keysym;
{

    if (num_lock_keys >= MAX_LOCK_KEYS)
	return(-1);

    lock_keys[num_lock_keys].keycode = keycode + DEVIDKBD - KEYCODE_ADJUST;
    lock_keys[num_lock_keys].state = LOCK_KEY_UP;

    switch (keysym) {
	case XK_Shift_Lock:
	case XK_Caps_Lock:
#ifdef KB_STANDALONE_DEBUG
            lock_keys[num_lock_keys].led_mask = 8;
#else
            lock_keys[num_lock_keys].led_mask = osi_getledmask("Caps_Lock");
#endif /*  KB_STANDALONE_DEBUG */
	    break;

	case XK_Scroll_Lock:
#ifdef KB_STANDALONE_DEBUG
            lock_keys[num_lock_keys].led_mask = 4;
#else
            lock_keys[num_lock_keys].led_mask = osi_getledmask("Scroll_Lock");
#endif /*  KB_STANDALONE_DEBUG */
	    break;

	case XK_Multi_key:
#ifdef KB_STANDALONE_DEBUG
            lock_keys[num_lock_keys].led_mask = 2;
#else
            lock_keys[num_lock_keys].led_mask = osi_getledmask("Multi_key");
#endif /*  KB_STANDALONE_DEBUG */
	    break;

	case XK_Num_Lock:
#ifdef KB_STANDALONE_DEBUG
            lock_keys[num_lock_keys].led_mask = 1;
#else
            lock_keys[num_lock_keys].led_mask = osi_getledmask("Num_Lock");
#endif /*  KB_STANDALONE_DEBUG */
	    break;

	default:
            lock_keys[num_lock_keys].led_mask = 0;
	    break;
    }

    num_lock_keys++;
    return(0);
}

#ifndef KB_STANDALONE_DEBUG

int
check_if_lock_key(NeWSkeycode)
    int NeWSkeycode;
{
    int i;

    for (i = 0; i < num_lock_keys; i++) {
	if (NeWSkeycode == lock_keys[i].keycode)
	    return(i);
    }
    return(-1);
}


is_lock_key_up(lock_key)
    int lock_key;
{
    assert(lock_key >= 0 && lock_key < num_lock_keys);

    if (lock_key >= 0 && lock_key < num_lock_keys)
        return(lock_keys[lock_key].state == LOCK_KEY_UP);
    return(-1);
}

is_lock_key_down(lock_key)
    int lock_key;
{
    assert(lock_key >= 0 && lock_key < num_lock_keys);

    if (lock_key >= 0 && lock_key < num_lock_keys)
        return(lock_keys[lock_key].state == LOCK_KEY_DOWN);
    return(-1);
}

is_lock_key_locked_down(lock_key)
    int lock_key;
{
    assert(lock_key >= 0 && lock_key < num_lock_keys);

    if (lock_key >= 0 && lock_key < num_lock_keys)
        return(lock_keys[lock_key].state == LOCK_KEY_LOCKED_DOWN);
    return(-1);
}

set_lock_key_up(lock_key)
    int lock_key;
{
    assert(lock_key >= 0 && lock_key < num_lock_keys);

    if (lock_key >= 0 && lock_key < num_lock_keys)
        lock_keys[lock_key].state = LOCK_KEY_UP;
}

set_lock_key_down(lock_key)
    int lock_key;
{
    assert(lock_key >= 0 && lock_key < num_lock_keys);

    if (lock_key >= 0 && lock_key < num_lock_keys)
        lock_keys[lock_key].state = LOCK_KEY_DOWN;
}


set_lock_key_locked_down(lock_key)
    int lock_key;
{
    assert(lock_key >= 0 && lock_key < num_lock_keys);

    if (lock_key >= 0 && lock_key < num_lock_keys)
        lock_keys[lock_key].state = LOCK_KEY_LOCKED_DOWN;
}

set_led_on(lock_key)
    int lock_key;
{
    int led_mask;
    int keybd;
    int	leds;

    assert(lock_key >= 0 && lock_key < num_lock_keys);

    if (lock_key >= 0 && lock_key < num_lock_keys) {
	led_mask = lock_keys[lock_key].led_mask;
	if (led_mask == LED_CAPS_LOCK || led_mask == LED_NUM_LOCK) {
	    if ((keybd = findfirstenvironment(keyboard_type)) >= 0) {
		leds = currentenvironment[keybd].env.keybd.leds;
		leds |= led_mask;
		currentenvironment[keybd].env.keybd.leds = leds;
		osi_devicecontrol(keybd, KEYBOARD_LEDSFLAG);
	    }
	}
    }
}


set_led_off(lock_key)
    int lock_key;
{
    int led_mask;
    int	leds;
    int keybd;

    assert(lock_key >= 0 && lock_key < num_lock_keys);

    if (lock_key >= 0 && lock_key < num_lock_keys) {
	led_mask = lock_keys[lock_key].led_mask;
	if (led_mask == LED_CAPS_LOCK || led_mask == LED_NUM_LOCK) {
	    if ((keybd = findfirstenvironment(keyboard_type)) >= 0) {
		leds = currentenvironment[keybd].env.keybd.leds;
	        leds &= ~led_mask;
		currentenvironment[keybd].env.keybd.leds = leds;
		osi_devicecontrol(keybd, KEYBOARD_LEDSFLAG);
	    }
	}
    }
}


/* called from X11.c */
InitKeyboardProperties()
{
    set_ledmap_prop();
}


/* called from ps_env.c */
int
set_ledmap_prop()
{
    int  error, i;
    REF  rootcv;
    DISPLAYINFO	display;

    if (! ValidAtom(SUN_XA_LEDMAP))
	SUN_XA_LEDMAP = MakeAtom(LED_PROP_NAME, strlen(LED_PROP_NAME), 1);

    display = cs_displayinfo();
    for (i=0; i < display->numScreens; i++) {
        rootcv = display->screens[i]->canvases;
        if (! change_property(rootcv, SUN_XA_LEDMAP,
		XA_INTEGER, 8*sizeof(KeySym), PropModeReplace, MAXLEDS+1,
		(void *)LEDmap, &error)) {
	    osi_server_message(MESSAGE_ERROR, "set_ledmap_prop: failed, error code = %d", error);
	}
   }
}

#endif /* NOT KB_STANDALONE_DEBUG */



#ifdef KB_STANDALONE_DEBUG

/*
** Scaled down versions for stand alone debugging
*/

void
sa_osi_server_message(unsigned int priority, char *fmt, DOTDOTDOT)
{
        va_list args;
        char   bp[BUFSIZ];

        va_start(args, fmt);
        vsprintf(bp, fmt, args);
        Printf("%s", bp);
        if (fmt[ strlen(fmt) - 1 ] != '\n') {
                Printf("\n");
        }
        va_end(args);
}

void
sa_osi_server_shutdown(unsigned int flags, 
                       const char *reason, const char *fromwhere)
{
        const char *reason_message    = "exiting because: %s\n";
        const char *fromwhere_message = "Shutdown from: %s\n";
	extern void		exit();

        if (reason && *reason) {
                Printf(reason_message, reason);
        }
        if (fromwhere && *fromwhere) {
                Printf(fromwhere_message, fromwhere);
        }
	exit(-1);
}


main(argc, argv)
    int argc;
    char **argv;
{
    KeySym ks;
    int i;
    KeyCode kc;

    openwinhome = getenv("OPENWINHOME");
    keybd_type = 4;
    keybd_layout = 0;
    nodev = 0;
    
    if (argc > 1) {
	keybd_type = atoi(argv[1]);
	Printf("keyboard type = %d\n", keybd_type);
        if (argc > 2) {
	    keybd_layout = atoi(argv[2]);
	    Printf("keyboard layout = %d\n", keybd_layout);
	}
    }
    if (initialize_keyboard()) {
	Printf("keyboard initialization failed\n");
    }

    init_lock_keys(); 

    ks =  (KeySym) getkeysym("XK_Caps_Lock");
    kc =  126;

    if (is_pseudolockkey(kc))
	add_lock_key(kc, ks);

    Printf("\nLock keys map :\n");
    for (i = 0; i < num_lock_keys; i++) {
        Printf("keycode = %d, led_mask = %d, state = %d\n",
	                     	lock_keys[i].keycode,
				lock_keys[i].led_mask,
				lock_keys[i].state);
    }
}

#endif /*  KB_STANDALONE_DEBUG */
