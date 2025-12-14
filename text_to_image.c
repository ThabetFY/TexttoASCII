// arabic_to_image.c
//
// Creates a PNG image with:
//   - Arabic text (full shaping + RTL via Pango)
//   - Transparent background
//   - Exact size = text bounding box (no padding)
//
// Build:
//   gcc -o arabic_to_image arabic_to_image.c $(pkg-config --cflags --libs pangocairo)

#include <cairo.h>
#include <pango/pangocairo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// read UTF-8 text from file or use literal argument
static char* read_all_text(const char *path_or_text) {
    FILE *f = fopen(path_or_text, "rb");
    if (!f) {
        // treat as literal UTF-8 text
        return strdup(path_or_text);
    }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    char *buf = malloc(sz + 1);
    fread(buf, 1, sz, f);
    fclose(f);
    buf[sz] = 0;
    return buf;
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        printf("Usage: %s <text | textfile> <out.png> [font name] [font size]\n", argv[0]);
        printf("Example:\n");
        printf("   %s \"السلام عليكم\" out.png \"Amiri\" 48\n", argv[0]);
        return 1;
    }

    const char *input = argv[1];
    const char *out_path = argv[2];
    const char *font_name = (argc >= 4 ? argv[3] : "Amiri");
    int font_size = (argc >= 5 ? atoi(argv[4]) : 48);

    if (font_size <= 0) font_size = 48;

    // load input UTF-8 text
    char *text = read_all_text(input);
    if (!text) {
        fprintf(stderr, "Error reading text\n");
        return 1;
    }

    //
    // --- STEP 1: create dummy Cairo surface for measuring ---
    //
    cairo_surface_t *dummy =
        cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 1, 1);
    cairo_t *cr = cairo_create(dummy);

    PangoLayout *layout = pango_cairo_create_layout(cr);

    // font description
    PangoFontDescription *desc = pango_font_description_new();
    pango_font_description_set_family(desc, font_name);
    pango_font_description_set_size(desc, font_size * PANGO_SCALE);
    pango_layout_set_font_description(layout, desc);
    pango_font_description_free(desc);

    // set text (UTF-8) — Pango will shape Arabic + bidirectional
    pango_layout_set_text(layout, text, -1);

    // right align (Arabic)
    pango_layout_set_alignment(layout, PANGO_ALIGN_RIGHT);

    //
    // --- STEP 2: measure bounding box for EXACT width/height ---
    //
    int ink_w, ink_h;
    pango_layout_get_pixel_size(layout, &ink_w, &ink_h);

    if (ink_w < 1) ink_w = 1;
    if (ink_h < 1) ink_h = 1;

    //
    // --- STEP 3: create actual transparent image surface ---
    //
    cairo_surface_t *surface =
        cairo_image_surface_create(CAIRO_FORMAT_ARGB32, ink_w, ink_h);
    cairo_t *cr2 = cairo_create(surface);

    // transparent (clear)
    cairo_set_source_rgba(cr2, 0, 0, 0, 0);
    cairo_set_operator(cr2, CAIRO_OPERATOR_SOURCE);
    cairo_paint(cr2);

    // draw text in black (change as needed)
    cairo_set_source_rgba(cr2, 1.0, 1.0, 1.0, 1.0);
    cairo_set_operator(cr2, CAIRO_OPERATOR_OVER);

    // render text at (0,0)
    pango_cairo_update_layout(cr2, layout);
    pango_cairo_show_layout(cr2, layout);

    //
    // --- STEP 4: save PNG ---
    //
    cairo_surface_write_to_png(surface, out_path);
    printf("Saved PNG: %s (%dx%d)\n", out_path, ink_w, ink_h);

    //
    // cleanup
    //
    cairo_destroy(cr2);
    cairo_surface_destroy(surface);
    g_object_unref(layout);
    cairo_destroy(cr);
    cairo_surface_destroy(dummy);
    free(text);

    return 0;
}
