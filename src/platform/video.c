#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "platform/video.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <errno.h>
#include <spawn.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
extern char **environ;
#endif

struct fractus_video {
    fractus_size_u32 size;
    char path[512], temporary[528];
#ifdef _WIN32
    HANDLE input, process;
    wchar_t output[512], partial[528];
#else
    int input;
    pid_t process;
#endif
};

static int start_encoder(fractus_video *v, unsigned fps)
{
    char dimensions[32], rate[16];
    snprintf(dimensions, sizeof(dimensions), "%ux%u", (unsigned)v->size.width, (unsigned)v->size.height);
    snprintf(rate, sizeof(rate), "%u", fps);
    char *args[] = {"ffmpeg", "-nostdin", "-loglevel", "error", "-y", "-f", "rawvideo",
        "-pix_fmt", "rgba", "-s", dimensions, "-r", rate, "-i", "pipe:0", "-an",
        "-c:v", "libx264", "-preset", "veryfast", "-crf", "18", "-pix_fmt", "yuv420p",
        "-movflags", "+faststart", "-f", "mp4", v->temporary, NULL};
#ifdef _WIN32
    wchar_t exe[1024], command[2048];
    DWORD n = GetModuleFileNameW(NULL, exe, 1024);
    if (!n || n >= 1000) return 0;
    wchar_t *base = wcsrchr(exe, L'\\');
    if (!base) return 0;
    wcscpy(base + 1, L"ffmpeg.exe");
    if (GetFileAttributesW(exe) == INVALID_FILE_ATTRIBUTES) {
        wchar_t path[32768];
        DWORD length = GetEnvironmentVariableW(L"PATH", path, 32768);
        if (!length || length >= 32768) return 0;
        n = SearchPathW(path, L"ffmpeg.exe", NULL, 1024, exe, NULL);
        if (!n || n >= 1024) return 0;
    }
    char line[2048] = {0};
    for (int i = 0; args[i]; ++i) {
        size_t used = strlen(line);
        int written = snprintf(line + used, sizeof(line) - used, "\"%s\" ", args[i]);
        if (written < 0 || (size_t)written >= sizeof(line) - used) return 0;
    }
    if (!MultiByteToWideChar(CP_UTF8, 0, line, -1, command, 2048)) return 0;
    SECURITY_ATTRIBUTES security = {sizeof(security), NULL, TRUE};
    HANDLE read_end;
    if (!CreatePipe(&read_end, &v->input, &security, 0)) return 0;
    STARTUPINFOW si = {0};
    PROCESS_INFORMATION pi = {0};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = read_end;
    si.hStdError = si.hStdOutput = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_WRITE | FILE_SHARE_READ,
        &security, OPEN_EXISTING, 0, NULL);
    int ok = SetHandleInformation(v->input, HANDLE_FLAG_INHERIT, 0) &&
        CreateProcessW(exe, command, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    CloseHandle(read_end);
    CloseHandle(si.hStdOutput);
    if (!ok) {
        CloseHandle(v->input);
        return 0;
    }
    CloseHandle(pi.hThread);
    v->process = pi.hProcess;
#else
    int fd[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, fd)) return 0;
#ifdef SO_NOSIGPIPE
    int one = 1;
    setsockopt(fd[0], SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof(one));
#endif
    posix_spawn_file_actions_t actions;
    int ok = 0;
    if (!posix_spawn_file_actions_init(&actions)) {
        ok = !posix_spawn_file_actions_addclose(&actions, fd[0]) &&
             !posix_spawn_file_actions_adddup2(&actions, fd[1], STDIN_FILENO) &&
             !posix_spawn_file_actions_addclose(&actions, fd[1]) &&
             !posix_spawnp(&v->process, args[0], &actions, NULL, args, environ);
        posix_spawn_file_actions_destroy(&actions);
    }
    close(fd[1]);
    if (!ok) {
        close(fd[0]);
        return 0;
    }
    v->input = fd[0];
#endif
    return 1;
}

fractus_video *fractus_video_open(const char *path, fractus_size_u32 size, unsigned fps)
{
    if (!path || !fps || !size.width || !size.height || (size.width | size.height) % 2) return NULL;
    fractus_video *v = calloc(1, sizeof(*v));
    if (!v) return NULL;
    if (strlen(path) >= sizeof(v->path)) {
        free(v);
        return NULL;
    }
    v->size = size;
    strcpy(v->path, path);
    snprintf(v->temporary, sizeof(v->temporary), "%s.part", path);
#ifdef _WIN32
    if (!MultiByteToWideChar(CP_UTF8, 0, v->path, -1, v->output, 512) ||
        !MultiByteToWideChar(CP_UTF8, 0, v->temporary, -1, v->partial, 528)) {
        free(v);
        return NULL;
    }
    HANDLE file = CreateFileW(v->partial, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        free(v);
        return NULL;
    }
    CloseHandle(file);
#else
    FILE *file = fopen(v->temporary, "wbx");
    if (!file) {
        free(v);
        return NULL;
    }
    fclose(file);
#endif
    if (!start_encoder(v, fps)) {
#ifdef _WIN32
        fprintf(stderr, "FFmpeg process error %lu\n", GetLastError());
        DeleteFileW(v->partial);
#else
        remove(v->temporary);
#endif
        free(v);
        return NULL;
    }
    return v;
}

int fractus_video_frame(fractus_video *v, fractus_framebuffer *fb)
{
    if (!v || !fb || fb->size.width != v->size.width || fb->size.height != v->size.height ||
        fractus_framebuffer_sync_rgba(fb) != FRACTUS_STATUS_OK) return 0;
    for (uint32_t y = 0; y < fb->size.height; ++y) {
        const uint8_t *src = fb->rgba_pixels + (size_t)y * fb->rgba_pitch_bytes;
        size_t left = (size_t)fb->size.width * 4;
        if (left == fb->rgba_pitch_bytes) {
            left *= fb->size.height;
            y = fb->size.height;
        }
        while (left) {
#ifdef _WIN32
            DWORD sent;
            if (!WriteFile(v->input, src, (DWORD)left, &sent, NULL) || !sent) return 0;
#else
#ifdef MSG_NOSIGNAL
            ssize_t sent = send(v->input, src, left, MSG_NOSIGNAL);
#else
            ssize_t sent = send(v->input, src, left, 0);
#endif
            if (sent < 0 && errno == EINTR) continue;
            if (sent <= 0) return 0;
#endif
            src += sent;
            left -= (size_t)sent;
        }
    }
    return 1;
}

int fractus_video_close(fractus_video *v, int save)
{
    if (!v) return 0;
#ifdef _WIN32
    CloseHandle(v->input);
    DWORD code;
    int ok = WaitForSingleObject(v->process, INFINITE) == WAIT_OBJECT_0 &&
        GetExitCodeProcess(v->process, &code) && !code;
    CloseHandle(v->process);
    ok = ok && save && MoveFileW(v->partial, v->output);
    if (!ok) DeleteFileW(v->partial);
#else
    close(v->input);
    int status;
    pid_t result;
    do { result = waitpid(v->process, &status, 0); } while (result < 0 && errno == EINTR);
    int ok = result == v->process && WIFEXITED(status) && !WEXITSTATUS(status) &&
        save && !link(v->temporary, v->path);
    unlink(v->temporary);
#endif
    free(v);
    return ok;
}
