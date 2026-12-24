#include <cstdio>
#include <thread>

thread_local int counter = 41;
static thread_local int hidden = 1;

int
main()
{
	int threadResult = 0;
	std::thread thread([&] { threadResult = ++counter + hidden; });
	thread.join();
	int mainResult = ++counter + hidden;
	printf("main %d, thread %d\n", mainResult, threadResult);
	return mainResult == 43 && threadResult == 43 ? 0 : 1;
}
