#ident "@(#)hist_stack.h	1.6 91/02/19 Copyright 1990 Sun Microsystems, Inc."

#ifndef	_HIST_STACK_H_
#define	_HIST_STACK_H_

#include "common.h"
#include <doc/list.h>

#define	MAXSTACKSIZE	42

// Forward class declarations
class	VIEWMGR;
class	VIEWER;

class HIST_STACK {
	private:

	class HIST_ITEM : public LIST {
	private:
		STRING	docid;
		STRING	path;
		int	page;

	protected:
		friend	HIST_STACK;

	public:
		// Constructor
		HIST_ITEM(STRING &docidArg, STRING &pathArg, int pageArg)
		{
			docid	= docidArg;
			path	= pathArg;
			page	= (pageArg > 0) ? pageArg : 1;
		}

		// Insert item before this
		void		InsertBefore(HIST_ITEM *item)
		{
			this->LIST::InsertBefore((LIST *) item);
		}

		// Given an item, return the next item on the stack
		HIST_ITEM      *Next()
		{
			return((HIST_ITEM *) this->LIST::Next());
		}

		// Remove this element from the stack
		void		Remove()
		{
			this->LIST::Remove();
		}
	};

	HIST_ITEM      *stack;
	int		stackSize;
	VIEWER	       *viewer;

	// Private functions
	void		Drop();
	public:

	HIST_STACK(VIEWER *viewerArg)
	{
		DbgFunc("HIST_STACK::HIST_STACK: entered" << endl);

		viewer = viewerArg;
		stack = (HIST_ITEM *) 0;
		stackSize = 0;
	}
	~HIST_STACK();

	STATUS		Exec();
	int		GetStackSize()		{ return(stackSize); }
	void		Pop();
	void		Push(STRING &docid, STRING &path, int page);
};

#endif /* _HIST_STACK_H_ */
