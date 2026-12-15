#ifndef FRACTUS_APP_BUFFERS_H
#define FRACTUS_APP_BUFFERS_H

#include "base/framebuffer.h"

typedef struct fractus_app_buffers {
    fractus_framebuffer ui_framebuffer;
    fractus_framebuffer drawing_framebuffer;
    int initialized;
} fractus_app_buffers;

fractus_status fractus_app_buffers_init(fractus_app_buffers *core, fractus_size_u32 logical_size);
void fractus_app_buffers_shutdown(fractus_app_buffers *core);

#endif
