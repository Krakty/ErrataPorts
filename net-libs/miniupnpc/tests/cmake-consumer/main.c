/* Includes the header as <miniupnpc.h>, which only works through the
   include directory exported by the miniupnpc CMake package. */
#include <miniupnpc.h>
#include <stdio.h>

int
main(void)
{
	printf("MINIUPNPC_API_VERSION %d\n", MINIUPNPC_API_VERSION);
	return 0;
}
