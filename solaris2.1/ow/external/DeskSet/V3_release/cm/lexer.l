%{
static char sccsid[] = "@(#)lexer.l 1.8 90/02/26 Copyr 1988 Sun Micro";

#include "rtable3.h"
#include <sys/param.h>
#include <string.h>
#include <rpc/rpc.h>
#include "util.h"
#include "parser.h"

int externNumberVal;
char *externQuotedString;
Period externPeriod;
Appt_Status externApptStatus;
WeekIndex externWeekIndex;
Tag externTag;
Privacy_Level externPrivacy;

%}
%%

\*\*\*\*.*	;
add		return (ADD);
remove		return (REMOVE);
access		return (ACCESS);
deny		return (DENY);

single		{externPeriod.period=single;		return (PERIODVAL);}
daily		{externPeriod.period=daily;		return (PERIODVAL);} 
weekly		{externPeriod.period=weekly;		return (PERIODVAL);}
biweekly	{externPeriod.period=biweekly;		return (PERIODVAL);}
monthly		{externPeriod.period=monthly;		return (PERIODVAL);}
yearly		{externPeriod.period=yearly;		return (PERIODVAL);}
nthWeekday	{externPeriod.period=nthWeekday;	return (PERIODVAL);}
everyNthDay	{externPeriod.period=everyNthDay;	return (PERIODVAL);}
everyNthWeek	{externPeriod.period=everyNthWeek;	return (PERIODVAL);}
everyNthMonth	{externPeriod.period=everyNthMonth;	return (PERIODVAL);}

first		{externWeekIndex=first; return (WEEKINDEX);}
second		{externWeekIndex=second;return (WEEKINDEX);}
third		{externWeekIndex=third; return (WEEKINDEX);}
fourth		{externWeekIndex=fourth;return (WEEKINDEX);}
fifth		{externWeekIndex=fifth; return (WEEKINDEX);}
last		{externWeekIndex=last;  return (WEEKINDEX);}

active		{externApptStatus=active;	return (APPTSTATUSVAL);}
pendingAdd	{externApptStatus=pendingAdd;	return (APPTSTATUSVAL);}
pendingDelete	{externApptStatus=pendingDelete;return (APPTSTATUSVAL);}
committed	{externApptStatus=committed;	return (APPTSTATUSVAL);}
cancelled	{externApptStatus=cancelled;	return (APPTSTATUSVAL);}
completed	{externApptStatus=completed;	return (APPTSTATUSVAL);}


appointment	{externTag.tag=appointment;	return(TAGSVAL);}
reminder	{externTag.tag=reminder;	return(TAGSVAL);}
otherTag	{externTag.tag=otherTag;	return(TAGSVAL);}
holiday		{externTag.tag=holiday;		return(TAGSVAL);}
toDo		{externTag.tag=toDo;		return(TAGSVAL);}

public		{externPrivacy=public;		return(PRIVACYVAL);}
private		{externPrivacy=private; 	return(PRIVACYVAL);}
semiprivate	{externPrivacy=semiprivate; 	return(PRIVACYVAL);}

Version		return(VERSION);
:		return(COLON);
\,		return(COMMA);
[0-9]+		{externNumberVal=atoi(yytext); return(NUMBER);}
\"[^"]*		{if (yytext[yyleng-1]=='\\')
		  yymore();
		else {
		  u_char doublequote = input();
		  /* Lex can't handle 8-bit char string.  This is a hack but it
		   * does not work if the string starts with \ and followed by
		   * any 8-bit chars because lex takes different path.
		   */
		  if ((doublequote >= 0240) && (doublequote <= 0377)) {
			do {
				yytext[yyleng++] = doublequote;
				while ((doublequote = input()) == '\\') {
					u_char c;
					if ((c = input()) == '\\')
						yytext[yyleng] = '\\';
					else if (c == 'n')
						yytext[yyleng] = '\n';
					else if (c == 't')
						yytext[yyleng] = '\t';
					else if (c == '"')
						yytext[yyleng] = '"';
					else
						break;
					yyleng++;
					continue;
				}
			} while (doublequote != '"');
			yytext[yyleng] = '\0';
		  }
		  if (doublequote != '"') {
			yyerror ("missing matching \"");
/*
			exit(-1); 
*/
		  }
		  else {
		  	externQuotedString = (char *) ckalloc(strlen(yytext));
		  	(void) strcpy (externQuotedString, yytext+1);
		  	return (QUOTEDSTRING);
		  }
		 }
		}
duration 	return(DURATION); 
period		return(PERIOD); 
ntimes		return(NTIMES); 
\(		return(OPENPAREN); 
\)		return(CLOSEPAREN); 
what		return(WHAT);
details		return(DETAILS);
mailto		return(MAILTO);
exceptions	return(EXCEPTION);
attributes	return(ATTRIBUTES);
author		return(AUTHOR);
key		return(KEY);
read		return(READ);
write		return(WRITE);
delete		return(DELETE);
exec		return(EXEC);
apptstat	return(APPTSTATUS);
tags		return(TAGS);
privacy		return(PRIVACY);
[ \t\n]		;

%%

yywrap()
{
	fclose (yyin);
	return (1);
}
setinput (f)
	FILE* f;
{
	yyin = f;
}


