/*
 * Read a 16-bit non-linear buffer at half scale from a secondary thread.
 *
 * gegl_downscale_2x2_generic2() (used for every format without a dedicated
 * downscaler: non-linear u16, u32, float, ...) puts up to
 * GEGL_ALLOCA_THRESHOLD bytes of temporary buffers on the stack with
 * alloca(). The threshold, 512 KiB, assumes thread stacks of 2 MiB; Haiku's
 * default thread stack is 256 KiB, so GIMP's preview and GEGL worker threads
 * overflowed their stacks (haikuports/haikuports#14655: GIMP crashing on
 * 16-bit TIFF images and on conversions to 16-bit, in
 * gegl_downscale_2x2_generic2 below gegl_buffer_read_at_level).
 *
 * Copyright 2026, Haiku, Inc. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

#include <gegl.h>
#include <stdio.h>
#include <stdlib.h>


typedef struct {
	GeglBuffer*		buffer;
	const Babl*		format;
	GeglRectangle	rect;
	gdouble			scale;
} ReadJob;


static gpointer
read_scaled(gpointer data)
{
	ReadJob* job = data;
	gint bpp = babl_format_get_bytes_per_pixel(job->format);
	guchar* dest = g_malloc(job->rect.width * job->rect.height * bpp);

	gegl_buffer_get(job->buffer, &job->rect, job->scale, job->format, dest,
		GEGL_AUTO_ROWSTRIDE, GEGL_ABYSS_NONE);

	g_free(dest);
	return GINT_TO_POINTER(1);
}


int
main(int argc, char** argv)
{
	static const char* formats[] = {
		"R'G'B' u16", "R'G'B'A u16", "R'G'B'A float", "Y' u16"
	};
	int failures = 0;
	gsize i;

	gegl_init(&argc, &argv);

	for (i = 0; i < G_N_ELEMENTS(formats); i++) {
		const Babl* format = babl_format(formats[i]);
		GeglRectangle extent = { 0, 0, 1024, 1024 };
		GeglBuffer* buffer = gegl_buffer_new(&extent, format);
		GeglColor* color = gegl_color_new("rgb(0.25, 0.5, 0.75)");
		/* sizes chosen so that the 2x2 downscale of the level 0 data
		 * needs more than 256 KiB but less than 512 KiB of temporary
		 * space, i.e. took the alloca() path */
		ReadJob jobs[] = {
			{ buffer, format, { 0, 0, 80, 80 }, 0.5 },
			{ buffer, format, { 0, 0, 512, 512 }, 0.5 },
			{ buffer, format, { 0, 0, 256, 256 }, 0.25 },
		};
		gsize j;

		gegl_buffer_set_color(buffer, &extent, color);
		g_object_unref(color);

		for (j = 0; j < G_N_ELEMENTS(jobs); j++) {
			GThread* thread = g_thread_new("mipmap-reader", read_scaled,
				&jobs[j]);
			if (g_thread_join(thread) != GINT_TO_POINTER(1)) {
				printf("FAIL: %s %dx%d at %g\n", formats[i],
					jobs[j].rect.width, jobs[j].rect.height, jobs[j].scale);
				failures++;
			}
		}
		g_object_unref(buffer);
		printf("ok: %s\n", formats[i]);
	}

	gegl_exit();

	if (failures != 0)
		return 1;
	printf("PASS\n");
	return 0;
}
