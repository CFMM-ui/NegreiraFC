/* Copyright 2026 The MathWorks, Inc. */
/* Stub implementation of MDFStream APIs */

#include "mdf_stream.h"
#include <px4_platform_common/log.h>

#include <stdio.h>
#include <string.h>

#define MDF_MAX_PATH_LEN 128

MDFBOOL mdfOpenStream(MDFStream *file, const char *path, MDFStreamMode mode)
{
    // Check if input pointers are valid
    if (!file || !path) {
        PX4_ERR("mdfOpenStream: NULL file or path pointer");
        return 0; // false
    }

    char fullpath[MDF_MAX_PATH_LEN];
    const char *prefix = "/fs/microsd/";

    if (snprintf(fullpath, sizeof(fullpath), "%s%s", prefix, path) >= (int)sizeof(fullpath)) {
        PX4_ERR("mdfOpenStream: Path too long: %s%s", prefix, path);
        return 0; // false
    }

    const char *openMode = (mode == MDFStreamModeRead) ? "rb" : "wb";
    *file = fopen(fullpath, openMode);

    if (*file == NULL) {
        return 0;
    }

    if (mode == MDFStreamModeWrite) {
        // Set to unbuffered mode for immediate writes
        if (setvbuf(*file, NULL, _IONBF, 0) != 0) {
            PX4_WARN("mdfOpenStream: Failed to set unbuffered mode");
        }
    }
    return (*file != NULL);
}

// Assumes:
// typedef FILE* MDFStream;
// typedef long MDFStreamOffset;

MDFBOOL mdfCloseStream(MDFStream *file)
{
    if (!file || !*file) {
        PX4_WARN("mdfCloseStream: NULL file pointer or already closed");
        return 0; // false
    }
    int ret = fclose(*file);
    if (ret != 0) {
        PX4_ERR("mdfCloseStream: fclose failed");
    }
    *file = NULL;
    return (ret == 0); // true if success
}

size_t mdfWriteToStream(MDFStream *file, void const *data, size_t size)
{
    if (!file || !*file || !data || size == 0) {
        PX4_WARN("mdfWriteToStream: Invalid input (file/data/size)");
        return 0;
    }
    size_t written = fwrite(data, 1, size, *file);
    if (written != size) {
        PX4_ERR("mdfWriteToStream: Write incomplete (%zu/%zu bytes)", written, size);
    }
    return written;
}

MDFBOOL mdfFlushStream(MDFStream *file)
{
    if (!file || !*file) {
        PX4_WARN("mdfFlushStream: NULL file pointer");
        return 0; // false
    }
    int ret = fflush(*file);
    if (ret != 0) {
        PX4_ERR("mdfFlushStream: fflush failed");
        return 0;
    }

    // Force kernel buffers to disk
    int fd = fileno(*file);
    if (fd >= 0) {
        ret = fdatasync(fd);
        if (ret != 0) {
            PX4_ERR("mdfFlushStream: fdatasync failed");
            return 0;
        }
    } else {
        PX4_WARN("mdfFlushStream: Could not get file descriptor");
        return 0;
    }
    return 1;
}

MDFBOOL mdfSeekStream(MDFStream *file, MDFStreamOffset offset)
{
    if (!file || !*file) {
        PX4_WARN("mdfSeekStream: NULL file pointer");
        return 0; // false
    }

    // Flush before seeking to ensure consistency
    fflush(*file);

    int ret = fseek(*file, offset, SEEK_SET);
    if (ret != 0) {
        PX4_ERR("mdfSeekStream: fseek failed (offset: %ld)", offset);
    }
    return (ret == 0);
}

MDFStreamOffset mdfTellStream(MDFStream *file)
{
    if (!file || !*file) {
        PX4_WARN("mdfTellStream: NULL file pointer");
        return (MDFStreamOffset)-1;
    }
    long pos = ftell(*file);
    if (pos < 0) {
        PX4_ERR("mdfTellStream: ftell failed");
        return (MDFStreamOffset)-1;
    }
    return (MDFStreamOffset)pos;
}

/* LocalWords:  rb wb MDFBOOL nmemb zu
*/
