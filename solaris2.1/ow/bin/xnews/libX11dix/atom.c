#ident "@(#)atom.c	24.7 91/08/14 LIBX11DIX SMI"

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


/***********************************************************
Copyright 1987 by Digital Equipment Corporation, Maynard, Massachusetts,
and the Massachusetts Institute of Technology, Cambridge, Massachusetts.

                        All Rights Reserved

Permission to use, copy, modify, and distribute this software and its
documentation for any purpose and without fee is hereby granted,
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in
supporting documentation, and that the names of Digital or MIT not be
used in advertising or publicity pertaining to distribution of the
software without specific, written prior permission.

DIGITAL DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING
ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL
DIGITAL BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR
ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS
SOFTWARE.

******************************************************************/

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <X11/X.h>
#include <X11/Xatom.h>
#include <X11server/misc.h>
#include <X11server/resource.h>
#include <palloc/palloc.h>

#include <nucleus/account.h>

/* for NeWS interface routines */
#include <X11server/cache.h>

#define InitialTableSize 150

typedef struct _Node {
    struct _Node *left,
               *right;
    Atom        a;
    unsigned int fingerPrint;
    char       *string;
}           NodeRec, *NodePtr;

static Atom lastAtom = None;
static NodePtr atomRoot = (NodePtr) NULL;
static unsigned long tableLength;
static NodePtr *nodeTable;


Atom
MakeAtom(string, len, makeit)
    char       *string;
    unsigned    len;
    Bool        makeit;
{
    register NodePtr *np;
    unsigned    i;
    int         comp;
    register unsigned int fp = 0;

    np = &atomRoot;
    for (i = 0; i < (len + 1) / 2; i++) {
	fp = fp * 27 + string[i];
	fp = fp * 27 + string[len - 1 - i];
    }
    while (*np != (NodePtr) NULL) {
	if (fp < (*np)->fingerPrint)
	    np = &((*np)->left);
	else if (fp > (*np)->fingerPrint)
	    np = &((*np)->right);
	else {			/* now start testing the strings */
	    comp = strncmp(string, (*np)->string, (int) len);
	    if ((comp < 0) || ((comp == 0) && (len < strlen((*np)->string))))
		np = &((*np)->left);
	    else if (comp > 0)
		np = &((*np)->right);
	    else
		return (*np)->a;
	}
    }
    if (makeit) {
	register NodePtr nd;

	nd = (NodePtr) palloc(NO_POOL, sizeof(NodeRec));
	if (!nd)
	    return BAD_RESOURCE;
	nd->string = (char *) palloc(NO_POOL, len + 1);
	if (!nd->string) {
	    pfree(nd);
	    return BAD_RESOURCE;
	}
	if ((lastAtom + 1) >= tableLength) {
	    NodePtr    *table;

	    table = (NodePtr *) prealloc(nodeTable,
					 tableLength * (2 * sizeof(NodePtr)));
	    if (!table) {
		pfree(nd->string);
		pfree(nd);
		return BAD_RESOURCE;
	    }
	    MA_adjust(interpreter_family, x_atom, tableLength*sizeof(NodePtr));
	    tableLength <<= 1;
	    nodeTable = table;
	}
	MA_create(interpreter_family, x_atom, sizeof(NodeRec) + len + 1);
	*np = nd;
	nd->left = nd->right = (NodePtr) NULL;
	nd->fingerPrint = fp;
	nd->a = (++lastAtom);
	strncpy(nd->string, string, (int) len);
	nd->string[len] = 0;
	*(nodeTable + lastAtom) = nd;
	return nd->a;
    } else
	return None;
}

ValidAtom(atom)
    Atom        atom;
{
    return (atom != None) && (atom <= lastAtom);
}

char       *
NameForAtom(atom)
    Atom        atom;
{
    NodePtr     node;

    if (atom > lastAtom)
	return 0;
    if ((node = nodeTable[atom]) == (NodePtr) NULL)
	return 0;
    return node->string;
}

AtomError()
{
    osi_server_shutdown(SHUTDOWN_FATAL, "Failure while creating atoms",
					"atom.c:AtomError()");
}

static int
XInternAtom_prim(ee)
    register struct execution_environment *ee;
{
    struct object *name;
    struct object *bool;
    Atom ret;

    /* name bool => atom */
    /* string bool => atom */

    check_ostackunderflow(2);

    name = &ee->ostack_ptr[-2];
    bool = &ee->ostack_ptr[-1];

    if (bool->type != boolean_type) {
	declare_error(typecheck);
    } else if (is_string_type(name->type) && is_readable(name)) {
	ret = MakeAtom(
		(char *) (corpus_of(*name)->corpus.string.chars +
			   name->value.substring.start),
		(int) name->value.substring.length,
		!bool->value.boolean);
    } else if (name->type == name_type) {
	struct name_data *kwd;
	kwd = (struct name_data *) entity_addr(*name);
	ret = MakeAtom(kwd->name, kwd->namelen, !bool->value.boolean);
    } else {
	declare_error(typecheck);
    }

    object_decref(ee->ostack_ptr - 2);
    set_integer_object(ee->ostack_ptr - 2, ret);
    adj_ostack(-1);
    JUMP_OLD;
}

static int
XGetAtomName_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *atom;
    register char *name;

    /* atom => kwd */

    check_ostackunderflow(1);

    atom = &ee->ostack_ptr[-1];

    if (atom->type != integer_type) {
	declare_error(typecheck);
    }

    name = NameForAtom(atom->value.integer);

    if (name != NULL) {
	*atom = new_name_from_buf(name, strlen(name));
    } else {
	clear_object(atom);
    }

    JUMP_OLD;
}

InitAtoms()
{
    FreeAllAtoms();
    tableLength = InitialTableSize;
    nodeTable = (NodePtr *) palloc(NO_POOL, InitialTableSize * sizeof(NodePtr));
    if (!nodeTable) {
	    osi_server_shutdown(SHUTDOWN_FATAL, "Out of memory for atom nodes",
					"atom.c:InitAtoms()");
    }
    MA_adjust(interpreter_family, x_atom, InitialTableSize * sizeof(NodePtr));
    nodeTable[None] = (NodePtr) NULL;
    MakePredeclaredAtoms();
    if (lastAtom != XA_LAST_PREDEFINED) {
	osi_server_shutdown(SHUTDOWN_FATAL,"Couldn't make predeclared atoms",
					"atom.c:InitAtoms()");
    }
}

FreeAllAtoms()
{
    if (atomRoot == (NodePtr) NULL)
	return;
    FreeAtom(atomRoot);
    atomRoot = (NodePtr) NULL;
    pfree(nodeTable);
    MA_adjust(interpreter_family, x_atom, -(tableLength * sizeof(NodePtr)));
    nodeTable = (NodePtr *) NULL;
    lastAtom = None;
}

FreeAtom(patom)
    NodePtr     patom;
{
    if (patom->left)
	FreeAtom(patom->left);
    if (patom->right)
	FreeAtom(patom->right);
    MA_destroy(interpreter_family, x_atom,
	strlen(patom->string) + 1 + sizeof(NodeRec));
    pfree(patom->string);
    pfree(patom);
}

init_NeWSAtoms()
{
    /* init NeWS interface */

    define_X_operator("XInternAtom",  XInternAtom_prim);  /* done */
    define_X_operator("XGetAtomName", XGetAtomName_prim); /* done */
}
