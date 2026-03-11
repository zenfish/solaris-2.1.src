/*
 *	db_dictionary_c.x
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

%#pragma ident	"@(#)db_dictionary_c.x	1.6	92/07/14 SMI"
 
#if RPC_HDR
%#ifndef _DB_DICTIONARY_H
%#define _DB_DICTIONARY_H

#ifdef USINGC
%#include "db_entry_c.h"
%#include "db_scheme_c.h"
%typedef void *nullptr;
%typedef u_int db_dict_version;
#else
%#include "db_entry.h"
%#include "db_scheme.h"
%#include "db.h"
#endif USINGC
#endif RPC_HDR

struct db_table_desc {
  string table_name<NIS_MAXNAMELEN>;
  u_long hashval;
  db_scheme * scheme;
#ifdef USINGC
  nullptr database;   /* for XDR, keep database from descriptor */
#else
  db *database;        /* for program use in c++ code */
#endif USINGC
  db_table_desc *next;
};
typedef struct db_table_desc * db_table_desc_p;

#ifndef USINGC
typedef u_int db_dict_version;
#endif USINGC

typedef char * db_table_namep;
typedef db_table_namep db_table_names<>;

struct db_dict_desc {
	db_dict_version vers;
	db_table_desc_p tables<>;
	int count;
};
typedef struct db_dict_desc * db_dict_desc_p;

#ifndef USINGC
#ifdef RPC_HDR
%class db_dictionary {
%  db_dict_desc_p dictionary;
%  bool_t initialized;
%  char* filename;
%  char* tmpfilename;
%
%/* Dump contents of this dictionary (minus the database representation)
%     to its file. Returns 0 if operation succeeds, -1 otherwise. */
%  int dump();
%
%/* Returns db_table_desc of table name 'tab'. */
%  db_table_desc * find_table_desc( char* table_name );
%
% public:
%/* Constructor:  creates an empty, uninitialized dictionary. */
%  db_dictionary() {initialized = FALSE;
%		   filename = NULL; tmpfilename = NULL; dictionary = NULL; }
%
%/* Destructor: noop. Use db_shutdown if you really want to clean up. */
%  ~db_dictionary() {}
%
%/* Real destructor: deletes filename and table descriptors */
%  db_status db_shutdown();
%
%/*  Initialize dictionary from contents in 'file'.
%    If there is already information in this dictionary, it is removed.
%    Therefore, regardless of whether the load from the file succeeds,
%    the contents of this dictionary will be altered.  Returns
%    whether table has been initialized successfully. */
%  bool_t init( char* fname );
%
%/* closes any open log files for all tables in dictionary or 'tab'.
%   "tab" is an optional argument.
% */
%   db_status db_standby( char* tab = 0 );
%
%/*  Checkpoints table specified by 'tab', or all tables if 'tab' is 0. */
%   db_status db_checkpoint( char* tab = 0 );
%
%
%/* Add table with given name 'tab' and description 'zdesc' to dictionary.
%   Returns FALSE if table already exists, or if no memory can be found
%   to store the descriptor, or if dictionary has not been intialized.  
%   Dictionary is updated to stable store if addition is successful.  
%   Fatal error occurs if dictionary cannot be saved.
%   Returns TRUE if dictionary has been updated successfully. */
%  bool_t add_table( char* table_name, table_obj* table_desc );
%
%/* Delete table with given name 'tab' from dictionary.
%   Returns FALSE if table does not exist or if dictionary has not been 
%   initialized.   Dictionary is updated to stable store if deletion is 
%   successful.  Fatal error occurs if dictionary cannot be saved.   
%   Returns TRUE if dictionary has been updated successfully.
%   Note that the files associated with the table are also removed.  */
%  bool_t delete_table( char* table_name );
%
%/* Return database structure of table named by 'tab'.
%   If 'where' is set, set it to the table_desc of 'tab.'
%   If the database is loaded in from stable store if it has not been loaded.
%   If it cannot be loaded, it is initialized using the scheme stored in
%   the table_desc.  NULL is returned if the initialization fails.   */
%  db* find_table( char* table_name, db_table_desc ** = NULL );
%
%/* Translate given nis attribute list to a db_query structure. 
%   Return FALSE if dictionary has not been initialized, or 
%   table does not have a scheme (which should be a fatal error?). */
%  db_query * translate_to_query( db_table_desc*, int, nis_attr * );
%
%/* Return an array of strings of table names of all tables in dictionary. */
%   db_table_names * get_table_names(); 
%};
%#ifdef __STDC__
%extern "C" bool_t xdr_db_dict_desc(XDR *, db_dict_desc *); 
%extern "C" bool_t xdr_db_dict_desc_p(XDR *, db_dict_desc_p *); 
%extern "C" bool_t xdr_db_table_namep(XDR *, db_table_namep *); 
%extern "C" bool_t xdr_db_table_names(XDR *, db_table_names *); 
%#endif

#endif RPC_HDR
#endif USINGC

#if RPC_HDR
%#endif _DB_DICTIONARY_H
#endif RPC_HDR

