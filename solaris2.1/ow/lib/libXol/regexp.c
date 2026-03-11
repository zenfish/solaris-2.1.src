/*	Copyright (c) 1990 UNIX System Laboratories, Inc.	*/
/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF     	*/
/*	UNIX System Laboratories, Inc.                     	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/* XOL SHARELIB - start */
/* This header file must be included before anything else */
#ifdef SHARELIB
#include <Xol/libXoli.h>
#endif
/* XOL SHARELIB - end */

#ifndef NOIDENT
#ident	"@(#)olmisc:regexp.c	1.2"
#endif

/*
 * regcmp.c
 *
 */

#include <stdio.h>
#include <string.h>

#include <X11/IntrinsicP.h>
#include <X11/StringDefs.h>

#include <OpenLook.h>
#include <strutil.h>
#include <memutil.h>
#include <buffutil.h>
#include <regexp.h>

typedef Bufferof(char *) StringBuffer;

typedef struct _Match
   {
   StringBuffer * buffer;
   char           matchany;
   char           once;
   } Match;

#define ANYCHAR    ""
#define ANYCHARS   NULL
#define EXPINCRE   10
#define MATCHINCRE 10

static Match * expcmp();

static char * match_begins;


/*
 * expcmp
 *
 */

static Match * expcmp(exp)
char * exp;
{
static Match * match = NULL;
static char * prev  = NULL;

register int i = 0;
register int s;
char * current;

if ((prev == NULL) || (strcmp(prev, exp) != 0))
   {
   int l = strlen(exp);

   if (prev != NULL)
      {
      FREE(prev);
      for (i = 0; i < match-> buffer-> used; i++)
         if (match-> buffer-> p[i] != ANYCHAR &&
             match-> buffer-> p[i] != ANYCHARS)
            FREE(match-> buffer-> p[i]);
      }
   else
      {
      match = (Match *) MALLOC(sizeof(Match));
      match-> buffer = (StringBuffer *)AllocateBuffer(sizeof(char *), EXPINCRE);
      }

   prev                  = strcpy(MALLOC((unsigned)strlen(exp) + 1), exp);
   match-> buffer-> used = 0;
   match-> once          = (*exp == '^') ? 1 : 0;
   match-> matchany      = 0;

   for (i = match-> once; i < l; i++)
      {
      if (BufferFilled(match-> buffer))
         GrowBuffer(match-> buffer, EXPINCRE);
      switch (exp[i])
         {
         case '[':
            for (s = ++i; i < l && exp[i] != ']';i++)           ;
            current = strndup(&exp[s], i-s);
            break;
         case '*':
            if (BufferEmpty(match-> buffer))
               match-> matchany = 1;
/*
            else
*/
               current = ANYCHARS;
            break;
         case '?':
            current = ANYCHAR;
            break;
         default:
            current = strndup(&exp[i], 1);
            break;
         }
      match-> buffer-> p[match-> buffer-> used++] = current;
      }

   while (match-> buffer-> used != 0 && 
          match-> buffer-> p[match-> buffer-> used - 1] == ANYCHARS)
      match-> buffer-> used--;
   }

return (match);

} /* end of expcmp */
/*
 * strexp
 *
 * The \fIstrexp\fR function is used to perform a regular expression forward
 * scan of \fIstring\fR for \fIexpression\fR starting at \fIcurp\fR.
 * The regular expression language used is:
 *
 * .so CWstart
 *        c - match c
 *  [<set>] - match any character in <set>
 * [!<set>] - match any character not in <set>
 *        * - match any character(s)
 *        ^ - match must start at curp
 * .so CWend
 *
 * Return value:
 *
 * NULL is returned if expression cannot be found in string; otherwise
 * a pointer to the first character in the substring which matches
 * expression is returned.  The fucntion streexp(3) can be used to get
 * the pointer to the last character in the match.
 *
 * See also:
 *
 * strrexp(3), streexp(3)
 *
 * Synopsis:
 *
 *#include <expcmp.h>
 * ...
 */

