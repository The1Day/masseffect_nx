/*
 * me_assets.c -- prepare the Mass Effect data tree from the user's APK and
 * external Android/data archive. No proprietary game data is committed.
 */
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

#include "dcr_setup.h"
#include "dcr_path.h"
#include "error.h"

#define ME_ASSETS_ZIP "assets.zip"
#define ME_APK_ASSETS_PREFIX "assets/"
#define ME_PUBLISHED_PREFIX "Android/data/com.ea.games.meinfiltrator_gamepad/published/"
#define ME_PUBLISHED_MIN_FILES 1000u
#define ME_PUBLISHED_MIN_BYTES 254000000ull
#define ME_PUBLISHED_SAFETY_BYTES (64ull * 1024ull * 1024ull)

static int me_remove_tree(const char *path) {
    struct stat st;
    if (lstat(path, &st) != 0)
        return errno == ENOENT;

    if (!S_ISDIR(st.st_mode))
        return unlink(path) == 0;

    DIR *dir = opendir(path);
    if (!dir)
        return 0;

    int ok = 1;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, ".."))
            continue;

        char child[640];
        int n = snprintf(child, sizeof(child), "%s/%s", path, entry->d_name);
        if (n < 0 || (size_t)n >= sizeof(child) || !me_remove_tree(child)) {
            ok = 0;
            break;
        }
    }
    closedir(dir);
    if (ok && rmdir(path) != 0)
        ok = 0;
    return ok;
}

static int me_safe_zip_relative(const char *path) {
    if (!path || !*path || path[0] == '/' || strchr(path, '\\'))
        return 0;

    const char *p = path;
    while (*p) {
        const char *end = strchr(p, '/');
        size_t n = end ? (size_t)(end - p) : strlen(p);
        if (n == 0 || (n == 1 && p[0] == '.') ||
            (n == 2 && p[0] == '.' && p[1] == '.'))
            return 0;
        p = end ? end + 1 : p + n;
    }
    return 1;
}

static void me_prepare_easp_text_styles(void) {
    char source_path[512], output_path[512], temp_path[544];
    rt_root_path(source_path, sizeof(source_path),
                 "assets/EASP/TextStyles_android.css");
    rt_root_path(output_path, sizeof(output_path),
                 "assets/EASP/TextStyles_switch.css");

    long source_size = rt_file_size(source_path);
    if (source_size <= 0 || source_size > 65536)
        fatal_error("EASP TextStyles_android.css is missing or has an invalid size.");

    FILE *in = fopen(source_path, "rb");
    if (!in)
        fatal_error("Could not read EASP TextStyles_android.css.");
    char *source = (char *)malloc((size_t)source_size + 1);
    if (!source) {
        fclose(in);
        fatal_error("Out of memory preparing EASP text styles.");
    }
    size_t got = fread(source, 1, (size_t)source_size, in);
    int read_error = ferror(in);
    fclose(in);
    if (got != (size_t)source_size || read_error) {
        free(source);
        fatal_error("Could not read the complete EASP text style sheet.");
    }
    source[source_size] = '\0';

    /* The APK CSS requests Android's Droid Sans families, but this title's
     * published tree supplies EurostileLTStd.ttf instead. The Switch path
     * redirect makes that file readable under the Android font filenames;
     * align the CSS family selector with the TTF's actual name-table family
     * ("Eurostile LT Std") so FontServer::GetFont can resolve the face.
     * Keep the original APK asset untouched and serve this sidecar instead.
     */
    static const char from[] =
        "font-family:\"Droid Sans\", \"Droid Sans Fallback\";";
    static const char to[] = "font-family:\"Eurostile LT Std\";";
    const size_t from_len = sizeof(from) - 1;
    const size_t to_len = sizeof(to) - 1;
    char *output = (char *)malloc((size_t)source_size + 1);
    if (!output) {
        free(source);
        fatal_error("Out of memory rewriting EASP text styles.");
    }

    size_t src = 0, dst = 0;
    unsigned replacements = 0;
    while (src < (size_t)source_size) {
        if (src + from_len <= (size_t)source_size &&
            !memcmp(source + src, from, from_len)) {
            memcpy(output + dst, to, to_len);
            dst += to_len;
            src += from_len;
            replacements++;
        } else {
            output[dst++] = source[src++];
        }
    }
    output[dst] = '\0';
    free(source);

    if (!replacements) {
        free(output);
        fatal_error("EASP text styles do not contain the expected Droid Sans family declarations.");
    }

    mz_uint32 output_crc = (mz_uint32)mz_crc32(0, (const unsigned char *)output,
                                                (mz_uint)dst);
    if (rt_file_size(output_path) == (long)dst &&
        rt_crc_of_file(output_path) == (unsigned long)output_crc) {
        free(output);
        return;
    }

    int n = snprintf(temp_path, sizeof(temp_path), "%s.part", output_path);
    if (n <= 0 || (size_t)n >= sizeof(temp_path)) {
        free(output);
        fatal_error("EASP text style sidecar path is too long.");
    }
    FILE *out = fopen(temp_path, "wb");
    if (!out) {
        free(output);
        fatal_error("Could not create the Switch EASP text style sidecar.");
    }
    int ok = fwrite(output, 1, dst, out) == dst;
    if (fclose(out) != 0)
        ok = 0;
    free(output);
    if (!ok) {
        unlink(temp_path);
        fatal_error("Could not write the Switch EASP text style sidecar.");
    }
    unlink(output_path);
    if (rename(temp_path, output_path) != 0) {
        unlink(temp_path);
        fatal_error("Could not install the Switch EASP text style sidecar.");
    }

    debugPrintf("[me/font] prepared Switch EASP styles: %u Droid Sans family selectors -> Eurostile LT Std\n",
                replacements);
}

