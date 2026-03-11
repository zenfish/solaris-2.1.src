#ifndef lint
static char sccsid[]= "@(#)doname.c 1.75 88/01/20 Copyr 1986 Sun Micro";
#endif lint

/*
 *	Copyright (c) 1986 by Sun Microsystems, Inc	[Remotely from S5R2]
 */

#include "defs.h"
#include "funny.h"
#include <sys/file.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <sys/signal.h>
#include <errno.h>
#include <ctype.h>
#include <string.h>
#ifdef PARALLEL
#include <sys/stat.h>
#include <sys/dk.h>
#include <rpc/rpc.h>
#include <rpcsvc/rstat.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#endif

static	Boolean	command_lines_differ();
static	Boolean	any_hardchars();
static	char	*compress();

/*
 *	dynamic_dependencies() checks if any dependency contains a macro ref
 *	If so, it replaces the dependency with the expanded version.
 *	Here, "$@" gets translated to target->string. That is
 *	the current name on the left of the colon in the
 *	makefile.  Thus,
 *		xyz:	s.$@.c
 *	translates into
 *		xyz:	s.xyz.c
 *
 *	Also, "$(@F)" translates to the same thing without a preceeding
 *	directory path (if one exists).
 *	Note, to enter "$@" on a dependency line in a makefile
 *	"$$@" must be typed. This is because make expands
 *	macros in dependency lists upon reading them.
 *	dynamic_dependencies() also expands file wildcards.
 *	If there are any Shell meta characters in the name,
 *	search the directory, and replace the dependency
 *	with the set of files the pattern matches
 */
static void
dynamic_dependencies(target)
	Name			target;
{
	char			pattern[MAXPATHLEN];
	register char		*p;
	Property		line;
	register Dependency	dependency;
	register Dependency	*remove;
	String			string;
	char			buffer[MAXPATHLEN];
	register Boolean	set_at= false;
	register char		*start;
	Dependency		new_depe;
	register Boolean	reuse_cell;
	Dependency		first_member;
	Name			directory;
	Name			lib;
	Name			member;
	Property		prop;
	Name			true_target= target;
	char			parenright;
	char			parenleft;
	char			*library;

	target->has_depe_list_expanded= true;
	if ((line= get_prop(target->prop, line_prop)) == NULL)
		return;
	/* If the target is constructed from a "::" target we consider that */
	if (target->has_target_prop)
		true_target= get_prop(target->prop, target_prop)->body.target.target;
	/* Scan all dependencies and process the ones that contain "$" chars */
	for (dependency= line->body.line.dependencies;
	     dependency != NULL;
	     dependency= dependency->next) {
		if (is_false(dependency->name->dollar))
			continue;
		/* The make macro $@ is bound to the target name once per */
		/* invocation of dynamic_dependencies() */
		if (is_false(set_at)) {
			(void)setvar(cached_names.c_at, true_target, false);
			set_at= true;
		};
		/* Expand this dependency string */
		init_string_from_stack(string, buffer);
		expand_value(dependency->name, &string, false);
		/* Remove the cell (later) if the macro was empty */
		if (strlen(string.buffer.start) == 0) {
			dependency->name= NULL;
		}
		/* Scan the expanded string. It could contain whitespace */
		/* which mean it expands to several dependencies */
		start= string.buffer.start;
		while (isspace(*start))
			start++;
		first_member= NULL;
		/* We use the original dependency cell for the first */
		/* dependency from the expansion */
		reuse_cell= true;
		/* We also have to deal with dependencies that expand to */
		/* lib.a(members) notation */
		for (p= start; *p != NUL; p++)
		    if ((*p == PARENLEFT) || (*p == BRACELEFT)) {
			lib= getname(start, p - start);
			if (*p == BRACELEFT) {
				lib->member_class= new_member;
				parenleft= BRACELEFT;
				parenright= BRACERIGHT;
			} else {
				lib->member_class= old_member;
				parenleft= PARENLEFT;
				parenright= PARENRIGHT;
			};
			first_member= dependency;
			start= p + 1;
			break;
		    };
		do {
		    /* First skip whitespace */
		    for (p= start; *p != NUL; p++)
			if ((*p == NUL) || isspace(*p) || (*p == PARENRIGHT) || (*p == BRACERIGHT))
				break;
		    /* Enter dependency from expansion if there is one */
		    if (p != start) {
			/* Create new dependency cell if this is not */
			/* the first dependency picked from the */
			/* expansion */
			if (is_false(reuse_cell)) {
				new_depe= alloc(Dependency);
				new_depe->next= dependency->next;
				new_depe->automatic= false;
				new_depe->stale= false;
				new_depe->built= false;
				dependency->next= new_depe;
				dependency= new_depe;
			};
			reuse_cell= false;
			/* Internalize the dependency name */
			dependency->name= getname(start, p - start);
			if ((debug_level > 0) && (first_member == NULL))
				(void)printf("%*sDynamic dependency `%s' for target `%s'\n",
					     BLANKS,
					     dependency->name->string,
					     true_target->string);
			for (start= p; isspace(*start); start++);
			p= start;
		    };
		} while ((*p != NUL) && (*p != PARENRIGHT) && (*p != BRACERIGHT));
		/* If the expansion was of lib.a(members) format we now enter */
		/* the proper member cells */
		if (first_member != NULL)
		    /* Scan the new dependencies and transform them from */
		    /* "foo" to "lib.a(foo)" */
		    for (; 1; first_member= first_member->next) {
			/* Build "lib.a(foo)" name */
			init_string_from_stack(string, buffer);
			append_string(lib->string, &string, (int)lib->hash.length);
			append_char(parenleft, &string);
			append_string(first_member->name->string, &string, FIND_LENGTH);
			append_char(parenright, &string);
			member= first_member->name;
			/* Replace "foo" with "lib.a(foo)" */
			first_member->name= getname(string.buffer.start, FIND_LENGTH);
			if (is_true(string.free_after_use))
				Free(string.buffer.start);
			if (debug_level > 0)
				(void)printf("%*sDynamic dependency `%s' for target `%s'\n",
					     BLANKS,
					     first_member->name->string,
					     true_target->string);
			first_member->name->member_class= lib->member_class;
			/* Add member property to member */
			prop= maybe_append_prop(first_member->name, member_prop);
			prop->body.member.library= lib;
			prop->body.member.entry= NULL;
			prop->body.member.member= member;
			if (first_member == dependency)
				break;
		    };
	};
	/* Then scan all the dependencies again. This time we want to expand */
	/* shell file wildcards */
	for (remove= &line->body.line.dependencies, dependency= *remove;
	     dependency != NULL;
	     dependency= *remove) {
	    if (dependency->name == NULL) {
		    dependency= *remove= (*remove)->next;
		    continue;
	    }
	    /* If dependency name string contains shell wildcards replace */
	    /* the name with the expansion */
	    if (is_true(dependency->name->wildcard)) {
#ifdef NSE
		nse_wildcard(target->string, dependency->name->string);
#endif
		if ((start= index(dependency->name->string, PARENLEFT)) != NULL) {
			/* lib(*) type pattern */
			library= buffer;
			(void)strncpy(buffer, dependency->name->string, start-dependency->name->string);
			buffer[start-dependency->name->string]= NUL;
			(void)strncpy(pattern,
				      start+1,
				      (int)(dependency->name->hash.length-(start-dependency->name->string)-2));
			pattern[dependency->name->hash.length-(start-dependency->name->string)-2]= NUL;
		} else {
			library= NULL;
			(void)strncpy(pattern,
				      dependency->name->string,
				      (int)dependency->name->hash.length);
			pattern[dependency->name->hash.length]= NUL;
		};
		if ((start= rindex(pattern, SLASH)) == NULL) {
			directory= cached_names.dot;
			p= pattern;
		} else {
			directory= getname(pattern, start-pattern);
			p= start+1;
		};
		/* The expansion is handled by the read_dir() routine */
		if (read_dir(directory, p, line, library))
			*remove= (*remove)->next;
		else
			remove= &dependency->next;
	    } else
		remove= &dependency->next;
        }

	/* Then unbind $@ */
	(void)setvar(cached_names.c_at, (Name) NULL, false);
}

/*
 *	dependency_exists() returns true if the target exists in the
 *	dependency list of the line.
 */
Boolean
dependency_exists(target, line)
Name target;
Property line;
{
	Dependency dp;

	if (line == NULL)
		return(false);
	for (dp= line->body.line.dependencies; dp != NULL; dp= dp->next)
		if (dp->name == target)
			return(true);
	return(false);
}

/*
 *	find_percent_rule() tries to find a rule from the list of wildcard
 *	matched rules.
 *	It scans the list attempting to match the target.
 *	For each target match it checks if the corresponding source exists.
 *	If it does the match is returned.
 *	The percent_list is built at makefile read time.
 *	Each percent rule get one entry on the list.
 */
static Doname
find_percent_rule(target, command)
	register Name		target;
	Property		*command;
{
	register Percent	pat_list;
	String			source_string;
	char			buffer[STRING_BUFFER_LENGTH];
	register Name		source;
	register Property	line;
	Name			true_target= target;
	register int		prefix_length;
	register int		suffix_length;
	Doname			result;

	/* If the target is constructed for a "::" target we consider that */
	if (target->has_target_prop)
		true_target= get_prop(target->prop, target_prop)->body.target.target;
	if (debug_level > 1)
		(void)printf("%*sLooking for %% rule for %s\n",
			     BLANKS, true_target->string);
	for (pat_list= percent_list;
	     pat_list != NULL;
	     pat_list= pat_list->next) {
		/* Avoid infinite recursion when expanding patterns */
		if (pat_list->being_expanded == true)
			continue;
		/* Compare the target name with the head/tail of pattern */
		/* If the pattern head/tail refs macros they are expanded */
		if (is_false(pat_list->target_prefix->dollar)) {
			if (!is_equaln(true_target->string,
				       pat_list->target_prefix->string,
				       prefix_length= (int)pat_list->target_prefix->hash.length))
				continue;
		} else {
			init_string_from_stack(source_string, buffer);
			expand_value(pat_list->target_prefix, &source_string,
			    false);
			if (!is_equaln(true_target->string,
				       source_string.buffer.start,
				       prefix_length= source_string.text.p-source_string.buffer.start))
				continue;
		};
		if (is_false(pat_list->target_suffix->dollar)) {
			suffix_length= pat_list->target_suffix->hash.length;
			if (!is_equal(true_target->string + true_target->hash.length -
						pat_list->target_suffix->hash.length,
				      pat_list->target_suffix->string))
				continue;
		} else {
			init_string_from_stack(source_string, buffer);
			expand_value(pat_list->target_suffix, &source_string,
			    false);
			if (!is_equal(true_target->string + true_target->hash.length -
						(suffix_length= source_string.text.p-source_string.buffer.start),
				      source_string.buffer.start))
				continue;
		};
		/* The rule matched the target. Construct the source name as */
		/* "source head" + "target body" + "source tail" */
		init_string_from_stack(source_string, buffer);
		if (is_false(pat_list->source_prefix->dollar))
			append_string(pat_list->source_prefix->string,
				      &source_string,
				      (int)pat_list->source_prefix->hash.length);
		else
			expand_value(pat_list->source_prefix, &source_string,
			    false);
		if (is_true(pat_list->source_percent))
			append_string(true_target->string + prefix_length,
				      &source_string,
				      (int)(true_target->hash.length - prefix_length - suffix_length));
		if (is_false(pat_list->source_suffix->dollar))
			append_string(pat_list->source_suffix->string,
				      &source_string,
				      (int)pat_list->source_suffix->hash.length);
		else
			expand_value(pat_list->source_suffix, &source_string,
			    false);
		/* Internalize the synthesized source name */
		source= getname(source_string.buffer.start, FIND_LENGTH);
		if (is_true(source_string.free_after_use))
			Free(source_string.buffer.start);
		if (debug_level > 1)
			(void)printf("%*sTrying %s\n", BLANKS, source->string);
		/* Try to build the source */
		pat_list->being_expanded= true;
		line= get_prop(target->prop, line_prop);
		if (is_true(dependency_exists(source, line)))
			result = source->state;
		else {
#ifdef NSE
			nse_check_derived_src(target, source->string, 
			    pat_list->command_template);
#endif
			result = doname(source, true, true);
		}
		switch (result) {
		    case build_dont_know:
			/* If make cant figure out how to build the source we */
			/* just try the next percent rule */
			pat_list->being_expanded= false;
			if (source->stat.time == FILE_DOESNT_EXIST)
				continue;
#ifdef PARALLEL
		    case build_running:
			pat_list->being_expanded= false;
			enter_dependency(maybe_append_prop(target, line_prop),
					 source,
					 false);
			return(build_running);
#endif
		    case build_ok:
			/* If we managed to build the source this rule is a match */
			break;
		    case build_failed:
			/* If the build of the source failed we give up */
			/* looking for a percent rule and propagate the error */
			pat_list->being_expanded= false;
			return(build_failed);
		};
		/* We matched the rule since the source exists */
		/* Now make sure "%.o: %.c" behaves the same as "foo.o: foo.c" */
		/* by saying that the target we matched has been mentioned in the makefile */
		if (true_target->colons == no_colon)
			true_target->colons= one_colon;
		pat_list->being_expanded= false;
		if (debug_level > 1)
			(void)printf("%*sMatched %s: %s from %s%%%s: %s%s%s\n",
				     BLANKS,
				     true_target->string,
				     source->string,
				     pat_list->target_prefix->string,
				     pat_list->target_suffix->string,
				     pat_list->source_prefix->string,
				     is_true(pat_list->source_percent) ? "%":"",
				     pat_list->source_suffix->string);
/* Since it is possible that the same target is built several times during the make run */
/* we have to patch the target with all information we found here */
/* Thus the target will have an explicit rule the next time around */
/* Enter the synthesized source as a dependency for the target in case the target is built again */
		line= maybe_append_prop(target, line_prop);
		*command= line;
		if ((source->stat.time > (*command)->body.line.dependency_time) &&
		    (debug_level > 1))
			(void)printf("%*sDate(%s)=%s Date-dependencies(%s)=%s\n",
				     BLANKS,
				     source->string,
				     time_to_string(source->stat.time),
				     true_target->string,
				     time_to_string((*command)->body.line.dependency_time));
		/* Determine if this new dependency make the target out of date */
		(*command)->body.line.dependency_time=
			max((*command)->body.line.dependency_time, source->stat.time);
		if (out_of_date(true_target->stat.time,
				(*command)->body.line.dependency_time)) {
			line->body.line.is_out_of_date= true;
			if (debug_level > 0)
				(void)printf("%*sBuilding %s using percent rule for %s%%%s: %s%s%s because it is out of date relative to %s\n",
					     BLANKS,
					     true_target->string,
					     pat_list->target_prefix->string,
					     pat_list->target_suffix->string,
					     pat_list->source_prefix->string,
					     is_true(pat_list->source_percent) ? "%":"",
					     pat_list->source_suffix->string,
					     source->string);
		};
		/* And stuff the rule we found as an explicit rule for target */
		line->body.line.sccs_command= false;
		line->body.line.target= true_target;
		if (line->body.line.command_template == NULL) {
			line->body.line.command_template= pat_list->command_template;
			enter_dependency(line, source, false);
			/* Also make sure the rule is build with $* and $< bound */
			/* $* is bound to the stuff that matched the "%" */
			line->body.line.star=
				getname(true_target->string + prefix_length,
					(int)(true_target->hash.length - prefix_length - suffix_length));
			line->body.line.less= source;
			line->body.line.percent= NULL;
		};
		return(build_ok);
	};
	/* This return is taken if no percent rule was found for the target */
	return(build_dont_know);
}

