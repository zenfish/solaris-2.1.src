/*
 *
 * api_ls.h - the API interface functions for link operations
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 */

#ifndef _LS_API_H
#define _LS_API_H

#include <api/c/ls_c.h>
#include <api/c/ls_X_c.h>

#define _LS_INITCHK \
if (! _lm_inited) return LS_ERR_INIT;

#define _LS_MSG_INITCHK \
if (! _lm_inited) return (Tt_message)error_pointer(LS_ERR_INIT);

#define _LS_CHAR_INITCHK \
if (! _lm_inited) return (char *)error_pointer(LS_ERR_INIT);

#define _LS_LINK_INITCHK \
if (! _lm_inited) return (Ls_link)error_pointer(LS_ERR_INIT);

#define _LS_FILTER_INITCHK \
if (! _lm_inited) return (Ls_filter)error_pointer(LS_ERR_INIT);

#define _LS_INT_INITCHK \
if (! _lm_inited) return error_int(LS_ERR_INIT);

Ls_status _ls_open(void);
Ls_status _ls_close();
Ls_status _ls_link_bprop(Ls_link lhandle, const char *propname,
			 int i, unsigned char **value, int *length);
Ls_status _ls_link_bprop_add(Ls_link lhandle, const char *propname,
			     const unsigned char *value, int length);
Ls_status _ls_link_bprop_set(Ls_link lhandle, const char *propname,
			     const unsigned char *value, int length);
Tt_message _ls_link_check(const char *linkid);
Ls_status _ls_link_close(Ls_link lhandle);
Ls_link   _ls_link_create(void);
char *    _ls_link_dest(Ls_link lhandle, int n);
Ls_status _ls_link_dest_add(Ls_link lhandle, const char *nodeid);
Ls_status _ls_link_dest_remove(Ls_link lhandle, const char *nodeid);
Tt_message _ls_link_destroy(const char *linkid);
int	  _ls_link_dests_count(Ls_link lhandle);
Tt_message _ls_link_follow(const char *linkid, const char *from_nodeid);
Ls_link	  _ls_link_open(const char *linkid);
char *    _ls_link_origin(Ls_link lhandle, int n);
Ls_status _ls_link_origin_add(Ls_link lhandle, const char *nodeid);
Ls_status _ls_link_origin_remove(Ls_link lhandle, const char *nodeid);
int	  _ls_link_origins_count(Ls_link lhandle);
char *    _ls_link_prop(Ls_link lhandle, const char *propname, int i);
Ls_status _ls_link_prop_add(Ls_link lhandle, const char *propname,
			    const char *value);
int	  _ls_link_prop_count(Ls_link lhandle, const char *propname);
Ls_status _ls_link_prop_set(Ls_link lhandle, const char *propname,
			    const char *value);
char *	  _ls_link_propname(Ls_link lhandle, int n);
int	  _ls_link_propnames_count (Ls_link lhandle);
char *	  _ls_link_type(Ls_link lhandle);
Ls_status _ls_link_type_set(Ls_link lhandle, const char *ltype);
Tt_message _ls_link_write(Ls_link lhandle);
char *	   _ls_link_write_db(Ls_link lhandle);
char *    _ls_node_link(const char *nodeid, int n);
char *	  _ls_node_link_in(const char *nodeid, int n);
char *    _ls_node_link_out(const char *nodeid, int n);
int       _ls_node_links_count(const char *nodeid);
int       _ls_node_links_in_count(const char *nodeid);
int       _ls_node_links_out_count(const char *nodeid);
int       _ls_string_list_encode(const char **list,
				 unsigned char **opaque_data_ptr);
int       _ls_string_list_decode(const unsigned char *opaque_data,
				 int opaque_data_len, char ***list_ptr);
int	  _ls_filter_shows_node(Ls_filter f, const char *objid);
int	  _ls_filter_shows_link(Ls_filter f, const char *linkid);
Ls_filter _ls_session_filter(const char *sessid);
Ls_status _ls_filter_destroy(Ls_filter f);
Ls_status _ls_file_nodes_filter(const char *filepath,
				Ls_linkfilter_function filter,
				void *context, void *accumulator);


Ls_status _ls_file_links_query(const char *filepath,
			       Ls_filter_function filter,
			       void *context, void *accumulator);
Ls_status _ls_filelist_links_query(const char **filepathlist,
				   Ls_filter_function filter,
				   void *context, void *accumulator);
Ls_status _ls_node_glyph(const char *nodeid, Ls_filter filter,
			 int maxpixelsize,
			 unsigned int *width, unsigned int *height,
			 char **data);
Ls_status _ls_nodes_glyph(int maxpixelsize,
			  unsigned int *width, unsigned int *height,
			  char **data);
#endif /* _LS_API_H */