static int me_check_published_sentinels(void) {
    char path[512];
    rt_root_path(path, sizeof(path), "assets/published/data/level_index.prefabs.sb");
    if (rt_file_size(path) != 6101)
        return 0;

    rt_root_path(path, sizeof(path), "assets/published/data/weapons.prefabs.sb");
    if (rt_file_size(path) != 28029)
        return 0;

    /* The Android shell's CreateDefaultFont() path is redirected to this
     * game-supplied fallback on Switch. Keep it in the sentinel set so a
     * damaged/incomplete published tree cannot pass the setup fast path. */
    rt_root_path(path, sizeof(path),
                 "assets/published/fonts/EurostileLTStd.ttf");
    return rt_file_size(path) == 82112;
}

/* The APK's dex class list describes Java classes that exist on Android.
 * This port also provides a small set of native-backed Java shims that are
 * deliberately not implemented by dex code. android32's FindClass honours
 * classes.txt strictly once it exists, so these port-owned classes must be
 * listed there or GetStaticMethodID returns NULL before our JMethodDef table
 * can dispatch the registered callback.
 *
 * This step runs RT_STEP_WITH_ZIP, after android32 has generated classes.txt.
 * Adding only missing exact lines is idempotent and does not alter the source
 * APK or its .setup stamp; ensure_classes() regenerates the file on APK change.
 */
static void me_ensure_synthetic_jni_classes(void) {
    static const char *const classes[] = {
        "com/ea/blast/MainActivity",
        "com/ea/blast/GetAppDataDirectoryDelegate",
        "com/ea/blast/SystemAndroidDelegate",
        "com/ea/blast/DisplayAndroidDelegate",
        "com/ea/blast/AccelerometerAndroidDelegate",
        "com/ea/blast/TouchSurfaceAndroid",
        "com/ea/blast/DeviceOrientationHandlerAndroidDelegate",
        "com/ea/blast/PowerManagerAndroid",
        "com/ea/blast/VirtualKeyboardAndroidDelegate",
        "com/ea/blast/PhysicalKeyboardAndroidDelegate",
        "com/ea/easp/EASPHandler",
        "com/ea/easp/VirtualKeyboardAndroidDelegate",
        "com/ea/EAIO/EAIO",
        "com/ea/EAMIO/StorageDirectory",
        "com/ea/games/Util",
    };
    enum { CLASS_COUNT = sizeof(classes) / sizeof(classes[0]) };
    int found[CLASS_COUNT] = {0};
    char path[512];
    rt_root_path(path, sizeof(path), "classes.txt");

    FILE *f = fopen(path, "rb");
    if (!f) {
        /* With no dex list the JNI runtime falls back to its permissive mode,
         * so there is no need to manufacture a partial classes.txt here. */
        debugPrintf("[me/jni] classes.txt not present; using JNI fallback class policy\n");
        return;
    }

    char line[256];
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        for (unsigned i = 0; i < CLASS_COUNT; i++)
            if (!found[i] && !strcmp(line, classes[i]))
                found[i] = 1;
    }
    fclose(f);

    unsigned missing = 0;
    for (unsigned i = 0; i < CLASS_COUNT; i++)
        missing += !found[i];
    if (!missing)
        return;

    f = fopen(path, "ab");
    if (!f)
        fatal_error("Could not update classes.txt with port-owned JNI shim classes.");
    for (unsigned i = 0; i < CLASS_COUNT; i++) {
        if (!found[i] && fprintf(f, "%s\n", classes[i]) < 0) {
            fclose(f);
            fatal_error("Could not append a port-owned JNI shim class to classes.txt.");
        }
    }
    if (fclose(f) != 0)
        fatal_error("Could not finish updating classes.txt.");

    debugPrintf("[me/jni] registered %u port-owned classes in classes.txt\n", missing);
}

