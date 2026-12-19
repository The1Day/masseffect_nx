/*
 * me_jni.c -- Mass Effect's Java-side compatibility objects.
 *
 * android32 supplies the VM, JNI dispatch and ARM32 ABI. This file only
 * implements the Android/EA classes actually needed by this donor.
 */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "dcr_path.h"
#include "jni.h"
#include "me_audio.h"
#include "rt_applet.h"
#include "rt_window.h"
#include "so_util.h"
#include "util.h"

const char *me_game_language(void);
const char *me_game_locale(void);
const char *me_game_strings_directory(void);

typedef struct MeAssetFile {
    int fd;
} MeAssetFile;

static so_module *g_me_game_module;

/* EA's path parser expects ordinary Android/POSIX absolute paths.
 * Keep Horizon's "sdmc:" device prefix inside filesystem calls only; the
 * android32 path translator restores it when EA later opens/creates a path.
 */
static const char *me_engine_path(const char *path) {
    return path && !strncmp(path, "sdmc:", 5) ? path + 5 : path;
}

void me_jni_bind_game_module(so_module *module) {
    g_me_game_module = module;
}

/*
 * The game calls this Java static method from its frame startup path.
 * The Android build normally forwards it to a separate native export. Some
 * donor builds omit that export; in that case StartupNativeImpl has already
 * been invoked by the adapter and we preserve the reference loader's no-op.
 */
static jvalue me_eaio_startup(JObj *self, const jvalue *args,
                              const JMethod *method) {
    (void)self; (void)method;
    uintptr_t address = g_me_game_module
        ? so_try_find_addr_rx(g_me_game_module, "Java_com_ea_EAIO_EAIO_Startup")
        : 0;
    if (!address) {
        debugPrintf("[me/jni] EAIO.Startup: no separate native export; "
                    "StartupNativeImpl was already called\n");
        return jv_none();
    }

    typedef void (*EaIoStartupFn)(void *env, void *clazz, void *asset_manager);
    EaIoStartupFn startup = (EaIoStartupFn)address;
    void *asset_manager = args ? args[0].l : NULL;
    debugPrintf("[me/jni] forwarding EAIO.Startup to donor export\n");
    startup(g_jni_env, NULL, asset_manager);
    jni_exception_report("EAIO.Startup");
    return jv_none();
}

static void me_asset_file_finalize(JObj *self) {
    MeAssetFile *file = (MeAssetFile *)self->p;
    if (!file)
        return;
    if (file->fd >= 0)
        close(file->fd);
    free(file);
    self->p = NULL;
}

static int me_asset_path(const char *name, char *out, size_t cap) {
    if (!name || !*name || !out || cap == 0)
        return 0;

    const char *p = name;
    if (!strncmp(p, "appbundle:", 10)) {
        p += 10;
        while (*p == '/')
            p++;
    }
    const char *bang = strstr(p, "!/");
    if (bang)
        p = bang + 2;

    /* Some EASP/AssetManager callers pass the Horizon absolute path back to
     * Java (for example sdmc:/switch/meinfiltrator_nx/assets/EASP/...). Strip the
     * device prefix and our own game root before treating the remainder as an
     * APK-relative asset name. The old code re-rooted the complete absolute
     * path below assets/ and could never open these files.
     */
    if (!strncmp(p, "sdmc:", 5))
        p += 5;
    const char *game_root = me_engine_path(dcr_game_root());
    size_t game_root_len = strlen(game_root);
    if (!strncmp(p, game_root, game_root_len) &&
        (p[game_root_len] == '/' || p[game_root_len] == '\0')) {
        p += game_root_len;
        while (*p == '/')
            p++;
    } else if (*p == '/') {
        return 0;
    }

    /* Android's external published tree is staged below assets/published/. */
    char external_prefix[192];
    snprintf(external_prefix, sizeof(external_prefix),
             "Android/data/%s/", DCR_PKG_NAME);
    if (!strncmp(p, external_prefix, strlen(external_prefix))) {
        p += strlen(external_prefix);
    } else {
        char marker[192];
        snprintf(marker, sizeof(marker), "Android/data/%s/", DCR_PKG_NAME);
        const char *external = strstr(p, marker);
        if (external)
            p = external + strlen(marker);
    }

    if (!strncmp(p, "assets/", 7))
        p += 7;

    /* EASP's Android resource loader probes resource_Android.cfg under
     * WinSet/Package/ and WinSet/Package/Android/, but the APK stores the
     * configuration one level above, at EASP/WinSet/resource_Android.cfg.
     * Keep the PackedFile entries inside that config relative to WinSet:
     * Package/Android/EASP.package and EASP1.package are present there.
     */
    if (!strcmp(p, "EASP/WinSet/Package/resource_Android.cfg") ||
        !strcmp(p, "EASP/WinSet/Package/Android/resource_Android.cfg")) {
        p = "EASP/WinSet/resource_Android.cfg";
    }

    if (!*p)
        return 0;

    /* Do not allow a virtual asset name to escape the game's assets folder. */
    const char *part = p;
    while (*part) {
        const char *slash = strchr(part, '/');
        size_t len = slash ? (size_t)(slash - part) : strlen(part);
        if (len == 0 || (len == 1 && part[0] == '.') ||
            (len == 2 && part[0] == '.' && part[1] == '.') ||
            memchr(part, '\\', len))
            return 0;
        part = slash ? slash + 1 : part + len;
    }

    int n = snprintf(out, cap, "%s/assets/%s", dcr_game_root(), p);
    return n > 0 && (size_t)n < cap;
}

