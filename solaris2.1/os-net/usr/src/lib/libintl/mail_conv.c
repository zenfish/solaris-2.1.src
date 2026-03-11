#include <stdio.h>
#include <locale.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include <sys/param.h>

/*
 *
 */

/* */
#define	_MAIL_CONV	"/usr/lib/locale/%s/LC_CTYPE/mailconv/%s.so"

/* */
#define	_MAIL_CONV_PATH	"MAIL_CONV_PATH"

/* */
#define	DEFAULT_CONV	"default"

/* */
#define	_EUC_CONV	"_euc_conv_"

/* */
enum euc_action {EUC_ENCODE, EUC_DECODE, EUC_RESET_STATE};

#pragma weak mail_conv = _mail_conv
int
_mail_conv(const char *from, char *to, size_t size,
	const char *encode, enum euc_action action)
{

	char *locale;
	const char *encode_type;
	char *p, *ep;
	void *h;
	int n;
	int (*func)();
	char libname[MAXPATHLEN];
	static char *pre_locale = NULL;
	static char *pre_encode_type = NULL;
	static void *pre_h = NULL;
	static int (*pre_func)();

	if ((locale = setlocale(LC_CTYPE, (char *)NULL)) == NULL)
		return (noconv(from, to, size, action));

	if (encode == NULL)
		encode_type = DEFAULT_CONV;
	else
		encode_type = encode;

	if (pre_h != NULL && pre_locale != NULL && pre_encode_type != NULL) {
		if (!strcmp((const char *)pre_locale,
			(const char *)locale) &&
			!strcmp((const char *)pre_encode_type,
			(const char *)encode_type)) {
			func = pre_func;
			goto opend;
		}
		free((void *)pre_locale);
		pre_locale = NULL;
		free((void *)pre_encode_type);
		pre_encode_type = NULL;
		dlclose(pre_h);
		pre_h = NULL;
	}

	p = libname;
#ifdef DEBUG
	if (ep = getenv((const char *)_MAIL_CONV_PATH)) {
		strcpy(libname, ep);
		p += strlen(ep);
	}
#endif /* DEBUG */
	sprintf(p, _MAIL_CONV, locale, encode_type);

	h = dlopen(libname, RTLD_LAZY);
	if (dlerror() != NULL)
		return (noconv(from, to, size, action));

	func = (int (*)())dlsym(h, _EUC_CONV);
	if (dlerror() != NULL) {
		dlclose(h);
		return (noconv(from, to, size, action));
	}

opend:
	n = (*func)(from, to, size, action);

	if (pre_h == NULL && pre_locale == NULL && pre_encode_type == NULL) {
		pre_h = h;
		if ((pre_locale = (char *)malloc(strlen(locale)+1)) != NULL) {
			strcpy(pre_locale, locale);
			if ((pre_encode_type =
			(char *)malloc(strlen(encode_type)+1)) != NULL) {
				strcpy(pre_encode_type, encode_type);
				pre_func = func;
			} else {
				pre_h = NULL;
				pre_locale = NULL;
				dlclose(h);
			}
		} else {
			pre_h = NULL;
			dlclose(h);
		}
	}

	return (n);
}

static int
noconv(from, to, size, action)
char *from, *to;
size_t size;
enum euc_action action;
{
	int n;

	if (action == EUC_RESET_STATE)
		return (1);

	n = size;

	while (size--)
		*to++ = *from++;

	return (n);
}
