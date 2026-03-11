#ident "@(#)dlextnutil.c	1.1 90/11/07 LIBX11DIX SMI"
 
/*
 * Copyright (c) 1987-1990 by Sun Microsystems, Inc.
 * All Rights Reserved.
*/
 

#include <stdio.h>
#include <values.h>
#include <sys/param.h>
#include <sys/dir.h>
#include <server/server.h>
#include <NeWS/psio.h>
#include <X11server/dlextnst.h>

#define SPECIFIC     1
#define SKIP_DOT(str)  ((*str == '.')  ? ++str : str)
#define EMPTY(str) ((str == NULL) || (*str == '\0'))
#define isdigit(c) (((c) >= '0') && ((c) <= '9') ? 1:0)

/*
 * open_extn_tbl() looks for a file specified in "file", first, in
 * DL_LOCAL_PATH/DL_TBL_LOCATION (see X11server/dlextnst.h) and then in 
 * OPENWINHOME/DL_TBL_LOCATION.
 * It places the actual location of "file" in "homepath"
 * Returns:
       FILE pointer for Success
       NULL for Failure
 *
*/  


FILE *open_extn_tbl(file,homepath)
  char *file;
  char *homepath;
{
   char *home[2];
   char tbl[DL_LINESIZE];
   FILE *fp = NULL;
   register int i = 0;
   extern char *getenv();

   home[0] = DL_LOCAL_PATH;
   home[1] = getenv("OPENWINHOME");

   for(i = 0; i < 2; i++) {
        sprintf(tbl, "%s%s/%s", home[i], DL_TBL_LOCATION,file);
        if ((fp = fopen(tbl, "r")) != NULL) {
		sprintf(homepath, "%s%s",home[i],DL_TBL_LOCATION);
                break;
        }
   }
 
   return(fp);

}


int 
get_field_info(line, index, length)
  char *line;      /* IN */
  int  *index;     /* OUT */
  int  *length;    /* OUT */
{
  register i, j;
 
            i  = 0;
            j  = 0;
 
            while((line[i] == ' ') || (line[i] == '\t')) i++;
            *index = i;
 
            while((line[i] != ' ') && (line[i] != '\t') && (line[i] != '\n')) {
                i++;
                j++;
            }
 
            *length = j;
            return(j);
}


/* get_fileds() gives info about the fields (nfields) of "buffer".
 * The fields should be separated atleast by one white space.
 * It places starting position and length of the fields in "indexvec"
 * and "lenvec" arrays.
 * Returns:
 *      number of fields found in the "buffer"
*/ 

int
get_fields(buffer,nfields,indexvec, lenvec)
   char *buffer;
   int nfields;
   int *indexvec, *lenvec;
{

   register int buff_index = 0;
   register int i = 0;
   int index = 0;

        while((buffer[buff_index] == ' ') || (buffer[buff_index] == '\t'))
                buff_index++;
 
        if(buffer[buff_index] == '#')
                return(0);
 

        for(i = 0; i < nfields; i++) {
                if(get_field_info(&buffer[buff_index], &index, &lenvec[i])) {
                        indexvec[i] = buff_index + index ;
                        buff_index += index + lenvec[i];
                }
                else
                        break;
        }

	return(i);
}


/*
 * Search for the specified shared object(sh_ob) in the specified dir. 
 * If version number is not specified, find a shared object with 
 * highest version. 
 * Returns:
 *    0 for Success, then sh_ob contains the available shared object in dir.
 *    1 for Failure.
 */