static int me_asset_trace_worthy(const char *name) {
    return name && (strstr(name, "resource_Android.cfg") ||
                    strstr(name, "EASP.package") ||
                    strstr(name, "EASP1.package") ||
                    strstr(name, "TextStyles_android.css") ||
                    strstr(name, "masseffect.bin"));
}

static MeAssetFile *me_asset_open(const char *name) {
    char path[768];
    int fd = -1;
    int trace_asset = me_asset_trace_worthy(name);
    if (me_asset_path(name, path, sizeof(path))) {
        fd = open(path, O_RDONLY);
        if (trace_asset) {
            static unsigned traced;
            if (traced < 32) {
                struct stat st;
                long long size = fstat(fd, &st) == 0 ? (long long)st.st_size : -1;
                debugPrintf("[me/assets] probe %s -> %s fd=%d size=%lld\n",
                            name, path, fd, size);
                traced++;
            }
        }
        if (fd < 0)
            debugPrintf("[me/assets] open failed: %s\n", path);
    } else {
        debugPrintf("[me/assets] invalid asset name: %s\n", name ? name : "(null)");
    }

    /* The donor's JNI layer cannot surface a normal Android IOException.
     * Always return a typed stream/descriptor; failed opens behave as EOF. */
    MeAssetFile *file = (MeAssetFile *)calloc(1, sizeof(*file));
    if (!file) {
        if (fd >= 0) close(fd);
        jni_throw("java/lang/OutOfMemoryError", "asset file");
        return NULL;
    }
    file->fd = fd;
    return file;
}

static jvalue me_main_activity_get_instance(JObj *self, const jvalue *args,
                                             const JMethod *method) {
    (void)self; (void)args; (void)method;
    static unsigned announced;
    if (!announced++)
        debugPrintf("[me/jni] MainActivity.GetInstance() -> shim\n");
    return jv_l(jni_singleton("com/ea/blast/MainActivity"));
}

static jvalue me_main_activity_get_assets(JObj *self, const jvalue *args,
                                          const JMethod *method) {
    (void)self; (void)args; (void)method;
    static unsigned announced;
    if (!announced++)
        debugPrintf("[me/jni] MainActivity.getAssets() -> AssetManager shim\n");
    return jv_l(jni_singleton("android/content/res/AssetManager"));
}

static jvalue me_activity_finish(JObj *self, const jvalue *args,
                                 const JMethod *method) {
    (void)self; (void)args; (void)method;
    debugPrintf("[me/jni] MainActivity.finish: requesting application exit\n");
    rt_request_exit();
    return jv_none();
}

static jvalue me_easp_set_log_enabled(JObj *self, const jvalue *args,
                                      const JMethod *method) {
    (void)self; (void)method;
    debugPrintf("[me/jni] EASPHandler.setLogEnabled(%u)\n",
                (unsigned)(args ? args[0].z : 0));
    return jv_none();
}

static jvalue me_input_open(JObj *self, const jvalue *args,
                            const JMethod *method) {
    (void)self; (void)method;
    MeAssetFile *file = me_asset_open(args ? jni_utf(args[0].l) : NULL);
    if (!file)
        return jv_l(NULL);

    JObj *stream = jni_new("java/io/InputStream");
    if (!stream) {
        if (file->fd >= 0) close(file->fd);
        free(file);
        jni_throw("java/lang/OutOfMemoryError", "InputStream");
        return jv_l(NULL);
    }
    stream->p = file;
    stream->finalize = me_asset_file_finalize;
    return jv_l(stream);
}

static jvalue me_input_open_fd(JObj *self, const jvalue *args,
                               const JMethod *method) {
    (void)self; (void)method;
    MeAssetFile *file = me_asset_open(args ? jni_utf(args[0].l) : NULL);
    if (!file)
        return jv_l(NULL);

    JObj *afd = jni_new("android/content/res/AssetFileDescriptor");
    if (!afd) {
        if (file->fd >= 0) close(file->fd);
        free(file);
        jni_throw("java/lang/OutOfMemoryError", "AssetFileDescriptor");
        return jv_l(NULL);
    }
    afd->p = file;
    afd->finalize = me_asset_file_finalize;
    return jv_l(afd);
}

static jvalue me_input_read(JObj *self, const jvalue *args,
                            const JMethod *method) {
    (void)method;
    MeAssetFile *file = self ? (MeAssetFile *)self->p : NULL;
    JObj *array = args ? (JObj *)args[0].l : NULL;
    jint offset = args ? args[1].i : 0;
    jint length = args ? args[2].i : 0;
    if (!file || file->fd < 0 || !array || array->kind != JK_ARRAY ||
        array->a.elem != 'B' || offset < 0 || length < 0 ||
        offset > array->a.len || length > array->a.len - offset)
        return jv_i(-1);
    if (length == 0)
        return jv_i(0);

    ssize_t n = read(file->fd, (uint8_t *)array->a.data + offset, (size_t)length);
    return jv_i(n <= 0 ? -1 : (jint)n);
}

static jvalue me_input_skip(JObj *self, const jvalue *args,
                            const JMethod *method) {
    (void)method;
    MeAssetFile *file = self ? (MeAssetFile *)self->p : NULL;
    jlong amount = args ? args[0].j : 0;
    if (!file || file->fd < 0 || amount < 0)
        return jv_j(-1);
    off_t before = lseek(file->fd, 0, SEEK_CUR);
    if (before < 0)
        return jv_j(-1);
    off_t after = lseek(file->fd, (off_t)amount, SEEK_CUR);
    return jv_j(after < 0 ? -1 : (jlong)(after - before));
}