/* Extract the complete Android APK assets/ tree, not just EAMCore.ini.
 * The Android startup requests splash.png/splash~2x.png through AssetManager
 * before the first visible menu. Those files live in the APK, while published/
 * content lives in the separate assets.zip archive.
 */
void me_extract_apk_assets(RtSetupCtx *ctx) {
    me_ensure_synthetic_jni_classes();

    const mz_uint count = mz_zip_reader_get_num_files(ctx->apk);
    mz_uint asset_count = 0;
    uint64_t total_bytes = 0;
    mz_uint32 fingerprint = mz_crc32(0, NULL, 0);

    for (mz_uint i = 0; i < count; ++i) {
        mz_zip_archive_file_stat info;
        if (!mz_zip_reader_file_stat(ctx->apk, i, &info))
            fatal_error("Could not read APK asset metadata.");

        if (strncmp(info.m_filename, ME_APK_ASSETS_PREFIX,
                    sizeof(ME_APK_ASSETS_PREFIX) - 1) || info.m_is_directory)
            continue;

        const char *relative = info.m_filename + sizeof(ME_APK_ASSETS_PREFIX) - 1;
        if (!me_safe_zip_relative(relative))
            fatal_error("Unsafe asset path in APK: %s", info.m_filename);

        asset_count++;
        total_bytes += info.m_uncomp_size;
        fingerprint = (mz_uint32)mz_crc32(
            fingerprint, (const unsigned char *)info.m_filename,
            strlen(info.m_filename) + 1);
        fingerprint = (mz_uint32)mz_crc32(
            fingerprint, (const unsigned char *)&info.m_crc32, sizeof(info.m_crc32));
        fingerprint = (mz_uint32)mz_crc32(
            fingerprint, (const unsigned char *)&info.m_uncomp_size,
            sizeof(info.m_uncomp_size));
    }

    if (!asset_count)
        fatal_error("The APK does not contain an assets/ directory.");

    unsigned long old_crc = 0, old_size = 0;
    int stamped = rt_setup_stamp_get("apkassets", &old_crc, &old_size);
    int needs_extract = !stamped ||
        old_crc != (unsigned long)fingerprint ||
        old_size != (unsigned long)total_bytes;

    /* A matching archive stamp is not enough when a user deleted an installed
     * asset manually. Verify all APK asset files before taking the fast path.
     */
    if (!needs_extract) {
        for (mz_uint i = 0; i < count; ++i) {
            mz_zip_archive_file_stat info;
            if (!mz_zip_reader_file_stat(ctx->apk, i, &info))
                fatal_error("Could not verify APK asset metadata.");
            if (strncmp(info.m_filename, ME_APK_ASSETS_PREFIX,
                        sizeof(ME_APK_ASSETS_PREFIX) - 1) || info.m_is_directory)
                continue;

            char dst[768];
            rt_root_path(dst, sizeof(dst), info.m_filename);
            if (rt_file_size(dst) != (long)info.m_uncomp_size ||
                rt_crc_of_file(dst) != (unsigned long)info.m_crc32) {
                needs_extract = 1;
                break;
            }
        }
    }

    if (!needs_extract) {
        debugPrintf("[me] APK assets/ tree already matches (%u files)\n",
                    (unsigned)asset_count);
        me_prepare_easp_text_styles();
        return;
    }

    mz_uint done = 0;
    for (mz_uint i = 0; i < count; ++i) {
        mz_zip_archive_file_stat info;
        if (!mz_zip_reader_file_stat(ctx->apk, i, &info))
            fatal_error("Could not read APK asset metadata.");

        if (strncmp(info.m_filename, ME_APK_ASSETS_PREFIX,
                    sizeof(ME_APK_ASSETS_PREFIX) - 1) || info.m_is_directory)
            continue;

        const char *relative = info.m_filename + sizeof(ME_APK_ASSETS_PREFIX) - 1;
        if (!me_safe_zip_relative(relative))
            fatal_error("Unsafe asset path in APK: %s", info.m_filename);

        char dst[768];
        rt_root_path(dst, sizeof(dst), info.m_filename);
        int p0 = ctx->p0 + (int)((uint64_t)done * (uint64_t)(ctx->p1 - ctx->p0) /
                                 asset_count);
        int p1 = ctx->p0 + (int)((uint64_t)(done + 1) * (uint64_t)(ctx->p1 - ctx->p0) /
                                 asset_count);
        if (rt_setup_extract_entry(ctx->apk, (int)i, dst,
                                   "Installing Mass Effect APK assets", p0, p1) != 0)
            fatal_error("Could not extract APK asset %s.", info.m_filename);
        done++;
    }

    rt_setup_stamp_set("apkassets", (unsigned long)fingerprint,
                       (unsigned long)total_bytes);
    debugPrintf("[me] extracted APK assets/ (%u files, %llu MB)\n",
                (unsigned)done, (unsigned long long)(total_bytes >> 20));
    me_prepare_easp_text_styles();
}