/*
 *	read_directory() reads the directory the specified file lives in.
 */
static void
read_directory_of_file(file)
	register Name		file;
{
	register Name		directory= cached_names.dot;
	register char		*p= rindex(file->string, SLASH);
	register int		length= p - file->string;

	/* If the filename contains a "/" we have to extract the path */
	/* Else the path defaults to "." */
	if (p != NULL) {
		/* Check a few popular directories first to possibly save time */
		/* Compare string length first to gain speed */
		if ((cached_names.usr_include->hash.length == length) &&
		    is_equaln(cached_names.usr_include->string, file->string, length))
			directory= cached_names.usr_include;
		else if ((cached_names.usr_include_sys->hash.length == length) &&
			 is_equaln(cached_names.usr_include_sys->string, file->string, length))
			directory= cached_names.usr_include_sys;
		else
			directory= getname(file->string, length);
	};
	(void)read_dir(directory, (char *)NULL, (Property)NULL, (char *)NULL);
}

/*
 *	doname_check() will call doname() and then inspect the return value
 */
Doname
doname_check(target, do_get, implicit, automatic)
	register Name		target;
	register Boolean	do_get;
	register Boolean	implicit;
	register Boolean	automatic;
{
	(void)fflush(stdout);
	switch (doname(target, do_get, implicit)) {
	    case build_ok:
		return(build_ok);
#ifdef PARALLEL
	    case build_running:
		return(build_running);
#endif
	    case build_failed:
		if (is_false(flag.interactive) && is_false(flag.continue_after_error))
			fatal("Target `%s' not remade because of errors",
			      target->string);
		build_failed_seen = true;
		return(build_failed);
	    case build_dont_know:
		if (is_true(flag.interactive)) {
			(void)printf("Don't know how to make `%s'\n",
				     target->string);
			return(build_failed);
		};
		/* If we cant figure out how to build an automatic (hidden) */
		/* dependency we just ignore it. We later declare the target */
		/* to be out of date just in case something changed */
		/* Also don't complain if just reporting the dependencies */
		/* and not building anything. */
		if (is_true(automatic) || is_true(flag.report_dependencies))
			return(build_dont_know);
		if (is_true(flag.continue_after_error)) {
			warning("Don't know how to make target `%s'",
				target->string);
			build_failed_seen = true;
			return(build_failed);
		};
		fatal("Don't know how to make target `%s'", target->string);
		break;
	};
#ifdef lint
	return(build_failed);
#endif
}

/*
 *	build_suffix_list() scans the .SUFFIXES list and figures out
 *	which suffixes this target can be derived from.
 *	The target itself is not know here, we just know the suffix of the target.
 *	For each suffix on the list the target can be derived iff
 *	a rule exists for the name "<suffix-on-list><target-suffix>".
 *	A list of all possible building suffixes is built, with the rule for each,
 *	and tacked to the target suffix nameblock.
 */
void
build_suffix_list(target_suffix)
	register Name		target_suffix;
{
	register Dependency	source_suffix;
	char			rule_name[MAXPATHLEN];
	register Property	line;
	register Property	suffix;
	Name			rule;

	/* If this is before default.mk has been read we just return to try */
	/* again later */
	if ((suffixes == NULL) || is_false(working_on_targets))
		return;
	if (debug_level > 1)
		(void)printf("%*sbuild_suffix_list(%s) ",
			     BLANKS, target_suffix->string);
	/* Mark the target suffix saying we cashed its list */
	target_suffix->has_read_suffixes= true;
	/* Scan the .SUFFIXES list */
	for (source_suffix= suffixes;
	     source_suffix != NULL;
	     source_suffix= source_suffix->next) {
		/* Build the name "<suffix-on-list><target-suffix>" */
		/* (a popular one would be ".c.o") */
		(void)strncpy(rule_name,
			      source_suffix->name->string,
			      (int)source_suffix->name->hash.length);
		(void)strncpy(rule_name + source_suffix->name->hash.length,
			      target_suffix->string,
			      (int)target_suffix->hash.length);
		/* Check if that name has a rule, if not it cannot match any */
		/* implicit rule scan and is ignored */
		/* The getname() call only check for presence, it will not */
		/* enter the name if it is not defined */
		if (((rule= getname_fn(rule_name,
				       (int)(source_suffix->name->hash.length +
						target_suffix->hash.length),
					DONT_ENTER)) != NULL) &&
		    ((line= get_prop(rule->prop, line_prop)) != NULL)) {
			if (debug_level > 1)
				(void)printf("%s ", rule->string);
			/* This makes it possible to quickly determine it it */
			/* will pay to look for a suffix property */
			target_suffix->has_suffixes= true;
			/* Add the suffix property to the target suffix and */
			/* save the rule with it */
			/* All information the implicit rule scanner need is */
			/* save in the suffix property */
			suffix= append_prop(target_suffix, suffix_prop);
			suffix->body.suffix.suffix= source_suffix->name;
			suffix->body.suffix.command_template=
				line->body.line.command_template;
		};
	};
	if (debug_level > 1)
		(void)printf("\n");
}

/*
 *	find_suffix_rule() does the lookup for single and double suffix rules.
 *	It calls build_suffix_list() to build the list of possible suffixes
 *	for the given target.
 *	It then scans the list to find the first possible source file that exists.
 *	This is done by concatenating the body of the target name (target name less target
 *	suffix) and the source suffix and checking if the resulting file exists.
 */
static Doname
find_suffix_rule(target, target_body, target_suffix, command)
	Name			target;
	Name			target_body;
	Name			target_suffix;
	Property		*command;
{
	register Name		source;
	register Property	source_suffix;
	char			sourcename[MAXPATHLEN];
	register char		*put_suffix;
	register Property	line;
	Name			true_target= target;
	Doname			result;

	/* If the target is a constructed one for a "::" target we need to */
	/* consider that */
	if (target->has_target_prop)
		true_target= get_prop(target->prop, target_prop)->body.target.target;
	if (debug_level > 1)
		(void)printf("%*sfind_suffix_rule(%s,%s,%s)\n",
			     BLANKS,
			     true_target->string,
			     target_body->string,
			     target_suffix->string);
	if ((true_target->suffix_scan_done == true) && (*command == NULL))
		return(build_ok);
	true_target->suffix_scan_done= true;
	/* Enter all names from the directory where the target lives as files */
	/* in makes sense */
	/* This will make finding the synthesized source possible */
	read_directory_of_file(target_body);
	/* Cache the suffixes for this target suffix if not done */
	if (is_false(target_suffix->has_read_suffixes))
		build_suffix_list(target_suffix);
	/* Preload the sourcename vector with the head of the target name */
	(void)strncpy(sourcename,
		      target_body->string,
		      (int)target_body->hash.length);
	put_suffix= sourcename + target_body->hash.length;
	/* Scan the suffix list for the target if one exists */
	if (is_true(target_suffix->has_suffixes))
		for (source_suffix= get_prop(target_suffix->prop, suffix_prop);
		     source_suffix != NULL;
		     source_suffix= get_prop(source_suffix->next, suffix_prop)) {
			/* Build the synthesized source name */
			(void)strncpy(put_suffix,
				      source_suffix->body.suffix.suffix->string,
				      (int)source_suffix->body.suffix.suffix->hash.length);
			put_suffix[source_suffix->body.suffix.suffix->hash.length]= NUL;
			if (debug_level > 1)
				(void)printf("%*sTrying %s\n",
					     BLANKS, sourcename);
			source= getname(sourcename, FIND_LENGTH);
			/* If the synth source file is not registered as a file */
			/* this source suffix did not match */
			if (is_false(source->stat.is_file))
				continue;
			/* The synth source is a file. Make sure it is up to date */
			line= get_prop(target->prop, line_prop);
			if (is_true(dependency_exists(source, line)))
				result = source->state;
			else {
#ifdef NSE
				nse_check_derived_src(target, source->string,
				   source_suffix->body.suffix.command_template);
#endif
				result = doname(source,
						source_suffix->body.suffix.suffix->with_squiggle,
						true);
			}
			switch (result) {
			    case build_dont_know:
				/* If we still cant build the synth source this */
				/* rule is not a match, try the next one */
				if (source->stat.time == FILE_DOESNT_EXIST)
					continue;
#ifdef PARALLEL
			    case build_running:
				true_target->suffix_scan_done= false;
				enter_dependency(maybe_append_prop(target, line_prop),
						 source, false);
				return(build_running);
#endif
			    case build_ok:
				break;
			    case build_failed:
				return(build_failed);
			};
			if (debug_level > 1)
				(void)printf("%*sFound %s\n", BLANKS, sourcename);
			if (is_true(source->depends_on_conditional))
				target->depends_on_conditional= true;
/* Since it is possible that the same target is built several times during the make run */
/* we have to patch the target with all information we found here */
/* Thus the target will have an explicit rule the next time around */
			line= maybe_append_prop(target, line_prop);
			if (*command == NULL)
				*command= line;
			if ((source->stat.time > (*command)->body.line.dependency_time) &&
			    (debug_level > 1))
				(void)printf("%*sDate(%s)=%s Date-dependencies(%s)=%s\n",
					     BLANKS,
					     source->string,
					     time_to_string(source->stat.time),
					     true_target->string,
					     time_to_string((*command)->body.line.dependency_time));
			/* Determine if this new dependency made the target out of date */
			(*command)->body.line.dependency_time=
				max((*command)->body.line.dependency_time,
				    source->stat.time);
			if (out_of_date(target->stat.time,
					(*command)->body.line.dependency_time)) {
			    line->body.line.is_out_of_date= true;
			    if (debug_level > 0)
				(void)printf("%*sBuilding %s using suffix rule for %s%s because it is out of date relative to %s\n",
					     BLANKS,
					     true_target->string,
					     source_suffix->body.suffix.suffix->string,
					     target_suffix->string, source->string);
			};
			/* Add the implicit rule as the targets explicit rule
			 * if none actually given and register dependency.
			 * the time checking above really should be conditional
			 * on actual use of implicit rule as well
			 */
			line->body.line.sccs_command= false;
			if (line->body.line.command_template == NULL) {
				line->body.line.command_template=
					source_suffix->body.suffix.command_template;
			}
			enter_dependency(line, source, false);
			line->body.line.target= true_target;
			/* Also make sure the rule is build with $* and $< bound properly */
			line->body.line.star= target_body;
			line->body.line.less= source;
			line->body.line.percent= NULL;
			if (line->body.line.query == NULL) {
				line->body.line.query= alloc(Chain);
				line->body.line.query->next= NULL;
				line->body.line.query->name= line->body.line.less;
			} else {
				Chain ch = line->body.line.query;

				for (; ch->next != NULL; ch = ch->next);
				ch->next = alloc(Chain);
				ch->next->next= NULL;
				ch->next->name= line->body.line.less;
			}
			return(build_ok);
		};
	/* Return here in case no rule matched the target */
	return(build_dont_know);
}

/*
 *	find_ar_suffix_rule() scans the .SUFFIXES list and tries
 *	to find a suffix on it that matches the tail of the target member name.
 *	If it finds a matching suffix it calls find_suffix_rule() to find
 *	a rule for the target using the suffix ".a".
 */
