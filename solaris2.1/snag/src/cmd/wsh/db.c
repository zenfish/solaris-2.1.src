/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)db.c	1.4	91/09/17 SMI"


/*
 *	File:		db.c
 *
 *	Description:	Utilities for managing the program database.
 *			The database is simply an "ASCII-name" to
 *			"internal address" mapping.
 *
 *			The database is a multi-way linked list.
 *			There are currently two ways to traverse
 *			the database: (1) linearly, in the order
 *			of creation, or (2) via parent-child
 *			relationship.  This should be sufficient,
 *			as there typically isn't a huge database
 *			of GUI gadgets.  Otherwise, some sort of
 *			hashing function could be added in the
 *			future if performance becomes an issue.
 */


#include "parser.h"

Tool_object	*tool_head = NULL;
Tool_object	*tool_tail = NULL;


/*
 *	adopt_child:
 *
 *	Given pointers to 2 widgets, make one the parent of
 *	the other.
 */

int
adopt_child(parent, child)
	Tool_object	*parent;
	Tool_object	*child;
{
	child->next_sibling = NULL;
	child->prev_sibling = parent->last_child;
	if (parent->first_child == NULL)
		parent->first_child = child;
	else
		parent->last_child->next_sibling = child;
	parent->last_child = child;
}



/*
 *	orphan_child:
 *
 *	Given a pointer to a widget, sever the connection to
 *	its parent widget.
 */

int
orphan_child(child)
	Tool_object	*child;
{
	if (child->prev_sibling)
		child->prev_sibling->next_sibling = child->next_sibling;
	if (child->next_sibling)
		child->next_sibling->prev_sibling = child->prev_sibling;

	if (child->owner) {
		if (child == child->owner->first_child)
			child->owner->first_child = child->next_sibling;
		if (child == child->owner->last_child)
			child->owner->last_child = child->prev_sibling;
	}
	child->next_sibling = NULL;
	child->prev_sibling = NULL;
}



/*
 *	new_tool_object:
 *
 *	Allocate a new widget structure, and append it the
 *	list of created widgets.
 */

Tool_object *
new_tool_object()
{
	Tool_object	*t;

	t = (Tool_object *)malloc(sizeof (Tool_object));
	t->id = NULL;
	t->handle = NULL;
	t->notify = NULL;
	t->widget = NULL;
	t->next_obj = NULL;
	t->prev_obj = NULL;
	t->next_sibling = NULL;
	t->prev_sibling = NULL;
	t->first_child = NULL;
	t->last_child = NULL;
	t->owner = NULL;

	if (tool_head == NULL)
		tool_head = t;
	else {
		tool_tail->next_obj = t;
		t->prev_obj = tool_tail;
	}
	tool_tail = t;


	return (t);
}



/*
 *	delete_tool_object:
 *
 *	Given a pointer to a widget, delete it from the
 *	database and from XView, and likewise for any
 *	of its children.
 *
 *	Needs to handle any associated malloc'd memory that
 *	isn't automatically freed by XView.  (TBD)
 */

int
delete_tool_object(t)
	Tool_object	*t;
{
	while (t->first_child)
		delete_tool_object(t->first_child);

	orphan_child(t);
	if (t->prev_obj)
		t->prev_obj->next_obj = t->next_obj;
	if (t->next_obj)
		t->next_obj->prev_obj = t->prev_obj;
	if (t == tool_tail)
		tool_tail = t->prev_obj;
	if (t == tool_head)
		tool_head = t->next_obj;

	t->next_obj = NULL;
	t->prev_obj = NULL;
	if (t->id)
		free(t->id);
	if (t->handle) {
		xv_set(t->handle, XV_SHOW, FALSE, NULL);
		xv_destroy(t->handle);
	}
	free(t);
}



/*
 *	find_obj_byname:
 *
 *	Find the database object referenced by name, starting
 *	from the database widget referenced by handle.
 */

Tool_object *
find_obj_byname(t, name)
	Tool_object	*t;
	char		*name;
{

	for (; t; t=t->next_obj)
		if ((t->id) && !strcmp(name, t->id))
			return (t);

	return (NULL);

}



/*
 *	find_obj_byhandle:
 *
 *	Find the database object referenced by handle, starting
 *	from the database widget referenced by handle.
 */

Tool_object *
find_obj_byhandle(t, handle)
	Tool_object	*t;
	Xv_opaque	handle;
{

	for (; t; t=t->next_obj)
		if (t->handle == handle)
			return (t);

	return (NULL);

}



/*
 *	find_obj_bywindow:
 *
 *	Find the database object referenced by window, starting
 *	from the database widget referenced by handle.
 */

Tool_object *
find_obj_bywindow(t, window)
	Tool_object	*t;
	Xv_Window	window;
{

	for (; t; t=t->next_obj)
		if (t->xv_window == window)
			return (t);

	return (NULL);

}
