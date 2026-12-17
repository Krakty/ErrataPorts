/*
 * Copyright 2026, RenkuOS. Distributed under the terms of the MIT License.
 *
 * PDF Writer setup child windows test (Haiku #12058).
 *
 * Loads the PDF Writer driver add-on like print_addon_server does, opens its
 * paper setup (config_page) and job setup (config_job) windows, opens the
 * child windows (Fonts, Advanced settings, Document information) and then
 * closes the setup window with its close button (B_QUIT_REQUESTED) while the
 * child is open. When config_page()/config_job() return, no window of the
 * driver may be left: print_addon_server unloads the add-on next, and a child
 * window left behind still points into the deleted setup window (its Fonts
 * object or settings message) and runs code of the unloaded add-on.
 *
 * Usage: pdfwriter-child-windows-test [add-on path] [spool folder]
 * Exits 0 if every case left no window behind.
 */

#include <Application.h>
#include <Button.h>
#include <Directory.h>
#include <Node.h>
#include <String.h>
#include <OS.h>
#include <Window.h>
#include <image.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


typedef BMessage* (*config_func)(BNode*, BMessage*);

static config_func sConfigFunc;
static BNode* sSpoolNode;
static int sFailures;


static int32
config_thread(void*)
{
	BMessage settings;
	BMessage* result = sConfigFunc(sSpoolNode, &settings);
	delete result;
	return 0;
}


static BWindow*
find_window(const char* title, bigtime_t timeout)
{
	bigtime_t end = system_time() + timeout;
	do {
		for (int32 i = 0; i < be_app->CountWindows(); i++) {
			BWindow* window = be_app->WindowAt(i);
			if (window != NULL && window->Title() != NULL
				&& strstr(window->Title(), title) != NULL)
				return window;
		}
		snooze(20000);
	} while (system_time() < end);
	return NULL;
}


static bool
invoke_button(BWindow* window, const char* name)
{
	if (!window->Lock())
		return false;
	BButton* button = dynamic_cast<BButton*>(window->FindView(name));
	if (button != NULL)
		button->Invoke();
	window->Unlock();
	return button != NULL;
}


static void
run_case(image_id addOn, const char* function, const char* setupTitle,
	const char* button, const char* childTitle)
{
	if (get_image_symbol(addOn, function, B_SYMBOL_TYPE_TEXT,
			(void**)&sConfigFunc) != B_OK) {
		printf("FAIL %s: no symbol\n", function);
		sFailures++;
		return;
	}

	thread_id thread = spawn_thread(config_thread, function, B_NORMAL_PRIORITY,
		NULL);
	resume_thread(thread);

	BWindow* setup = find_window(setupTitle, 10000000);
	if (setup == NULL || !invoke_button(setup, button)
		|| find_window(childTitle, 10000000) == NULL) {
		printf("FAIL %s: could not open \"%s\" from \"%s\"\n", function,
			childTitle, setupTitle);
		sFailures++;
		kill_thread(thread);
		return;
	}

	// close the setup window with its close button, child still open
	setup->PostMessage(B_QUIT_REQUESTED);
	status_t status;
	wait_for_thread(thread, &status);

	BWindow* left = find_window(childTitle, 500000);
	if (left != NULL) {
		printf("FAIL %s: \"%s\" still open after %s() returned\n", function,
			childTitle, function);
		sFailures++;
		if (left->Lock())
			left->Quit();
	} else
		printf("OK %s: \"%s\" closed with \"%s\"\n", function, childTitle,
			setupTitle);
}


static int32
test_thread(void* data)
{
	const char** paths = (const char**)data;

	image_id addOn = load_add_on(paths[0]);
	if (addOn < 0) {
		printf("FAIL: cannot load %s: %s\n", paths[0], strerror(addOn));
		sFailures++;
	} else {
		run_case(addOn, "config_page", "paper setup", "advanced",
			"Advanced settings");
		run_case(addOn, "config_page", "paper setup", "fonts", "Fonts");
		run_case(addOn, "config_job", "job setup", "documentInfo",
			"Document information");
		unload_add_on(addOn);
	}

	be_app->PostMessage(B_QUIT_REQUESTED);
	return 0;
}


int
main(int argc, char** argv)
{
	setvbuf(stdout, NULL, _IONBF, 0);

	const char* paths[2] = {
		argc > 1 ? argv[1] : "/boot/system/add-ons/Print/PDF Writer",
		argc > 2 ? argv[2] : "pdfwriter-test-spool"
	};

	create_directory(paths[1], 0755);
	BNode node(paths[1]);
	if (node.InitCheck() != B_OK) {
		printf("FAIL: cannot open spool folder %s\n", paths[1]);
		return 1;
	}
	BString printerName("Test PDF");
	node.WriteAttrString("Printer Name", &printerName);
	sSpoolNode = &node;

	BApplication app("application/x-vnd.RenkuOS-pdfwriter-child-test");
	thread_id thread = spawn_thread(test_thread, "test", B_NORMAL_PRIORITY,
		paths);
	resume_thread(thread);
	app.Run();

	status_t status;
	wait_for_thread(thread, &status);
	return sFailures == 0 ? 0 : 1;
}
