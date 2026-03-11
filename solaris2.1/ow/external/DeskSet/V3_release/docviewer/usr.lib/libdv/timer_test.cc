
#include <doc/timer.h>

main()
{
TIMER	tim;

	tim.Start();
	for (int i=0; i<1000000; i++) ;
	tim.Stop();

	cout << (char*) tim << endl;

	cout << tim ;
}
