/* SPDX-License-Identifier: MIT
 * libusb process-exit test (Haiku #19171).
 *
 * The libusb Haiku backend runs a BLooper (RosterLooper) that watches
 * /dev/bus/usb. It is stopped by libusb_exit() and by the destructor of the
 * static gUsbRoster. Stopping it must work in every order a program can end:
 *
 *   exit          libusb_init, libusb_exit, return from main
 *   noexit        libusb_init, return from main without libusb_exit
 *   fini          libusb_init, libusb_exit from a destructor function at
 *                 image termination (what libusb-compat's _usb_exit does)
 *   fini-init     libusb_init and libusb_exit from a destructor function
 *                 (init may fail there, but must not crash)
 *   dlclose       dlopen libusb-1.0, init, exit, dlclose, return
 *   dlclose-noexit  dlopen libusb-1.0, init, dlclose without libusb_exit
 *   compat        dlopen libusb-0.1 (libusb-compat), usb_init,
 *                 usb_find_busses, usb_find_devices, return (avrdude's path)
 *
 * Each mode must end with exit status 0 and no debugger call.
 * Build: gcc -o libusb-exit-test libusb-exit-test.c -lusb-1.0
 */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <libusb.h>

static libusb_context *sFiniContext;
static int sInitInFini;

static void __attribute__((destructor))
exit_from_fini(void)
{
	if (sInitInFini) {
		libusb_context *ctx = NULL;
		int result = libusb_init(&ctx);
		if (result == 0)
			libusb_exit(ctx);
		fprintf(stderr, "libusb_init from fini: %d\n", result);
	}
	if (sFiniContext != NULL) {
		libusb_exit(sFiniContext);
		sFiniContext = NULL;
		/* stdout may already be closed here */
		fputs("libusb_exit from fini done\n", stderr);
	}
}

static int
count_devices(libusb_context *ctx)
{
	libusb_device **list;
	ssize_t n = libusb_get_device_list(ctx, &list);
	if (n >= 0)
		libusb_free_device_list(list, 1);
	return (int)n;
}

int
main(int argc, char **argv)
{
	const char *mode = argc > 1 ? argv[1] : "exit";
	libusb_context *ctx = NULL;

	if (strcmp(mode, "fini-init") == 0) {
		if (libusb_init(&ctx) != 0) {
			fprintf(stderr, "libusb_init failed\n");
			return 2;
		}
		libusb_exit(ctx);
		sInitInFini = 1;
		printf("%s: init/exit done, again from fini\n", mode);
		return 0;
	}

	if (strcmp(mode, "exit") == 0 || strcmp(mode, "noexit") == 0
		|| strcmp(mode, "fini") == 0) {
		if (libusb_init(&ctx) != 0) {
			fprintf(stderr, "libusb_init failed\n");
			return 2;
		}
		printf("%s: %d devices\n", mode, count_devices(ctx));
		if (strcmp(mode, "exit") == 0)
			libusb_exit(ctx);
		else if (strcmp(mode, "fini") == 0)
			sFiniContext = ctx;
		return 0;
	}

	if (strncmp(mode, "dlclose", 7) == 0) {
		void *lib = dlopen("libusb-1.0.so.0", RTLD_NOW | RTLD_LOCAL);
		if (lib == NULL) {
			fprintf(stderr, "dlopen: %s\n", dlerror());
			return 2;
		}
		int (*init)(libusb_context **)
			= (int (*)(libusb_context **))dlsym(lib, "libusb_init");
		void (*fini)(libusb_context *)
			= (void (*)(libusb_context *))dlsym(lib, "libusb_exit");
		if (init == NULL || fini == NULL || init(&ctx) != 0) {
			fprintf(stderr, "libusb_init via dlsym failed\n");
			return 2;
		}
		if (strcmp(mode, "dlclose") == 0)
			fini(ctx);
		dlclose(lib);
		printf("%s: dlclose done\n", mode);
		return 0;
	}

	if (strcmp(mode, "compat") == 0) {
		void *lib = dlopen("libusb-0.1.so.4", RTLD_NOW | RTLD_GLOBAL);
		if (lib == NULL) {
			fprintf(stderr, "dlopen: %s\n", dlerror());
			return 2;
		}
		void (*usbInit)(void) = (void (*)(void))dlsym(lib, "usb_init");
		int (*findBusses)(void) = (int (*)(void))dlsym(lib, "usb_find_busses");
		int (*findDevices)(void) = (int (*)(void))dlsym(lib,
			"usb_find_devices");
		if (usbInit == NULL || findBusses == NULL || findDevices == NULL) {
			fprintf(stderr, "libusb-0.1 symbols missing\n");
			return 2;
		}
		usbInit();
		findBusses();
		printf("compat: %d devices\n", findDevices());
		return 0;
	}

	fprintf(stderr, "unknown mode %s\n", mode);
	return 2;
}
