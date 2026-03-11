/* @(#)var.c	2.1 - 90/07/16 */

/* var.c -- do mail variable control */
#include <stdio.h>
#include "ck_strings.h"


void vm_init();
void *vm_get();
void vm_set();
void vm_unset();

struct __var_methods var_methods = {
	vm_init,
	vm_get,
	vm_set,
	vm_unset,
};


struct variable {
	struct variable *v_next;
	char *v_name;
	char *v_value;
};

static struct *var_list;


static void
vm_init()
{
	var_list = NULL;

	/* ZZZ:katin: we should read the initialization file at this point */
}

static struct variable *
find( name )
char *name;
{
	struct variable *v;

	for (v = var_list; v ; v = v->v_next) {
		if( ! strcmp(name, v->v_name) {
			return( v );
		}
	}

	return (NULL);
}


static void *
vm_get( name )
char *name;
{
	struct variable *v;

	v = find(name);

	if (v) {
		return (v->v_value);
	} else {
		return (NULL);
	}
}


static void
vm_set( name, value )
char *name;
char *value;
{
	struct variable *v;

	v = find(name);

	if (v) {
		/* free the old value */
		ck_free(v->v_value);
	} else {
		/* link in a new node */
		v = ck_malloc(sizeof (struct variable));
		v->v_name = ck_strdup(name);
		v->v_next = var_list;
		var_list = v;
	}

	/* allocate and initialize the new value */
	v->v_value = ck_strdup(value);
}


static void
vm_unset( name )
char *name;
{
	struct variable *v;
	struct variable *last_v = NULL;

	for(v = var_list; v ; last_v = v, v = v->v_next) {
		if (! strcmp(v->v_name, name)) {
			/* we have a match */
			if (last_v) {
				/* an interior match */
				last_v->v_next = v->v_next;
			} else {
				/* the match was at the head of the list */
				var_list = v->v_next;
			}

			/* free the variable */
			ck_free(v->v_name);
			ck_free(v->v_value);
			ck_free(v);
			break;
		}
	}
}
