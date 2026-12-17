/*
 * Regression test for haikuports#1859 (Transmission crash on quit):
 * evdns_base_new(base, EVDNS_BASE_INITIALIZE_NAMESERVERS) must read Haiku's
 * resolv.conf (B_SYSTEM_SETTINGS_DIRECTORY/network/resolv.conf) instead of
 * the missing /etc/resolv.conf and return a usable DNS base.
 *
 * Build and run on Haiku:
 *   gcc evdns-system-resolv-conf-test.c -o evdns-test -levent
 *   ./evdns-test
 * Exit status 0 = pass, 1 = fail, 77 = skipped (no resolv.conf with a
 * nameserver in the network settings, e.g. no network configured).
 */
#include <stdio.h>
#include <string.h>

#include <FindDirectory.h>

#include <event2/dns.h>
#include <event2/event.h>

int
main(void)
{
	char path[B_PATH_NAME_LENGTH];
	char line[256];
	int haveNameserver = 0;
	FILE* file;
	struct event_base* base;
	struct evdns_base* dns;
	int count;

	if (find_directory(B_SYSTEM_SETTINGS_DIRECTORY, -1, false, path,
			sizeof(path)) != B_OK)
		return 1;
	strlcat(path, "/network/resolv.conf", sizeof(path));
	file = fopen(path, "r");
	if (file != NULL) {
		while (fgets(line, sizeof(line), file) != NULL) {
			if (strncmp(line, "nameserver", 10) == 0)
				haveNameserver = 1;
		}
		fclose(file);
	}
	if (!haveNameserver) {
		printf("SKIP: no nameserver in %s\n", path);
		return 77;
	}

	base = event_base_new();
	if (base == NULL) {
		printf("FAIL: event_base_new()\n");
		return 1;
	}
	dns = evdns_base_new(base, EVDNS_BASE_INITIALIZE_NAMESERVERS);
	if (dns == NULL) {
		printf("FAIL: evdns_base_new(base, EVDNS_BASE_INITIALIZE_NAMESERVERS)"
			" returned NULL with %s present\n", path);
		event_base_free(base);
		return 1;
	}
	count = evdns_base_count_nameservers(dns);
	printf("evdns_base_new: %d nameserver(s) from %s\n", count, path);
	evdns_base_free(dns, 0);
	event_base_free(base);
	if (count < 1) {
		printf("FAIL: no nameservers\n");
		return 1;
	}
	printf("PASS\n");
	return 0;
}
