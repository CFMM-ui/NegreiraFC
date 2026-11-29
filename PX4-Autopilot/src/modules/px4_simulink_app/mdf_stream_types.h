/* Copyright 2025-2026 The MathWorks, Inc. */
#ifndef MDF_FS_TYPES_H
#define MDF_FS_TYPES_H

#include "mdf_types.h"
#include <stdio.h>

typedef FILE* MDFStream;             // File handle for MDF logging
typedef long  MDFStreamOffset;       // File offset type

#define MDF_LINK_TO_FILE_OFFSET(link) ((MDFStreamOffset)(link))
#define MDF_FILE_OFFSET_TO_LINK(offset) ((MDFLINK)(offset))

#endif
