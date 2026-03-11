#ifndef lint
static char sccsid[] = "@(#)ce_build.c	1.3 3/7/91 Copyright 1989 Sun Microsystems, Inc.";
#endif lint

/* @(#)ce_build.c 9/3/90 @(#)ce_build.c	1.6
 * routines to build CE database
 */
#include <stdio.h>
#include <sys/param.h>
#include "ce_int.h"
#include "y.tab.h"

/* number of namespaces */
int num_ns = 0;
/* Global Name Space array */
CE_NS ns_arr[CE_MAX_NS];
FILE *infile; /* used by input routine in lex */
BOOLEAN db_built = FALSE;


/* global indices to various arrays */
int curr_NS = 0, next_NS = 0;
int curr_ENT = 0, next_ENT = 0;
int curr_ATTR = 0, next_ATTR = 0;
int curr_AV = 0, next_AV = 0;


BUILD_STATES curr_state = start_all;

extern int yyparse ();
extern char yytext [];

/* reads in the database using yacc & lex */
int
build_db ()

{
  static char db_name[] = ".cetables";
  char *temp;
  char db_path[MAXPATHLEN];
  int size, i;

  /* only read & build the in-memory database if we haven't already done it */
  if (db_built == FALSE)
    {
      db_built = TRUE;
      /* get ptr to home */
      temp = (char *)getenv ("HOME");
      if (temp)
	{
	  size = strlen (temp);
	  
	  if (temp && size)
	    {
	      /* cat home & db name to get the db pathname */
	      (void)strcpy (db_path, temp);
	      (void)strcat (db_path, "/");
	      (void)strcat (db_path, db_name);
	      
	      if ((infile = (FILE *) fopen (db_path, "r")) == NULL)
		return (-1);
	      yyparse ();
	    }
	}
      else
	return (-1);

    }
  return (0);
}

void
yyerror (s)
     char *s;

{
  extern int linenumber;
  printf ("YYERROR:%s, line %d, symbol %s\n", s, linenumber, yytext);
}

caddr_t 
add_name_space(name)
     caddr_t name;
{
  extern int fns_build();
  extern int fns_lookup();
  extern int tns_build();
  extern int tns_match();

  curr_NS = next_NS;
  if (curr_NS <= CE_MAX_NS)
    {
#ifdef DEBUG
      printf ("add_name_space:%s\n", (char *)name);
#endif
      /* first init this name space table */
      ns_arr[curr_NS].ns_name = (char *)name;
      ns_arr[curr_NS].attr_def = (CE_ATTR *) calloc (CE_MAX_ATTR, sizeof (CE_ATTR));
      ns_arr[curr_NS].entries = (CE_ENT *) calloc (CE_MAX_ENT, sizeof (CE_ENT));
      num_ns = curr_NS + 1;
      next_NS++;
      curr_ENT = next_ENT = 0;
      curr_ATTR = next_ATTR = 0;
      curr_AV = next_AV = 0;

      /* set up ptrs to compile & lookup routines */
      if (strcmp (ns_arr[curr_NS].ns_name, "Files") == 0)
	{
	  ns_arr[curr_NS].compile_func = fns_build;
	  ns_arr[curr_NS].match_func = fns_lookup;
	}
      else
	if (strcmp (ns_arr[curr_NS].ns_name, "Types") == 0)
	  {
	    ns_arr[curr_NS].compile_func = tns_build;
	    ns_arr[curr_NS].match_func = tns_match;
	  }
    }
  else
    {
      printf ("Exhausted max number of name spaces\n");
      exit (1);
    }
}
void 
set_state (state)
     BUILD_STATES state;
{
  curr_state = state;
}
caddr_t 
add_attr (attr)
     caddr_t attr;
{
  extern CE_ATTRIBUTE find_attr();
  CE_ATTRIBUTE result;
  /* first check if this attr exists - if it does, then return a ptr
   *  to its id
   */

  if (result = find_attr (&ns_arr[curr_NS], attr))
    return (caddr_t)&result->a_id;
  else
    {
      curr_ATTR = next_ATTR;
      if (curr_ATTR <= CE_MAX_ATTR)
	{
#ifdef DEBUG	  
	  printf ("add_attr:%s\n", (char *)attr);
#endif
	  ns_arr[curr_NS].attr_def[curr_ATTR].a_name = (char *)attr;
	  if (curr_state == in_match_attrs)
	    ns_arr[curr_NS].attr_def[curr_ATTR].a_type = CE_MATCH_ATTR;
	  else 
	    ns_arr[curr_NS].attr_def[curr_ATTR].a_type = CE_OPAQUE_ATTR;
	  ns_arr[curr_NS].attr_def[curr_ATTR].a_id = curr_ATTR;
	  ns_arr[curr_NS].num_attrs = curr_ATTR + 1;
	  next_ATTR++;
	  return ((caddr_t)&curr_ATTR);
	}
      else
	{
	  printf ("Exhausted attr space for %s\n", ns_arr[curr_NS].ns_name);
	  exit (1);
	}
    }
}
caddr_t 
add_av (name, type, value)
     caddr_t name;
     caddr_t type;
     caddr_t value;
{
  CE_AV *this_av;
  int *attr_id;

  if (curr_state == in_ns_attrs)
    {
      ;
#ifdef DEBUG
      printf ("ns_add_av: %s %s %s\n", (char *) name, (char *) type, (char *) value);
#endif
    }
  else 
    {
      if (curr_state == in_ns_entries || curr_state == start_new_entry)
	{
#ifdef DEBUG
	  printf("New entry\n");
#endif
	  curr_AV = next_AV = 0;
	  curr_ENT++;
	  curr_state = in_an_entry;
	}
#ifdef DEBUG
      printf ("ent_add_av: %s %s %s\n", (char *) name, (char *) type, (char *) value);
#endif
    }
  if (curr_ENT < CE_MAX_ENT)
    {
      /* add the attr name to the table of attr names */
      attr_id = (int *)add_attr (name);
      /* check if the AV array for this entry has been created */
      ns_arr[curr_NS].entries[curr_ENT].ent_id = curr_ENT;
      if (ns_arr[curr_NS].entries[curr_ENT].avs == NULL)
	/* create it */
	ns_arr[curr_NS].entries[curr_ENT].avs = (CE_AV *)calloc (CE_MAX_AV,
								 sizeof (CE_AV));
      ns_arr[curr_NS].num_ents = curr_ENT + 1;
      curr_AV = next_AV;
      this_av = &ns_arr[curr_NS].entries[curr_ENT].avs[curr_AV];
      ns_arr[curr_NS].entries[curr_ENT].num_avs = curr_AV + 1;

      /* now we can initialize this av */
      this_av->a_id = *attr_id;
      this_av->a_val = value;
      this_av->a_size = strlen ((char *) value);
      if (ns_arr[curr_NS].attr_def[*attr_id].a_type ==
	  CE_MATCH_ATTR)
	  this_av->is_match = TRUE;
      else
	this_av->is_match = FALSE;
      next_AV++;
    }
  else
    {
      printf ("Exhausted entries in %s\n", ns_arr[curr_NS].ns_name);
      exit (1);
    }
      
      

}