static jvalue me_input_close(JObj *self, const jvalue *args,
                             const JMethod *method) {
    (void)args; (void)method;
    MeAssetFile *file = self ? (MeAssetFile *)self->p : NULL;
    if (file && file->fd >= 0) {
        close(file->fd);
        file->fd = -1;
    }
    return jv_none();
}

static jvalue me_asset_fd_length(JObj *self, const jvalue *args,
                                 const JMethod *method) {
    (void)args; (void)method;
    MeAssetFile *file = self ? (MeAssetFile *)self->p : NULL;
    struct stat st;
    if (!file || file->fd < 0 || fstat(file->fd, &st) != 0)
        return jv_j(-1);
    return jv_j((jlong)st.st_size);
}

static jvalue me_asset_list(JObj *self, const jvalue *args,
                            const JMethod *method) {
    (void)self; (void)method;
    char path[768];
    if (!me_asset_path(args ? jni_utf(args[0].l) : "", path, sizeof(path)))
        snprintf(path, sizeof(path), "%s/assets", dcr_game_root());

    DIR *dir = opendir(path);
    if (!dir)
        return jv_l(jni_array('L', 0));

    char **names = NULL;
    size_t count = 0;
    size_t capacity = 0;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, ".."))
            continue;
        if (count >= 4096)
            break;
        if (count == capacity) {
            size_t next = capacity ? capacity * 2 : 16;
            char **grown = (char **)realloc(names, next * sizeof(*names));
            if (!grown)
                break;
            names = grown;
            capacity = next;
        }
        names[count] = strdup(entry->d_name);
        if (!names[count])
            break;
        count++;
    }
    closedir(dir);

    JObj *array = jni_array('L', (jsize)count);
    if (!array) {
        for (size_t i = 0; i < count; i++) free(names[i]);
        free(names);
        jni_throw("java/lang/OutOfMemoryError", "AssetManager.list");
        return jv_l(NULL);
    }

    /* Match the Android descriptor [Ljava/lang/String;, not Object[]. */
    array->cls = jni_class("[Ljava/lang/String;");
    JObj **items = (JObj **)array->a.data;
    for (size_t i = 0; i < count; i++) {
        items[i] = jni_str(names[i]);
        free(names[i]);
    }
    free(names);
    return jv_l(array);
}

static JObj *g_me_writable_storage;

static int me_storage_probe(const char *path) {
    char probe[800];
    int n = snprintf(probe, sizeof(probe), "%s/.me-writable-probe", path);
    if (n <= 0 || (size_t)n >= sizeof(probe))
        return 0;
    int fd = open(probe, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0)
        return 0;
    close(fd);
    unlink(probe);
    return 1;
}