static Doname
find_ar_suffix_rule(target, true_target, command)
	register Name		target;
	Name			true_target;
	Property		*command;
{
	register Dependency	suffix;
	register int		suffix_length;
	register int		target_end;
	register char		*cap;
	register char		*cbp;
	Property		line;
	Name			body;

	/* We compare the tail of the target name with the suffixes from .SUFFIXES */
	target_end= (int)true_target->string + true_target->hash.length;
	if (debug_level > 1)
		(void)printf("%*sfind_ar_suffix_rule(%s)\n",
			     BLANKS, true_target->string);
	/* Scan the .SUFFIXES list to see if the target matches any of those suffixes */
	for (suffix= suffixes; suffix != NULL; suffix= suffix->next) {
		/* Compare one suffix */
		suffix_length= suffix->name->hash.length;
		compare_string(suffix->name->string,
			       (char *)(target_end - suffix_length),
			       suffix_length,
			       not_this_one,
			       cap, cbp);
		/* The target tail matched a suffix from the .SUFFIXES list. */
		/* Now check for a rule to match. */
		target->suffix_scan_done = false;
		switch (find_suffix_rule(target,
					 body= getname(true_target->string,
						       (int)(true_target->hash.length -
							     suffix_length)),
					 cached_names.dot_a,
					 command)) {
		  case build_ok:
		    line= get_prop(target->prop, line_prop);
		    line->body.line.star= body;
		    return(build_ok);
#ifdef PARALLEL
		  case build_running:
		    return(build_running);
#endif
		}
		/* If no rule is found we try the next suffix to see if it */
		/* matched the target tail. And so on. */
		/* Go here if the suffix did not match the target tail */
not_this_one:	;			 
	}
	return(build_dont_know);
}

/*
 *	find_double_suffix_rule() scans the .SUFFIXES list and tries
 *	to find a suffix on it that matches the tail of the target name.
 *	If it finds a matching suffix it calls find_suffix_rule() to find
 *	a rule for the target.
 */
static Doname
find_double_suffix_rule(target, command)
	register Name		target;
	Property		*command;
{
	register Dependency	suffix;
	register int		suffix_length;
	register int		target_end;
	Name			true_target= target;
	register char		*cap;
	register char		*cbp;

	/* If the target is a constructed one for a "::" target we need to */
	/* consider that */
	if (target->has_target_prop)
		true_target= get_prop(target->prop, target_prop)->body.target.target;
	/* We compare the tail of the target name with the suffixes from .SUFFIXES */
	target_end= (int)true_target->string + true_target->hash.length;
	if (debug_level > 1)
		(void)printf("%*sfind_double_suffix_rule(%s)\n",
			     BLANKS, true_target->string);
	/* Scan the .SUFFIXES list to see if the target matches any of those suffixes */
	for (suffix= suffixes; suffix != NULL; suffix= suffix->next) {
		/* Compare one suffix */
		suffix_length= suffix->name->hash.length;
		compare_string(suffix->name->string,
			       (char *)(target_end - suffix_length),
			       suffix_length,
			       not_this_one,
			       cap, cbp);
		/* The target tail matched a suffix from the .SUFFIXES list. */
		/* Now check for a rule to match. */
		switch (find_suffix_rule(target,
					 getname(true_target->string,
						 (int)(true_target->hash.length -
						       suffix_length)),
					 suffix->name,
					 command)) {
		  case build_ok:
		    return(build_ok);
#ifdef PARALLEL
		  case build_running:
		    return(build_running);
#endif
		}
		target->suffix_scan_done= false;
		true_target->suffix_scan_done= false;
		/* If no rule is found we try the next suffix to see if it */
		/* matched the target tail. And so on. */
		/* Go here if the suffix did not match the target tail */
not_this_one:	;			 
	};
	return(build_dont_know);
}

/*
 *	build_command_strings() builds the command string to used when
 *	building a target. If the string is different from the previous one
 *	is_out_of_date is set.
 */
static void
build_command_strings(target, line)
	Name			target;
	register Property	line;
{
	String			command_line;
	register Cmd_line	template= line->body.line.command_template;
	register Cmd_line	*insert= &line->body.line.command_used;
	register Cmd_line	used= *insert;
	char			buffer[STRING_BUFFER_LENGTH];
	char			*start;
	Name			new;
	register Boolean	new_command_longer= false;
	register Boolean	ignore_all_command_dependency= true;
	Property		member;

	/* We have to check if a target depends on conditional macros */
	/* Targets that do must be reprocessed by doname() each time around */
	/* since the macro values used when building the target might have */
	/* changed */
	is_conditional= false;
	/* If we are building a lib.a(member) target $@ should be bound to lib.a */
	if ((target->member_class != not_member) &&
	    ((member= get_prop(target->prop, member_prop)) != NULL))
		target= member->body.member.library;
	/* If we are building a "::" help target $@ should be bound to the real */
	/* target name */
	/* A lib.a(member) target is never :: */
	if (target->has_target_prop)
		target= get_prop(target->prop, target_prop)->body.target.target;
	/* Bind the magic macros that make supplies */
	(void)setvar(cached_names.c_at, target, false);
	(void)setvar(cached_names.star, line->body.line.star, false);
	(void)setvar(cached_names.less, line->body.line.less, false);
	(void)setvar(cached_names.percent, line->body.line.percent, false);
	/* $? is seldom used and it is expensive to build */
	/* so we store the list form and build the string on demand */
	(void)setvar_daemon(cached_names.query,
			    (Name)line->body.line.query,
			    false,
			    chain_daemon);

/* We have two command sequences we need to handle */
/* The old one that we probably read from .make.state */
/* and the new one we are building that will replace the old one */
/* Even when KEEP_STATE is not on we build a new command sequence and store it */
/*  in the line prop. This command sequence is then executed by run_command() */
/* If KEEP_STATE is on it is also later written to .make.state */
/* The routine replaces the old command line by line with the new one trying to reuse Cmd_lines */

	/* If there is no old command_used we have to start creating Cmd_lines */
	/* to keep the new cmd in */
	if (used == NULL) {
		new_command_longer= true;
		*insert= used= alloc(Cmd_line);
		used->next= NULL;
		used->command_line= NULL;
		insert= &used->next;
	};
	/* Run thru the template for the new command and build the expanded new */
	/* command lines */
	for (;
	     template != NULL;
	     template= template->next, insert= &used->next, used= *insert) {
		/* If there is no old command_used Cmd_line we need to create */
		/* one and say that cmd consistency failed */
		if (used == NULL) {
			new_command_longer= true;
			*insert= used= alloc(Cmd_line);
			used->next= NULL;
			used->command_line= cached_names.empty_suffix_name;
		};
		/* Prepare the Cmd_line for the processing */
		/* The command line prefixes "@-=?" are stripped and that */
		/* information is saved in the Cmd_line */
		used->assign= false;
		used->ignore_error= flag.ignore_errors;
		used->silent= flag.silent;
		/* Expand the macros in the command line */
		init_string_from_stack(command_line, buffer);
		make_word_mentioned= false;
		query_mentioned= false;
		expand_value(template->command_line, &command_line, true);
		/* If the macro $(MAKE) is mentioned in the command "make -n" */
		/* runs actually execute the command */
		used->make_refd= make_word_mentioned;
		used->ignore_command_dependency= query_mentioned;
		/* Strip the prefixes */
		start= command_line.buffer.start;
		for (;
		     isspace(*start) || (funny[*start] & COMMAND_PREFIX_FUNNY);
		     start++)
			switch (*start) {
			    case QUESTION:
				used->ignore_command_dependency= true;
				break;
			    case EXCLAM:
				used->ignore_command_dependency= false;
				break;
			    case EQUAL:
				used->assign= true;
				break;
			    case HYPHEN:
				used->ignore_error= true;
				break;
			    case AT:
				if (is_false(flag.do_not_exec_rule))
					used->silent= true;
				break;
			};
		/* If all command lines of the template are prefixed with "?" */
		/* the VIRTUAL_ROOT is not used for cmd consistency checks */
		if (is_false(used->ignore_command_dependency))
			ignore_all_command_dependency= false;
		/* Internalize the expanded and stripped command line */
		new= getname(start, FIND_LENGTH);
		/* Compare it with the old one for command consistency */
		if (command_lines_differ(used->command_line, new)) {
		    if (is_true(flag.keep_state) &&
			is_false(used->ignore_command_dependency)) {
			    if (debug_level > 0)
				if (used->command_line != NULL
				    && *used->command_line->string != '\0')
					(void)printf("%*sBuilding %s because new command \n\t%s\n%*sdifferent from old\n\t%s\n",
						     BLANKS,
						     target->string,
						     new->string,
						     BLANKS,
						     used->command_line->string);
				else
					(void)printf("%*sBuilding %s because new command \n\t%s\n%*sdifferent from empty old command\n",
						     BLANKS,
						     target->string,
						     new->string,
						     BLANKS);
			    command_changed= line->body.line.is_out_of_date= true;
		    };
		    used->command_line= new;
		};
		if (is_true(command_line.free_after_use))
			Free(command_line.buffer.start);
	};
	/* Check if the old command is longer than the new for command consistency */
	if (used != NULL) {
		*insert= NULL;
		if (is_true(flag.keep_state) &&
		    is_false(ignore_all_command_dependency)) {
			if (debug_level > 0)
				(void)printf("%*sBuilding %s because new command shorter than old\n",
					     BLANKS, target->string);
			command_changed= line->body.line.is_out_of_date= true;
		};
	};
	/* Check if the new command is longer than the old command for command */
	/* consistency */
	if (is_true(new_command_longer) &&
	    is_false(ignore_all_command_dependency) &&
	    is_true(flag.keep_state)) {
		if (debug_level > 0)
			(void)printf("%*sBuilding %s because new command longer than old\n",
				     BLANKS, target->string);
		command_changed= line->body.line.is_out_of_date= true;
	};
	/* Unbind the magic macros */
	(void)setvar(cached_names.c_at, (Name) NULL, false);
	(void)setvar(cached_names.star, (Name) NULL, false);
	(void)setvar(cached_names.less, (Name) NULL, false);
	(void)setvar(cached_names.percent, (Name) NULL, false);
	(void)setvar(cached_names.query, (Name) NULL, false);
	if (is_true(is_conditional))
		target->depends_on_conditional= true;
}

/*
 * See if two command lines differ.
 * Try to compress out all meaningless whitespace.
 * This can get tricky.  If either command has any quotes
 * (single, double or back) then no compression is done.
 * Also check for escaped whitespace.  It is common to have
 * escaped newlines but unless there are some quotes then these
 * cannot be meaningful.
 */
static	Boolean
command_lines_differ(old, new)
	Name		old;
	Name		new;
{
	int		len;
	char		*old_str;
	char		*new_str;
	Boolean		r;

	if ((old == NULL && new != NULL) || (old != NULL && new == NULL)) {
		return true;
	}
	if (any_hardchars(old->string) || any_hardchars(new->string)) {
		return (Boolean) (old != new);
	}
	old_str = compress(old->string);
	new_str = compress(new->string);
	r = (Boolean) (strcmp(old_str, new_str) != 0);
	free(old_str);
	free(new_str);
	return r;
}

/*
 * Check a string for characters that give command compariions
 * a hard time.  Looking for single, double, or backquotes
 * (because they can contain embedded whitespace that cannot
 * be compressed out) and escaped whitespace other than newlines.
 */
static	Boolean
any_hardchars(str)
	char		*str;
{
	char		*p;

	for (p = str; *p; p++) {
		switch (*p) {
		case '"':
		case '\'':
		case '`':
			return true;
		case '\\':
			if (p[1] != '\n' && isspace(p[1])) {
				return true;
			}
			break;
		}
	}
	return false;
}

/*
 * Make a copy of a string and change all instances of multiple
 * whitespace characters into a single whitespace char.
 * Also remove all trailing whitespace.
 * This routine mallocs space for the copy so the
 * caller must free the space.
 */
static	char *
compress(str)
	char		*str;
{
	char		*new_str;
	char		*to;
	char		*from;
	Boolean		ws;

	new_str = (char *) malloc(strlen(str) + 1);
	to = new_str;
	ws = false;
	for (from = str; *from; from++) {
		if (isspace(*from)) {
			ws = true;
		} else {
			if (ws) {
				*to++ = ' ';
				ws = false;
			}
			*to++ = *from;
		}
	}
	*to = '\0';
	return new_str;
}

/*
 *	do_assign() handles runtime assignments
 *	For command lines prefixed with "="
 */
static void
do_assign(line, target)
	register Name		line;
	register Name		target;
{
	register char		*equal;
	register char		*string= line->string;
	register Boolean	append= false;
	register Name		name;

	/* If any runtime assignments are done doname() must reprocess all */
	/* targets in the future */
	/* since the macro values used to build the command lines for the */
	/* targets might have changed */
	assign_done= true;
	/* Skip white space */
	while (isspace(*string))
		string++;
	equal= string;
	/* Find "+=" or "=" */
	while (!isspace(*equal) && (*equal != PLUS) && (*equal != EQUAL))
		equal++;
	/* Internalize macro name */
	name= getname(string, equal - string);
	/* Skip over "+=" "=" */
	while (!((*equal == NUL) || (*equal == EQUAL) || (*equal == PLUS)))
		equal++;
	switch (*equal) {
	    case NUL:
		fatal("= expected in rule `%s' for target `%s'",
		      line->string,
		      target->string);
	    case PLUS:
		append= true;
		equal++;
		break;
	};
	equal++;
	/* Skip over whitespace in front of value */
	while (isspace(*equal))
		equal++;
	/* Enter new macro value */
	enter_equal(name,
		    getname(equal, line->string + line->hash.length - equal),
		    append);
}

