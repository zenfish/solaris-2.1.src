/*      @(#)ace.h 1.12 89/08/23 Copyright 1988 Sun Microsystems	*/

#ifndef _nmw_ace_h
#define _nmw_ace_h

#include "c_varieties.h"


/**
 * ace.h - This header file describes the parse-tree structure by which
 * most programs interact with ACE.
 *
 * Ace_item_t - an enumerated describing what type of information the
 *	structure has:
 *		ACE_PIPE - an object describing a pipe (a sequence of commands)
 *		ACE_COMMAND - an object describing a single executable
 *			command which may contain a list of flags and
 *			a list of arguments.
 *		ACE_FLAG - an object describing a flag which may contain
 *			a list of arguments that must be supplied with
 *			the flag.
 *		ACE_ARG - an object describing an argument.  In general,
 *			only things of type ACE_ARG require user input
 *			and user values.
 *		ACE_TOKEN - an arbitrary name/value pair that is not
 *			recognized as special by the parser.  Tokens
 *			are used to supply extra information that is
 *			not required to be understood by all programs.
 *		ACE_TYPE - an object representing a "type".  In general,
 *			only the "name" field is used, with the name
 *			of the type giving all necessary information.
 *			For the type "radio", however, more information
 *			is needed (what the possible values are), so
 *			the info.type.args must be investigated.
 *
 *
 * Ace_value_t - a structure used for describing a "value" in ACE terms.
 *	A value has three components:
 *		1) whether or not the user should be prompted to
 *			supply the real value (the prompt field)
 *		2) the initial value given in the ace script file.
 *		3) the current value.
 *
 *	Programs should, in general, be concerned only with the "prompt"
 *	field and with the "value" field.  In general, they need never
 *	access the "initial_value" field.  The Ace interpreter routines
 *	(ace, ace_file, and ace_string) ensure that when the parse-tree
 *	is first given to the program that value == initial_value.
 *
 *
 * Ace_info - the structure used to encode the parse tree.
 *	The most important part of the structure is the "info" union
 *	which is actually a discriminated union with "type" as the
 *	descriminator.  The "info" union shows us that:
 *
 *		Pipes contain information about the input, output, and error
 *			output (all stored as ACE_ARG's) and the
 *			commands that make up the pipe.
 *		Commands contain information about their flags (ACE_FLAG's)
 *			and about any arguments they have (ACE_ARG's).
 *			For a command invoked as "foo -bar -ofile baz infile",
 *			the "-bar" and "-ofile" flags would be represented
 *			by ACE_FLAG structs and the "infile" would be
 *			represented by an ACE_ARG struct.
 *		Flags may have a value (which should be "on" or "off"),
 *			and may also have arguments (ACE_ARG's).
 *		Args have types (ACE_TYPE's) and values.  The values are
 *			always stored as characters (as they would be
 *			typed to a shell when invoking the program,
 *			for instance).
 *		Types in general only use the "name" field to specify
 *			the name of the type.  For radio buttons, however,
 *			(name == "radio") the type arguments describe
 *			what each of the options are.
 *		Tokens have values only.
 *
 *	In addition to the "info" information, the structure also includes
 *	the following:
 *		
 *		name - the name of the object
 *		help - the help message (if any)
 *		label - the label (if any)
 *		type - the type of the object, used to pick the appropriate
 *			branch of the "info" union.
 *		any_prompts - TRUE if this object, or any of it's children
 *			requires the user to supply information (e.g.
 *			if this object or any of its children have a "prompt"
 *			field TRUE).
 *		client_data - a field not used by the ace tools at all that
 *			allow a programmer to associate information with
 *			the parse-tree structure.  One use would be to
 *			store "button" associated with a given ACE_ARG,
 *			so that when called to supply a value for an arg,
 *			the program need only look at the button which
 *			was stored in the client data.
 *		tokens - a linked list of tokens associated with the object.
 *		next - a pointer to the next object on a list.  Commands,
 *			for example, are kept on a linked list under the
 *			appropriate Pipe parent.
 *		parent - a pointer to the parent.  With the parent and
 *			next pointers, the programmer can walk along the
 *			parse tree in any way they desire.
 */

typedef enum {ACE_PIPE, ACE_COMMAND, ACE_FLAG, ACE_ARG,
		ACE_TOKEN, ACE_TYPE} Ace_item_t;

typedef struct {
		int	prompt;
		char	*initial_value;
		char	*value;
} Ace_value_t;

typedef struct ace_item {
		Ace_item_t	type;		/* e.g.  ACE_PIPE, etc */
		char		*name;
		char		*help;
		char		*label;
		int		any_prompts;	/* True if anything here or
						 * in child requires a value
						 * supplied by the user.
						 */
		void		*client_data;	/* This is not used by
						 * any ace routine - it
						 * is a convenience for
						 * the programmer.
						 */
		struct ace_item *tokens;	/* A Linked list of tokens
						 * for this object.
						 */
		union {
			struct {
				struct ace_item *input_file;
				struct ace_item *output_file;
				struct ace_item *errout_file;
				struct ace_item *commands;
			} pipe;
			struct {
				struct ace_item *flags;
				struct ace_item *args;
			} command;
			struct {
				Ace_value_t value;
				struct ace_item *args;
			} flag;
			struct {
				struct ace_item *types;
				Ace_value_t value;
			} arg;
			struct {
				struct ace_item *args;
			} type;
			struct {
				Ace_value_t value;
			} token;
		} info;

		struct ace_item *next;
		struct ace_item *parent;
} Ace_info;

/* Function Definitions */
/* Need stdio.h for ace_action_write_all/changes */
#include <stdio.h>
EXTERN_FUNCTION ( int ace, 	(char *string, Ace_info **parse_tree));
EXTERN_FUNCTION ( int ace_file,	(char *initial, char *file, Ace_info **parse_tree));
EXTERN_FUNCTION ( int ace_string, (char *initial, char *string,
						Ace_info **parse_tree));
EXTERN_FUNCTION ( void ace_free,	(Ace_info *parse_tree,
					void (*callback)(Ace_info *)
					));
EXTERN_FUNCTION ( int ace_action_init, (Ace_info *p,
					int (*display_func)(Ace_info *,
						int get_value)
					));
EXTERN_FUNCTION ( int ace_action_get_values, (Ace_info *p,
				int (*display_func)(Ace_info *, int get_value),
				char *(*value_func)(Ace_info *),
				void (*error_func)(Ace_info *, char *)
				));
EXTERN_FUNCTION ( int ace_action_doit, (Ace_info *p,
					int (*confirm_func)(char *),
					void (*error_func)(Ace_info *, char *)
					));
EXTERN_FUNCTION ( int ace_action_write_all, (FILE *fp, Ace_info *p));
EXTERN_FUNCTION ( int ace_action_write_changes, (FILE *fp, Ace_info *p));
EXTERN_FUNCTION ( void ace_print_info, (Ace_info *, char *indent));
#endif /* !_nmw_ace_h */