extern char * strexp(string, curp, expression)
char * string;
char * curp;
char * expression;
{
Match * match = NULL;
char * found = NULL;

if ( curp == NULL  ||  expression == NULL ||
    *curp == '\0'  || *expression == '\0')
   return(NULL);

if ((match = expcmp(expression)) != NULL)
   {
   register int matchpos;
   char * pos;
   char * matchstart;
   char * stringend = &curp[strlen(curp)];

   if (match-> once && string != curp)
      return (NULL);

   matchstart = pos = curp;
   matchpos = 0;

   if (match-> buffer-> used != 0)
   do
      {

      if (matchpos < match-> buffer-> used &&
	match-> buffer-> p[matchpos] != ANYCHARS &&	
  (*match-> buffer-> p[matchpos] == '\0' ||
  (*match-> buffer-> p[matchpos] != '!' && strchr(match-> buffer-> p[matchpos], *pos) != NULL) ||
  (*match-> buffer-> p[matchpos] == '!' && strchr(match-> buffer-> p[matchpos], *pos) == NULL)))
         {
         match-> matchany = 0;
         if (matchpos == match-> buffer-> used - 1)
            match_begins = pos;
         if (++matchpos == match-> buffer-> used)
            found = matchstart;
         }
      else
         if (match-> buffer-> p[matchpos] == ANYCHARS)
            {
            for (; matchpos < match-> buffer-> used; matchpos++)
               if (match-> buffer-> p[matchpos] != ANYCHARS)
                  break;
            match-> matchany = 1;
            }
         else
            if (!match-> matchany)
               {
               matchpos = 0;
               matchstart = pos + 1;
               if (match-> once) break;
               }
      pos++;
      } while (found == NULL && pos != stringend);
   }

return (found);

} /* end of strexp */
/*
 * strrexp
 *
 * The \fIstrrexp\fR function is used to perform a regular expression backward
 * scan of \fIstring\fR for \fIexpression\fR starting at \fIcurp\fR.
 * The regular expression language used is:
 *
 * .so CWstart
 *        c - match c
 *  [<set>] - match any character in <set>
 * [!<set>] - match any character not in <set>
 *        * - match any character(s)
 *        ^ - match must start at curp
 * .so CWend
 *
 * Return value:
 *
 * NULL is returned if expression cannot be found in string; otherwise
 * a pointer to the first character in the substring which matches
 * expression is returned.  The fucntion streexp(3) can be used to get
 * the pointer to the last character in the match.
 *
 * See also:
 *
 * strexp(3), streexp(3)
 *
 * Synopsis:
 *
 *#include <expcmp.h>
 * ...
 */

extern char * strrexp(string, curp, expression)
char * string;
char * curp;
char * expression;
{
Match * match = NULL;
char * found = NULL;

if (expression == NULL || *expression == '\0')
   return(NULL);

if (curp == NULL) 
   curp = &string[strlen(string) - 1];

if (curp < string)
   return(NULL);

if ((match = expcmp(expression)) != NULL)
   {
   register int matchpos;
   char * pos;
   char * stringend = string;

   if (match-> once)
      {
      if (string != curp)
	 return (strexp(string, string, expression));
      }
   else
      if ((strexp(curp, curp, expression)) == curp)
         return(curp);

   pos = curp;
   matchpos = match-> buffer-> used - 1;

   if (match-> buffer-> used != 0)
   do
      {
      if (matchpos < match-> buffer-> used &&
  (*match-> buffer-> p[matchpos] == '\0' ||
  (*match-> buffer-> p[matchpos] != '!' && strchr(match-> buffer-> p[matchpos], *pos) != NULL) ||
  (*match-> buffer-> p[matchpos] == '!' && strchr(match-> buffer-> p[matchpos], *pos) == NULL)))
         {
         match-> matchany = 0;
         if (matchpos == match-> buffer-> used - 1)
            match_begins = pos;
         if (--matchpos == -1)
            found = pos;
         }
      else
         if (match-> buffer-> p[matchpos] == ANYCHARS)
            {
            for (; matchpos >= 0; matchpos--)
               if (match-> buffer-> p[matchpos] != ANYCHARS)
                  break;
            match-> matchany = 1;
            }
         else
            if (!match-> matchany)
               {
               matchpos = match-> buffer-> used - 1;
               if (match-> once) break;
               }
      pos--;
      } while (found == NULL && pos >= stringend);
   }

return (found);

} /* end of strrexp */
/*
 * streexp
 *
 * The \fIstreexp\fR function is used to retrieve the pointer of the last
 * character in a match found following a strexp/strrexp function call.
 *
 * See also:
 *
 * strexp(3), strrexp(3)
 *
 * Synopsis:
 *
 *#include <regexp.h>
 * ...
 */

extern char * streexp()
{

return (match_begins);

} /* end of streexp */
