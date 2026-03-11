/* @(#)gram.y	23.2 92/06/28	SMI*/

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*-
	C grammer

	gram.y, Thu May 12 20:28:27 1988

		James Gosling,
		Sun Microsystems
 */

%{
#include "tree.h"
#include "allocation.h"
#include "match.h"
#include "print.h"
#include "yylex.h"
%}
%token <node> NUMBER IDENT STRING COMMENT TYPE STORAGE UNIONSTRUCT
%token <lineno> SINGLEQUOTE EQ LE GE NE ASGPLUS ASGMINUS ASGTIMES ASGDIV OROR ANDAND
%token <lineno> ASGAND ASGOR ASGXOR ASGMOD ASGSHLEFT SHLEFT ASGSHRIGHT SHRIGHT ARROW
%token <lineno> PLUSPLUS MINUSMINUS SIZEOF ELSE IF WHILE DO FOR SWITCH CASE DEFAULT BREAK
%token <lineno> CONTINUE RETURN GOTO ENUM REPLACE WITH
%token <node> PREFIX
%token <lineno> DEFPREFIX CAST PROCEDURE ARGLIST PROCSET REPLACEAFTER
%token <lineno> ',' '=' '?' ':' '|' '^' '&' '<' '>' '+' '-' '*' '/' '%' '!'
%token <lineno> '~' '.' '[' '(' ')' '{' ';'
%left ','
%right '=' ASGAND ASGOR ASGXOR ASGMOD ASGSHLEFT ASGSHRIGHT ASGPLUS ASGMINUS ASGTIMES ASGDIV
%right '?' ':'
%left OROR
%left ANDAND
%left '|'
%left '^'
%left '&'
%left EQ NE
%left '<' '>' LE GE
%left SHLEFT SHRIGHT
%left '+' '-'
%left '*' '/' '%'
%left PLUSPLUS MINUSMINUS '!' '~' SIZEOF
%right ARROW '.' '[' '(' TYPE ')'
%type <node> abstract_declarator procdecl
%type <node> cme declaration declaration_list declarator e init_declarator
%type <node> init_declarator_list init_declarator_list_opt optenum_decl_list
%type <node> initializer initializer_list funcargs funcarglist
%type <node> optelse opt_init_declarator_list
%type <node> opt_declaration_list opte optstruct_decl_list paren_follow
%type <node> statement statement_list opt_statement_list struct_decl enumerator enum_decl_list
%type <node> struct_decl_list struct_declarator struct_declarator_list
%type <node> type_list type_specifier external_definition opt_type
%type <lineno> replace_key
%%
program:	
	|	program external_definition
				{ if ($2 && !errcnt)
				    PrintExtern($2);
				  resetstorage(); }
e:		IDENT
	|	NUMBER
	|	STRING
	|	e '(' funcargs ')'
				{ $$ = newbin('(', $1, $3, $2); }
	|	PLUSPLUS e	{ $$ = newbin(PLUSPLUS, 0, $2, $1); }
	|	e PLUSPLUS	{ $$ = newbin(PLUSPLUS, $1, 0, $2); }
	|	MINUSMINUS e	{ $$ = newbin(MINUSMINUS, 0, $2, $1); }
	|	e MINUSMINUS	{ $$ = newbin(MINUSMINUS, $1, 0, $2); }
	|	'-' e	{ $$ = newbin('-', 0, $2, $1); }
	|	'!' e	{ $$ = newbin('!', 0, $2, $1); }
	|	'~' e	{ $$ = newbin('~', 0, $2, $1); }
	|	'&' e	{ $$ = newbin('&', 0, $2, $1); }
	|	'*' e	{ $$ = newbin('I', 0, $2, $1); }
	|	SIZEOF e	{ $$ = newbin(SIZEOF, 0, $2, $1); }
	|	SIZEOF '(' type_specifier abstract_declarator ')'
				{ $$ = newbin(SIZEOF, 0, newbin(DECLARE, $3, $4, $1), $1); }
	| 	'(' paren_follow{ $$ = $2; }
	|	'+' e	{ $$ = $2; }
	|	e ARROW IDENT{ $$ = newbin(ARROW, $1, $3, $2); }
	|	e '.' IDENT	{ $$ = newbin('.', $1, $3, $2); }
	|	e '[' cme ']'	{ $$ = newbin('[', $1, $3, $2); }
	|	e '%' e		{ $$ = newbin('%', $1, $3, $2); }
	|	e '&' e		{ $$ = newbin('&', $1, $3, $2); }
	|	e '|' e		{ $$ = newbin('|', $1, $3, $2); }
	|	e '^' e		{ $$ = newbin('^', $1, $3, $2); }
	|	e '+' e		{ $$ = newbin('+', $1, $3, $2); }
	|	e '-' e		{ $$ = newbin('-', $1, $3, $2); }
	|	e '*' e		{ $$ = newbin('*', $1, $3, $2); }
	|	e '/' e		{ $$ = newbin('/', $1, $3, $2); }
	|	e SHLEFT e	{ $$ = newbin(SHLEFT, $1, $3, $2); }
	|	e SHRIGHT e	{ $$ = newbin(SHRIGHT, $1, $3, $2); }
	|	e '>' e		{ $$ = newbin('>', $1, $3, $2); }
	|	e '<' e		{ $$ = newbin('<', $1, $3, $2); }
	|	e '=' e		{ $$ = newbin('=', $1, $3, $2); }
	|	e EQ e		{ $$ = newbin(EQ, $1, $3, $2); }
	|	e LE e		{ $$ = newbin(LE, $1, $3, $2); }
	|	e GE e		{ $$ = newbin(GE, $1, $3, $2); }
	|	e NE e		{ $$ = newbin(NE, $1, $3, $2); }
	|	e OROR e	{ $$ = newbin(OROR, $1, $3, $2); }
	|	e ANDAND e	{ $$ = newbin(ANDAND, $1, $3, $2); }
	|	e ASGAND e	{ $$ = newbin(ASGAND, $1, $3, $2); }
	|	e ASGOR e	{ $$ = newbin(ASGOR, $1, $3, $2); }
	|	e ASGXOR e	{ $$ = newbin(ASGXOR, $1, $3, $2); }
	|	e ASGMOD e	{ $$ = newbin(ASGMOD, $1, $3, $2); }
	|	e ASGSHLEFT e	{ $$ = newbin(ASGSHLEFT, $1, $3, $2); }
	|	e ASGSHRIGHT e	{ $$ = newbin(ASGSHRIGHT, $1, $3, $2); }
	|	e ASGPLUS e	{ $$ = newbin(ASGPLUS, $1, $3, $2); }
	|	e ASGMINUS e	{ $$ = newbin(ASGMINUS, $1, $3, $2); }
	|	e ASGTIMES e	{ $$ = newbin(ASGTIMES, $1, $3, $2); }
	|	e ASGDIV e	{ $$ = newbin(ASGDIV, $1, $3, $2); }
	|	e '?' cme ':' e	{ $$ = newbin('?', $1, newbin(':', $3, $5, $2), $2); }
