/*
 * tttar_api.cc - Link Service/ToolTalk object archiving interface functions.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 */

#include <errno.h>
#include <osfcn.h>
#include <sys/param.h>
#include <api/c/api_api.h>
#include <api/c/tt_c.h>
#if defined(LINK_MANAGER)
#include <api/c/ls_c.h>
#endif /* LINK_MANAGER */
#include <util/tt_path.h>
#include "tttar_utils.h"
#include "tttar_file_utils.h"
#include "tttar_spec.h"
#include "tttar_link.h"
#include "tttar_api.h"

#ifdef SVR4
#define SVR4_ACOMP_BUG
#endif /* SVR4 */

/*
 * Type definitions
 */

#if defined(LINK_MANAGER)
typedef bool_t (*Ls_untar_linkP_func)( Lstar_link *,
				      Lstar_string_map_table_ptr,
				      _Tt_string_list_ptr );
#endif /* LINK_MANAGER */

/*
 * Constants
 */

// Number of buckets in a hash table of interesting specs in an archive.
#define SPEC_MAP_SIZE	1000

/*
 * Private functions
 */
static bool_t		path_lstt_archive(
				_Tt_string	path,
				bool_t		archive_links,
				bool_t		archive_external_links,
				_Tt_string_list_ptr	specs_archived,
				_Tt_string_list_ptr	paths2archive,
				int		verbosity,
				XDR	       *xdrs );
#if defined(LINK_MANAGER)
static bool_t		spec_links_archive(
				_Tt_string	spec,
				bool_t		archive_external_links,
				_Tt_string_list_ptr	specs_archived,
				_Tt_string_list_ptr	paths2archive,
				int		verbosity,
				int	       *num_links_archived,
				XDR	       *xdrs );
static bool_t		link_archive(
				_Tt_string	link_id,
				Ls_link		link,
				int		verbosity,
				XDR	       *xdrs,
				Ls_status      *err );
static bool_t		link_dearchive(
				char	      **new_link_id_ptr,
				Lstar_string_map_table_ptr spec_map,
#ifdef SVR4_ACOMP_BUG
				void (*dearchive_this_link)(),
#else
				Ls_untar_linkP_func dearchive_this_link,
#endif /* SVR4_ACOMP_BUG */
				_Tt_string_list_ptr paths_to_extract,
				bool_t	        preserve__props,
				int		verbosity,
				XDR	       *xdr,
				Ls_status      *err );
bool_t			dearchive_this_link(
				Lstar_link	       *plink,
				Lstar_string_map_table_ptr spec_map,
				_Tt_string_list_ptr	paths_to_extract
				);
#endif /* LINK_MANAGER */
bool_t			dearchive_this_path(
				char *path, void *ppaths_to_extract );
static Tt_filter_action		gather_specs( const char *spec_id, void *,
				void *specs);

/*
 * pathlist_lstt_archive() - Archive the LS/TT objects in the given paths.
 */
