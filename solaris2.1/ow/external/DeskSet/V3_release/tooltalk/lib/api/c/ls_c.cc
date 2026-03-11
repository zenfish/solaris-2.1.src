/*
 * ls_c.cc
 * 
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 * Implementation of Link Service C API routines called directly from
 * integrated applications.
 * 
 * Currently (April 4, 1990) these routines just turn around and call
 * the corresponding _ls_<name> routines defined in api_ls.h.  Before
 * shipping, these routines need to get changed to use dlopen() and
 * friends to conditionally dynamically load the real tt library.
 */

#include <api/c/ls_c.h>
#include <api/c/api_ls.h>

Ls_status
ls_open()
{
	return _ls_open();
}

Ls_status
ls_close()
{
	return _ls_close();
}

Ls_status
ls_file_links_query(const char *filepath, Ls_filter_function filter,
		    void *context, void *accumulator)
{
	return _ls_file_links_query(filepath, filter, context, accumulator);
}

Ls_status
ls_filelist_links_query(const char **filepathlist, Ls_filter_function filter,
			void *context, void *accumulator)
{
	return _ls_filelist_links_query(filepathlist,filter,
					context,accumulator);
}

Ls_status
ls_link_bprop(Ls_link lhandle, const char *propname, int i,
	      unsigned char **value, int *length)
{
	return _ls_link_bprop(lhandle, propname, i, value, length);
}

Ls_status
ls_link_bprop_add(Ls_link lhandle, const char *propname,
		  const unsigned char *value, int length)
{
	return _ls_link_bprop_add(lhandle, propname, value, length);
}

Ls_status
ls_link_bprop_set(Ls_link lhandle, const char *propname,
		  const unsigned char *value, int length)
{
	return _ls_link_bprop_set(lhandle, propname, value, length);
}

Tt_message
ls_link_check(const char *linkid)
{
	return _ls_link_check(linkid);
}

Ls_status
ls_link_close(Ls_link lhandle)
{
	return _ls_link_close(lhandle);
}

Ls_link
ls_link_create()
{
	return _ls_link_create();
}

char *
ls_link_dest(Ls_link lhandle, int n)
{
	return _ls_link_dest(lhandle,n);
}

Ls_status
ls_link_dest_add(Ls_link lhandle, const char *nodeid)
{
	return _ls_link_dest_add(lhandle,nodeid);
}

Ls_status
ls_link_dest_remove(Ls_link lhandle, const char *nodeid)
{
	return _ls_link_dest_remove(lhandle,nodeid);
}

Tt_message
ls_link_destroy(const char *linkid)
{
	return _ls_link_destroy(linkid);
}

int
ls_link_dests_count(Ls_link lhandle)
{
	return _ls_link_dests_count(lhandle);
}

Tt_message
ls_link_follow(const char *linkid, const char *from_nodeid)
{
	return _ls_link_follow(linkid, from_nodeid);
}

Ls_link
ls_link_open(const char *linkid)
{
	return _ls_link_open(linkid);
}

char *
ls_link_origin(Ls_link lhandle, int n)
{
	return _ls_link_origin(lhandle,n);
}

Ls_status
ls_link_origin_add(Ls_link lhandle, const char *nodeid)
{
	return _ls_link_origin_add(lhandle,nodeid);
}

Ls_status
ls_link_origin_remove(Ls_link lhandle, const char *nodeid)
{
	return _ls_link_origin_remove(lhandle, nodeid);
}

int
ls_link_origins_count(Ls_link lhandle)
{
	return _ls_link_origins_count(lhandle);
}

char *
ls_link_prop(Ls_link lhandle, const char *propname, int i)
{
	return _ls_link_prop(lhandle,propname,i);
}

Ls_status
ls_link_prop_add(Ls_link lhandle, const char *propname, const char *value)
{
	return _ls_link_prop_add(lhandle,propname,value);
}

int
ls_link_prop_count(Ls_link lhandle, const char *propname)
{
	return _ls_link_prop_count(lhandle,propname);
}

Ls_status
ls_link_prop_set(Ls_link lhandle, const char *propname, const char *value)
{
	return _ls_link_prop_set(lhandle,propname,value);
}

char *
ls_link_propname(Ls_link lhandle, int n)
{
	return _ls_link_propname(lhandle,n);
}

int
ls_link_propnames_count(Ls_link lhandle)
{
	return _ls_link_propnames_count(lhandle);
}

char *
ls_link_type(Ls_link lhandle)
{
	return _ls_link_type(lhandle);
}

Ls_status
ls_link_type_set(Ls_link lhandle, const char *ltype)
{
	return _ls_link_type_set(lhandle, ltype);
}

Tt_message
ls_link_write(Ls_link lhandle)
{
	return _ls_link_write(lhandle);
}

char *
ls_node_link(const char *nodeid, int n)
{
	return _ls_node_link(nodeid,n);
}

char *
ls_node_link_in(const char *nodeid, int n)
{
	return _ls_node_link_in(nodeid,n);
}

char *
ls_node_link_out(const char *nodeid, int n)
{
	return _ls_node_link_out(nodeid,n);
}

int
ls_node_links_count(const char *nodeid)
{
	return _ls_node_links_count(nodeid);
}

int
ls_node_links_in_count(const char *nodeid)
{
	return _ls_node_links_in_count(nodeid);
}

int
ls_node_links_out_count(const char *nodeid)
{
	return _ls_node_links_out_count(nodeid);
}

int
ls_filter_shows_node(Ls_filter f, const char *objid)
{
	return _ls_filter_shows_node(f,objid);
}

int
ls_filter_shows_link(Ls_filter f, const char *linkid)
{
	return _ls_filter_shows_node(f,linkid);
}

Ls_filter
ls_session_filter(const char *sessid)
{
	return _ls_session_filter(sessid);
}

Ls_status
ls_filter_destroy(Ls_filter f)
{
	return _ls_filter_destroy(f);
}

Ls_status
ls_file_nodes_filter(const char *filepath,
		     Ls_linkfilter_function filter,
		     void *context, void *accumulator)
{
	return _ls_file_nodes_filter(filepath,filter,context,accumulator);
}

int
ls_string_list_encode(const char **list, unsigned char **opaque_data_ptr)
{
	return _ls_string_list_encode(list, opaque_data_ptr);
}

int
ls_string_list_decode(const unsigned char *opaque_data,
		      int opaque_data_len, char ***list_ptr)
{
	return _ls_string_list_decode(opaque_data, opaque_data_len, list_ptr);
}

Ls_status
ls_node_glyph(const char *nodeid, Ls_filter filter,
	      int maxpixelsize,
	      unsigned int *width, unsigned int *height,
	      char **data)
{
	return _ls_node_glyph(nodeid, filter, maxpixelsize,
			      height, width, data);
}

Ls_status
ls_nodes_glyph(int maxpixelsize,
	       unsigned int *width, unsigned int *height,
	       char **data)
{
	return _ls_nodes_glyph(maxpixelsize, width, height, data);
}

