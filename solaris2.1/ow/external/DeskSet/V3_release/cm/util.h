/*	static  char sccsid[] = "@(#)util.h 2.7 91/03/19 Copyr 1991 Sun Microsystems, Inc."; 
*/

/*	util.h		*/

#define DEFAULT_FONT "/usr/lib/fonts/fixedwidthfonts/screen.r.7"
#define MAXSTRING 80

#ifndef SVR4
#define MAXNAMELEN 255  /*for SVR4: defined in <sys/param.h> to be 256 */

#endif "SVR4"
#define LASTINT 999999999
#define CERROR	1
#define PWERROR	2
#define DOTS(a)	(a[0] == '.' && \
	(a[1] == 0 || (a[1] == '.' && a[2] == 0)))

typedef enum {false, true} Boolean;
	
typedef struct lines {
	char *s;
	struct lines *next;
} Lines;

/*	1. Take a glob of text and break it down into lines	*/
extern Lines	*text_to_lines(/* char *s; int n; */);

/*	2. Destroy a linked list of lines created by 'to_lines' */
extern void	destroy_lines(/* Lines *l */);

/*	3. Strip the carriages returns out of the string	*/
extern char	*cr_to_str(/* char *s */);

/*	4. Convert string to lower case	*/
extern void	lowercase(/* char *s */);

/*	Copies of the string functions from the library with
	bug fixes -- ie. NULL checking & bounds checking.	*/

/*	5. Compute the length of a string			*/
extern int	cm_strlen(/* char *s */);

/*	6. Return a copy of s2 in s1. No storage alloc.		*/
extern char	*cm_strcpy(/* char *s1, *s2 */);

/*	7. Return a copy of s1. Storage alloc.			*/
extern char	*cm_strdup(/* char *s1 */);

/*	8. Concatenate s2 onto s1. No storage alloc.		*/
extern char	*cm_strcat(/* char *s1, *s2 */);

/*	9. Substring s, beginning a position m, for n places.
	   Storage alloc.					*/
extern char	*substr(/* char *s; int m, n */);

/*	10.Extract from foo@bar, foo. Storage alloc.		*/
extern char	*str_to_name(/* char *s */);

/*	11.Extract from foo@bar, bar. Storage alloc.		*/
extern char	*str_to_host(/* char *s */);

/*	12.Transform string patters of \\ into \ and
	   \n into carriage returns. Storage alloc.		*/
extern char	*str_to_cr(/* char *s */);

/*	13.Check if automounter is running			*/
extern int	check_automounter();

/*	14.Allocator package wrapped around malloc which gives
	diagnostic feedback upon failures.			*/
extern char	*ckalloc();

/*	15.Optional diagnostic proc used with ckalloc		*/
extern void	syserr(/* char *msg; int a1, a2, a3 */);

/*	16. returns `Calendar Manager : current release name`. */
extern char*	cm_get_relname();

/*	17. returns true or false  				*/
extern Boolean	has_whitespace();

/* definitions to satisfy saberC */
extern char *strncat();

/* Routines for processing multibyte strings */
extern int cm_mbstrlen();
extern char *cm_mbchar ();