paren_follow:	type_specifier abstract_declarator ')' e
				{ $$ = newbin(CAST, newbin(DECLARE, $1, $2, $3), $4, $3); }
	|	cme ')'		{ $$ = $1; }
cme:		e		{ $$ = $1 && $1->type == ',' ? newbin(',', $1, 0, $1->line) : $1; }
	|	e ',' cme	{ $$ = newbin(',', $1, $3, $2); }
funcarglist:	e
	|	e ',' funcarglist { $$ = newbin(ARGLIST, $1, $3, $2); }
funcargs:			{ $$ = 0; }
	|	funcarglist
type_specifier:	type_list
	|	UNIONSTRUCT '{' struct_decl_list '}'
				{ $$ = newbin($1->type, 0, $3, $2);
				  $$->flags = $1->flags; }
	|	UNIONSTRUCT IDENT optstruct_decl_list
				{ $$ = newbin($1->type, $2, $3, $3 ? $3->line : -1);
				  $$->flags = $1->flags; }
	|	ENUM '{' enum_decl_list '}'{ $$ = newbin(ENUM, 0, $3, $2); }
	|	ENUM IDENT optenum_decl_list
				{ $$ = newbin(ENUM, $2, $3, $1); }
	|	STORAGE opt_type{ $$ = $1 == 0 ? $2 : $2 == 0 ? $1
					: newbin(' ', $1, $2, -1); }
type_list:	TYPE
	|	TYPE type_list	{ $$ = newbin(' ', $1, $2, -1); }
abstract_declarator:		{ $$ = 0; }
	|	abstract_declarator '(' abstract_declarator ')'
				{ if ($3 == 0 || $1 != 0) $$ = newbin('(', $1, $3, $2);
				  else $$ = $3; }
	|	'*' abstract_declarator		{ $$ = newbin('I', 0, $2, $1); }
	|	abstract_declarator '[' opte ']'{ $$ = newbin('[', $1, $3, $2); }
optstruct_decl_list:		{ $$ = 0; }
	|	'{' struct_decl_list '}'	{ $$ = $2; }
optenum_decl_list:		{ $$ = 0; }
	|	'{' enum_decl_list '}'	{ $$ = $2; }
enum_decl_list:	enumerator
	|	enumerator ',' enum_decl_list
				{ $$ = $1==0 ? $3 : $3 == 0 ? $1 : newbin(',', $1, $3, $2); }
enumerator:			{ $$ = 0; }
	|	e

struct_decl_list:		{ $$ = 0; }
	|	struct_decl_list struct_decl	{ $$ = argappend($1, $2, ';'); }
struct_decl:	type_specifier struct_declarator_list ';'
				{ $$ = newbin(DECLARE, $1, $2, $3); }
struct_declarator_list:	struct_declarator
	|	struct_declarator ',' struct_declarator_list { $$ = newbin(',', $1, $3, $2); }