bool_t
pathlist_lstt_archive(
	_Tt_string_list_ptr	paths,
	bool_t			recurse,
	bool_t			follow_symlinks,
	bool_t			archive_links,
	bool_t			archive_external_links,
	int			verbosity,
	XDR		       *xdrs )
{
	_Tt_string_list_ptr	realpaths2tar;
	_Tt_string_list_ptr	specs_archived(new _Tt_string_list);
	Object_kind		obj_kind;
#ifdef LIST_COPY_NOT_BROKEN	/* XXX */
	_Tt_string_list_ptr	paths_copy( paths );
#else
	_Tt_string_list_ptr	paths_copy(new _Tt_string_list);
	_Tt_string_list_cursor	path_cursor( paths );
	while (path_cursor.next()) {
		paths_copy->append( *path_cursor );
	}
#endif

	bool_t need_preliminary_pass =     follow_symlinks
					&& recurse
					&& ! archive_external_links;
	if (verbosity && need_preliminary_pass ) {
		fprintf( stderr,
			 "Scanning to see which links will count "
		         "as internal to the archive...\n" );
	}
	realpaths2tar = realtrees( paths_copy, need_preliminary_pass );

	obj_kind = VERSION_NUM;
	int version = CURRENT_ARCHIVE_VERSION;
	if (    (! xdr_enum( xdrs, (enum_t *)&obj_kind ))
	     || (! xdr_int( xdrs, &version )))
	{
		fprintf( stderr, "%s: Could not record version number on "
			 "archive stream.\n", our_process_name );
		return FALSE;
	}
	while (! paths_copy->is_empty()) {
		_Tt_string_list_ptr	children;
		_Tt_string		path( paths_copy->top() );

		paths_copy->pop();
		if (! path_lstt_archive( path, archive_links,
					 archive_external_links,
					 specs_archived,
					 realpaths2tar, verbosity, xdrs ))
		{
			return FALSE;
		}
		if (recurse) {
			children = _tt_dir_entries( path, follow_symlinks );
			children->append_destructive( paths_copy );
			paths_copy = children;
		}
	}
	obj_kind = ARCHIVE_END;
	if (! xdr_enum( xdrs, (enum_t *)&obj_kind )) {
		fprintf( stderr, "%s: Could not record end-of-archive on "
			 "archive stream.\n", our_process_name );
		return FALSE;
	}
	return TRUE;

} /* pathlist_lstt_archive() */

/*
 * pathlist_lstt_dearchive() - Extract the LS/TT objects of the given paths.
 *	If no paths are given, extract everything in the archive.
 */
bool_t
pathlist_lstt_dearchive(
	_Tt_string_list_ptr	paths_to_extract,
	Lstar_string_map_list_ptr renamings,
	_Tt_string		where_to_dearchive,
	bool_t			preserve__props,
	int			verbosity,
	XDR		       *xdrs )
{
	_Tt_string			last_path;
	char			       *this_path	= NULL;
	int				num_specs	= 0;
	int				num_links	= 0;
	bool_t				last_path_valid	= FALSE;
	Object_kind			obj_kind	= NO_KIND;
	Lstar_string_map_table_ptr	spec_map;
	int				mem_mark	= tt_mark();

	spec_map = new Lstar_string_map_table(Lstar_string_map_old_string,
					      SPEC_MAP_SIZE );
	do {
		bool_t	just_dearchived_spec = FALSE;
		bool_t	just_dearchived_link = FALSE;

		if (! xdr_enum( xdrs, (enum_t *)&obj_kind )) {
			fprintf( stderr, "%s: Could not read object kind "
				 "from archive stream.\n", our_process_name );
			return FALSE;
		}
		switch (obj_kind) {
		    case VERSION_NUM:
			int version;
			if (! xdr_int( xdrs, &version)) {
				fprintf( stderr, "%s: Could not read archive "
					 "version from archive stream.\n",
					 our_process_name );
				return FALSE;
			}
			if (version != CURRENT_ARCHIVE_VERSION) {
				fprintf( stderr, "%s: Found archive version "
					 "%d, but expected version %d.\n",
					 our_process_name, version,
					 CURRENT_ARCHIVE_VERSION );
				return FALSE;
			}
			break;
		    case SPEC:
			char	       *old_spec_id;
			char	       *new_spec_id;
			Tt_status	err;

			old_spec_id	= NULL;
			new_spec_id	= NULL;
			err		= TT_OK;

			if (! spec_dearchive( &old_spec_id, &new_spec_id,
					      &this_path, renamings,
					      (char *)where_to_dearchive,
					      preserve__props,
					      dearchive_this_path,
					      (void *)&paths_to_extract,
					      verbosity,
					      xdrs, &err ))
			{
				my_tt_release( mem_mark );
				return FALSE;
			}
			if (new_spec_id != NULL) {
				Lstar_string_map_ptr m = new Lstar_string_map;

				m->old_string_set( old_spec_id );
				m->new_string_set( new_spec_id );
				m->extra_set( this_path );
				spec_map->insert( m );
				num_specs++;
				just_dearchived_spec = TRUE;
			}
			break;
		    case ARCHIVE_END:
			break;
#if defined(LINK_MANAGER)
		    case SUN_LINK:
			char   	       *new_link_id	= NULL;
			Ls_status	ls_err		= LS_OK;
			if (! link_dearchive( &new_link_id, spec_map,
					      (void (*)())dearchive_this_link,
					      paths_to_extract,
					      preserve__props,
					      verbosity, xdrs, &ls_err ))
			{
				my_tt_release( mem_mark );
				return FALSE;
			}
			if (new_link_id != NULL) {
				num_links++;
				just_dearchived_link = TRUE;
			}
			break;
#endif /* LINK_MANAGER */
		    case NO_KIND:
		    default:
			fprintf( stderr, "%s: found object of unknown kind "
				 "%d in archive.\n", our_process_name,
				 (int)obj_kind );
			return FALSE;
			break;
		}
		if (verbosity && (    (last_path != this_path)
				 || (obj_kind == ARCHIVE_END)))
		{
			if (last_path_valid) {
				if (just_dearchived_spec) {
					num_specs--;
				} else if (just_dearchived_link) {
					num_links--;
				}
				if (verbosity > 1) {
					fprintf( stderr, "\n" );
				}
				if ( (num_specs > 0) || (num_links > 0)) {
					fprintf( stderr, "x %s %d %s, %d %s\n",
						 (char *)last_path, num_specs,
						 (   num_specs == 1
						   ? "spec" : "specs" ),
						 num_links,
						 (   num_links == 1
						   ? "link" : "links" ));
				}
				num_specs = 0;
				num_links = 0;
				if (just_dearchived_spec) {
					num_specs = 1;
				} else if (just_dearchived_link)  {
					num_links = 1;
				}
			}
			last_path = this_path;
			if (! last_path_valid) {
				last_path_valid = TRUE;
			}
		}
	} while (obj_kind != ARCHIVE_END);
	my_tt_release( mem_mark );
	return TRUE;

} /* pathlist_lstt_dearchive() */

