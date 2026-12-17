/* haikuports#14937: GObject may run dispose more than once.  Running
 * g_usb_context_dispose() twice must not free the idle_events mutex twice. */
#include <gusb.h>
#include <stdio.h>

int
main(void)
{
	GError *error = NULL;
	GUsbContext *ctx = g_usb_context_new(&error);
	if (ctx == NULL) {
		printf("SKIP: no context: %s\n", error->message);
		return 77;
	}
	g_object_run_dispose(G_OBJECT(ctx));
	g_object_unref(ctx);
	printf("PASS: context disposed twice without crashing\n");
	return 0;
}