/* create the match array for the current entry
 */
void
create_match_info ()

{
  CE_NAMESPACE curr_namespace;
  CE_ENTRY curr_entry;
  int status;
  CE_ENTRY make_entry_handle ();
  int size;

  /* make a namespace handle */
  curr_namespace = &ns_arr[curr_NS];
  /* make an entry handle */
  curr_entry = &curr_namespace->entries[curr_ENT];

  /* call the appropriate compile func */
  status = (*curr_namespace->compile_func) (curr_namespace, curr_entry, 
					    &curr_entry->match_vals,
					    &size);
  curr_entry->match_size = size;
  return;
}
	

caddr_t 
alloc_id ()
{
  char *loc_ptr;

  loc_ptr = (char *)strdup ((char *)yytext);
  return (caddr_t) loc_ptr;
}

caddr_t
alloc_val ()
{
  char *loc_ptr;
  char begin_val = '<';
  char end_val = '>';
  int len = 0;
  int i;

  len = strlen ((char *)yytext);

  /* subtract 2 because we're not going to store the value delimiters */
  len = len - 2;
  
  /* malloc memory to store value */
  loc_ptr = (char *) malloc (len + 1);

  /* copy the bytes over */
  for (i = 0; i < len; i++)
    loc_ptr [i] = yytext [i + 1];
  loc_ptr [len] = '\0';

  return (caddr_t) loc_ptr;
  
}

  

void
print_db ()
{
  int i, j, k, l;

  for (i = 0; i < num_ns; i++)
    {
      printf ("NS_NAME:%s\n", ns_arr [i].ns_name);
      /* attribute defns */
      for (j = 0; j < ns_arr[i].num_attrs; j++)
	{
	  printf (" ATTR_NAME:%s ", ns_arr[i].attr_def[j].a_name);
	  printf (" ATTR_TYPE:%d ", ns_arr[i].attr_def [j].a_type);
	  printf (" ATTR_ID:%d\n", ns_arr [i].attr_def [j].a_id);
	}
      /* entries */
      for (k = 0; k < ns_arr [i].num_ents; k++)
	{
	  printf (" ENT: id %d #avs %d\n", ns_arr [i].entries [k].ent_id,
		  ns_arr [i].entries [k].num_avs);
	  /* the avs in an entry */
	  for (l = 0; l < ns_arr[i].entries[k].num_avs; l++)
	    {
	      printf ("  AV: id %d size %d value %s ",
		      ns_arr[i].entries[k].avs[l].a_id,
		      ns_arr[i].entries[k].avs[l].a_size,
		      (char *) ns_arr[i].entries[k].avs[l].a_val);
	      if (ns_arr[i].entries[k].avs[l].is_match == TRUE)
		printf ("is_match\n");
	      else
		printf ("\n");
	    }
	}
    }
}

