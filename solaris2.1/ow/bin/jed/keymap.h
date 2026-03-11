/*
 *	@(#)keymap.h 1.9 92/05/06 Copyright 1990-91 Sun Microsystems
 *
 * This file is a product of Sun Microsystems, Inc. and is provided for
 * unrestricted use provided that this legend is included on all tape
 * media and as a part of the software program in whole or part.  Users
 * may copy or modify this file without charge, but are not authorized to
 * license or distribute it to anyone else except as part of a product
 * or program developed by the user.
 * 
 * THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
 * WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
 * 
 * This file is provided with no support and without any obligation on the
 * part of Sun Microsystems, Inc. to assist in its use, correction,
 * modification or enhancement.
 * 
 * SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
 * INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
 * OR ANY PART THEREOF.
 * 
 * In no event will Sun Microsystems, Inc. be liable for any lost revenue
 * or profits or other special, indirect and consequential damages, even
 * if Sun has been advised of the possibility of such damages.
 * 
 * Sun Microsystems, Inc.
 * 2550 Garcia Avenue
 * Mountain View, California  94043
 */

/*
 *	Keyboard mapping tables
 */

#ifndef _KEYMAP_INCLUDED_
#define _KEYMAP_INCLUDED_

#include <jot/bytestring.h>

/* There are two kinds of keymaps.  Full keymaps and sparse keymaps.
   A full keymap just has an array of NKEY entries, whereas a sparse
   keymap has an array of key/entry pairs.  In either case, an entry
   in a keymap is either another keymap or a built-in procedure or a
   keyboard macro. */

typedef enum {
    sparse_map,
    full_map,
    builtin_proc,
    keyboard_macro,
    filter,
    string,
    number,
    truefalse
} object_type;

typedef struct {
    int	type;
} keymap_object;

/* Object has a type and a name, and a pointer to the next object.
   For each object type, there is a data field relavent for that
   object.  E.g., for built-in procedures that piece of data is a
   pointer to that procedure.  When the object is a filter type,
   the object NAME doubles as the UNIX command through which the
   selection is filtered. */

typedef struct object {
    int		    type;
    char	    *name;
    struct object   *next;
    union {
	caddr_t	    dummy;	    /* dummy slot */
	void	    (*proc)();	    /* builtin procedure */
	Bytestring  *macro_body;    /* keyboard macro body */
	char	    *string;	    /* string variable */
	int	    number;	    /* number variable */
	boolean	    bool;	    /* boolean variable */
    } datum;
} object;

typedef struct {
    char	    key;
    keymap_object   *obj;
} sparse_entry;

typedef struct {
    int	type;
    union {
	keymap_object	**full_map;	/* simple array indexed by key */
	struct {
	    Bytestring  procs;		/* array of sparse_entry's */
	    int		nkeys;		/* number of keys in this map */
	} sparse_map;
    } keys;
} Keymap;

typedef struct {
    short   offset;	    /* index into the macro we're executing */
    object  *macro;	    /* the macro we're executing */
} macro_exec;

#define NKEYS	    256

extern Keymap	    *global_map;
extern int	    last_key_typed;
extern object	    *current_cmd;
extern boolean	    kbd_macro_define;

extern object 	    *object_define(char *name, object_type type, caddr_t datum);
extern Keymap	    *keymap_New(object_type type);
extern void	    keymap_Bind(Keymap *map, object *proc, char *keys);
extern void	    keymap_Dispatch(int key, int shift_state);
extern void	    define_cmd(char *name, void (*proc)(), ...);
extern void	    define_variable(char *name, object_type type, ...);
extern void	    set_variable(object *var, char *value);
extern object	    *object_find(char *name);
extern void	    parse_rc_file(char *filename);
extern char	    *get_string_var(char *name);
extern int	    get_number_var(char *name);
extern boolean	    get_boolean_var(char *name);
extern void	    exec_object(object *obj);

#endif
