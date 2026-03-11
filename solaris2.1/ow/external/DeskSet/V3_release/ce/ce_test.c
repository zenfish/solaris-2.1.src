#ifndef lint
static char sccsid[] = "@(#)ce_test.c	1.4 4/30/91 Copyright 1989 Sun Microsystems, Inc.";
#endif lint

/* test program that exercises all aspects of the CE API
 *
 */
#include "ce.h"

#define NULL 0
extern CE_NAMESPACE ce_get_namespace_id ();

extern CE_ATTRIBUTE ce_get_attribute_id ();
extern char *ce_get_attribute ();
extern int ce_get_attribute_size ();
extern CE_ENTRY ce_get_ns_entry ();
extern void *ce_map_through_namespaces ();
extern void *ce_map_through_entries ();
extern void *ce_map_through_attrs ();
extern char *ce_get_namespace_name ();
extern char *ce_get_attribute_name ();
extern void *ce_map_through_ns_attrs ();

main (argc, argv)
int argc;
char *argv[];

{

	/* everybody gets this test */
	CE_NAMESPACE namespace, f_namespace, new_namespace;
	CE_ENTRY entry, new_entry;
	CE_ATTRIBUTE attribute, ns_attribute;
	char *icon_path, *ns_attr_val;
	void *any_ptr;
	CE_ENTRY	ns_entry;
	int	status;
	char	*new_attr_val;
	char	**db_names, **db_paths;
	int	num_db;
	int	i;
	char	*name, *path;
	char	*database;
	CE_NAMESPACE other_ns;
	
	void *ns_map_func ();
	void *ent_map_func ();
	void *attr_map_func ();
  

	if (ce_begin (NULL) != NULL)	{
		printf ("Error reading CE databases\n");
		exit (1);
	}
 start:
	
	(void)ce_get_dbs (&num_db, &db_names, &db_paths);
	for (i = 0; i < num_db; i++)
		printf ("Database name = %s path = %s\n", db_names[i], db_paths [i]);
	printf ("\n");
	
  
	namespace = ce_get_namespace_id ("Types");
	entry = ce_get_entry (namespace, 1, "cmdtool-prog");
	status = ce_get_entry_db_info (namespace, entry, &name, &path);
	
	
	/* get the ICON attribute handle */
	attribute = ce_get_attribute_id (namespace, "TYPE_ICON");
	icon_path = (char *)ce_get_attribute (namespace, entry, attribute);
	
	/* get an attribute value & size  */
	printf ("Attr value & size test: \n");
	printf (" TYPE_ICON = %s, Size = %d\n", icon_path, ce_get_attribute_size (namespace, entry, attribute));
	
	/* get a namespace attribute & size */
	printf ("NS Attr value & size test: \n");
	ns_attribute = ce_get_attribute_id (namespace, "NS_MANAGER");
	ns_entry = ce_get_ns_entry (namespace);
	
	ns_attr_val = (char *)ce_get_attribute (namespace, ns_entry, ns_attribute);
	printf (" NS_MANAGER = %s, Size = %d\n", ns_attr_val, ce_get_attribute_size (namespace, ns_entry, ns_attribute));

	/* run map through namespaces */
	printf ("Test map through namespaces\n");
	any_ptr = ce_map_through_namespaces (ns_map_func, "MAP1");

	
	/* start and abort a write */
	database = argv[1];


	
	if (ce_test_ok_to_write (database, CE_FLAG_TEST_ALL) != 0)
		exit (1);
	
	if (ce_start_write (database) == 0)	{
		
		(void)ce_test_ok_to_write ("network", CE_FLAG_TEST_ALL);
		
		/* now try to add an av to the type namespace 
		 * chained to the "cmdtool-prog" entry 
		 */

		status = ce_clone_namespace (&namespace);

		status = ce_alloc_entry (namespace, &entry);

		status = ce_add_attribute (namespace, &entry, "SOME_ATTR",
					   "some_new_attr_type",
					   "Some chained to Attr Value",
					   26);

		status = ce_add_entry (namespace, entry);


		attribute = ce_get_attribute_id (namespace, "SOME_ATTR");
		
		new_attr_val = ce_get_attribute (namespace, entry, attribute);

		/* get the binder-prog entry & try to modify its icon  */
		entry = ce_get_entry (namespace, 1, "binder-prog");
		attribute = ce_get_attribute_id (namespace, "TYPE_NAME");

		status = ce_modify_attribute (namespace, &entry, "TYPE_ICON",
					      "icon-file",
					      "/home/eswarp/my-binder-icon",
					      27);
/*
		new_attr_val = ce_get_attribute (namespace, entry, attribute); 
*/		
		ce_commit_write (NULL); 

		ce_end();

		
	}
}


void *
ns_map_func (namespace, args)
     CE_NAMESPACE namespace;
     void *args;
{
  void *result;
  printf (" Name space = %s, Args = %s\n", ce_get_namespace_name (namespace), 
	  (char *) args);
  printf ("  Namespace attributes are:\n");
  result = ce_map_through_ns_attrs (namespace, attr_map_func, "ATTR_MAP");
  result = ce_map_through_entries (namespace, ent_map_func, "ENT_MAP");
  
  return NULL;
}

void *
ent_map_func (namespace, entry, args)
     CE_NAMESPACE namespace;
     CE_ENTRY entry;
     void *args;
{
  void *result;
  
  printf ("  Entry attributes are: \n");
  result = ce_map_through_attrs (namespace, entry, attr_map_func, args);
  return NULL;
}

void *
attr_map_func (attr_handle, attr_val, args)
     CE_ATTRIBUTE attr_handle;
     char  *attr_val;
     void *args;
     
{
  printf ("    Attr name = %s, Attr value = %s, Arg = %s\n", ce_get_attribute_name (attr_handle),
	  (char *) attr_val, (char *) args);
  return NULL;
}
