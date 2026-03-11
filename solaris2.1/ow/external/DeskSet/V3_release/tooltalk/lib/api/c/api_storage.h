/* -*-C++-*-
 *
 * api_storage.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 * mark/release storage management for storage returned over api
 */
#if !defined(_API_STORAGE_H)
#define _API_STORAGE_H

#include <malloc.h>
#include "util/tt_object.h"
#include "util/tt_list.h"

declare_list_of(_Tt_api_stg_stack_elm)
declare_ptr_to(_Tt_api_stg_stack)

class _Tt_api_stg_stack_elm : public _Tt_object {
      public:
	_Tt_api_stg_stack_elm() {};
	~_Tt_api_stg_stack_elm();
	enum {STACK_MARK, STACK_STORAGE}	entry_type;
	caddr_t					addr;
	void		print(FILE *fs = stdout) const;
};

class _Tt_api_stg_stack : public _Tt_object {
      public:
	_Tt_api_stg_stack();
	virtual ~_Tt_api_stg_stack();
	int			mark();
	void			release(int mark);
	caddr_t		 	malloc(size_t size);
	// take(p,s) is for taking a normally ::malloc'ed chunk of
        // storage and putting it under mark/release control.
	caddr_t			take(caddr_t addr);
	void		        free(caddr_t addr);
	void		print(FILE *fs = stdout) const;
      private:
	_Tt_api_stg_stack_elm_list_ptr stack;
	int			mark_counter;
};

#endif