struct_declarator:
		declarator
	|	declarator ':' e	{ $$ = newbin(':', $1, $3, $2); }
	|	':' e			{ $$ = newbin(':', 0, $2, $1); }
declarator:	IDENT
	|	'(' declarator ')'	{ $$ = $2; }
	|	'*' declarator		{ $$ = newbin('I', 0, $2, $1); }
	|	declarator '(' funcargs ')'	{ $$ = newbin('(', $1, $3, $2); }
	|	declarator '[' opte ']'	{ $$ = newbin('[', $1, $3, $2); }
opte:				{ $$ = 0; }
	|	cme
declaration:	type_specifier init_declarator_list_opt ';'
				{ $$ = newbin(DECLARE, $1, $2, $3); }
init_declarator_list_opt:	{ $$ = 0; }
	|	init_declarator_list
init_declarator_list:
		init_declarator
	|	init_declarator ',' init_declarator_list
				{ $$ = newbin(',', $1, $3, $2); }
init_declarator:declarator
	|	declarator '=' initializer	{ $$ = newbin('=', $1, $3, $2); }
initializer:		{ $$ = 0; }
	|	e
	|	'{' initializer_list '}'	{ $$ = $2; }
initializer_list: initializer
	|	initializer ',' initializer_list { $$ = newbin('{', $1, $3, $2); }
declaration_list: declaration
	|	declaration_list declaration { $$ = argappend($1, $2, ';'); }
opt_declaration_list:		{ $$ = 0; }
	|	declaration_list

statement_list:	statement
	|	statement_list statement	{ $$ = argappend($1, $2, ';'); }
opt_statement_list:		{ $$ = 0; }
	|	statement_list
optelse:				{ $$ = 0; }
	|	ELSE statement	{ $$ = $2; }
statement:	cme ';'
	|	'{' opt_declaration_list opt_statement_list '}'
				{ $$ = argappend($2, $3, ';'); }
	|	IF '(' cme ')' statement optelse
				{ $$ = newbin('?', $3, newbin(':', $5, $6, $2), $2); }
	|	WHILE '(' cme ')' statement
				{ $$ = newbin(WHILE, $3, $5, $2); }
	|	DO statement WHILE '(' cme ')'
				{ $$ = newbin(DO, $5, $2, $1); }
	|	FOR '(' opte ';' opte ';' opte ')' statement
				{ $$ = newbin(FOR, newbin(ARGLIST, $3, $5, $2),
					      newbin(ARGLIST, $7, $9, $2), $2); }
	|	SWITCH '(' cme ')' statement
				{ $$ = newbin(SWITCH, $3, $5, $2); }
	|	CASE cme ':' statement
				{ $$ = newbin(CASE, $2, $4, $3); }
	|	DEFAULT ':' statement
				{ $$ = newbin(DEFAULT, 0, $3, $2); }
	|	BREAK ';'	{ $$ = newbin(BREAK, 0, 0, $2); }
	|	CONTINUE ';'	{ $$ = newbin(CONTINUE, 0, 0, $2); }
	|	RETURN opte ';'	{ $$ = newbin(RETURN, 0, $2, $1); }
	|	GOTO IDENT ';'	{ $$ = newbin(GOTO, 0, $2, $1); }
	|	IDENT ':' statement
				{ $$ = newbin('L', $1, $3, $2); }
	|	replace_key statement WITH statement
				{ $$ = 0; addrule($2, $4, $1);
				  protectstorage(); }
	|	PREFIX '(' funcargs ')' statement
				{ $$ = newbin('(', $1, argappend($3, $5, ARGLIST), $2); }
	|	DEFPREFIX '(' IDENT ',' IDENT ')' ';'
				{ $$ = 0; defprefix($3, $5); }
	|	';'		{ $$ = 0; }
	|	error ';'	{ $$ = 0; }
opt_type:			{ $$ = 0; }
	|	type_specifier
opt_init_declarator_list:	{ $$ = 0; }
	|	init_declarator_list
external_definition:	opt_type opt_init_declarator_list ';'
				{ $$ = $1 || $2 ? newbin(DECLARE, $1 ? $1 : int_key, $2, $3) : 0; }
	|	procdecl
	|	PROCSET '(' cme ')' procdecl
				{ $$ = newbin('(', procexpand_key, newbin(ARGLIST, $3, $5, $2), $2); }
	|	replace_key statement WITH statement
				{ $$ = 0; addrule($2, $4, $1); }
	|	DEFPREFIX '(' IDENT ',' IDENT ')' ';'
				{ $$ = 0; defprefix($3, $5); }
replace_key:	REPLACE		{ $$ = 0; }
	|	REPLACEAFTER	{ $$ = 1; }
procdecl:	opt_type declarator struct_decl_list
		'{' opt_declaration_list opt_statement_list '}'
				{ $$ = newbin(PROCEDURE, newbin(DECLARE, $1 ? $1 : int_key, $2, $4),
					newbin(',', $3, argappend($5, $6, ';'), $4), $4); }
