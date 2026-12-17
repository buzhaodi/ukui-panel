#include <stdio.h>
#include <wayland-client.h>

static void announce(void *data, struct wl_registry *registry, uint32_t name,
                     const char *interface, uint32_t version)
{
    (void)data;
    (void)registry;
    printf("%s version %u (global %u)\n", interface, version, name);
}

static void remove_global(void *data, struct wl_registry *registry, uint32_t name)
{
    (void)data;
    (void)registry;
    (void)name;
}

int main(void)
{
    static const struct wl_registry_listener listener = {announce, remove_global};
    struct wl_display *display = wl_display_connect(NULL);
    if (!display) {
        perror("wl_display_connect");
        return 1;
    }

    struct wl_registry *registry = wl_display_get_registry(display);
    wl_registry_add_listener(registry, &listener, NULL);
    int result = wl_display_roundtrip(display);
    wl_registry_destroy(registry);
    wl_display_disconnect(display);
    return result < 0;
}
