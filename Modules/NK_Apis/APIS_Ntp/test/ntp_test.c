#include <stdio.h>
#include "APIS_Export.h"

int main(int argc, char* argv[])
{
	
	APIS_NTP_Start(NULL, NULL, 8*60, 60);
	system("date");
	while(1)sleep(4);
	return 0;
}