/*
 *	vpath_translation() translates one command line by
 *	checking each word. If the word has an alias it is translated.
 */
static Name
vpath_translation(cmd)
	register Name		cmd;
{
	char			buffer[STRING_BUFFER_LENGTH];
	String			new_cmd;
	char			*p;
	char			*start;

	if ((cmd == NULL) || (cmd->hash.length == 0))
		return(cmd);
	init_string_from_stack(new_cmd, buffer);
	p= cmd->string;
	while (*p != NUL) {
		while (isspace(*p) && (*p != NUL))
			append_char(*p++, &new_cmd);
		start= p;
		while (!isspace(*p) && (*p != NUL))
			p++;
		cmd= getname(start, p - start);
		if (is_true(cmd->has_vpath_alias_prop)) {
			cmd= get_prop(cmd->prop, vpath_alias_prop)->
						body.vpath_alias.alias;
			append_string(cmd->string, &new_cmd, (int)cmd->hash.length);
		} else
			append_string(start, &new_cmd, p - start);
	};
	cmd= getname(new_cmd.buffer.start, FIND_LENGTH);
	if (is_true(new_cmd.free_after_use))
		Free(new_cmd.buffer.start);
	return(cmd);
}

#ifdef PARALLEL
/*
 *	report_cmd() reports the given command to the maketool
 */
void
report_cmd(cmd)
char *cmd;
{
	int sock;
	struct sockaddr_in to;
	int tolen, cc;

	sock = socket(AF_INET, SOCK_STREAM, 0);
	if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (char *)0, 0) == -1) {
		perror("make: REUSEADDR");
		return;
	}
	if (setsockopt(sock, SOL_SOCKET, SO_DONTLINGER, (char *)0, 0) == -1) {
		perror("make: DONTLINGER");
		return;
	}
	tolen = sizeof(to);
	to.sin_family = AF_INET;
	to.sin_port = maketool_port;
	to.sin_addr.s_addr = maketool_addr;
	if (connect(sock, (struct sockaddr *)(&to), tolen) < 0) {
		perror("make: connect");
		(void)close(sock);
		return;
	}
	cc = strlen(cmd);
	cc = send(sock, cmd, cc, 0);
	if (cc < 0)
		perror("make: send");
	(void)shutdown(sock, 2);
	(void)close(sock);
}
#endif


/*
 * execute_serial() runs thru the command line for the target and
 * executes the rules one by one
 */
static Doname
execute_serial(line)
Property line;
{
	Cmd_line		rule;
	Name			target= line->body.line.target;
	Doname			result= build_ok;

#ifdef PARALLEL
	if (is_true(maketool_report))
		report_cmd(target->string);
#endif
	target->has_recursive_dependency = false;
	for (rule= line->body.line.command_used;
	     rule != NULL;
	     rule= rule->next) {
		if (is_true(vpath_defined))
			rule->command_line= vpath_translation(rule->command_line);
		/* Echo command line, maybe */
		if ((rule->command_line->hash.length > 0) &&
		    is_false(flag.silent) &&
		    (is_false(rule->silent) || is_true(flag.do_not_exec_rule))) {
			(void)printf("%s\n", rule->command_line->string);
		};
		if (rule->command_line->hash.length > 0) {
			/* Do assignment if command line was prefixed with "=" */
			if (is_true(rule->assign)) {
				result= build_ok;
				do_assign(rule->command_line, target);
			} else if (is_false(flag.report_dependencies)) {
				/* Execute command line */
				setvar_envvar();
				result= dosys(rule->command_line,
					      rule->ignore_error,
					      rule->make_refd,
					      boolean(is_true(rule->silent) &&
						      is_true(rule->ignore_error)),
					      target);
#ifdef NSE
				nse_did_recursion= false;
#endif
				check_state(result, temp_file_name);
#ifdef NSE
				nse_check_cd(line);
#endif
			};
		} else
			result= build_ok;
		if (result == build_failed) {
			if (is_true(flag.silent))
				(void)printf("The following command caused the error:\n%s\n",
					     rule->command_line->string);
			if (is_false(rule->ignore_error)) {
				if (is_false(flag.continue_after_error)) {
#ifdef PARALLEL
					if (is_true(maketool_report))
						report_cmd("!");
#endif
					fatal("Command failed for target `%s'", target->string);
				}
				/* Make sure a failing command is not save in .make.state */
				line->body.line.command_used= NULL;
				break;
			} else	result= build_ok;
	        }
	}
	temp_file_name = NULL;
#ifdef PARALLEL
	if (is_true(maketool_report))
		report_cmd((result == build_ok)? "" : "!");
#endif
	return(result);
}

#ifdef PARALLEL
/*
 * redirect_io() redirects stdin, stdout, and stderr for a parallel child
 */
static void
redirect_io()
{
	(void)close(0);
	(void)open("/dev/null", O_RDONLY);
	(void)close(1);
	(void)close(2);
	if (open(stdout_file->string, O_WRONLY | O_CREAT, S_IREAD|S_IWRITE) < 0)
		fatal("Couldn't open standard out temp file `%s': %s", 
		      stdout_file->string, errmsg(errno));
	if (is_true(stdout_stderr_same))
		(void)dup2(1,2);
	else if (open(stderr_file->string, O_WRONLY | O_CREAT, S_IREAD|S_IWRITE) < 0)
		fatal("Couldn't open standard error temp file `%s': %s",
		      stderr_file->string, errmsg(errno));
}

#ifdef DEBUG
char *
timestamp()
{
	static char str[50];
	char *date;
	long curtime;

	time(&curtime);
	date = ctime(&curtime);
	date[19] = '\0';
	(void)sprintf(str, "%ld %s", curtime, &date[11]);
	return(str);
}
#endif /*DEBUG*/

/*
 *	update_machine_max() checks the load every so often and adjusts the
 *	maximum allowed processes per processor.
 */
void
update_machine_max()
{
	struct timeval now;
	int i, load, *lp, *ml, *mm, *fp, used, idle;
	char **mp;
	u_long *ap;
	struct statsswtch stat;
	Running rp;
	long *bp;

	if (is_true(first_time)) {
#ifdef DEBUG
		if (getenv("MAKE_DEBUG") != NULL) {
			(void)sprintf(debug_filename, "%s.%s.%d", getenv("MAKE_DEBUG"),
				      myhost, getpid());
			debugfl = fopen(debug_filename, "w");
			if (debugfl != NULL)
				fprintf(debugfl, "%s %s %s", timestamp(),
					myhost, current_path->string);
		} else	debugfl = NULL;
#endif /*DEBUG*/
		for (mp=machines, ap=machine_addr, lp=machine_load, ml=machine_limit,
		     mm=machine_max, bp=machine_boot, fp=machine_failcnt;		     *mp; mp++, ap++, lp++, ml++, mm++, bp++, fp++) {
			if (*ap == myaddr) {
				*mm = *ml;
			} else {
				if (is_false(host_stat(*ap, &stat))) {
					/* host may be dead */
					if (*fp > 0)
						*fp = MAX_FAILS;
					*mm = -1;
					*lp = 0;
					continue;
				}
				if (*mm == -1) {
					*mm = 0;
					*lp = 0;
					continue;
				}
				if (stat.boottime.tv_sec != *bp) {
					*bp = stat.boottime.tv_sec;
					*mm = 0;
					*lp = 0;
					continue;
				}
				for (i=0, used=0; i<CP_IDLE; i++)
					used += stat.cp_time[i];
				used -= *lp;
				idle = stat.cp_time[CP_IDLE] - *mm;
				if (used == 0)
					load = 0;
				else if (idle > 0)
					load = (used * 100)/(used + idle);
				else	load = 100;
				if (load < 30)
					*mm = *ml;
				else if (load < 80)
					*mm = 1;
				else	*mm = 0;
			}
			*lp = 0;
#ifdef DEBUG
			if (debugfl != NULL)
				fprintf(debugfl, " %s %d", *mp, load);
#endif /*DEBUG*/
		}
		first_time = false;
		(void)gettimeofday(&now, (struct timezone *)NULL);
		next_load_check.tv_sec = now.tv_sec + UPDATE_DELAY;
#ifdef DEBUG
		if (debugfl != NULL)
			fprintf(debugfl, "\n");
#endif /*DEBUG*/
	} else {
		(void)gettimeofday(&now, (struct timezone *)NULL);
		if (now.tv_sec < next_load_check.tv_sec)
			return;
		next_load_check.tv_sec = now.tv_sec + UPDATE_DELAY - 1;
#ifdef DEBUG
		if (debugfl != NULL)
			fprintf(debugfl, "%s", timestamp());
#endif /*DEBUG*/
		for (i=0, mp=machines, ap=machine_addr, ml=machine_limit,
		     mm=machine_max, lp=machine_load, bp=machine_boot, fp=machine_failcnt;
		     *mp; i++, mp++, ap++, ml++, mm++, lp++, bp++, fp++) {
			long timediff;

			if (*ap == myaddr)
				continue;
			if (is_false(host_stat(*ap, &stat))) {
				if (++(*fp) == MAX_FAILS) {
					warning("No answer from host %s", *mp);
					for (rp = running_list; rp != NULL; rp = rp->next)
						if (rp->host == i)
							(void)kill(rp->pid, SIGKILL);
				}
				*mm = -1;
				continue;
			}
			if (*mm == -1)
				*mm = 0;
			*fp = 0;
			timediff = stat.boottime.tv_sec - *bp;
			if (timediff > 10 || timediff < -10) {
				if (*bp != 0) {
					warning("Host %s rebooted", *mp);
					for (rp = running_list; rp != NULL; rp = rp->next)
						if (rp->host == i)
							(void)kill(rp->pid, SIGKILL);
				}
			}
			*bp = stat.boottime.tv_sec;
			load = (int)stat.avenrun[0];
			/*
			 * If the load is less than 0.50, we assume the machine is
			 * unloaded and allocate the limit.  If the load is less than
			 * the limit then we add one more.  If the load is more than
			 * the current max, the load is too high and we back off one.
			 */
			if (load < (FSCALE/2))
				*mm = *ml;
			else if (load < *ml * FSCALE) {
				if (*mm < *ml)
					(*mm)++;
			}
			else if (load > (*ml * FSCALE)) {
				if (*mm > 0)
					(*mm)--;
			}
#ifdef DEBUG
			if (debugfl != NULL)
				fprintf(debugfl, " %s %.2f %d %d", *mp,
					(float)load/(float)FSCALE, *lp, *mm);
#endif /*DEBUG*/
		}
#ifdef DEBUG
		if (debugfl != NULL)
			fprintf(debugfl, "\n");
#endif /*DEBUG*/
	}
	for (mp=machines, mm=machine_max, fp=machine_failcnt; *mp; mp++, mm++, fp++) {
		if (!(*mm == -1 && *fp >= MAX_FAILS))
			break;
	}
	if (*mp == NULL) {
		if (is_false(flag.local)) {
			warning("No answer from any host on list, using local machine");
			flag.local = true;
		}
	} else if (is_true(flag.local)) {
		warning("Host responded, not running local anymore");
		flag.local = false;
	}
}

/*
 * distribute_process() finds a machine on which to run the given command.
 */
static int
distribute_process(command)
char **command;
{
	int i, *lp, min_load, *mm, available;
	char **argv, **ap, *program;
	Property remote_command;
	u_long address;
	Boolean warned = false;

	min_load= 1000;
	process_machine= -1;
	while (process_machine == -1) {
		update_machine_max();
		if (parallel_process_cnt == 0 &&
		    is_true(flag.parent) &&
		    mymachine != -1) {
			process_machine = mymachine;
			break;
		}
		if (is_true(flag.local)) {
			if (parallel_process_cnt == 0)
				break;
			else {
				await_parallel(false);
				finish_children(true);
				continue;
			}
		}
		for (i=0, lp=machine_load, mm=machine_max;
		     i<machine_cnt; i++, lp++, mm++)
			if (*lp < min_load && *lp < *mm) {
				process_machine= i;
				min_load= *lp;
			}
		if (process_machine == -1) {
			if (parallel_process_cnt == 0) {
				update_machine_max();
				available = 0;
				for (i=0, mm=machine_max;
				     i<machine_cnt; i++, mm++)
					if (*mm > 0)
						available += *mm;
				if (available == 0) {
					if (isatty(2)) {
						warning("No machines available, waiting for load to come down");
						warned = true;
					}
					sleep(UPDATE_DELAY);
				}
			} else {
				await_parallel(false);
				finish_children(true);
			}
		}
	}
	if (is_true(warned)) {
		warned = false;
		warning("Machines available, continuing...");
	}
	if (is_true(flag.local)) {
		address = myaddr;
	} else {
		address = *(machine_addr+process_machine);
		*(machine_load+process_machine) += 1;
	}
	if (address == myaddr) {
		argv= command;
		program= "/usr/nse/etc/makesh";
	} else {
		for (i=0, argv=command; *argv; i++, argv++);
		argv= (char **)alloca((i+4) * sizeof(char *));
		program = NULL;
		ap= argv;
		if ((remote_command=
		     get_prop(cached_names.remote_command->prop, macro_prop)) != NULL)
			program= remote_command->body.macro.value->string;
		if (program != NULL && strlen(program) > 0)
			*ap++ = program;
		else {
			program= is_true(flag.nse_active) ?
			  	     "/usr/nse/bin/nse_on" : "/usr/bin/on";
			*ap++ = program;
			*ap++ = "-i";
		}
		*ap++ = *(machines+process_machine);
		while (*command) *ap++ = *command++;
		*ap= NULL;
	}
	setvar_envvar();
	if ((process_running = vfork()) == 0) {
#ifdef V4_0
		enable_interrupt((void (*) ()) SIG_DFL);
#else
		enable_interrupt((int (*) ()) SIG_DFL);
#endif
		redirect_io();
		(void)execve(program, argv, environ);
		(void)fprintf(stderr, "make: Cannot load command `%s': %s\n",
			      program, errmsg(errno));
		(void)fflush(stderr);
		_exit(1);
	}
	enable_interrupt(handle_interrupt);
}

