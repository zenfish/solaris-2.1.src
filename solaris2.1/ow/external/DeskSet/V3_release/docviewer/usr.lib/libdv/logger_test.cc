#ident "@(#)logger_test.cc	1.1 9/5/90 Copyright 1990 Sun Microsystems, Inc."

#include <doc/common.h>
#include <doc/logger.h>

char   *progName;

#ifdef	DEBUG
int	debug = 0;
#endif	/* DEBUG */

main(int, char **argv)
{
	LOGGER *logger = new(LOGGER)("logger_test.log");

	progName = argv[0];

	(void) logger->Init();

	logger->LogIt("FOOBIE_BLETCH");

	(void) sleep(2);

	logger->LogIt("FOOBIE_BLETCH_DONE", "results=%s", "flim-flam");

	logger->LogIt("YADA-YADA", "This %s a %s of %s LogIt() %s",
		      "is", "test", "the", "function");

	(void) sleep(3);

	logger->LogIt("TEST_OVER");

	delete(logger);

	exit(0);
}
