/*
 * Build-time workaround, preloaded into node while QtWebEngine builds.
 *
 * The nodejs package's V8 discards pages with posix_madvise(MADV_FREE).
 * This libroot rejects that with B_BAD_VALUE, while madvise(MADV_FREE)
 * works, so node aborts in OS::DiscardSystemPages. Route posix_madvise
 * through madvise and return an errno-style result as POSIX requires.
 * Remove once nodejs (or libroot) is fixed.
 */
#include <errno.h>
#include <stddef.h>
#include <sys/mman.h>

int
posix_madvise(void *address, size_t length, int advice)
{
	return madvise(address, length, advice) == 0 ? 0 : errno;
}