#define MAXRULES 100

/*
 * execute_parallel() spawns a parallel process to execute the command group
 */
static Doname
execute_parallel(line)
Property line;
{
	Cmd_line		rule;
	Name			target= line->body.line.target;
	char			*argv[MAXRULES+5];
	char			**p, *cp;
	int			silent, ignore, argcnt;
	char			string[MAXPATHLEN];

	p = argv;
	*p++ = "/usr/nse/etc/makesh";
	*p++ = current_path->string;
	*p++ = getvar(cached_names.shell)->string;
	*p++ = is_true(flag.silent)? "-silent" : "-nosilent";
	argcnt = 0;
	for (rule= line->body.line.command_used;
	     rule != NULL;
	     rule= rule->next) {
		if (is_true(vpath_defined))
			rule->command_line= vpath_translation(rule->command_line);
		silent = ignore = 0;
		if (rule->command_line->hash.length > 0) {
			if (++argcnt == MAXRULES) {
				/* Too many rules, run serially instead */
				return(build_serial);
			}
			if (is_true(rule->silent) && is_false(flag.silent)) silent++;
			if (is_true(rule->ignore_error)) ignore++;
			if (silent || ignore) {
				*p = (char *)alloca(strlen(rule->command_line->string)
						    +silent+ignore+1);
				cp = *p++;
				if (silent) *cp++ = '@';
				if (ignore) *cp++ = '-';
				(void)strcpy(cp, rule->command_line->string);
			} else {
				*p++ = rule->command_line->string;
			}
		}
	}
	if (argcnt == 0) return(build_ok);
	*p = NULL;
	(void)sprintf(string, "/tmp/make.stdout.%d.%d", getpid(), file_number++);
	stdout_file = getname_fn(string, FIND_LENGTH, FILE_TYPE);
	if (is_false(stdout_stderr_same)) {
		(void)sprintf(string, "/tmp/make.stderr.%d.%d",
			      getpid(), file_number++);
		stderr_file = getname_fn(string, FIND_LENGTH, FILE_TYPE);
	} else	stderr_file = NULL;
	distribute_process(argv);
	parallel_process_cnt++;
	if (is_true(maketool_report))
		report_cmd(target->string);
	return(build_running);
}
#endif

/*
 * update_target() updates the status of a target after executing its commands
 */
void
update_target(line, result)
Property line;
Doname result;
{
	Name			target= line->body.line.target;
	Chain			target_group;
	Property		line2;

	if ((result == build_ok) && (line->body.line.command_used != NULL)) {
		if (is_true(flag.do_not_exec_rule) || is_true(flag.touch))
			/* If we are simulating execution we need to fake a new */
			/* timestamp for the target we didnt build */
			target->stat.time= FILE_MAX_TIME;
		else {
			/* If we really built the target we read the new timestamp */
			target->stat.time= FILE_NO_TIME;
			(void)exists(target);
		};
		/* If the target is part of a group we need to propagate the */
		/* result of the run to all members */
		for (target_group= line->body.line.target_group;
		     target_group != NULL;
		     target_group= target_group->next) {
			target_group->name->stat.time= target->stat.time;
			line2= maybe_append_prop(target_group->name, line_prop);
			line2->body.line.command_used= line->body.line.command_used;
			line2->body.line.target= target_group->name;
		};
	};
	target->ran_command = true;
}

/*
 *	run_command() Takes one Cmd_line and runs the commands from it.
 */
static Doname
run_command(line)
	register Property	line;
{
	register Doname		result= build_ok;
	register Boolean	remember_only= false;
	register Chain		target_group;
	register Name		target= line->body.line.target;
	String			touch_string;
	char			buffer[MAXPATHLEN];
	char			string[MAXPATHLEN];
	Name			touch;
	Name			name;

	/* Build the command if we know the target is out of date or if we want */
	/* to check cmd consistency */
	if (is_true(line->body.line.is_out_of_date) || is_true(flag.keep_state))
		build_command_strings(target, line);
	/* Never mind */
	if (is_false(line->body.line.is_out_of_date))
		return(build_ok);
	/* If quest is on we just need to know that something is out of date */
	if (is_true(flag.quest))
		exit(1);
	/* We actually had to do something this time */
	rewrite_statefile= commands_done= true;
/* If this is a sccs command we have do do some extra checking and possibly complain */
/* If the file cannt be gotten because it is checked out we complain and then */
/* behave as if the command was executed even when we ignore the command */
	if (is_false(flag.touch) &&
	    is_true(line->body.line.sccs_command) &&
	    (target->stat.time != FILE_DOESNT_EXIST) &&
	    ((target->stat.mode & 0222) != 0)) {
		fatal("%s is writable so it cannot be sccs gotten",
			     target->string);
		target->has_complained= remember_only= true;
	};
/* If KEEP_STATE is on we make sure we have the timestamp for .make.state. */
/* If .make.state changes during the command run we reread .make.state after the command */
/* We also setup the environment variable that asks utilities to report dependencies */
	if (is_false(flag.touch) &&
	    is_true(flag.keep_state) &&
	    is_false(remember_only)) {
		(void)exists(cached_names.make_state);
		(void)sprintf(string,
			      "%s/make.dependency.%d.%d %s",
			      temp_file_directory,
			      getpid(),
			      file_number++,
			      target->string);
		(void)setvar(cached_names.sunpro_dependencies,
			     getname(string, FIND_LENGTH),
			     false);
		*index(string, SPACE)= NUL;
		temp_file_name= getname_fn(string, FIND_LENGTH, FILE_TYPE);
	} else
		temp_file_name= NULL;

	/* In case we are interrupted we need to know what was going on */
	current_target= target;
	/* We also need to be able to save an empty command instead of the */
	/* interrupted one in .make.state */
	current_line= line;
	/* If this is an sccs get command we need to ignore we skip all the */
	/* command execution stuff */
	if (is_true(remember_only));
	/* If this is an "make -t" run we do this */
	else if (is_true(flag.touch)) {
	    /* We touch all targets in the target group ("foo + fie:"), if any */
	    for (name= target, target_group= NULL; name != NULL;) {
		if (name->member_class == not_member) {
			/* Build a touch command that can be passed to dosys() */
			/* If KEEP_STATE is on "make -t" will */
			/* save the proper command, not the */
			/* "touch" in .make.state */
			init_string_from_stack(touch_string, buffer);
			append_string("touch ", &touch_string, FIND_LENGTH);
			touch= name;
			if (name->has_vpath_alias_prop)
				touch= get_prop(name->prop, vpath_alias_prop)->
							body.vpath_alias.alias;
			append_string(touch->string, &touch_string, FIND_LENGTH);
			touch= getname(touch_string.buffer.start, FIND_LENGTH);
			if (is_true(touch_string.free_after_use))
				Free(touch_string.buffer.start);
			if (is_false(flag.silent) ||
			    is_true(flag.do_not_exec_rule) && (target_group == NULL))
				(void)printf("%s\n", touch->string);
			/* Run the touch command, or simulate it */
			if (is_false(flag.do_not_exec_rule))
				result= dosys(touch, false, false, false, name);
			else
				result= build_ok;
		    } else
			result= build_ok;
		    if (target_group == NULL)
			target_group= line->body.line.target_group;
		    else
			target_group= target_group->next;
		    if (target_group != NULL)
			name= target_group->name;
		    else
			name= NULL;
	    }
	} else {
		/* If this is not a touch run we need to execute the */
		/* proper command for the target */
#ifdef PARALLEL
		if (is_true(flag.parallel)) {
			if (is_false(parallel(target))) {
				if (parallel_process_cnt == 0)
					result = execute_serial(line);
				else {
					current_target= NULL;
					current_line= NULL;
					return(build_serial);
				}
			} else {
				result = execute_parallel(line);
				switch (result) {
				      case build_running:
					return(build_running);
				      case build_serial:
					if (parallel_process_cnt == 0)
						result = execute_serial(line);
					else {
						current_target= NULL;
						current_line= NULL;
						target->parallel = false;
						return(build_serial);
					}
				}
			}
		} else	result = execute_serial(line);
#else
		result = execute_serial(line);
#endif
	}
	temp_file_name= NULL;
	update_target(line, result);
	current_target= NULL;
	current_line= NULL;
	return(result);
}

/*
 *	sccs_get figures out if it possible to sccs get a file
 *	and builds the command to do it if it is.
 */
static Doname
sccs_get(target, command)
	register Name		target;
	register Property	*command;
{
	register Timetype	sccs_time;
	register Property	line;

	/* read_dir() also reads the ?/SCCS dir and saves information about */
	/* which files have SCSC/s. files */
	if (target->stat.has_sccs == dont_know_sccs)
		read_directory_of_file(target);
	switch (target->stat.has_sccs) {
	    case dont_know_sccs:
		/* We dont know by now there is no SCCS/s.* */
		target->stat.has_sccs= no_sccs;
	    case no_sccs:
		/* If there is no SCCS/s.* but the plain file exists we say */
		/* thing are OK */
		if (target->stat.time > FILE_DOESNT_EXIST)
			return(build_ok);
		/* If we cant find the plain file we give up */
		return(build_dont_know);
	    case has_sccs:
		/* Pay dirt. We now need to figure out if the plain file is out */
		/* of date relative to the SCCS/s.* file */
		sccs_time= exists(get_prop(target->prop, sccs_prop)->body.sccs.file);
		break;
	};
	if (is_false(target->has_complained) &&
	    (sccs_time != FILE_DOESNT_EXIST) &&
	    (sccs_get_rule != NULL)) {
		/* We provide a command line for the target. The line is a */
		/* "sccs get" command from default.mk */
		line= maybe_append_prop(target, line_prop);
		*command= line;
		if (sccs_time > target->stat.time) {
			/* And only if the plain file is out of date do we */
			/* request execution of the command */
			line->body.line.is_out_of_date= true;
			if (debug_level > 0)
				(void)printf("%*sSccs getting %s because s. file is younger than source file\n",
					      BLANKS, target->string);
		};
		line->body.line.sccs_command= true;
		line->body.line.command_template= sccs_get_rule;
		line->body.line.target= target;
		/* Also make sure the rule is build with $* and $< bound properly */
		line->body.line.star= NULL;
		line->body.line.less= NULL;
		line->body.line.percent= NULL;
		return(build_ok);
	};
	return(build_dont_know);
}

/*
 * Scan the list of conditionals defined for pattern targets and add any that
 * match this target to its list of conditionals
 */
static void
add_pattern_conditionals(target)
	register Name		target;
{
	register Property	conditional;
	Property		save_prop;
	Property		new_prop;
	Property		*previous;
	struct Name		dummy;
	char			*pattern;
	char			*percent;
	int			length;

	length= strlen(target->string);
	for (conditional= get_prop(cached_names.conditionals->prop, conditional_prop);
	     conditional != NULL;
	     conditional= get_prop(conditional->next, conditional_prop)) {
		pattern= conditional->body.conditional.target->string;
		if (pattern[1] != 0) {
			percent= index(pattern, PERCENT);

			if (strncmp(target->string, pattern, percent-pattern)||
			    strcmp(target->string+length-strlen(percent+1),
				   percent+1)) {
				continue;
			};
		};
		for (previous= &target->prop;
		     *previous != NULL;
		     previous= &(*previous)->next) {
			if (((*previous)->type == conditional_prop) &&
			    ((*previous)->body.conditional.sequence >
			     conditional->body.conditional.sequence)) {
				break;
			};
		};
		if (*previous == NULL) {
			new_prop= append_prop(target, conditional_prop);
		} else {
			dummy.prop= NULL;
			new_prop= append_prop(&dummy, conditional_prop);
			new_prop->next= *previous;
			*previous= new_prop;
		}
		target->conditional_cnt++;
		new_prop->body.conditional= conditional->body.conditional;
	};
}

/*
 *	set_locals() sets any conditional macros for the target.
 *	Each target carries a possibly empty set of conditional properties.
 */
static void
set_locals(target, old_locals)
	register Name		target;
	register Property	old_locals;
{
	register Property	conditional;
	register int		i;
	register Boolean	saved_is_conditional= is_conditional;
	Chain			cond_name;

	/* Scan the list of conditional properties and apply each one */
	for (conditional= get_prop(target->prop, conditional_prop), i= 0;
	     conditional != NULL;
	     conditional= get_prop(conditional->next, conditional_prop), i++) {
		/* Save the old value */
		old_locals[i].body.macro=
			maybe_append_prop(conditional->body.conditional.name,
					  macro_prop)->body.macro;
		if (debug_level > 1)
			(void)printf("%*sActivating conditional value: ",
				     BLANKS);
		/* Set the conditional value. Macros are expanded when the */
		/* macro is refd as usual */
                if ((conditional->body.conditional.name != cached_names.virtual_root) ||
                    (conditional->body.conditional.value != cached_names.virtual_root)) {
                        (void)setvar(conditional->body.conditional.name,
                                     conditional->body.conditional.value,
                                     conditional->body.conditional.append);
                };
		cond_name = alloc(Chain);
		cond_name->name = conditional->body.conditional.name;
	};
	is_conditional= saved_is_conditional;
}

