#ifndef FRACTUS_VIDEO_H
#define FRACTUS_VIDEO_H

#include "base/framebuffer.h"

typedef struct fractus_video fractus_video;

fractus_video *fractus_video_open(const char *path, fractus_size_u32 size, unsigned fps);
int fractus_video_frame(fractus_video *video, fractus_framebuffer *fb);
int fractus_video_close(fractus_video *video, int save);

#endif
