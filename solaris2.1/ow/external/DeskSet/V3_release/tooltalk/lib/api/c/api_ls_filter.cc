/*
 *
 * api_ls_filter.cc
 *
 * Implementation of link filter query function.
 *
 * This is broken out into a file of its own since it has some
 * private type definitions and helper functions, which makes
 * it a little more heavyweight than other things in api_ls.cc.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include "api/c/api_ls.h"

/*
 * This struct is used to pass values down into nodefilter, which is
 * a tt_file_nodes_query callback which invokes the Ls_linkfilter_function
 * callback provided by the user...
 */
typedef struct _ls_filter_context {
	Ls_linkfilter_function ufunc;
	void *ucontext;
	void *uaccumulator;
	Ls_filter sessfilter;
} _Ls_filter_context;

static Tt_filter_action nodefilter(const char *objid, void *context,
				   void *accumulator);

Ls_status
_ls_file_nodes_filter(const char *filepath,
		      Ls_linkfilter_function user_filter,
		      void *user_context, void *user_accumulator)
{
	int stackmark;
	_Ls_filter_context c;

	stackmark = tt_mark();
	c.ufunc = user_filter;
	c.ucontext = user_context;
	c.uaccumulator = user_accumulator;
	c.sessfilter = ls_session_filter(tt_default_session());
	
	tt_file_objects_query(filepath, nodefilter,
			      (void *)&c, (void *)0);
	return (Ls_status)TT_OK;
}
					
static Tt_filter_action
nodefilter(const char *objid, void *vcptr, void * /*accumulator*/)
{
	_Ls_filter_context *cptr;

	int inlinkcount, outlinkcount;
	int visible_inlinkcount, visible_outlinkcount;
	int i;
	char *linkid;
	Tt_filter_action act;

	cptr = (_Ls_filter_context *)vcptr;
	
	inlinkcount = ls_node_links_in_count(objid);
	visible_inlinkcount = 0;
	for (i=0;i<inlinkcount;++i) {
		linkid = ls_node_link_in(objid,i);
		if (ls_filter_shows_link(cptr->sessfilter,linkid)) {
			++visible_inlinkcount;
		}
	}
	outlinkcount = ls_node_links_out_count(objid);
	visible_outlinkcount = 0;
	for (i=0;i<outlinkcount;++i) {
		linkid = ls_node_link_out(objid,i);
		if (ls_filter_shows_link(cptr->sessfilter,linkid)) {
			++visible_outlinkcount;
		}
	}
	act = (Tt_filter_action) (*cptr->ufunc)(objid,
			     ls_filter_shows_node(cptr->sessfilter,objid),
			     inlinkcount+outlinkcount,
			     visible_inlinkcount+visible_outlinkcount,
			     cptr->ucontext,
			     cptr->uaccumulator);
	return (Tt_filter_action)act;
}
	
	

	
					 