/*
 *	reset_locals() removes any conditional macros for the target.
 */
static void
reset_locals(target, old_locals, conditional, index)
	register Name		target;
	register Property	old_locals;
	register Property	conditional;
	register int		index;
{
	register Property	this_conditional;

	/* Scan the list of conditional properties and restore the old value to each one */
	/* Reverse the order relative to when we assigned macros */
	this_conditional= get_prop(conditional->next, conditional_prop);
	if (this_conditional != NULL)
		reset_locals(target, old_locals, this_conditional, index+1);
	get_prop(conditional->body.conditional.name->prop,
			macro_prop)->body.macro=
				old_locals[index].body.macro;
        if (conditional->body.conditional.name == cached_names.virtual_root) {
                setvar(cached_names.virtual_root,
                       getvar(cached_names.virtual_root),
                       false);
        };
	if (debug_level > 1) {
	    if (old_locals[index].body.macro.value != NULL)
		(void)printf("%*sdeactivating conditional value: %s= %s\n",
			     BLANKS,
			     conditional->body.conditional.name->string,
			     old_locals[index].body.macro.value->string);
	    else
		(void)printf("%*sdeactivating conditional value: %s =\n",
			     BLANKS,
			     conditional->body.conditional.name->string);
	};
}

/*
 * check_auto_dependencies() returns true if the target now has a dependency it didn't
 * previously have (saved on automatics).
 */
Boolean
check_auto_dependencies(result, target, auto_count, automatics)
Doname result;
Name target;
int auto_count;
Name *automatics;
{
	Name *p;
	int n;
	Property line;
	Dependency dependency;

	if (is_true(flag.keep_state) && (result == build_ok)) {
		if ((line= get_prop(target->prop, line_prop)) == NULL)
			return(false);
		/* Go thru new list of automatic depes */
		for (dependency= line->body.line.dependencies;
		     dependency != NULL;
		     dependency= dependency->next, p++) {
			/* And make sure that each one existed before we built the target */
			if (is_true(dependency->automatic)) {
				for (n= auto_count, p= automatics; n > 0; n--)
					if (*p++ == dependency->name)
						/* If we can find it on the */
						/* saved list of autos we are OK  */
						goto not_new;
				/* But if we scan over the old list of auto */
				/* without finding it it is new and we must check it */
				return(true);
			}
		      not_new:;
		}
		return(false);
	} else {
		return(false);
	}
}

#ifdef PARALLEL
/*
 * doname_subtree() completely computes an object and its dependents for a
 * serial subtree build.
 */
static void
doname_subtree(target, do_get, implicit)
Name target;
Boolean do_get;
Boolean implicit;
{
	Running save_running_list, *save_running_tail;

	save_running_list = running_list;
	save_running_tail = running_tail;
	running_list = NULL;
	running_tail = &running_list;
	target->state = build_subtree;
	target->checking_subtree = true;
	while(doname_check(target, do_get, implicit, false) == build_running) {
		target->checking_subtree = false;
		finish_running();
		target->state = build_subtree;
	}
	target->checking_subtree = false;
	running_list = save_running_list;
	running_tail = save_running_tail;
}	

/*
 *	is_running() returns true if the target is running.
 */
Boolean
is_running(target)
Name target;
{
	Running rp;

	if (target->state != build_running)
		return(false);
	for (rp = running_list; rp != NULL && target != rp->target;
	     rp = rp->next);
	if (rp == NULL)
		return(false);
	else	return((rp->state == build_running)? true : false);
}
#endif

/*
 *	doname() chases all files the target depends on and builds any that are out
 *	of date. If the target is out of date it is then rebuilt.
 */