/*
 * pathlist_lstt_archive_list() - List the LS/TT objects of the given paths.
 *	If no paths are given, list everything in the archive.
 */
bool_t
pathlist_lstt_archive_list(
	_Tt_string_list_ptr	paths_to_list,
	int			verbosity,
	XDR		       *xdrs )
{
	_Tt_string	last_path;
	_Tt_string	this_path;
	int		num_specs	= 0;
	int		num_links	= 0;
	bool_t		last_path_valid	= FALSE;
	Object_kind	obj_kind	= NO_KIND;
	Lstar_string_map_table_ptr	spec_map;
	int		mem_mark	= tt_mark();

	spec_map = new Lstar_string_map_table(Lstar_string_map_old_string,
					      SPEC_MAP_SIZE );
	do {
		Lstar_spec	spec;
#if defined(LINK_MANAGER)
		Lstar_link	link;
#endif /* LINK_MANAGER */

		if (! xdr_enum( xdrs, (enum_t *)&obj_kind )) {
			fprintf( stderr,
				 "%s: Could not read object kind "
				 "from archive stream.\n",
				 our_process_name );
			return FALSE;
		}
		switch (obj_kind) {
		    case VERSION_NUM:
			int version;
			if (! xdr_int( xdrs, &version)) {
				fprintf( stderr, "%s: Could not read archive "
					 "version from archive stream.\n",
					 our_process_name );
				return FALSE;
			}
			if (version != CURRENT_ARCHIVE_VERSION) {
				fprintf( stderr, "%s: Found archive version "
					 "%d, but expected version %d.\n",
					 our_process_name, version,
					 CURRENT_ARCHIVE_VERSION );
				return FALSE;
			}
			break;
		    case SPEC:
			if (! spec.xdr(xdrs)) {
				my_tt_release( mem_mark );
				return FALSE;
			}
			if (dearchive_this_path( (char *)spec.path(),
						   &paths_to_list ))
			{
				Lstar_string_map_ptr m = new Lstar_string_map;

				/*
				 * Insert it into this "map" just so that
				 * we can use the map to figure out if
				 * a given link counts under paths_to_list.
				 */
				m->old_string_set( spec.id() );
				m->extra_set( spec.path() );
				spec_map->insert( m );
				this_path = spec.path();
				num_specs++;
				if (verbosity > 1) {
					spec.print( stdout );
				}
			} else {
				continue;
			}
			break;
		    case ARCHIVE_END:
			break;
#if defined(LINK_MANAGER)
		    case SUN_LINK:
			if (! link.xdr(xdrs)) {
				my_tt_release( mem_mark );
				return FALSE;
			}
			if (dearchive_this_link( &link, spec_map,
						 paths_to_list ))
			{
				num_links++;
				if (verbosity > 1) {
					link.print( stdout );
				}
			} else {
				continue;
			}
			break;
#endif /* LINK_MANAGER */
		    case NO_KIND:
		    default:
			fprintf( stderr, "%s: found object of unknown kind "
				 "%d in archive.\n", our_process_name,
				 (int)obj_kind );
			return FALSE;
			break;
		}
		if (    (last_path != this_path)
		     || (obj_kind == ARCHIVE_END))
		{
			if (last_path_valid) {
				if (obj_kind == SPEC) {
					num_specs--;
				} else if (obj_kind == SUN_LINK) {
					num_links--;
				}
				printf( "%s %d %s, %d %s\n",
				        (char *)last_path, num_specs,
				        (num_specs == 1 ? "spec" : "specs" ),
				        num_links,
				        (num_links == 1 ? "link" : "links" ));
				num_specs = 0;
				num_links = 0;
				if (obj_kind == SPEC) {
					num_specs = 1;
				} else if (obj_kind == SUN_LINK)  {
					num_links = 1;
				}
			}
			last_path = this_path;
			if (! last_path_valid) {
				last_path_valid = TRUE;
			}
		}
	} while (obj_kind != ARCHIVE_END);
	my_tt_release( mem_mark );
	return TRUE;

} /* pathlist_lstt_archive_list() */

