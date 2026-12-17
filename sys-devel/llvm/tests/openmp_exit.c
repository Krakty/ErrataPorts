/*
 * Reproducer for the libomp shutdown abort on Haiku (haikuports#11972):
 * every OpenMP program ended with
 *   OMP: Error #179: Function sigaction failed:
 *   OMP: System error #-2147483643: Invalid Argument
 * and abort(), because __kmp_remove_signals() took sigismember()'s -1 for
 * signal 41 (NSIG is 65, the last signal 40) as "in the set".
 *
 *   clang -fopenmp openmp_exit.c -o openmp_exit && OMP_TOOL=disabled \
 *       ./openmp_exit
 * exits with status 0 and prints the thread count and the sum.
 * (OMP_TOOL=disabled keeps libomp from dlopen()ing and dlclose()ing
 * libarcher.so, which crashes on its own in a runtime_loader with lazy
 * binding that does not have runtime_loader/dlclose-terminate-before-unmap.)
 */

#include <omp.h>
#include <stdio.h>


int
main(void)
{
	long sum = 0;
	int threads = 0;

	#pragma omp parallel reduction(+:sum)
	{
		#pragma omp single
		threads = omp_get_num_threads();

		#pragma omp for
		for (long i = 1; i <= 1000000; i++)
			sum += i;
	}

	printf("threads=%d sum=%ld\n", threads, sum);
	return sum == 500000500000L ? 0 : 1;
}
