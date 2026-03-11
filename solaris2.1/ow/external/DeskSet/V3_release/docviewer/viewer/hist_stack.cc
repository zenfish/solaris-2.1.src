#ident "@(#)hist_stack.cc	1.9 10 May 1991 Copyright 1990 Sun Microsystems, Inc."

#include "viewmgr.h"
#include "gen_link.h"
#include "hist_stack.h"

void
HIST_STACK::Drop()
{
	register HIST_ITEM     *bot = stack;

	assert(stackSize > 0);

	if (!bot)
		return;

	// Find the bottom of the stack ...
	while (bot->Next())
		bot = bot->Next();

	// ... and delete it
	delete(bot);

	return;
}

STATUS
HIST_STACK::Exec()
{
	int		page;
	STATUS		status = STATUS_OK;

	DbgFunc("HIST_STACK::Exec: entered" << endl);

	if (!stack) {
		return (status);
	}

	DbgLow("HIST_STACK::Exec:"
	       << "\n\tstack->docid\t= " << (char *) stack->docid
	       << "\n\tstack->path\t= " << (char *) stack->path
	       << "\n\tstack->page\t= " << stack->page
	       << endl);
	/*
	 * XXX - Remember that LoadDocument will push the current viewer
	 * state on the stack, so save the correct page
	 * stack->Next()->page
	 */
	page = stack->page;
	if (viewer->LoadDocument(stack->docid, stack->path, NULL_STRING) == STATUS_OK &&
	    viewer->GotoPage(page) == STATUS_OK) {

		/*
		 * XXX - Pop off the stuff that was pushed on by
		 * LoadDocument() or GotoPage()
		 */
		Pop();
	}
	else
		status = STATUS_FAILED;

	// Pop off the cookie that we just executed
	Pop();

	return (status);
}

void
HIST_STACK::Pop()
{
	HIST_ITEM      *nextItem;

	if (stackSize <= 0) {
		return;
	}

	// If this is the last element, delete it and return ...
	if (!(nextItem = stack->Next())) {
		delete(stack);
		stack = (HIST_ITEM *) 0;
		stackSize = 0;
		return;
	}

	// ... else delete the top, and make stack point to the next item
	delete(stack);
	stack = nextItem;
	--stackSize;

	return;
}

void
HIST_STACK::Push(STRING	&docid, STRING &path, int page)
{
	HIST_ITEM      *item;

	if (docid == NULL_STRING && path == NULL_STRING && stack) {
		path = stack->path;
	}

	assert(docid != NULL_STRING || path != NULL_STRING);

	item = new HIST_ITEM(docid, path, page);

	if (stack)
		stack->InsertBefore(item);

	stack = item;

	if (++stackSize > MAXSTACKSIZE) {
		Drop();
		--stackSize;
	}

	return;
}

HIST_STACK::~HIST_STACK()	
{
	register HIST_ITEM     *nextItem;
	register HIST_ITEM     *sptr;

	for (sptr = stack; sptr; sptr = nextItem) {
		nextItem = sptr->Next();
		delete(sptr);
	}
}