/*
 * path_lstt_archive() - Archive the specs on the given path.  Append the
 *	spec id's archived to specs_archived.  If archive_links, archive
 *	any link l of a spec-being-archived s for which s is the last spec
 *	of l that we will be archiving.
 */
static bool_t
path_lstt_archive(
	_Tt_string		path,
	bool_t			archive_links,
	bool_t			archive_external_links,
	_Tt_string_list_ptr	specs_archived,
	_Tt_string_list_ptr	paths2archive,
	int			verbosity,
	XDR		       *xdrs )
{
	_Tt_string_list	       *specs;
	Object_kind		obj_kind;
	int			num_specs_archived = 0;
	int			num_links_archived = 0;
	bool_t			val2return	   = TRUE;

	specs		= new _Tt_string_list;
	note_err( tt_file_objects_query( (char *)path, gather_specs, NULL, specs ));
	if (IS_TT_ERR(err_noted)) {
		delete specs;
		return TRUE;
	}
	while (! specs->is_empty()) {
		_Tt_string  spec = specs->top();
		Tt_status   tt_err;

		obj_kind = SPEC;
		specs->pop();
		if (! xdr_enum( xdrs, (enum_t *)&obj_kind )) {
			fprintf( stderr,
				 "%s: Could not record what kind of Link "
				 "Service/ToolTalk object I'm archiving.\n",
				 our_process_name );
			val2return = FALSE;
			break;
		}
		if (! spec_archive( (char *)spec, (char *)path, verbosity,
				    xdrs, &tt_err ))
		{
			val2return = FALSE;
			break;
		}
		num_specs_archived++;
#if defined(LINK_MANAGER)
		if (archive_links) {
			int num_archived = 0;

			specs_archived->push( spec );
			if (! spec_links_archive(
				spec, archive_external_links, specs_archived,
				paths2archive, verbosity, &num_archived, xdrs))
			{
				val2return = FALSE;
				break;
			}
			num_links_archived += num_archived;
		}
#endif /* LINK_MANAGER */
	}
	if ((verbosity && num_specs_archived > 0 ) || (verbosity > 1)) {
		if (verbosity > 1) {
			fprintf( stderr, "\n" );
		}
		fprintf( stderr, "a %s: %d %s, %d %s\n", (char *)path,
		         num_specs_archived,
		         ((num_specs_archived == 1) ? "spec" : "specs" ),
		         num_links_archived,
		         ((num_links_archived == 1) ? "link" : "links" ));
	}
	delete specs;
	return val2return;

} /* path_lstt_archive() */

