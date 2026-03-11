#ident "@(#)timer.cc	1.4 90/08/29 Copyright 1990 Sun Microsystems, Inc."

#include <doc/timer.h>
void
TIMER:: Start()
{
	ftime(&start_time);
	getrusage(RUSAGE_SELF,&Start_time);
}
void
TIMER :: Stop()
{
	ftime(&stop_time);
	getrusage(RUSAGE_SELF,&Stop_time);

	elapsed.tv_sec = stop_time.time - start_time.time ;
	elapsed.tv_usec = (stop_time.millitm - start_time.millitm) * 1000;
	if (elapsed.tv_usec < 0){
		elapsed.tv_sec --;
		elapsed.tv_usec += 1000000;
	}

	user.tv_sec = Stop_time.ru_utime.tv_sec - Start_time.ru_utime.tv_sec;
	user.tv_usec = Stop_time.ru_utime.tv_usec - Start_time.ru_utime.tv_usec;
	if (user.tv_usec < 0){
		user.tv_sec --;
		user.tv_usec += 1000000;
	}

	system.tv_sec = Stop_time.ru_stime.tv_sec - Start_time.ru_stime.tv_sec;
	system.tv_usec = Stop_time.ru_stime.tv_usec - Start_time.ru_stime.tv_usec;
	if (system.tv_usec < 0){
		system.tv_sec --;
		system.tv_usec += 1000000;
	}
}
TIMER:: operator char*()
{
static 	char	buf[128];
	
	sprintf(buf,"%d.%03d elapsed (%d.%03d usr, %d.%03d sys)", 
				elapsed.tv_sec,	elapsed.tv_usec/1000 ,
				user.tv_sec,	user.tv_usec / 1000,
				system.tv_sec,	system.tv_usec / 1000 );
	return buf ;
}
ostream &
operator <<  (ostream &ostr, TIMER &t)
{
	ostr << "------------------ TIMER ------------------" << endl ;
	ostr << "Elapsed                         \t"	
				<< t.elapsed.tv_sec	<< " secs "
				<< t.elapsed.tv_usec	<< " usecs"	<< endl;	  
	ostr << "User                            \t"	
				<< t.user.tv_sec 	<< " secs " 
				<< t.user.tv_usec 	<< " usecs" 	<< endl;
	ostr << "System                          \t"	
				<< t.system.tv_sec 	<< " secs " 
				<< t.system.tv_usec 	<< " usecs" 	<< endl;

	ostr << "page faults not requiring I/O   \t" 
	     << t.Stop_time.ru_minflt - t.Start_time.ru_minflt 		<< endl ;
	ostr << "page faults requiring I/O       \t"
	     << t.Stop_time.ru_majflt - t.Start_time.ru_majflt 		<< endl ;
	ostr << "swaps                           \t"
	     << t.Stop_time.ru_nswap - t.Start_time.ru_nswap 		<< endl ;
	ostr << "block input operations          \t"
	     << t.Stop_time.ru_inblock - t.Start_time.ru_inblock 	<< endl ;
	ostr << "block output operations         \t"
	     << t.Stop_time.ru_oublock - t.Start_time.ru_oublock 	<< endl ;
	ostr << "voluntary context switches	 \t"
	     << t.Stop_time.ru_nvcsw - t.Start_time.ru_nvcsw 		<< endl ;
	ostr << "involuntary context switches	 \t"
	     << t.Stop_time.ru_nivcsw - t.Start_time.ru_nivcsw 		<< endl ;

	return ostr;
}