void me_extract_published(RtSetupCtx *ctx) {
    char zip_path[512], published_path[512];
    rt_root_path(zip_path, sizeof(zip_path), ME_ASSETS_ZIP);
    rt_root_path(published_path, sizeof(published_path), "assets/published");

    struct stat archive_stat;
    if (stat(zip_path, &archive_stat) != 0 || !S_ISREG(archive_stat.st_mode))
        fatal_error("Missing %s. Copy the user-supplied assets.zip to the "
                    "masseffect_nx game folder on the SD card.", ME_ASSETS_ZIP);

    unsigned long archive_size = (unsigned long)archive_stat.st_size;
    unsigned long fingerprint = (unsigned long)archive_stat.st_mtime;
    fingerprint ^= archive_size * 2654435761ul;

    if (rt_setup_stamp_get("published", NULL, NULL) &&
        me_check_published_sentinels()) {
        unsigned long old_fingerprint = 0, old_size = 0;
        rt_setup_stamp_get("published", &old_fingerprint, &old_size);
        if (old_fingerprint == fingerprint && old_size == archive_size) {
            debugPrintf("[me] published/ tree already matches assets.zip stamp\n");
            return;
        }
    }

    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    if (!mz_zip_reader_init_file(&zip, zip_path, 0))
        fatal_error("Could not open %s as a ZIP archive.", ME_ASSETS_ZIP);

    const mz_uint count = mz_zip_reader_get_num_files(&zip);
    mz_uint published_count = 0;
    uint64_t published_bytes = 0;
    int have_level_index = 0, have_weapons = 0, have_eurostile = 0;

    for (mz_uint i = 0; i < count; i++) {
        mz_zip_archive_file_stat info;
        if (!mz_zip_reader_file_stat(&zip, i, &info)) {
            mz_zip_reader_end(&zip);
            fatal_error("Could not read file metadata from %s.", ME_ASSETS_ZIP);
        }
        if (strncmp(info.m_filename, ME_PUBLISHED_PREFIX, sizeof(ME_PUBLISHED_PREFIX) - 1) ||
            info.m_is_directory)
            continue;

        const char *relative = info.m_filename + sizeof(ME_PUBLISHED_PREFIX) - 1;
        if (!me_safe_zip_relative(relative)) {
            mz_zip_reader_end(&zip);
            fatal_error("Unsafe path in assets.zip: %s", info.m_filename);
        }

        published_count++;
        published_bytes += info.m_uncomp_size;
        if (!strcmp(relative, "data/level_index.prefabs.sb") && info.m_uncomp_size == 6101)
            have_level_index = 1;
        if (!strcmp(relative, "data/weapons.prefabs.sb") && info.m_uncomp_size == 28029)
            have_weapons = 1;
        if (!strcmp(relative, "fonts/EurostileLTStd.ttf") && info.m_uncomp_size == 82112)
            have_eurostile = 1;
    }

    if (published_count < ME_PUBLISHED_MIN_FILES ||
        published_bytes < ME_PUBLISHED_MIN_BYTES ||
        !have_level_index || !have_weapons || !have_eurostile) {
        mz_zip_reader_end(&zip);
        fatal_error("%s does not contain the expected Mass Effect Gamepad published/ data "
                    "(files=%u, bytes=%llu, level_index=%d, weapons=%d, eurostile=%d).",
                    ME_ASSETS_ZIP, (unsigned)published_count,
                    (unsigned long long)published_bytes, have_level_index, have_weapons,
                    have_eurostile);
    }

    struct statvfs space;
    if (statvfs(dcr_game_root(), &space) == 0) {
        uint64_t available = (uint64_t)space.f_bavail * (uint64_t)space.f_frsize;
        if (available < published_bytes + ME_PUBLISHED_SAFETY_BYTES) {
            mz_zip_reader_end(&zip);
            fatal_error("Not enough free SD-card space for Mass Effect data: "
                        "need at least %llu MB free.",
                        (unsigned long long)((published_bytes + ME_PUBLISHED_SAFETY_BYTES) >> 20));
        }
    }

    debugPrintf("[me] assets.zip: %u published files, %llu MB uncompressed\n",
                (unsigned)published_count,
                (unsigned long long)(published_bytes >> 20));

    if (!me_remove_tree(published_path)) {
        mz_zip_reader_end(&zip);
        fatal_error("Could not replace the old assets/published directory.");
    }

    mz_uint done = 0;
    for (mz_uint i = 0; i < count; i++) {
        mz_zip_archive_file_stat info;
        if (!mz_zip_reader_file_stat(&zip, i, &info)) {
            mz_zip_reader_end(&zip);
            fatal_error("Could not read file metadata from %s.", ME_ASSETS_ZIP);
        }
        if (strncmp(info.m_filename, ME_PUBLISHED_PREFIX, sizeof(ME_PUBLISHED_PREFIX) - 1) ||
            info.m_is_directory)
            continue;

        const char *relative = info.m_filename + sizeof(ME_PUBLISHED_PREFIX) - 1;
        if (!me_safe_zip_relative(relative)) {
            mz_zip_reader_end(&zip);
            fatal_error("Unsafe path in assets.zip: %s", info.m_filename);
        }

        char rel_dst[512], dst[640];
        int n = snprintf(rel_dst, sizeof(rel_dst), "assets/published/%s", relative);
        if (n < 0 || (size_t)n >= sizeof(rel_dst)) {
            mz_zip_reader_end(&zip);
            fatal_error("Mass Effect asset path is too long: %s", relative);
        }
        rt_root_path(dst, sizeof(dst), rel_dst);

        int p0 = ctx->p0 + (int)((uint64_t)done * (uint64_t)(ctx->p1 - ctx->p0) /
                                 published_count);
        int p1 = ctx->p0 + (int)((uint64_t)(done + 1) * (uint64_t)(ctx->p1 - ctx->p0) /
                                 published_count);
        if (rt_setup_extract_entry(&zip, (int)i, dst,
                                   "Installing Mass Effect published data", p0, p1) != 0) {
            mz_zip_reader_end(&zip);
            fatal_error("Could not extract Mass Effect asset %s.", relative);
        }
        done++;
    }
    mz_zip_reader_end(&zip);

    if (!me_check_published_sentinels())
        fatal_error("The extracted Mass Effect published/ data failed sentinel checks.");

    rt_setup_stamp_set("published", fingerprint, archive_size);
    debugPrintf("[me] extracted assets/published/ (%u files)\n", (unsigned)done);
}
