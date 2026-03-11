%{
/* @(#)ce_merge.y	2.1 - 90/12/20 */

/*
 * Grammar for Name Space Table
 */
#include "ce_int.h"
/* Functions used */
extern caddr_t add_name_space();
extern void set_state ();
extern caddr_t add_attr ();
extern caddr_t add_avlist ();
extern caddr_t alloc_id ();
%}
/*
 * terminals
 */
%token 	Id
%token  av_token
%token	')'
%token 	'('
%token	'}'
%token	'{'
%token 	'='
%token	NS_NAME
%token	NS_ATTR
%token	NS_ENTRIES
%token	NS_MANAGER
%token	','
%token	'$'

%%

database        :	 name_space
                |	 database name_space

name_space
		:	'{' name ns_attrs entries '}'

name
		:	 NS_NAME '=' variable 
                         {
				 add_name_space ($3);
			 }

ns_attrs	:	/* empty */
			{
				set_new_entry(1);
			}
		|	NS_ATTR '=' '(' av_list  ')'
                        {
				set_new_entry(1);
			}


av_list		:	av 
		|	av_list av 


av		:	'(' variable ',' variable ',' av_val ')'
                        {
				$$ = (int)add_avlist ($2, $4, $6);
			}

entries		:       NS_ENTRIES '=' '(' entry_info_list ')'


entry_info_list	:	entry_ent
		|	entry_info_list entry_ent 


entry_ent	:	'(' av_list ')' 
                        {
				set_new_entry(0);
			}

variable        :	Id
                        {
				$$ = (int)alloc_id ();
			}

av_val          :	av_token
                        {
				$$ = (int)alloc_val ();
			}

	