Doname
doname(target, do_get, implicit)
	register Name		target;
	register Boolean	do_get;
	register Boolean	implicit;
{
	register Doname		result= build_dont_know;
	Doname			dep_result;
	Chain			out_of_date_list= NULL;
	register Chain		*out_of_date_tail= &out_of_date_list;
#ifdef PARALLEL
	Chain			target_group;
#endif
	Property		old_locals;
	register Property	line;
	Property		command= NULL;
	register Dependency	dependency;
	Name			less= NULL;
	Name			true_target= target;
	Name			*automatics;
	register int		auto_count;
	Boolean			rechecking_target= false;
	Boolean			saved_commands_done;
	Boolean			dependencies_running;
	Boolean			restart= false;
	Boolean			save_readdep;
#ifdef PARALLEL
	Boolean			save_parallel= flag.parallel;
	Boolean			doing_subtree = false;
#endif

#ifdef PARALLEL
	if (target->state == build_running) return(build_running);
#endif
	line= get_prop(target->prop, line_prop);
#ifdef PARALLEL
	if (line != NULL)
		for (target_group= line->body.line.target_group;
		     target_group != NULL;
		     target_group= target_group->next) {
			if (is_true(is_running(target_group->name))) {
				target->state = build_running;
				add_pending(target, recursion_level,
					    do_get, implicit, false);
				return(build_running);
			}
		}
#endif
#ifdef NSE
	nse_check_file_backquotes(target->string);
#endif
	/* If the target is a constructed one for a "::" target we need to */
	/* consider that */
	if (target->has_target_prop)
		true_target= get_prop(target->prop, target_prop)->body.target.target;
	if (target->has_target_prop)
		/* Make sure we have a valid time for :: targets */
		true_target->stat.time= FILE_NO_TIME;
	(void)exists(true_target);
	/* If the target has been processed we dont need to do it again */
	/* Unless it depends on conditional macros or a delayed assignment */
	/* has been done when KEEP_STATE is on */
	if ((target->state == build_ok) &&
	    (is_false(flag.keep_state) ||
	     (is_false(target->depends_on_conditional) && is_false(assign_done))))
		return(build_ok);
#ifdef PARALLEL
	if (target->state == build_subtree) {
		target->state = build_dont_know;
		doing_subtree = true;
		if (is_false(target->checking_subtree))
			restart = true;
	}
	else if (target->state == build_pending) {
		target->state = build_dont_know;
		restart = true;
	}
	else if (is_true(flag.parallel) && is_true(flag.keep_state)
		 && target->conditional_cnt > 0) {
		add_subtree(target, recursion_level, do_get, implicit);
		target->state = build_running;
		return(build_running);
	}
#endif
	/* If KEEP_STATE is on we have to rebuild the target if the building of it */
	/* caused new automatic dependencies to be reported. This is where we */
	/* restart the build */
recheck_target:
	/* Init all local variables */
	result= build_dont_know;
	out_of_date_list= NULL;
	out_of_date_tail= &out_of_date_list;
	command= NULL;
	less= NULL;
	auto_count= 0;
	if (is_false(restart) && line != NULL)
		for (dependency= line->body.line.dependencies;
		     dependency != NULL;
		     dependency= dependency->next)
			dependency->built = false;
	/* Save the set of automatic depes defined for this target */
	if (is_true(flag.keep_state) &&
	    (line != NULL) &&
	    (line->body.line.dependencies != NULL)) {
		Name *p;

		/* First run thru the dependency list to see how many autos there are */
		for (dependency= line->body.line.dependencies;
		     dependency != NULL;
		     dependency= dependency->next)
			if (is_true(dependency->automatic))
				auto_count++;
		/* Create vector to hold the current autos */
		automatics= (Name *) alloca(auto_count * sizeof(Name));
		/* Copy them */
		for (p= automatics, dependency= line->body.line.dependencies;
		     dependency != NULL;
		     dependency= dependency->next)
			if (is_true(dependency->automatic))
				*p++= dependency->name;
	};
	if (debug_level > 1)
		(void)printf("%*sdoname(%s)\n", BLANKS, true_target->string);
	recursion_level++;
	/* avoid infinite loops */
	if (target->state == build_in_progress) {
		warning("Infinite loop: Target `%s' depends on itself",
				target->string);
		return(build_ok);};
	target->state= build_in_progress;

	/* Activate conditional macros for the target */
	if (is_false(target->added_pattern_conditionals)) {
		add_pattern_conditionals(target);
		target->added_pattern_conditionals= true;
	};
	if (target->conditional_cnt > 0) {
		old_locals= (Property) alloca(target->conditional_cnt *
							sizeof(struct Property));
		set_locals(target, old_locals);
	};
	if (is_false(target->has_depe_list_expanded)) {
		save_readdep = reading_dependencies;
		reading_dependencies= true;
		dynamic_dependencies(target);
		reading_dependencies= save_readdep;
	};
/* If the target is a "lib.a(member)" form we add a dependency to "member" to it */
/* We also patch in a rule for "lib.a(member)" that is fetched from default.mk */
/* We also fudge the date of "member" if it does not exist. It is set to the date of "lib.a(member)" */
	if ((target->member_class == new_member) &&
	    is_false(target->has_member_depe) &&
	    (get_prop(target->prop, member_prop) != NULL)) {
		target->has_member_depe= true;
		/* Fool doname() to think this doesnt have to exist */
		target->colons= one_colon;
		line= maybe_append_prop(target, line_prop);
		line->body.line.target= target;
		if (line->body.line.command_template == NULL)
			line->body.line.command_template= ar_replace_rule;
		dependency= alloc(Dependency);
		dependency->next= line->body.line.dependencies;
		line->body.line.dependencies= dependency;
		line= get_prop(target->prop, member_prop);
		less= dependency->name= line->body.member.member;
		dependency->automatic= false;
		dependency->built= false;
		(void)exists(line->body.member.member);
		if (line->body.member.member->stat.time == FILE_DOESNT_EXIST)
			line->body.member.member->stat.time= target->stat.time;
		if (debug_level > 0)
			(void)printf("Adding dependency `%s: %s'\n",
			    target->string, line->body.member.member->string);
	};

/*
 *	FIRST SECTION -- GO THROUGH DEPENDENCIES AND COLLECT EXPLICIT
 *	COMMANDS TO RUN
 */
	if ((line= get_prop(target->prop, line_prop)) != NULL) {
		line->body.line.dependency_time= FILE_DOESNT_EXIST;
		line->body.line.query= NULL;
		line->body.line.is_out_of_date= false;
		dependencies_running = false;
		/* Run thru all the dependencies and call doname() recursively on them */
		for (dependency= line->body.line.dependencies;
		     dependency != NULL;
		     dependency= dependency->next) {
		    if (dependency->name == cached_names.wait) {
			    if (is_true(dependencies_running))
			    	break;
		    } else {
			if (is_true(dependency->built))
				dep_result = dependency->name->state;
			else {
#ifdef NSE
				nse_check_sccs(target->string, 
				    dependency->name->string);
				nse_check_derived_src(target,
				    dependency->name->string, 
				    line->body.line.command_template);
#endif
				dep_result = doname_check(dependency->name,
						  do_get, false,
						  dependency->automatic);
			}

			dependency->built = true;
			switch (dep_result) {
#ifdef PARALLEL
			    case build_running:
				dependencies_running = true;
				continue;
#endif
			    case build_failed:
				result= build_failed;
				break;
			    case build_dont_know:
/* If make cant figure out how to make a dependency maybe the dependency is out of date */
/* In this case we just declare the target out of date and go on */
/* If we really need the dependency the makeing of the target will fail */
/* This will only happen for automatic (hidden) dependencies */
				line->body.line.is_out_of_date= true;
				/* Make sure the dependency is not saved in the state file */
				dependency->stale= true;
				rewrite_statefile= command_changed= true;
				if (debug_level > 0)
					(void)printf("Target %s rebuilt because dependency %s does not exist\n",
						     true_target->string,
						     dependency->name->string);
				break;
			};
			if (is_true(dependency->name->depends_on_conditional))
				target->depends_on_conditional= true;
			if (dependency->name == cached_names.force) {
				target->stat.time =
					dependency->name->stat.time;
			}
			/* Propagate new timestamp from "member" to "lib.a(member)" */
			(void)exists(dependency->name);
			if ((dependency->name->member_class == new_member) &&
			    (get_prop(dependency->name->prop, member_prop) != NULL))
				dependency->name->stat.time =
					get_prop(dependency->name->prop, member_prop)->
						body.member.member->stat.time;
			if ((dependency->name->stat.time > line->body.line.dependency_time) &&
			    (debug_level > 1))
				(void)printf("%*sDate(%s)=%s Date-dependencies(%s)=%s\n",
					     BLANKS,
					     dependency->name->string,
					     time_to_string(dependency->name->stat.time),
					     true_target->string,
					     time_to_string(line->body.line.dependency_time));
			/* Collect the timestamp of the youngest dependency */
			line->body.line.dependency_time=
				max(dependency->name->stat.time,
				    line->body.line.dependency_time);
			/* Build the $? list */
			(void)exists(true_target);
			if ((true_target->stat.time <= dependency->name->stat.time) &&
			    (dependency->name != cached_names.force) &&
			    (dependency->stale == false)) {
				*out_of_date_tail= (Chain) alloca(sizeof(struct Chain));
				if ((dependency->name->member_class != not_member) &&
				    (get_prop(dependency->name->prop, member_prop) != NULL))
					(*out_of_date_tail)->name =
						get_prop(dependency->name->prop, member_prop)->
							body.member.member;
				else
				    (*out_of_date_tail)->name= dependency->name;
				(*out_of_date_tail)->next= NULL;
				out_of_date_tail= &(*out_of_date_tail)->next;
				if (debug_level > 0)
					(void)printf("%*sBuilding %s because it is out of date relative to %s\n",
						 BLANKS, true_target->string, dependency->name->string);
			};
			if (dependency->name == cached_names.force) {
				cached_names.force->stat.time = FILE_MAX_TIME;
				cached_names.force->state = build_dont_know;
			};
		    }
	        };
#ifdef PARALLEL
		if (is_true(dependencies_running)) {
			if (is_true(doing_subtree)) {
				if (target->conditional_cnt > 0)
					reset_locals(target, old_locals,
					     get_prop(target->prop, conditional_prop), 0);
				return(build_running);
			} else {
				target->state = build_running;
				add_pending(target, --recursion_level,
					    do_get, implicit, false);
				if (target->conditional_cnt > 0)
					reset_locals(target, old_locals,
					     get_prop(target->prop, conditional_prop), 0);
				return(build_running);
			}
		}
#endif
		/* After scanning all the dependencies we check the rule if we found one */
		if (line->body.line.command_template != NULL) {
			if (is_true(line->body.line.command_template_redefined))
				warning("Too many rules defined for target %s",
					       target->string);
			command= line;
			/* Check if the target is out of date */
			if (out_of_date(true_target->stat.time,
					line->body.line.dependency_time))
				line->body.line.is_out_of_date= true;
			line->body.line.sccs_command= false;
			line->body.line.target= true_target;
			if (less != NULL)
				line->body.line.less= less;
			line->body.line.percent= NULL;
		};
		line->body.line.query= out_of_date_list;
	};
#ifdef PARALLEL
	if (is_true(doing_subtree))
		flag.parallel = false;
#endif

/* Do not try to find rule for target if target is :: type */
/* All actions will be taken by separate branches */
/* Else we try to find an implicit rule using various methods */
/* We quit doing that as soon as one is found */
	if (target->colon_splits == 0) {
		/* Look for percent matched rule */
		if (result == build_dont_know)
			switch (find_percent_rule(target, &command)) {
			  case build_failed:
			    result= build_failed;
			    break;
#ifdef PARALLEL
			  case build_running:
			    target->state = build_running;
			    add_pending(target, --recursion_level, do_get, implicit, false);
			    if (target->conditional_cnt > 0)
				    reset_locals(target, old_locals,
					 get_prop(target->prop, conditional_prop), 0);
			    return(build_running);
#endif
			}
		/* Look for double suffix rule */
		if (result == build_dont_know) { Property member;
			if ((target->member_class == old_member) &&
			    ((member= get_prop(target->prop, member_prop)) != NULL)) {
			        switch (find_ar_suffix_rule(target, member->body.member.member,
							    &command)) {
				  case build_failed:
				    result= build_failed;
				    break;
#ifdef PARALLEL
				  case build_running:
				    target->state = build_running;
				    add_pending(target, --recursion_level, do_get,
						implicit, false);
				    if (target->conditional_cnt > 0)
					    reset_locals(target, old_locals,
						 get_prop(target->prop, conditional_prop), 0);
				    return(build_running);
#endif
				  default:
				    /* ALWAYS bind $% for old style ar rules */
				    if (line == NULL)
				    	line= maybe_append_prop(target, line_prop);
				    line->body.line.percent= member->body.member.member;
				    break;
				}
			    } else {
				switch (find_double_suffix_rule(target, &command)) {
				  case build_failed:
				    result= build_failed;
				    break;
#ifdef PARALLEL
				  case build_running:
				    target->state = build_running;
				    add_pending(target, --recursion_level, do_get,
						implicit, false);
				    if (target->conditional_cnt > 0)
					    reset_locals(target, old_locals,
						 get_prop(target->prop, conditional_prop), 0);
				    return(build_running);
#endif
				}
			    }
		}
		/* Look for single suffix rule */
		if ((result == build_dont_know) && is_false(implicit) &&
		    ((line == NULL) ||
		     ((line->body.line.target != NULL) &&
		      is_false(line->body.line.target->has_regular_dependency))))
			switch (find_suffix_rule(target, target,
						 cached_names.empty_suffix_name, &command)) {
			  case build_failed:
			    result= build_failed;
			    break;
#ifdef PARALLEL
			  case build_running:
			    target->state = build_running;
			    add_pending(target, --recursion_level, do_get, implicit, false);
			    if (target->conditional_cnt > 0)
				    reset_locals(target, old_locals,
					 get_prop(target->prop, conditional_prop), 0);
			    return(build_running);
#endif
			}
		/* Try to sccs get */
		if ((command == NULL) && (result == build_dont_know) && is_true(do_get))
			result= sccs_get(target, &command);

		/* Use .DEFAULT rule if it is defined. */
		if ((command == NULL) &&
		    (result == build_dont_know) &&
		    (true_target->colons == no_colon) &&
		    default_rule && is_false(implicit)) {
			/* Make sure we have a line prop */
			line= maybe_append_prop(target, line_prop);
			command= line;
			if (out_of_date(true_target->stat.time,
					line->body.line.dependency_time)) {
				line->body.line.is_out_of_date= true;
				if (debug_level > 0)
					(void)printf("%*sBuilding %s using .DEFAULT because it is out of date\n",
						 BLANKS, true_target->string);
			};
			line->body.line.sccs_command= false;
			line->body.line.command_template= default_rule;
			line->body.line.target= true_target;
			line->body.line.star= NULL;
			line->body.line.less= true_target;
			line->body.line.percent= NULL;
		};
	};

	/* We say "target up to date" if no commands were executed for the target */
	if (is_false(target->is_double_colon_parent))
		commands_done= false;
	/* Run commands if any. */
	target->has_built = true;
	if ((command != NULL) && (command->body.line.command_template != NULL)) {
		if (is_false(flag.report_dependencies)) {
			if (is_true(is_out_of_date)) {
				if (debug_level > 0)
					(void)printf("%*sBuilding %s because everything is being rebuilt\n",
						      BLANKS, true_target->string);
				command->body.line.is_out_of_date= true;
			};
			if (result != build_failed) {
				result = run_command(command);
#ifdef NSE
				nse_check_no_deps_no_rule(target, 
				    get_prop(target->prop, line_prop), 
				    command);
#endif
			}
			switch (result) {
#ifdef PARALLEL
			      case build_running:
				add_running(target, true_target, --recursion_level,
					    auto_count, automatics, do_get, implicit);
				target->state = build_running;
				if ((line= get_prop(target->prop, line_prop)) != NULL)
					line->body.line.query= NULL;
				if (target->conditional_cnt > 0)
					reset_locals(target, old_locals,
					     get_prop(target->prop, conditional_prop), 0);
				return(build_running);
			      case build_serial:
				add_serial(target, --recursion_level, do_get, implicit);
				target->state = build_running;
				if ((line= get_prop(target->prop, line_prop)) != NULL)
					line->body.line.query= NULL;
				if (target->conditional_cnt > 0)
					reset_locals(target, old_locals,
					     get_prop(target->prop, conditional_prop), 0);
				return(build_running);
#endif
			      case build_ok:
				/* If all went OK set a nice timestamp */
				if (true_target->stat.time == FILE_DOESNT_EXIST)
					true_target->stat.time= FILE_MAX_TIME;
				break;
			}
		} else {
			result = build_ok;
		}
	} else {
		/* If no command was found for the target and it doesnt exist */
		/* and it is mentioned as a target in the makefile we say it is extremely */
		/* new and that it is OK */
		if (target->colons != no_colon) {
			if (true_target->stat.time == FILE_DOESNT_EXIST)
				true_target->stat.time= FILE_MAX_TIME;
			result= build_ok;
		};
		/* If the file exists it is OK that we couldnt figure out how to build it */
		(void)exists(target);
		if ((target->stat.time != FILE_DOESNT_EXIST) && (result == build_dont_know))
			result= build_ok;
	};

	/*
	 * Some of the following is duplicated in the function finish_doname.  If anything
	 * is changed here, check to see if it needs to be changed there.
	 */
	if ((line= get_prop(target->prop, line_prop)) != NULL)
		line->body.line.query= NULL;
	target->state= result;
#ifdef PARALLEL
	flag.parallel = save_parallel;
#endif
	if (target->conditional_cnt > 0)
		reset_locals(target, old_locals,
		     get_prop(target->prop, conditional_prop), 0);
	recursion_level--;
	if (target->member_class != not_member) { Property member;
		/* Propagate the timestamp from the member file to the member */
		if ((target->stat.time != FILE_MAX_TIME) &&
		    ((member= get_prop(target->prop, member_prop)) != NULL) &&
		    (exists(member->body.member.member) > FILE_DOESNT_EXIST))
			target->stat.time= member->body.member.member->stat.time;
	};
	/* Check if we found any new auto dependencies when we built the target */
	if (is_true(check_auto_dependencies(result, target, auto_count, automatics))) {
		if (debug_level > 0)
			(void)printf("%*sTarget `%s' acquired new dependencies from build, checking those\n",
				 BLANKS, true_target->string);
		rechecking_target= true;
		saved_commands_done= commands_done;
		goto recheck_target;
	}

	if (is_true(rechecking_target) && is_false(commands_done))
		commands_done= saved_commands_done;
	return(result);
}

#ifdef PARALLEL
/*
 * add_running() adds a record on the running list for this target, which was just
 * spawned and is running.
 */
void
add_running(target, true_target, recursion_level, auto_count, automatics, do_get, implicit)
Name target;
Name true_target;
int recursion_level, auto_count;
Name *automatics;
Boolean do_get, implicit;
{
	Running rp;
	Name *p;

	rp = alloc(Running);
	rp->state = build_running;
	rp->target = target;
	rp->true_target = true_target;
	rp->recursion_level = recursion_level;
	rp->do_get = do_get;
	rp->implicit = implicit;
	rp->auto_count = auto_count;
	if (auto_count > 0) {
		rp->automatics = (Name *) Malloc(auto_count * sizeof(Name));
		for (p = rp->automatics; auto_count > 0; auto_count--)
			*p++ = *automatics++;
	} else	rp->automatics = NULL;
	rp->pid = process_running;
	rp->host = process_machine;
	rp->stdout_file = stdout_file;
	rp->stderr_file = stderr_file;
	rp->temp_file = temp_file_name;
	rp->redo = false;
	rp->next = NULL;
	process_running = -1;
	stdout_file = NULL;
	stderr_file = NULL;
	temp_file_name = NULL;
	current_target = NULL;
	current_line = NULL;
	*running_tail = rp;
	running_tail = &rp->next;
}

/*
 * add_pending() adds a record on the running list for a pending target (waiting for
 * its dependents to finish running).
 */
void
add_pending(target, recursion_level, do_get, implicit, redo)
Name target;
int recursion_level;
Boolean do_get, implicit, redo;
{
	Running rp;

	rp = alloc(Running);
	rp->state = build_pending;
	rp->target = target;
	rp->recursion_level = recursion_level;
	rp->do_get = do_get;
	rp->implicit = implicit;
	rp->next = NULL;
	rp->stdout_file = NULL;
	rp->stderr_file = NULL;
	rp->temp_file = NULL;
	rp->redo = redo;
	*running_tail = rp;
	running_tail = &rp->next;
}

/*
 * add_serial() adds a record on the running list for a target which must be executed
 * in serial after others have finished.
 */
void
add_serial(target, recursion_level, do_get, implicit)
Name target;
Boolean do_get;
Boolean implicit;
{
	Running rp;

	rp = alloc(Running);
	rp->target = target;
	rp->recursion_level = recursion_level;
	rp->do_get = do_get;
	rp->implicit = implicit;
	rp->state = build_serial;
	rp->next = NULL;
	rp->stdout_file = NULL;
	rp->stderr_file = NULL;
	rp->temp_file = NULL;
	rp->redo = false;
	*running_tail = rp;
	running_tail = &rp->next;
}

/*
 * add_subtree() adds a record on the running list for a target which must be executed
 * in isolation after others have finished.
 */
void
add_subtree(target, recursion_level, do_get, implicit)
Name target;
Boolean do_get;
Boolean implicit;
{
	Running rp;

	rp = alloc(Running);
	rp->target = target;
	rp->recursion_level = recursion_level;
	rp->do_get = do_get;
	rp->implicit = implicit;
	rp->state = build_subtree;
	rp->next = NULL;
	rp->stdout_file = NULL;
	rp->stderr_file = NULL;
	rp->temp_file = NULL;
	rp->redo = false;
	*running_tail = rp;
	running_tail = &rp->next;
}

#endif
/*
 * check_state() reads and checks the state changed by the previously executed command
 */
void
check_state(result, temp_file_name)
Doname result;
Name temp_file_name;
{
	if (result == build_ok) {
		/* Then read the temp file that now might */
		/* contain dependency reports from utilities */
		read_dependency_file(temp_file_name);
		/* And reread .make.state if it */
		/* changed (the command ran recursive makes) */
		check_read_state_file();
	}
	if (temp_file_name != NULL)
		(void)unlink(temp_file_name->string);
}

#ifdef PARALLEL
/*
 * await_parallel() waits for parallel children to exit and finishes their
 * processing.  If waitflg is false, the function returns after UPDATE_DELAY.
 */
