#include <errno.h>
#include <string.h>
char * getenv(char * name);
int putenv(char * name_equals_value);

/*
 * Use this routine to fetch the value that should be
 * passed on to the next display process.
 */
char *
get_auth_path(void)
{
/*
 * This always returns _some_ path ...but not
 * necessarily a path to a file that really
 * exists and contains the right thing.
 *
 * This algorithm promises that if the desired
 * file exists it will return the right path.  
 * However if the desired file does not exist
 * it will return a path that points to where
 * it _should_ have been.
 */
	char * retval;
	char workbuffer[1050];

	if ((retval = getenv("XAUTHORITY")) != NULL) {
		return retval;
	} else if ((retval = getenv("HOME")) != NULL) {
		strcpy(workbuffer, retval);
		strcat(workbuffer, "/");
		strcat(workbuffer, ".Xauthority");
		return(strdup(workbuffer));
	} else {
		strcpy(workbuffer, "/");
		strcat(workbuffer, ".Xauthority");
		return(strdup(workbuffer));
	}
}

/*
 * Forward declaration of locally defined utility
 * routine used by env_init().
 */
static int is_env_string(char * argptr);

/*
 * Use this routine to pass arbitrary environment values
 * from one display process to another without having
 * the "framework" do it for us.  Call this routine 
 * in main(), after setlocale() and before xv_init().  
 */
void
env_init(int * argcp, char * argv[])
{
#define argc (*argcp)
	int i, j;
	int rc;
	char * new_env_val;

	for (i = 1; i < argc; ++i) {
		if (argv[i] == NULL) {
			/* _should_ never happen  ...but */
			break;
		}
		if (is_env_string(argv[i])) {
			/* set new value */
			new_env_val = strdup(&(argv[i][1]));
			rc = putenv(new_env_val);
			/* remove string from command line */
			for (j = i; j < argc; ++j) {
				argv[j] = argv[j+1];
			}
			argv[argc] = NULL;
			--argc;
			/* restart at current slot */
			--i;
		}
	}

	return;
}

static int
is_env_string(char * argptr)
{
	char nextchar;
		if (*(argptr++) != '-') {
			return 0;
		}
		if (! isupper(*(argptr++))) {
			return 0;
		}
		while ((nextchar = *(argptr++)) != '\0') {
			if (nextchar == '\0') {
				return 0;
			}
			if (nextchar == '=') {
				return 1;
			}
			if (!isupper(nextchar)) {
				return 0;
			}
		}
		return 0;
}