int 
get_so_name(dir, sh_ob)
  char *dir;            /* location of shared objcets */                 
  char *sh_ob;          /* share object name */
{
    char *p;
    char version[DL_SO_LEN];
    char file[DL_SO_LEN];
    int len = 0;
    int sh_ob_len = 0;
    DIR *dirp;
    register struct direct *dp;
    int maj = -MAXINT;
    int min = -MAXINT;
    int cmp = 0;
    int flag = 0;

/*
    * determine whether a specific version of 
    * the library is wanted.
*/


	*file = *version = '\0';
	p = sh_ob;
	while (*p != '\0') {
        	len++;
                if (*p != '.') 
			p++;
                else
                        break;
        }
        if (*p == '.') {
                if (strncmp(++p, "so", 2))
			return(1);
                else {
                        flag = SPECIFIC;
                        sh_ob_len =  p - sh_ob + 3;
                        if (!find_digit(p + 3,'.', &p, &maj))
				return(1);
                        if (!find_digit(++p, '.', &p, &min))
				return(1);
                }
        } 
	else 
		strcat(sh_ob, ".so.");

        sprintf(version,"%d.%d", maj, min);
        len = strlen(sh_ob);

/*
         * open the directory, dir
*/

        dirp = opendir(dir);
        if (dirp == NULL)
                return (1);
        
        for (dp = readdir(dirp); dp != NULL; dp = readdir(dirp)) {
                if (!strncmp(sh_ob , dp->d_name, len)) {
                        if (flag == SPECIFIC) {
                                strncpy(file, dp->d_name, sh_ob_len);
				file[sh_ob_len] = '\0';
				break;
                        } 
			else {
                              if (((cmp = verscmp(&(dp->d_name[len]), 
                                    version)) > 0) || ((cmp == 0) && 
                                                        (*file == NULL))) {
                                        strncpy(file, dp->d_name, len);
					file[len] = '\0';
                                        *version = '\0';
                                        strcpy(version, dp->d_name + len);
                                }
                        }
                }
        }
        closedir(dirp);
        if (*file == NULL) 
                return (1);
         
	else {
                strcpy(sh_ob, file);
                strcat(sh_ob, version);
	}

        return (0);
}
 
/*
 * Test whether the string is of digit[.digit]* format
 */

int
rest_ok(str)
        char *str;                      /* input string */
{
        int dummy = 0;                      /* integer place holder */
        int valid = 1;                  /* return flag */

        while (!EMPTY(str)) {
                if (!find_digit(str, '.', &str, &dummy)) {
			valid = 0;
			break;
                }
                if (EMPTY(str)) 
                        break;
                else 
			SKIP_DOT(str);
        }
        return(valid);
}
 
/*
 * Compare 2 strings and test whether they are of the form digit[.digit]*.
 * It will return -1, 0, or 1 depending on whether dstr1 is less, equal or
 * greater than dstr2 
 */

int
verscmp(dstr1, dstr2)
        char *dstr1;                     /* input string */
        char *dstr2;                     /* input string */
{


        char *pdstr1 = dstr1;              
        char *pdstr2 = dstr2;             
        int  valid = 0;            /* is dstr1 a valid string */
        int digit1 = 0;            /* int that dstr1 represents */
        int digit2 = 0;            /* int that dstr2 represents */
 
        while ((valid = find_digit(pdstr1,'.', &pdstr1, &digit1)) &&
                find_digit(pdstr2,'.', &pdstr2, &digit2) && 
                (digit1 == digit2)) {

               if (EMPTY(pdstr1) && EMPTY(pdstr2))
                        return(0);
                else if (EMPTY(pdstr1) && !EMPTY(pdstr2) && 
                              rest_ok(SKIP_DOT(pdstr2)))
                        return(-1);
                else if (EMPTY(pdstr2) && !EMPTY(pdstr1) && 
                              rest_ok(SKIP_DOT(pdstr1)))
                        return(1);
                pdstr1++; pdstr2++;
        }
        if (!valid)
                return(-1);
        else if (digit1 < digit2) 
                return(-1);
        else if ((digit1 > digit2) && rest_ok(SKIP_DOT(pdstr1)))
                return(1);
        else return(-1);
}

 
/*
 * find_digit attempts to interpret a collection of characters between 
 * delimiters  as a decimal digit. It stops interpreting when it reaches 
 * a delimiter or character does not represent a digit. 
 * In the first case it returns success and in the latter failure.
 */


int
find_digit(idstr, delimit, odstr, digit)
        char *idstr;                   /* input string */
        char delimit;                  /* delimiter */
        char **odstr;                  /* output string pointing to  del. or 
                                          illegal character */
        int *digit;                    /* digit that the dstr represents */
{
        char ch = '\0';                /* current char */
        int num = 0;                   /* working copy of digit */
        int neg = 0;                   /* is number negative */
 
        if (odstr != (char **)0)
                *odstr = idstr; /* in case no number is formed */
 
        if (EMPTY(idstr))
                return(0);
 
        if (!isdigit(ch = *idstr) && (ch == '-')) {
                neg++;
                ch = *++idstr;
        };
        if (EMPTY(idstr) || !isdigit(ch))
                return(0);
 
 
        while (isdigit(ch = *idstr) && (*idstr++ != '\0')) {
                num *= 10;
                num += ch - '0';
        };
        if (odstr != (char **)0)
                *odstr = idstr;
 
        if ((*idstr == '\0') || (*idstr == delimit)) {
                *digit = neg ? -num : num;
                return (1);
        };
        return (0);
}