void
await_parallel(waitflg)
Boolean waitflg;
{
	int pid, waiterr;
	Running rp;
	union wait status;
	Boolean nohang;

	nohang = false;
	for(;;) {
		if (is_false(nohang))
			(void)alarm(UPDATE_DELAY);
		pid = wait3(&status, is_true(nohang)? WNOHANG:0,
			    (struct rusage *)NULL);
		waiterr = errno;
		if (is_false(nohang))
			(void)alarm(0);
		if (pid <= 0) {
			if (waiterr == EINTR) {
				if (is_true(waitflg)) {
					update_machine_max();
					continue;
				} else	return;
			} else	return;
		}
		for (rp = running_list; rp != NULL && pid != rp->pid;
		     rp = rp->next);
		if (rp == NULL)
			fatal("Internal error: returned child pid not in running_list");
		else	rp->state = status.w_status? build_failed : build_ok;
		nohang = true;
		parallel_process_cnt--;
		if (rp->host >= 0)
			*(machine_load+rp->host) -= 1;
		if (is_true(maketool_report))
			report_cmd((rp->state == build_ok)? "" : "!");
	}
}

/*
 * finish_children() finishes the processing for all targets which were running
 * and have now completed.
 */
void
finish_children(docheck)
Boolean docheck;
{
	Running rp, *rp_prev;
	Property line;
	char *host;

	for(rp_prev = &running_list, rp = running_list; rp != NULL;
	    rp = rp->next) {
		if (rp->state == build_ok || rp->state == build_failed) {
			*rp_prev = rp->next;
			if (rp->next == NULL)
				running_tail = rp_prev;
			if (rp->stdout_file != NULL) {
				dump_out_file(rp->stdout_file->string, 1);
				rp->stdout_file = NULL;
			}
			if (rp->stderr_file != NULL) {
				dump_out_file(rp->stderr_file->string, 2);
				rp->stderr_file = NULL;
			}
			check_state(rp->state, rp->temp_file);
			rp->temp_file = NULL;
			if (rp->state == build_failed) {
				line = get_prop(rp->target->prop, line_prop);
				if (line != NULL)
					line->body.line.command_used = NULL;
				if (rp->host == -1)
					host = myhost;
				else	host = *(machines+rp->host);
				if (is_true(flag.continue_after_error) ||
				    is_true(fatal_in_progress) || is_false(docheck))
					warning("Command failed for target `%s' (on host %s)",
						rp->target->string, host);
				else {
					fatal("Command failed for target `%s' (on host %s)",
					      rp->target->string, host);
				}
			}
			if (is_false(docheck))
				continue;
			update_target(get_prop(rp->target->prop, line_prop),
				      rp->state);
			finish_doname(rp);
		} else	rp_prev = &rp->next;
	}
}

#define BUFSIZE 1024
/*
 * dump_out_file() writes the contents of the file to output then unlinks the file
 */
dump_out_file(filename, out_fd)
char *filename;
int out_fd;
{
	int fd, cc;
	char copybuf[BUFSIZE];
	struct stat filestat;

	if ((fd = open(filename, O_RDONLY)) < 0)
		fatal("Couldn't open output temporary file: %s", errmsg(errno));
	/* the on command puts a final, extra <cr><lf> at the end which we'll remove */
	if (stat(filename, &filestat) < 0)
		fatal("Couldn't stat temporary file: %s", errmsg(errno));
	if (filestat.st_size > 2) {
		if (lseek(fd, (long)(filestat.st_size-3), L_SET) < 0)
			fatal("Failed lseek on temporary file: %s", errmsg(errno));
		if (read(fd, copybuf, 3) < 0)
			fatal("Failed read on temporary file: %s", errmsg(errno));
		if (copybuf[0] == 012 &&
		    copybuf[1] == 015 && copybuf[2] == 012) {
			if (truncate(filename, filestat.st_size-2) < 0)
				fatal("Couldn't truncate temporary file: %s", errmsg(errno));
		}
		if (lseek(fd, (long)0, L_SET) < 0)
			fatal("Failed lseek on temporary file: %s", errmsg(errno));
	}
	for (cc = read(fd, copybuf, BUFSIZE); cc > 0;
	     cc = read(fd, copybuf, BUFSIZE)) {
		/*
		 * read buffers from the source file until end or error.
		 */
		if (write(out_fd, copybuf, cc) < 0)
			fatal("Write failed to output: %s", errmsg(errno));
	}
	(void)close(fd);
	(void)unlink(filename);
}

Name subtree_conflict;
Name subtree_conflict2;
/*
 *	dependency_conflict() returns true if there is an intersection between the subtree
 *	of the target and any dependents of the pending targets.
 */
Boolean
dependency_conflict(target)
Name target;
{
	Property line, pending_line;
	Dependency dp, pending_dp;
	Running rp;

	if (is_true(target->checking_subtree))
		return(false);
	target->checking_subtree= true;
	line= get_prop(target->prop, line_prop);
	if (line == NULL) {
		target->checking_subtree= false;
		return(false);
	}
	for (dp= line->body.line.dependencies; dp != NULL; dp= dp->next) {
	    if (dp->name != cached_names.wait) {
		for (rp= running_list; rp != NULL; rp= rp->next) {
			if (rp->state == build_pending) {
				pending_line= get_prop(rp->target->prop, line_prop);
				if (pending_line == NULL)
					continue;
				for(pending_dp= pending_line->body.line.dependencies;
				    pending_dp != NULL; pending_dp= pending_dp->next) {
					if (dp->name == pending_dp->name) {
						target->checking_subtree= false;
						subtree_conflict= rp->target;
						subtree_conflict2 = dp->name;
						return(true);
					}
				}
			}
		}
		if (dependency_conflict(dp->name)) {
			target->checking_subtree= false;
			return(true);
		}
	    }
	}
	target->checking_subtree= false;
	return(false);
}
	
/*
 *	process_next() searches the running list for any targets which can start
 *	processing.  This can be either a pending target, a serial target,
 *	or a subtree target.
 */
void
process_next()
{
	Running rp, *rp_prev;
	Property line;
	Chain target_group;
	Dependency dep;
	Boolean quiescent= true;
	Running *subtree_target;
	Boolean saved_commands_done;

	subtree_target= NULL;
	subtree_conflict= NULL;
	subtree_conflict2= NULL;
	for(rp_prev = &running_list, rp = running_list;
	    rp != NULL && parallel_process_cnt == 0;
	    rp = rp->next) {
		if (rp->state == build_serial) {
			*rp_prev = rp->next;
			if (rp->next == NULL)
				running_tail = rp_prev;
			recursion_level = rp->recursion_level;
			rp->target->state = build_pending;
			(void)doname_check(rp->target, rp->do_get,
					   rp->implicit, false);
			quiescent= false;
		} else	rp_prev = &rp->next;
	}
	for(rp_prev = &running_list, rp = running_list; rp != NULL;
	    rp = rp->next) {
		if (!(rp->state == build_pending || rp->state == build_subtree)) {
			quiescent= false;
			rp_prev = &rp->next;
		}
		else if (rp->state == build_pending) {
			line = get_prop(rp->target->prop, line_prop);
			for(dep = line->body.line.dependencies;
			    dep != NULL;
			    dep = dep->next) {
				if (dep->name->state == build_running ||
				    dep->name->state == build_pending ||
				    dep->name->state == build_serial)
					break;
			}
			if (dep == NULL) {
				for (target_group= line->body.line.target_group;
				     target_group != NULL;
				     target_group= target_group->next) {
					if (is_true(is_running(target_group->name)))
						break;
				}
				if (target_group == NULL) {
					*rp_prev = rp->next;
					if (rp->next == NULL)
						running_tail = rp_prev;
					recursion_level = rp->recursion_level;
					rp->target->state = is_true(rp->redo)? build_dont_know : build_pending;
					saved_commands_done = commands_done;
					if (doname_check(rp->target, rp->do_get,
							 rp->implicit, false) != build_running
					      && is_false(commands_done))
						commands_done = saved_commands_done;
					quiescent= false;
				} else	rp_prev = &rp->next;
			} else	rp_prev = &rp->next;
		} else	rp_prev = &rp->next;
	}
	if (is_true(quiescent)) {
		for(rp_prev = &running_list, rp = running_list; rp != NULL;
		    rp = rp->next) {
			if (rp->state == build_subtree) {
				if (is_false(dependency_conflict(rp->target))) {
					*rp_prev = rp->next;
					if (rp->next == NULL)
						running_tail = rp_prev;
					recursion_level = rp->recursion_level;
					doname_subtree(rp->target, rp->do_get, rp->implicit);
					quiescent= false;
				} else {
					subtree_target= rp_prev;
					rp_prev = &rp->next;
				}
			} else	rp_prev = &rp->next;
		}
	}
	if (is_true(quiescent)) {
		if (subtree_target == NULL) {
			fatal("Internal error: deadlock detected in process_next");
		}
		else {
			rp = *subtree_target;
			if (debug_level > 0)
				warning("Conditional macro conflict encountered for %s between %s and %s",
			      subtree_conflict2->string, rp->target->string,
			      subtree_conflict->string);
			*subtree_target = (*subtree_target)->next;
			if (rp->next == NULL)
				running_tail = subtree_target;
			recursion_level = rp->recursion_level;
			doname_subtree(rp->target, rp->do_get, rp->implicit);
		}
	}
}

/*
 * finish_doname() completes the processing for a target which was left
 * running.
 */
void
finish_doname(rp)
Running rp;
{
	Doname result= rp->state;
	Name target= rp->target;
	int auto_count= rp->auto_count;
	Name *automatics= rp->automatics;
	Name true_target= rp->true_target;

	recursion_level = rp->recursion_level;
	if (result == build_ok) {
		/* If all went OK set a nice timestamp */
		if (true_target->stat.time == FILE_DOESNT_EXIST)
			true_target->stat.time= FILE_MAX_TIME;
	}
	target->state= result;
	if (target->member_class != not_member) { Property member;
		/* Propagate the timestamp from the member file to the member */
		if ((target->stat.time != FILE_MAX_TIME) &&
		    ((member= get_prop(target->prop, member_prop)) != NULL))
			target->stat.time= exists(member->body.member.member);
	};
	/* Check if we found any new auto dependencies when we built the target */
	if (is_true(check_auto_dependencies(result, target, auto_count, automatics))) {
		if (debug_level > 0)
			(void)printf("%*sTarget `%s' acquired new dependencies from build, checking those\n",
				 BLANKS, true_target->string);
		target->state = build_running;
		add_pending(target, recursion_level, rp->do_get, rp->implicit, true);
	}
}

/*
 * finish_running() keeps processing until the running_list is emptied out.
 */
void
finish_running()
{
	while (running_list != NULL) {
		await_parallel(true);
		finish_children(true);
		if (running_list != NULL)
			process_next();
	}
}
#endif

/*
 * doname_parallel() processes the given target and finishes up any parallel processes left
 * running.
 */
Doname
doname_parallel(target, do_get, implicit)
Name target;
Boolean do_get;
Boolean implicit;
{
	Doname result;

	result = doname_check(target, do_get, implicit, false);
#ifdef PARALLEL
	if (result == build_ok || result == build_failed)
#endif
		return(result);
#ifdef PARALLEL
	finish_running();
	return(target->state);
#endif
}

#ifdef PARALLEL
/*
 * parallel() returns true if the target can be run in parallel
 */
Boolean
parallel(target)
Name target;
{
	Boolean assign, make_refd;
	Property line;
	Cmd_line rule;

	assign = make_refd = false;
	if ((line = get_prop(target->prop, line_prop)) == NULL)
		return(false);
	for (rule= line->body.line.command_used; rule != NULL; rule = rule->next) {
		if (is_true(rule->assign))
			assign = true;
		else if (is_true(rule->make_refd))
			make_refd = true;
	}
	if (is_true(assign))
		return(false);
	else if (is_true(target->parallel))
		return(true);
	else if (is_true(target->no_parallel))
		return(false);
	else if (is_true(flag.all_parallel))
		return(true);
	else if (is_true(flag.only_parallel))
		return(false);
	else if (is_true(make_refd))
		return(false);
	return(true);
}

/*
 *	host_stat() does an rstat() with a timeout of 5 seconds.  False is returned
 *	on failure.
 */
Boolean
host_stat(addr, statsswtch)
u_long addr;
struct statsswtch *statsswtch;
{
	CLIENT *client;
	struct timeval timeout;
	struct sockaddr_in serveradr;
	int snum;
	enum clnt_stat clnt_stat;

	snum = RPC_ANYSOCK;
	serveradr.sin_addr.s_addr = addr;
	serveradr.sin_family = AF_INET;
	serveradr.sin_port = 0;
	timeout.tv_sec = 5;
	timeout.tv_usec = 0;
	if ((client = clntudp_bufcreate(&serveradr, RSTATPROG,
	    RSTATVERS_SWTCH, timeout, &snum, sizeof(struct rpc_msg),
	    sizeof(struct rpc_msg) + sizeof(struct statsswtch))) == NULL)
		return(false);
	timeout.tv_sec = 5;
	timeout.tv_usec = 0;
	clnt_stat = clnt_call(client, RSTATPROC_STATS, xdr_void, 0,
		xdr_statsswtch, statsswtch, timeout);
	clnt_destroy(client);
	(void)close(snum);
	if (clnt_stat != RPC_SUCCESS)
		return(false);
	return(true);
}
#endif
