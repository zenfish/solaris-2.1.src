
#include "defs.h"

void   print_dependencies();
static void	print_deps();
static void	print_more_deps();
static void	print_filename();
static Boolean	should_print_dep();
static void	print_forest();
static void	print_deplist();
void		print_value();
static void	print_rule();
static	void	print_rec_info();

/*	print_dependencies(target, line)
 *
 *	Print all the dependencies of a target. First print all the Makefiles.
 *	Then print all the dependencies. Finally, print all the .INIT
 *	dependencies.
 *
 *	Parameters:
 *		target		The target we print dependencies for
 *		line		We get the dependency list from here
 *
 *	Global variables used:
 *		done		The Name ".DONE"
 *		init		The Name ".INIT"
 *		makefiles_used	List of all makefiles read
 */
void
print_dependencies(target, line)
	register Name           target;
	register Property	line;
{
	Dependency	dp;

#ifdef SUNOS4_AND_AFTER
	if (target_variants) {
#else
	if (is_true(flag.target_variants)) {
#endif
		depvar_print_results();
	}
	
	/*
	 * Search the makefile list for the primary makefile,
	 * then print it and its inclusions.  After that go back
	 * and print the default.mk file and its inclusions.
	 */
	for (dp = makefiles_used; dp != NULL; dp = dp->next) {
		if (dp->name == primary_makefile) {
			break;
		}
	}
	if (dp) {
		print_deplist(dp);
		for (dp = makefiles_used; dp != NULL; dp = dp->next) {
			if (dp->name == primary_makefile) {
				break;
			}
			(void)printf(" %s", dp->name->string);
		}
	}
	(void) printf("\n");
	print_deps(target, line);
#ifdef SUNOS4_AND_AFTER
	print_more_deps(target, init);
	print_more_deps(target, done);
	if (target_variants) {
#else
	print_more_deps(target, cached_names.init);
	print_more_deps(target, cached_names.done);
	if (is_true(flag.target_variants)) {
#endif
		print_forest(target);
	}
}

/*
 *	print_more_deps(target, name)
 *
 *	Print some special dependencies.
 *	These are the dependencies for the .INIT and .DONE targets.
 *
 *	Parameters:
 *		target		Target built during make run
 *		name		Special target to print dependencies for
 *
 *	Global variables used:
 */
static void
print_more_deps(target, name)
	Name		target;
	Name		name;
{
	Property	line;
	register Dependency	dependencies;

	line = get_prop(name->prop, line_prop);
	if (line != NULL && line->body.line.dependencies != NULL) {
		(void) printf("%s:\t", target->string);
		print_deplist(line->body.line.dependencies);
		(void) printf("\n");
		for (dependencies= line->body.line.dependencies;
		     dependencies != NULL;
		     dependencies= dependencies->next) {
	                 print_deps(dependencies->name,
				 get_prop(dependencies->name->prop, line_prop));
		}
	}
}

/*
 *	print_deps(target, line, go_recursive)
 *
 *	Print a regular dependency list.  Append to this information which
 *	indicates whether or not the target is recursive.
 *
 *	Parameters:
 *		target		target to print dependencies for
 *		line		We get the dependency list from here
 *		go_recursive	Should we show all dependencies recursively?
 *
 *	Global variables used:
 *		recursive_name	The Name ".RECURSIVE", printed
 */
static void
print_deps(target, line)
	register Name		target;
	register Property	line;
{
	register Dependency	dep;
	register Property	recursive;

#ifdef SUNOS4_AND_AFTER
	if (target->dependency_printed) {
#else
	if (is_true(target->dependency_printed)) {
#endif
		return;
	}
	target->dependency_printed= true;

	/* only print entries that are actually derived and are not leaf
	 * files and are not the result of sccs get.
	 */
	if (should_print_dep(line)) {
#ifdef NSE
		nse_check_no_deps_no_rule(target, line, line);
#endif
		print_filename(target);
	    	(void)printf(":\t");
	    	print_deplist(line->body.line.dependencies);
		print_rec_info(target);
	   	(void)printf("\n");
	 	for (dep= line->body.line.dependencies; dep != NULL;
	            dep= dep->next) {
	                print_deps(dep->name,
				 get_prop(dep->name->prop, line_prop));
		}
	}
}

/*
 * Given a dependency print it and all its siblings.
 */
static void
print_deplist(head)
	Dependency	head;
{
	Dependency	dp;

	for (dp = head; dp != NULL; dp = dp->next) {
		putchar(' ');
		print_filename(dp->name);
	}
}

/*
 * Print the name of a file for the -P option.
 * If the file is a directory put on a trailing slash.
 */
static void
print_filename(name)
	Name		name;
{
	(void) printf("%s", name->string);
	if (name->stat.is_dir) {
		putchar('/');
	}
}

/*
 *	should_print_dep(line)
 *
 *	Test if we should print the dependencies of this target.
 *	The line must exist and either have children dependencies
 *	or have a command that is not an SCCS command.
 *
 *	Return value:
 *				true if the dependencies should be printed
 *
 *	Parameters:
 *		line		We get the dependency list from here
 *
 *	Global variables used:
 */
static Boolean
should_print_dep(line)
	Property	line;
{
	if (line == NULL) {
		return false;
	}
	if (line->body.line.dependencies != NULL) {
		return true;
	}
#ifdef SUNOS4_AND_AFTER
	if (line->body.line.sccs_command) {
#else
	if (is_true(line->body.line.sccs_command)) {
#endif
		return false;
	}
	return true;
}

/*
 * Print out the root nodes of all the dependency trees
 * in this makefile.
 */
static void
print_forest(target)
	Name		target;
{
	Name		np;
	Property	line;
	int		n;

#ifdef SUNOS4_AND_AFTER
	for (n= hashsize - 1; n >= 0; n--) {
#else
 	for (n= HASHSIZE - 1; n >= 0; n--) {
#endif
		for (np= hashtab[n]; np != NULL; np= np->next) {
#ifdef SUNOS4_AND_AFTER
			if (np->is_target && !np->has_parent && np != target) {
#else
			if (is_true(np->is_target) && 
			    is_false(np->has_parent) &&
			    np != target) {
#endif
				(void) doname_check(np, true, false, false);
				line = get_prop(np->prop, line_prop);
				printf("-\n");
				print_deps(np, line);
			}
		}
	}
}

#ifndef SUNOS4_AND_AFTER
printdesc()
{
	register int		n;
	register Name		p;
	register Property	prop;
	register Dependency	dep;
	register Cmd_line	rule;
	Percent			percent;

	/* Default target */
	if (default_target_to_build != NULL) {
		print_rule(default_target_to_build);
		default_target_to_build->dependency_printed= true;
	};
	(void)printf("\n");

	/* .AR_REPLACE */
	if (ar_replace_rule != NULL) {
		(void)printf("%s:\n", cached_names.ar_replace->string);
		for (rule= ar_replace_rule; rule != NULL; rule= rule->next)
			(void)printf("\t%s\n", rule->command_line->string);
	};

	/* .DEFAULT */
	if (default_rule != NULL) {
		(void)printf("%s:\n", cached_names.default_rule->string);
		for (rule= default_rule; rule != NULL; rule= rule->next)
			(void)printf("\t%s\n", rule->command_line->string);
	};

	/* .IGNORE */
	if (is_true(flag.ignore_errors))
		(void)printf("%s:\n", cached_names.ignore->string);

	/* .KEEP_STATE: */
	if (is_true(flag.keep_state))
		(void)printf("%s:\n\n", cached_names.dot_keep_state->string);

	/* .PRECIOUS */
	(void)printf("%s: ", cached_names.precious->string);
	for (n= HASHSIZE - 1; n >= 0; n--)
		for (p= hashtab[n]; p != NULL; p= p->next)
			if (is_true(p->stat.is_precious))
				(void)printf("%s ", p->string);
	(void)printf("\n");

	/* .SCCS_GET */
	if (sccs_get_rule != NULL) {
		(void)printf("%s:\n", cached_names.sccs_get->string);
		for (rule= sccs_get_rule; rule != NULL; rule= rule->next)
			(void)printf("\t%s\n", rule->command_line->string);
	};

	/* .SILENT */
	if (is_true(flag.silent))
		(void)printf("%s:\n", cached_names.silent->string);

	/* .SUFFIXES: */
	(void)printf("%s: ", cached_names.suffixes->string);
	for (dep= suffixes; dep != NULL; dep= dep->next) {
		(void)printf("%s ", dep->name->string);
		build_suffix_list(dep->name);
	};
	(void)printf("\n\n");

	/* % rules */
	for (percent= percent_list; percent != NULL; percent= percent->next) {
		(void)printf("%s%%%s:\t%s%%%s\n",
			     percent->target_prefix->string,
			     percent->target_suffix->string,
			     percent->source_prefix->string,
			     percent->source_suffix->string);
		for (rule= percent->command_template; rule != NULL; rule= rule->next)
			(void)printf("\t%s\n", rule->command_line->string);
	};

	/* Suffix rules */
	for (n= HASHSIZE - 1; n >= 0; n--)
		for (p= hashtab[n]; p != NULL; p= p->next)
			if (is_false(p->dependency_printed) && (p->string[0] == PERIOD)) {
				print_rule(p);
				p->dependency_printed= true;
			};

	/* Macro assignments */
	for (n= HASHSIZE - 1; n >= 0; n--)
		for (p= hashtab[n]; p != NULL; p= p->next)
			if (((prop= get_prop(p->prop, macro_prop)) != NULL) &&
			    (prop->body.macro.value != NULL)) {
				(void)printf("%s", p->string);
				print_value(prop->body.macro.value,
					    prop->body.macro.daemon);
			};
	(void)printf("\n");

	/* Delays */
	for (n= HASHSIZE - 1; n >= 0; n--)
		for (p= hashtab[n]; p != NULL; p= p->next)
			for (prop= get_prop(p->prop, conditional_prop);
			     prop != NULL;
			     prop= get_prop(prop->next, conditional_prop)) {
				(void)printf("%s := %s",
					     p->string,
					     prop->body.conditional.name->string);
				print_value(prop->body.conditional.value, no_daemon);
			};
	(void)printf("\n");

	/* All other dependencies */
	for (n= HASHSIZE - 1; n >= 0; n--)
		for (p= hashtab[n]; p != NULL; p= p->next)
			if (is_false(p->dependency_printed) && (p->colons != no_colon))
				print_rule(p);
	(void)printf("\n");
	exit(0);
}
#endif

/*
 *	This is a set  of routines for dumping the internal make state
 *	Used for the -p option
 */
void
print_value(value, daemon)
	register Name		value;
#ifdef SUNOS4_AND_AFTER
        Daemon			daemon;
#else
	enum daemon		daemon;
#endif
{
	Chain			cp;

	if (value == NULL)
		(void)printf("=\n");
	else
		switch (daemon) {
		    case no_daemon:
			(void)printf("= %s\n", value->string);
			break;
		    case chain_daemon:
			for (cp= (Chain) value; cp != NULL; cp= cp->next)
				(void)printf(cp->next == NULL ? "%s" : "%s ",
					cp->name->string);
			(void)printf("\n");
			break;
		};
}

static void
print_rule(target)
	register Name		target;
{
	register Cmd_line	rule;
	register Property	line;

	if (((line= get_prop(target->prop, line_prop)) == NULL) ||
	    ((line->body.line.command_template == NULL) &&
	     (line->body.line.dependencies == NULL)))
		return;
	print_dependencies(target, line);
	for (rule= line->body.line.command_template; rule != NULL; rule= rule->next)
		(void)printf("\t%s\n", rule->command_line->string);
}


/* 
 *  If target is recursive,  print the following to standard out:
 *	.RECURSIVE subdir targ Makefile
 */
static void
print_rec_info(target)
	Name	target;
{
	Recursive_make	rp;
	char		*buffer;
	char		*dollar;
	char		*colon;

	report_recursive_init();

	rp = find_recursive_target(target);

	if (rp) {
		/* 
		 * if found,  print starting with the space after the ':'
		 */
		colon = strchr(rp->oldline, (int) colon_char);
		(void) printf("%s", colon + 1 );
	}
}
		