#if defined(LINK_MANAGER)
/*
 * spec_links_archive() - Archive any links of this spec that are ready to
 *	be archived.  A link is ready to be archived if this spec is the
 *	last end that we will be archiving for the link.
 */
static bool_t
spec_links_archive(
	_Tt_string		spec,
	bool_t			archive_external_links,
	_Tt_string_list_ptr	specs_archived,
	_Tt_string_list_ptr	paths2archive,
	int		     	verbosity,
	int		       *num_links_archived,
	XDR		       *xdrs )
{
	int		mem_mark = tt_mark();

#define RETURN_ON_ERR(err, val)				\
	if (IS_TT_ERR(err)) {				\
		my_tt_release( mem_mark );		\
		return val;				\
	}
#define CLOSE_AND_RETURN_ON_ERR(err, l, val)		\
	if (IS_TT_ERR(err)) {				\
		note_ls_err( ls_link_close( l ));	\
		my_tt_release( mem_mark );		\
		return val;				\
	}
	
	*num_links_archived = 0;
	note_int_err( ls_node_links_count( (char *)spec ));
	RETURN_ON_ERR( err_noted, TRUE );
	int num_links = int_returned;

	for (int link_num = 0; link_num < num_links; link_num++) {
		bool_t skip_link = FALSE;

		note_ptr_err( ls_node_link( (char *)spec, link_num ));
		RETURN_ON_ERR( err_noted, TRUE );
		_Tt_string link_id = ptr_returned;

		note_ptr_err( (char *)ls_link_open( (char *)link_id ));
		RETURN_ON_ERR( err_noted, TRUE );
		Ls_link link = (Ls_link)ptr_returned;

		note_int_err( ls_link_origins_count( link ));
		CLOSE_AND_RETURN_ON_ERR( err_noted, link, TRUE );
		int num_origins = int_returned;

		for (int end_num = 0; end_num < num_origins; end_num++) {
			note_ptr_err( ls_link_origin( link, end_num ));
			CLOSE_AND_RETURN_ON_ERR( err_noted, link, TRUE );
			_Tt_string origin = ptr_returned;

			if (archive_external_links) {
				note_ptr_err( tt_spec_file( (char *)origin ));
				CLOSE_AND_RETURN_ON_ERR(err_noted, link, TRUE);
				_Tt_string file = ptr_returned;
				bool_t is_child, is_in_list;
				is_child = is_child_in( file, paths2archive );
				is_in_list = in_list( origin, specs_archived );
				if ( is_child && ! is_in_list ) {
					skip_link = TRUE;
					break;
				}
			} else {
				if (! in_list( origin, specs_archived )) {
					skip_link = TRUE;
					break;
				}
			}
		}
		if (skip_link) {
			continue;
		}

		note_int_err( ls_link_dests_count( link ));
		CLOSE_AND_RETURN_ON_ERR( err_noted, link, TRUE );
		int num_dests = int_returned;

		for (end_num = 0; end_num < num_dests; end_num++) {
			note_ptr_err( ls_link_dest( link, end_num ));
			CLOSE_AND_RETURN_ON_ERR( err_noted, link, TRUE );
			_Tt_string dest = ptr_returned;

			if (archive_external_links) {
				note_ptr_err( tt_spec_file( (char *)dest ));
				CLOSE_AND_RETURN_ON_ERR(err_noted, link, TRUE);
				_Tt_string file = ptr_returned;
				bool_t is_child, is_in_list;
				is_child = is_child_in( file, paths2archive );
				is_in_list = in_list( dest, specs_archived );
				if ( is_child && ! is_in_list ) {
					skip_link = TRUE;
					break;
				}
			} else {
				if (! in_list( dest, specs_archived )) {
					skip_link = TRUE;
					break;
				}
			}
		}
		if (skip_link) {
			continue;
		}

		Object_kind obj_kind = SUN_LINK;
		if (! xdr_enum( xdrs, (enum_t *)&obj_kind )) {
			fprintf( stderr,
				 "%s: Could not record what kind of Link "
				 "Service/ToolTalk object I'm archiving.\n",
				 our_process_name );
			my_tt_release( mem_mark );
			return FALSE;
		}

		Ls_status ls_err;
		if (! link_archive( link_id, link, verbosity, xdrs, &ls_err)) {
			note_ls_err( ls_link_close( link ));
			my_tt_release( mem_mark );
			return FALSE;
		}
		(*num_links_archived)++;
	}
	my_tt_release( mem_mark );
	return TRUE;

} /* spec_links_archive() */
#endif /* LINK_MANAGER */

