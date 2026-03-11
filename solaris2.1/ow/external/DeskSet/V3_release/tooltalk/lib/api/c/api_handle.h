/*
 * api_handle.h
 *
 * Classes for managing mapping from API handles to internal structures,
 * and maintaining user data.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#ifndef _API_HANDLE_H
#define _API_HANDLE_H

#include "util/tt_list.h"
#include "mp/mp_pattern_utils.h"
#include "mp/mp_message_utils.h"
#ifdef LINK_MANAGER
#include "api/c/ls_c.h"
#include "lm/lm_link_filter.h"
#endif /* LINK_MANAGER */
#include "mp/mp_message.h"
#include "mp/mp_pattern.h"
#ifndef FILE
#include <stdio.h>
#endif

declare_list_of(_Tt_api_handle)
declare_list_of(_Tt_api_userdata)
declare_list_of(_Tt_api_callback)

class _Tt_api_handle : public _Tt_object {
      public:
	_Tt_api_handle();
	virtual ~_Tt_api_handle();
	void		ptr_set(_Tt_message_ptr p);
	void		ptr_set(_Tt_pattern_ptr p);
#ifdef LINK_MANAGER
	void		ptr_set(_Ls_link_filter_ptr p);
#endif /* LINK_MANAGER */
	_Tt_message_ptr mptr();
	_Tt_pattern_ptr pptr();
#ifdef LINK_MANAGER
	_Ls_link_filter_ptr fptr();
#endif /* LINK_MANAGER */
	void		store(int key, void *userdata);
	void *		fetch(int key);
	void		add_callback(Tt_message_callback f);
	Tt_callback_action run_callbacks(Tt_message mh, Tt_pattern ph);
	void		print(FILE *fs = stdout) const;
      private:
	// only one of the following 3 pointers will be non-null.
	_Tt_message_ptr _mptr;
	_Tt_pattern_ptr _pptr;
#ifdef LINK_MANAGER
	_Ls_link_filter_ptr _fptr;
#endif /* LINK_MANAGER */
	_Tt_api_userdata_list_ptr udlp;
	_Tt_api_callback_list_ptr cblp;
};

class _Tt_api_userdata : public _Tt_object {
    friend class _Tt_api_handle;
      public:
        _Tt_api_userdata();
        virtual ~_Tt_api_userdata();
	void		print(FILE *fs = stdout) const;
      private:
	int		key;
	void *		userdata;
};

class _Tt_api_callback : public _Tt_object {
    friend class _Tt_api_handle;
      public:
        _Tt_api_callback();
        virtual	~_Tt_api_callback();
	void		print(FILE *fs = stdout) const;
      private:
	Tt_message_callback	callback;
};

class _Tt_api_handle_table : public _Tt_object {
      public:
	_Tt_api_handle_table();
	virtual	~_Tt_api_handle_table();
	_Tt_message_ptr 	lookup_msg(Tt_message h);
	_Tt_pattern_ptr 	lookup_pat(Tt_pattern h);
	_Tt_pattern_ptr 	lookup_pat_by_id(_Tt_string pattern_id);
#ifdef LINK_MANAGER
	_Ls_link_filter_ptr	lookup_filter(Ls_filter f);
#endif /* LINK_MANAGER */
	Tt_message		lookup_mhandle(_Tt_message_ptr m);
	Tt_pattern		lookup_phandle(_Tt_pattern_ptr p);
#ifdef LINK_MANAGER
	Ls_filter		lookup_fhandle(_Ls_link_filter_ptr f);
#endif /* LINK_MANAGER */
	void			clear(_Tt_message_ptr m);
	void			clear(_Tt_pattern_ptr p);
#ifdef LINK_MANAGER
	void			clear(_Ls_link_filter_ptr f);
#endif /* LINK_MANAGER */
	void			clear(Tt_message p);
	void			clear(Tt_pattern p);
#ifdef LINK_MANAGER
	void			clear(Ls_filter f);
#endif /* LINK_MANAGER */

	void			store(Tt_message h, int key,
				      void * userdata);
	void			store(Tt_pattern h, int key,
				      void * userdata);
	void		       *fetch(Tt_message h, int key); 
	void		       *fetch(Tt_pattern h, int key);
	void			add_callback(Tt_message h,
					     Tt_message_callback f);
	void			add_callback(Tt_pattern h,
					     Tt_message_callback f);
	Tt_callback_action	run_message_callbacks(Tt_message h,
						      Tt_pattern ph);
	Tt_callback_action	run_pattern_callbacks(Tt_pattern h,
						      Tt_message mh);
	void			print(FILE *fs = stdout) const;
      private:
	_Tt_api_handle_list_ptr	content;
	_Tt_api_handle_ptr	last_mhandle;
};
extern _Tt_api_handle_table *_tt_htab;
#endif 

