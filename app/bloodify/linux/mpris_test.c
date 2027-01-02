// Build as a standalone test, with unused platform hooks dropped by the linker.
#include "bloodify.c"

static void check_art(const char *file) {
    GVariant *metadata = g_variant_ref_sink(mpris_build_metadata());
    const gchar *uri = NULL;
    gboolean found = g_variant_lookup(metadata, "mpris:artUrl", "&s", &uri);
    g_assert_cmpint(found, ==, file != NULL);
    if (file) {
        gchar *decoded = g_filename_from_uri(uri, NULL, NULL);
        g_assert_cmpstr(decoded, ==, file);
        g_free(decoded);
    }
    g_variant_unref(metadata);
}

static void track(uint64_t ticket, int state) {
    bl_now((const uint8_t *)"Test", 4, NULL, 0, NULL, 0, 60, 0, state, ticket);
}

int main(void) {
    gchar *dir = g_dir_make_tmp("yummysic-XXXXXX", NULL);
    g_assert_nonnull(dir);
    gchar *path = g_build_filename(dir, "обложка #1", NULL);
    const uint8_t *bytes = (const uint8_t *)path;
    track(1, 1);
    bl_art(1, bytes, strlen(path));
    check_art(NULL);
    g_assert_true(g_file_set_contents(path, "test", 4, NULL));
    bl_art(1, bytes, strlen(path));
    check_art(path);
    track(1, 2);
    check_art(path);
    track(2, 1);  // Different track with identical text metadata.
    check_art(NULL);
    bl_art(1, bytes, strlen(path));
    check_art(NULL);
    bl_art(2, bytes, strlen(path));
    check_art(path);
    track(2, 0);
    bl_art(2, bytes, strlen(path));
    check_art(NULL);
    g_assert_cmpint(unlink(path), ==, 0);
    g_assert_cmpint(rmdir(dir), ==, 0);
    g_free(path);
    g_free(dir);
    return 0;
}