static JObj *me_storage_writable_dir(void) {
    JObj *cached = __atomic_load_n(&g_me_writable_storage, __ATOMIC_ACQUIRE);
    if (cached)
        return jni_retain(cached);

    static const char *const candidates[] = {
        "saves",
        "data/files",
        "external/files",
        NULL
    };

    char path[768];
    int selected = 0;
    for (unsigned i = 0; candidates[i]; i++) {
        int n = snprintf(path, sizeof(path), "%s/%s",
                         dcr_game_root(), candidates[i]);
        if (n <= 0 || (size_t)n >= sizeof(path))
            continue;

        if (mkdir(path, 0777) != 0 && errno != EEXIST)
            continue;
        if (me_storage_probe(path)) {
            selected = 1;
            break;
        }
    }

    if (!selected) {
        snprintf(path, sizeof(path), "%s", dcr_game_root());
        debugPrintf("[me/storage] WARNING: no writable subdirectory found; "
                    "falling back to game root\n");
    }

    JObj *candidate = jni_str(me_engine_path(path));
    if (!candidate)
        return NULL;

    JObj *expected = NULL;
    if (__atomic_compare_exchange_n(&g_me_writable_storage, &expected,
                                    candidate, 0,
                                    __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
        debugPrintf("[me/storage] writable directory: %s (EA path: %s)\n",
                    path, me_engine_path(path));
        return jni_retain(candidate);
    }

    /* Another thread won the first-use race; keep its shared string. */
    jni_release(candidate);
    return expected ? jni_retain(expected) : NULL;
}

static jvalue me_storage_internal(JObj *self, const jvalue *args,
                                  const JMethod *method) {
    (void)self; (void)args; (void)method;
    return jv_l(me_storage_writable_dir());
}

static jvalue me_storage_external(JObj *self, const jvalue *args,
                                  const JMethod *method) {
    (void)self; (void)args; (void)method;
    return jv_l(me_storage_writable_dir());
}

static jvalue me_storage_state(JObj *self, const jvalue *args,
                               const JMethod *method) {
    static JObj *value;
    (void)self; (void)args; (void)method;
    if (!value)
        value = jni_str("mounted");
    return jv_l(jni_retain(value));
}

static jvalue me_storage_dedicated(JObj *self, const jvalue *args,
                                   const JMethod *method) {
    (void)self; (void)args; (void)method;
    return jv_l(me_storage_writable_dir());
}

static jvalue me_storage_ctor(JObj *self, const jvalue *args,
                              const JMethod *method) {
    (void)self; (void)args; (void)method;
    return jv_none();
}

/* ------------------------------------------------ platform delegate
 * The gamepad Android shell queries Java for device capabilities and display
 * geometry before it creates its first scene. The runtime has no Android
 * framework behind it, so answer those queries from the Switch window instead
 * of letting JNI's generic default return zero for every numeric method.
 */
static jvalue me_platform_noop(JObj *self, const jvalue *args,
                               const JMethod *method) {
    (void)self; (void)args; (void)method;
    return jv_none();
}

static jvalue me_platform_false(JObj *self, const jvalue *args,
                                const JMethod *method) {
    (void)self; (void)args; (void)method;
    return jv_z(0);
}

/* The donor constructs this delegate even though Switch has no physical
 * accelerometer. Motion gestures are synthesized by the controller adapter. */
static jvalue me_accelerometer_set_enabled(JObj *self, const jvalue *args,
                                            const JMethod *method) {
    (void)self; (void)args; (void)method;
    return jv_none();
}

static jvalue me_accelerometer_set_frequency(JObj *self, const jvalue *args,
                                              const JMethod *method) {
    (void)self; (void)args; (void)method;
    return jv_none();
}

static jvalue me_platform_zero(JObj *self, const jvalue *args,
                                const JMethod *method) {
    (void)self; (void)args; (void)method;
    return jv_i(0);
}

static jvalue me_platform_one(JObj *self, const jvalue *args,
                               const JMethod *method) {
    (void)self; (void)args; (void)method;
    return jv_i(1);
}

static jvalue me_application_version_code(JObj *self, const jvalue *args,
                                           const JMethod *method) {
    (void)self; (void)args; (void)method;
    return jv_i(42);
}

static jvalue me_application_version(JObj *self, const jvalue *args,
                                      const JMethod *method) {
    (void)self; (void)args; (void)method;
    return jv_l(jni_str("1.0.58"));
}

static jvalue me_platform_string(JObj *self, const jvalue *args,
                                  const JMethod *method) {
    (void)self; (void)args;
    const char *value = "";
    if (method) {
        /* EAMCore uses this Android device profile to construct its
         * subsystem modules. R800/sony selects the Xperia Play keyboard
         * module that our Switch controls feed through KeyboardAndroid;
         * the actual model remains Nintendo Switch. These are compatibility
         * properties, not claims about physical Switch sensors/peripherals.
         */
        if (!strcmp(method->name, "GetManufacturer"))
            value = "sony";
        else if (!strcmp(method->name, "GetDeviceName"))
            value = "R800";
        else if (!strcmp(method->name, "GetDeviceModel"))
            value = "Nintendo Switch";
        else if (!strcmp(method->name, "GetChipset"))
            value = "0";
        else if (!strcmp(method->name, "GetFirmware"))
            value = "1";
        else if (!strcmp(method->name, "GetPhoneNumber") ||
                 !strcmp(method->name, "GetDeviceSubscriberID"))
            value = "0";
        else if (!strcmp(method->name, "GetDeviceUniqueId"))
            value = "-1";
        else if (!strcmp(method->name, "GetDisplayCount") ||
                 !strcmp(method->name, "GetPhysicalKeyboardCount") ||
                 !strcmp(method->name, "GetVirtualKeyboardCount"))
            value = "1";
        else if (!strcmp(method->name, "GetLocationAvailable"))
            value = "true";
        else if (!strcmp(method->name, "IsBatteryStateAvailable"))
            value = "0";
        else if (!strcmp(method->name, "GetApiLevel"))
            value = "19";
        else if (!strcmp(method->name, "GetPlatformRawName") ||
                 !strcmp(method->name, "GetPlatformStdName"))
            value = "Android";
        else if (!strcmp(method->name, "GetPlatformVersion"))
            value = "4.4.4";
        else if (!strcmp(method->name, "GetProcessorArchitecture"))
            value = "armeabi-v7a";
        else if (!strcmp(method->name, "GetLanguage"))
            value = me_game_language();
        else if (!strcmp(method->name, "GetLocale"))
            value = me_game_locale();
        else if (!strcmp(method->name, "GetTotalRAM"))
            value = "-1";
        else if (!strcmp(method->name, "GetHardwareFloatingPointSupport"))
            value = "true";
    }
    return jv_l(jni_str(value));
}

static jvalue me_display_width(JObj *self, const jvalue *args,
                                const JMethod *method) {
    int width = 0;
    (void)self; (void)args; (void)method;
    dcr_window_size(&width, NULL);
    return jv_i(width > 0 ? width : 640);
}

static jvalue me_display_height(JObj *self, const jvalue *args,
                                 const JMethod *method) {
    int height = 0;
    (void)self; (void)args; (void)method;
    dcr_window_size(NULL, &height);
    return jv_i(height > 0 ? height : 480);
}

static jvalue me_display_dpi(JObj *self, const jvalue *args,
                              const JMethod *method) {
    (void)self; (void)args; (void)method;
    return jv_f(160.0f);
}

/* The published tree and EAMCore.ini are validated and installed by setup
 * before port_run() calls NativeOnCreate. The Android helper uses this flag
 * to gate the first scene while its downloadable content is prepared. */
static jvalue me_content_ready(JObj *self, const jvalue *args,
                                const JMethod *method) {
    (void)self; (void)args; (void)method;
    return jv_z(1);
}

/* The APK's com/ea/games/Util helper supplies the content root and manifest
 * package identity to EASP. Assets are installed before launch, so the
 * content-ready gate is always true. Keep the strings cached: DeleteLocalRef
 * is intentionally a no-op in this JNI runtime and these getters are reused.
 */
static JObj *g_me_util_content_path;
static JObj *g_me_util_package;

static JObj *me_cached_jni_string(JObj **slot, const char *value) {
    JObj *cached = __atomic_load_n(slot, __ATOMIC_ACQUIRE);
    if (cached)
        return jni_retain(cached);

    JObj *candidate = jni_str(value ? value : "");
    if (!candidate)
        return NULL;

    JObj *expected = NULL;
    if (__atomic_compare_exchange_n(slot, &expected, candidate, 0,
                                    __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
        return jni_retain(candidate);

    jni_release(candidate);
    return expected ? jni_retain(expected) : NULL;
}

static jvalue me_util_get_total_memory(JObj *self, const jvalue *args,
                                       const JMethod *method) {
    (void)self; (void)args; (void)method;
    static unsigned announced;
    if (!announced++)
        debugPrintf("[me/jni] Util.getTotalMemory -> 256 MB\n");
    return jv_j(256);
}

static jvalue me_util_get_content_path(JObj *self, const jvalue *args,
                                       const JMethod *method) {
    (void)self; (void)args; (void)method;
    char path[512];
    snprintf(path, sizeof(path), "%s/assets", me_engine_path(dcr_game_root()));
    static unsigned announced;
    if (!announced++)
        debugPrintf("[me/jni] Util.getContentPath -> %s\n", path);
    return jv_l(me_cached_jni_string(&g_me_util_content_path, path));
}

static jvalue me_util_get_package(JObj *self, const jvalue *args,
                                  const JMethod *method) {
    (void)self; (void)args; (void)method;
    static unsigned announced;
    if (!announced++)
        debugPrintf("[me/jni] Util.getPackage -> %s\n", DCR_PKG_NAME);
    return jv_l(me_cached_jni_string(&g_me_util_package, DCR_PKG_NAME));
}

/* EASP has a separate virtual-keyboard class from the BLAST activity class.
 * Switch text entry is not currently required by the port, but all callbacks
 * must exist because EASP constructs and queries this delegate during startup.
 */
static jvalue me_easp_keyboard_is_visible(JObj *self, const jvalue *args,
                                          const JMethod *method) {
    (void)self; (void)args; (void)method;
    return jv_z(0);
}

static jvalue me_easp_keyboard_set_cursor(JObj *self, const jvalue *args,
                                          const JMethod *method) {
    (void)self; (void)method;
    static unsigned logged;
    if (logged < 8) {
        logged++;
        debugPrintf("[me/jni] EASP VirtualKeyboard.SetCursor(%d, %d) ignored\n",
                    args ? args[0].i : 0, args ? args[1].i : 0);
    }
    return jv_none();
}

/* The donor's GetAppDataDirectoryDelegate reports the game tree, not
 * Android's private files directory. Assets are rooted at <game>/assets and
 * published/ is one level below the root in the donor's virtual filesystem.
 */
static JObj *g_me_app_data_dir;

static JObj *me_app_data_directory(void) {
    JObj *cached = __atomic_load_n(&g_me_app_data_dir, __ATOMIC_ACQUIRE);
    if (cached)
        return jni_retain(cached);

    JObj *candidate = jni_str(me_engine_path(dcr_game_root()));
    if (!candidate)
        return NULL;
    JObj *expected = NULL;
    if (__atomic_compare_exchange_n(&g_me_app_data_dir, &expected, candidate,
                                    0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
        return jni_retain(candidate);
    jni_release(candidate);
    return expected ? jni_retain(expected) : NULL;
}

static jvalue me_app_data_ctor(JObj *self, const jvalue *args,
                               const JMethod *method) {
    (void)self; (void)args; (void)method;
    return jv_none();
}

static jvalue me_app_data_get(JObj *self, const jvalue *args,
                              const JMethod *method) {
    (void)self; (void)args; (void)method;
    return jv_l(me_app_data_directory());
}

/* Trace Android system-font opens through android32's b_open()/b_fopen().
 * Combined with the directory redirect log, this confirms actual opens rather
 * than only showing the translated path.
 */
int dcr_path_traced(const char *path) {
    return path && (strstr(path, ".apk") ||
                    strstr(path, "/system/fonts") ||
                    strstr(path, "/published/strings/"));
}

/* Last step of android32's Android-path translation. Keep appbundle:/ and the
 * donor's published/ virtual mount pointed at the extracted assets tree.
 */
const char *port_path_fixup(const char *real, char *out, size_t cap) {
    if (!real || !out || !cap)
        return real;

    const char *root = dcr_game_root();
    const size_t root_len = strlen(root);

    /* Present a real directory at Android's system-font path. Preserve each
     * basename so EAText sees the Droid Sans filenames it expects and each
     * file resolves to its matching bundled TTF. Reject nested/unsafe names:
     * Android's system fonts are flat files, not a writable virtual mount.
     */
    const char *system_fonts = strstr(real, "/system/fonts");
    if (system_fonts) {
        const char *font_name = system_fonts + sizeof("/system/fonts") - 1;
        if (*font_name && *font_name != '/')
            return real;
        while (*font_name == '/')
            font_name++;

        if (!*font_name) {
            int n = snprintf(out, cap, "%s/assets/system_fonts", root);
            if (n > 0 && (size_t)n < cap) {
                static unsigned directory_redirects;
                if (directory_redirects < 8) {
                    debugPrintf("[me/font] Android font directory %s -> %s\n",
                                real, out);
                    directory_redirects++;
                }
                return out;
            }
            return real;
        }

        if (strchr(font_name, '/') || strchr(font_name, '\\') ||
            !strcmp(font_name, ".") || !strcmp(font_name, ".."))
            return real;

        int n = snprintf(out, cap, "%s/assets/system_fonts/%s", root, font_name);
        if (n > 0 && (size_t)n < cap) {
            static unsigned font_redirects;
            if (font_redirects < 32) {
                debugPrintf("[me/font] Android font %s -> %s\n", real, out);
                font_redirects++;
            }
            return out;
        }
        return real;
    }

    const char *scheme = strstr(real, "appbundle:/");
    if (scheme) {
        char asset[512];
        const char *suffix = scheme + sizeof("appbundle:/") - 1;
        while (*suffix == '/')
            suffix++;
        snprintf(asset, sizeof(asset), "%s", suffix);
        int n = snprintf(out, cap, "%s/assets/%s", root, asset);
        return n > 0 && (size_t)n < cap ? out : real;
    }

    const char *published = NULL;
    if (!strncmp(real, root, root_len)) {
        const char *tail = real + root_len;
        if (!strncmp(tail, "/assets/published", 17) &&
            (tail[17] == '/' || tail[17] == '\0'))
            published = tail + 17;
        else if (!strncmp(tail, "/published", 10) &&
            (tail[10] == '/' || tail[10] == '\0'))
            published = tail + 10;
        else if (!strncmp(tail, "/data/files/published", 21) &&
                 (tail[21] == '/' || tail[21] == '\0'))
            published = tail + 21;
        else if (!strncmp(tail, "/data/published", 15) &&
                 (tail[15] == '/' || tail[15] == '\0'))
            published = tail + 15;
        else if (!strncmp(tail, "/external/published", 19) &&
                 (tail[19] == '/' || tail[19] == '\0'))
            published = tail + 19;
        else if (!strncmp(tail, "/external/files/published", 25) &&
                 (tail[25] == '/' || tail[25] == '\0'))
            published = tail + 25;
    }

    if (!published) {
        const char *marker = "Android/data/" DCR_PKG_NAME "/published";
        const char *found = strstr(real, marker);
        if (found) {
            published = found + strlen(marker);
            if (*published && *published != '/')
                published = NULL;
        }
    }

    if (published) {
        /* published may point into out when dcr_translate_path() has already
         * translated an Android external-storage name. Copy before writing. */
        char suffix[512];
        snprintf(suffix, sizeof(suffix), "%s", published);

        /* This Gamepad build always requests ENG_US/masseffect.bin. Its
         * string system does not select a table from the system locale, so
         * redirect only that exact known table to the locale selected by the
         * Switch adapter. Other published paths remain untouched. */
        const char *strings_directory = me_game_strings_directory();
        static const char english_table[] = "/strings/ENG_US/masseffect.bin";
        size_t english_table_len = sizeof(english_table) - 1;
        size_t suffix_len = strlen(suffix);
        if (strings_directory && strcmp(strings_directory, "ENG_US") != 0 &&
            suffix_len >= english_table_len &&
            strcmp(suffix + suffix_len - english_table_len, english_table) == 0) {
            char localized_suffix[512];
            size_t prefix_len = suffix_len - english_table_len;
            int localized_len = snprintf(localized_suffix,
                                         sizeof(localized_suffix),
                                         "%.*s/strings/%s/masseffect.bin",
                                         (int)prefix_len, suffix,
                                         strings_directory);
            if (localized_len > 0 &&
                (size_t)localized_len < sizeof(localized_suffix)) {
                int n = snprintf(out, cap, "%s/assets/published%s",
                                 root, localized_suffix);
                if (n > 0 && (size_t)n < cap) {
                    debugPrintf("[me/locale] string table ENG_US -> %s\n",
                                strings_directory);
                    return out;
                }
            }
        }

        int n = snprintf(out, cap, "%s/assets/published%s", root, suffix);
        return n > 0 && (size_t)n < cap ? out : real;
    }
    return real;
}

const JMethodDef jni_method_defs[] = {
    {"com/ea/blast/GetAppDataDirectoryDelegate", "<init>", "()V", me_app_data_ctor},
    {"com/ea/blast/GetAppDataDirectoryDelegate", "GetAppDataDirectory",
     "()Ljava/lang/String;", me_app_data_get},
    {"com/ea/blast/GetAppDataDirectoryDelegate", "GetExternalStorageDirectory",
     "()Ljava/lang/String;", me_app_data_get},

    {"com/ea/blast/MainActivity", "GetInstance",
     "()Lcom/ea/blast/MainActivity;", me_main_activity_get_instance},
    {"com/ea/blast/MainActivity", "getAssets",
     "()Landroid/content/res/AssetManager;", me_main_activity_get_assets},
    {"com/ea/blast/MainActivity", "finish", "()V", me_activity_finish},

    {"com/ea/easp/EASPHandler", "setLogEnabled", "(Z)V",
     me_easp_set_log_enabled},
    {"com/ea/EAIO/EAIO", "Startup",
     "(Landroid/content/res/AssetManager;)V", me_eaio_startup},

    {"android/media/AudioTrack", "<init>", "(IIIIII)V", me_audio_track_ctor},
    {"android/media/AudioTrack", "getMinBufferSize", "(III)I", me_audio_track_min_buffer},
    {"android/media/AudioTrack", "play", "()V", me_audio_track_play},
    {"android/media/AudioTrack", "stop", "()V", me_audio_track_stop},
    {"android/media/AudioTrack", "release", "()V", me_audio_track_release},
    {"android/media/AudioTrack", "write", "([SII)I", me_audio_track_write_shorts},
    {"android/media/AudioTrack", "write", "([SIII)I", me_audio_track_write_shorts_mode},
    {"android/media/AudioTrack", "write", "([BII)I", me_audio_track_write_bytes},
    {"android/media/AudioTrack", "write", "([BIII)I", me_audio_track_write_bytes_mode},


    /* The Gamepad donor asks for these AssetManager operations on InputStream. */
    {"java/io/InputStream", "open",
     "(Ljava/lang/String;)Ljava/io/InputStream;", me_input_open},
    {"java/io/InputStream", "open",
     "(Ljava/lang/String;I)Ljava/io/InputStream;", me_input_open},
    {"java/io/InputStream", "openFd",
     "(Ljava/lang/String;)Landroid/content/res/AssetFileDescriptor;", me_input_open_fd},
    {"java/io/InputStream", "read", "([BII)I", me_input_read},
    {"java/io/InputStream", "skip", "(J)J", me_input_skip},
    {"java/io/InputStream", "close", "()V", me_input_close},
    {"java/io/InputStream", "list", "(Ljava/lang/String;)[Ljava/lang/String;",
     me_asset_list},

    /* Some engine paths use GetObjectClass(AssetManager) after getAssets(). */
    {"android/content/res/AssetManager", "open",
     "(Ljava/lang/String;)Ljava/io/InputStream;", me_input_open},
    {"android/content/res/AssetManager", "open",
     "(Ljava/lang/String;I)Ljava/io/InputStream;", me_input_open},
    {"android/content/res/AssetManager", "openFd",
     "(Ljava/lang/String;)Landroid/content/res/AssetFileDescriptor;", me_input_open_fd},
    {"android/content/res/AssetManager", "list", "(Ljava/lang/String;)[Ljava/lang/String;",
     me_asset_list},

    {"android/content/res/AssetFileDescriptor", "getLength", "()J",
     me_asset_fd_length},

    {"com/ea/EAMIO/StorageDirectory", "<init>", "()V", me_storage_ctor},
    {"com/ea/EAMIO/StorageDirectory", "GetInternalStorageDirectory",
     "()Ljava/lang/String;", me_storage_internal},
    {"com/ea/EAMIO/StorageDirectory", "GetPrimaryExternalStorageDirectory",
     "()Ljava/lang/String;", me_storage_external},
    {"com/ea/EAMIO/StorageDirectory", "GetPrimaryExternalStorageState",
     "()Ljava/lang/String;", me_storage_state},
    {"com/ea/EAMIO/StorageDirectory", "GetDedicatedDirectory",
     "()Ljava/lang/String;", me_storage_dedicated},
    { "com/ea/blast/SystemAndroidDelegate", "<init>", "()V", me_platform_noop },
    { "com/ea/blast/SystemAndroidDelegate", "GetAccelerometerCount", "()I", me_platform_one },
    { "com/ea/blast/SystemAndroidDelegate", "GetCameraCount", "()I", me_platform_zero },
    { "com/ea/blast/SystemAndroidDelegate", "GetCompassCount", "()I", me_platform_zero },
    { "com/ea/blast/SystemAndroidDelegate", "GetGyroscopeCount", "()I", me_platform_one },
    { "com/ea/blast/SystemAndroidDelegate", "GetMicrophoneCount", "()I", me_platform_one },
    { "com/ea/blast/SystemAndroidDelegate", "GetTouchPadCount", "()I", me_platform_one },
    { "com/ea/blast/SystemAndroidDelegate", "GetTouchScreenCount", "()I", me_platform_one },
    { "com/ea/blast/SystemAndroidDelegate", "GetTrackBallCount", "()I", me_platform_zero },
    { "com/ea/blast/SystemAndroidDelegate", "GetVibratorCount", "()I", me_platform_zero },
    /* These logical peripherals are synthesized by the Switch adapter;
     * EAMCore still needs their module factories present. */
    { "com/ea/blast/SystemAndroidDelegate", "GetApplicationVersionCode", "()I", me_application_version_code },
    { "com/ea/blast/SystemAndroidDelegate", "GetApplicationVersion", "()Ljava/lang/String;", me_application_version },
    { "com/ea/blast/SystemAndroidDelegate", "IsBatteryStateAvailable", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetDisplayCount", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetLocationAvailable", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetPhysicalKeyboardCount", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetPlatformRawName", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetPlatformStdName", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetTotalRAM", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetVirtualKeyboardCount", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetChipset", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetFirmware", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetManufacturer", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetDeviceModel", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetDeviceName", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetPhoneNumber", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetDeviceSubscriberID", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetDeviceUniqueId", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetHardwareFloatingPointSupport", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetApiLevel", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetPlatformVersion", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetProcessorArchitecture", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetLanguage", "()Ljava/lang/String;", me_platform_string },
    { "com/ea/blast/SystemAndroidDelegate", "GetLocale", "()Ljava/lang/String;", me_platform_string },

    { "com/ea/blast/DisplayAndroidDelegate", "<init>", "()V", me_platform_noop },
    { "com/ea/blast/DisplayAndroidDelegate", "GetDefaultWidth", "()I", me_display_width },
    { "com/ea/blast/DisplayAndroidDelegate", "GetDefaultHeight", "()I", me_display_height },
    { "com/ea/blast/DisplayAndroidDelegate", "GetDpiX", "()F", me_display_dpi },
    { "com/ea/blast/DisplayAndroidDelegate", "GetDpiY", "()F", me_display_dpi },
    { "com/ea/blast/DisplayAndroidDelegate", "SetStdOrientation", "(I)V", me_platform_noop },
    { "com/ea/blast/DisplayAndroidDelegate", "GetStdOrientation", "()I", me_platform_zero },
    { "com/ea/blast/DisplayAndroidDelegate", "GetDisplayOrientationLock", "()I", me_platform_zero },

    { "com/ea/blast/AccelerometerAndroidDelegate", "<init>", "()V", me_platform_noop },
    { "com/ea/blast/AccelerometerAndroidDelegate", "SetUpdateFrequency", "(I)V", me_accelerometer_set_frequency },
    { "com/ea/blast/AccelerometerAndroidDelegate", "SetEnabled", "(Z)V", me_accelerometer_set_enabled },

    { "com/ea/blast/TouchSurfaceAndroid", "IsTouchScreenMultiTouch", "()Z", me_platform_false },

    { "com/ea/blast/DeviceOrientationHandlerAndroidDelegate", "<init>", "()V", me_platform_noop },
    { "com/ea/blast/DeviceOrientationHandlerAndroidDelegate", "OnLifeCycleFocusGained", "()V", me_platform_noop },
    { "com/ea/blast/DeviceOrientationHandlerAndroidDelegate", "SetEnabled", "(Z)V", me_platform_noop },

    { "com/ea/blast/PowerManagerAndroid", "<init>", "()V", me_platform_noop },
    { "com/ea/blast/PowerManagerAndroid", "ApplyKeepAwake", "(Z)V", me_platform_noop },

    { "com/ea/blast/VirtualKeyboardAndroidDelegate", "<init>", "()V", me_platform_noop },
    { "com/ea/blast/VirtualKeyboardAndroidDelegate", "IsVisible", "()Z", me_platform_false },
    { "com/ea/blast/VirtualKeyboardAndroidDelegate", "UserSetVisible", "(Z)V", me_platform_noop },

    { "com/ea/blast/PhysicalKeyboardAndroidDelegate", "<init>", "()V", me_platform_noop },
    { "com/ea/blast/PhysicalKeyboardAndroidDelegate", "IsPhysicalKeyboardVisible", "()Z", me_platform_false },
    { "com/ea/blast/PhysicalKeyboardAndroidDelegate", "IsNavigationVisible", "()Z", me_platform_false },
    { "com/ea/blast/VirtualKeyboardAndroidDelegate", "OnPhysicalKeyboardVisibilityChanged", "(Z)V", me_platform_noop },

    { "com/ea/games/Util", "getTotalMemory", "()J", me_util_get_total_memory },
    { "com/ea/games/Util", "isContentReady", "()Z", me_content_ready },
    { "com/ea/games/Util", "getContentPath", "()Ljava/lang/String;", me_util_get_content_path },
    { "com/ea/games/Util", "getPackage", "()Ljava/lang/String;", me_util_get_package },

    { "com/ea/easp/VirtualKeyboardAndroidDelegate", "<init>", "()V", me_platform_noop },
    { "com/ea/easp/VirtualKeyboardAndroidDelegate", "IsVisible", "()Z", me_easp_keyboard_is_visible },
    { "com/ea/easp/VirtualKeyboardAndroidDelegate", "OnPhysicalKeyboardVisibilityChanged", "(Z)V", me_platform_noop },
    { "com/ea/easp/VirtualKeyboardAndroidDelegate", "SetEnterKeyLabel", "(I)V", me_platform_noop },
    { "com/ea/easp/VirtualKeyboardAndroidDelegate", "SetLayout", "(I)V", me_platform_noop },
    { "com/ea/easp/VirtualKeyboardAndroidDelegate", "SetShiftEnabled", "(Z)V", me_platform_noop },
    { "com/ea/easp/VirtualKeyboardAndroidDelegate", "Shutdown", "()V", me_platform_noop },
    { "com/ea/easp/VirtualKeyboardAndroidDelegate", "UserSetVisible", "(Z)V", me_platform_noop },
    { "com/ea/easp/VirtualKeyboardAndroidDelegate", "SetText", "(Ljava/lang/String;)V", me_platform_noop },
    { "com/ea/easp/VirtualKeyboardAndroidDelegate", "SetMaxTextLength", "(I)V", me_platform_noop },
    { "com/ea/easp/VirtualKeyboardAndroidDelegate", "OnUpdate", "()V", me_platform_noop },
    { "com/ea/easp/VirtualKeyboardAndroidDelegate", "SetCursor", "(II)V", me_easp_keyboard_set_cursor },

    /* Complete the BLAST keyboard delegate contract as well. */
    { "com/ea/blast/VirtualKeyboardAndroidDelegate", "OnPhysicalKeyboardVisibilityChanged", "(Z)V", me_platform_noop },
    { "com/ea/blast/VirtualKeyboardAndroidDelegate", "SetEnterKeyLabel", "(I)V", me_platform_noop },
    { "com/ea/blast/VirtualKeyboardAndroidDelegate", "SetLayout", "(I)V", me_platform_noop },
    { "com/ea/blast/VirtualKeyboardAndroidDelegate", "SetShiftEnabled", "(Z)V", me_platform_noop },
    { "com/ea/blast/VirtualKeyboardAndroidDelegate", "Shutdown", "()V", me_platform_noop },

    {NULL, NULL, NULL, NULL},
};

const JFieldDef jni_field_defs[] = {
    {NULL, NULL, NULL, 0, NULL},
};

const char *const jni_class_supers[][2] = {
    {"com/ea/blast/MainActivity", "android/app/Activity"},
    {"android/app/Activity", "android/content/Context"},
    {NULL, NULL},
};

const char *const jni_missing_classes[] = {
    NULL,
};