/*
 * spec_archive() - Archive a spec onto the given XDR stream.
 */
bool_t
spec_archive( char *id, char *path, int verbosity, XDR *xdrs, Tt_status *err )
{
	_Tt_string	_path( path );
	_Tt_string	_id( id );

	*err = TT_OK;
	if (xdrs->x_op == XDR_ENCODE) {
		Lstar_spec spec( _id, _path );

		*err = spec.read_self();
		if (IS_TT_ERR(*err)) {
			return FALSE;
		}
		if (! spec.xdr(xdrs)) {
			return FALSE;
		}
		if (verbosity > 1) {
			spec.print( stderr );
		}
	} else {
		return FALSE;
	}
	return TRUE;

} /* spec_archive() */

/*
 * spec_dearchive() - Recreate a spec that was archived on this XDR stream.
 */
bool_t
spec_dearchive(
	char  	      **old_spec_id_ptr,
	char  	      **new_spec_id_ptr,
	char	      **path_as_archived,
	Lstar_string_map_list_ptr renamings,
	char  	       *where_to_create,
	bool_t		preserve__props,
	bool_t	      (*dearchive_this_path)(char *, void *),
	void	       *context,
	int		verbosity,
	XDR    	       *xdrs,
 	Tt_status      *err )
{
	_Tt_string	where( where_to_create );

	*err = TT_OK;
	*old_spec_id_ptr = NULL;
	*new_spec_id_ptr = NULL;
	*path_as_archived = NULL;
	if (xdrs->x_op == XDR_ENCODE) {
		return FALSE;
	} else if (xdrs->x_op == XDR_DECODE) {
		Lstar_spec spec;
		_Tt_string path;

		if (! spec.xdr(xdrs)) {
			return FALSE;
		}
		*old_spec_id_ptr = _tt_strdup( (char *)spec.id());
		*path_as_archived = _tt_strdup( (char *)spec.path());
		path = spec.path();
		if (    (dearchive_this_path == NULL)
		     || (dearchive_this_path( (char *)path, context )))
		{
			_Tt_string _new_name = new_name( spec.path(),
						         renamings );
			if (_new_name.len() > 0) {
				if (verbosity > 2) {
					fprintf( stderr, "renaming %s ",
						 (char *)spec.path() );
				}
				spec.path_set( _new_name );
				if (verbosity > 2) {
					fprintf( stderr, "to %s\n",
						 (char *)spec.path() );
				}
			}
			*new_spec_id_ptr =
				spec.write_self( where, preserve__props, err );
			if (! IS_TT_ERR(*err) && (verbosity > 1)) {
				spec.print( stdout );
			}
		}
	}
	return TRUE;

} /* spec_dearchive() */

#if defined(LINK_MANAGER)
/*
 * link_archive() - Archive a link onto the given XDR stream.
 */
static bool_t
link_archive( _Tt_string link_id, Ls_link linkh, int verbosity, XDR *xdrs,
	      Ls_status *err )
{
	if (xdrs->x_op == XDR_ENCODE) {
		Lstar_link link( link_id, linkh );

		*err = link.read_self();
		if (IS_TT_ERR(*err)) {
			return FALSE;
		}
		if (! link.xdr(xdrs)) {
			return FALSE;
		}
		if (verbosity > 1) {
			link.print( stdout );
		}
	} else {
		return FALSE;
	}
	return TRUE;

} /* link_archive() */

/*
 * link_dearchive() - Read a link from this archive xdr stream, and
 *	re-create it if paths_to_extract indicates this is appropriate.
 */
static bool_t
link_dearchive(
	char			      **new_link_id_ptr,
	Lstar_string_map_table_ptr	spec_map,
#ifdef SVR4_ACOMP_BUG
	void (*dearchive_this_link)(),
#else
	Ls_untar_linkP_func		dearchive_this_link,
#endif /* SVR4_ACOMP_BUG */
	_Tt_string_list_ptr		paths_to_extract,
	bool_t				preserve__props,
	int				verbosity,
	XDR			       *xdrs,
	Ls_status		       *err )
{
	*err = LS_OK;
	*new_link_id_ptr = NULL;
	if (xdrs->x_op == XDR_ENCODE) {
		return FALSE;
	} else if (xdrs->x_op == XDR_DECODE) {
		Lstar_link link;

		if (! link.xdr(xdrs)) {
			return FALSE;
		}
		bool_t do_it = TRUE;
		if (dearchive_this_link != NULL) {
			do_it = ((Ls_untar_linkP_func)
				dearchive_this_link)( &link, spec_map,
						     paths_to_extract );
		}
		if (do_it) {
			(void) link.remap_ends( spec_map );
			*new_link_id_ptr = link.write_self( preserve__props,
							    err);
			if (! IS_TT_ERR(*err) && (verbosity > 1)) {
				link.print( stdout );
			}
		}
	}
	return TRUE;

} /* link_dearchive() */

/*
 * dearchive_this_link() - Should we dearchive this link?
 *
 *	A link should be dearchived if any of the objects it links
 *	have been or will be dearchived.  We ignore paths_to_extract
 *	because our algorithm requires that a link be archived only
 *	after all its specs (that are going to be archived) have been
 *	archived.  That is, we never put a spec into a position in the
 *	archive that is after a link that has that spec as an origin
 *	or destination.
 */
bool_t
dearchive_this_link(
	Lstar_link		       *plink,
	Lstar_string_map_table_ptr	spec_map,
	_Tt_string_list_ptr		paths_to_extract )
{
	Lstar_string_map_ptr pspec_map;
	if (paths_to_extract->count() == 0) {
		return TRUE;
	}
	_Tt_string_list_cursor spec_cursor( plink->origins() );
	while (spec_cursor.next()) {
		pspec_map = spec_map->lookup(*spec_cursor);
		if (! pspec_map.is_null()) {
			return TRUE;
		}
	}
	spec_cursor.reset( plink->dests() );
	while (spec_cursor.next()) {
		pspec_map = spec_map->lookup(*spec_cursor);
		if (! pspec_map.is_null()) {
			return TRUE;
		}
	}
	return FALSE;
} /* dearchive_this_link() */
#endif /* LINK_MANAGER */

/*
 * dearchive_this_path() - Should we extract this <path> from its archive?
 *
 *	Returns true if *ppaths_to_extract is an empty list.
 */
bool_t
dearchive_this_path( char *path, void *ppaths_to_extract )
{
	_Tt_string_list_ptr	paths;
	_Tt_string		_path( path );

	if (ppaths_to_extract == NULL) {
		return TRUE;
	}
	paths = *(_Tt_string_list_ptr *)ppaths_to_extract;
	if (paths->count() <= 0) {
		return TRUE;
	}
	return is_child_in( _path, paths );

} /* dearchive_this_path() */

/*
 * gather_specs()
 */
static Tt_filter_action
gather_specs( const char *spec_id, void *, void *specs )
{
	_Tt_string id = spec_id;
	((_Tt_string_list *)specs)->push( id );
	return TT_FILTER_CONTINUE;
}
