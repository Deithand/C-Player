#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include "playlist.h"

// Проверка, является ли файл аудио файлом
static int is_audio_file(const char *filename) {
    const char *ext = strrchr(filename, '.');
    if (!ext) return 0;

    return (strcasecmp(ext, ".mp3") == 0 ||
            strcasecmp(ext, ".wav") == 0 ||
            strcasecmp(ext, ".flac") == 0 ||
            strcasecmp(ext, ".ogg") == 0);
}

void playlist_init(Playlist *playlist) {
    if (!playlist) {
        fprintf(stderr, "[ERROR] playlist_init: NULL pointer\n");
        return;
    }

    playlist->count = 0;
    playlist->current_index = 0;
    memset(playlist->tracks, 0, sizeof(playlist->tracks));
}

int playlist_load_from_directory(Playlist *playlist, const char *directory) {
    if (!playlist || !directory) {
        fprintf(stderr, "[ERROR] playlist_load_from_directory: NULL pointer\n");
        return -1;
    }

    DIR *dir = opendir(directory);
    if (!dir) {
        fprintf(stderr, "[ERROR] Cannot open directory: %s\n", directory);
        return -1;
    }

    struct dirent *entry;
    struct stat statbuf;
    char full_path[MAX_PATH_LENGTH];

    playlist->count = 0;

    while ((entry = readdir(dir)) != NULL) {
        // Пропускаем "." и ".."
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        // Формируем полный путь
        snprintf(full_path, MAX_PATH_LENGTH, "%s/%s", directory, entry->d_name);

        // Проверяем, что это файл
        if (stat(full_path, &statbuf) == 0 && S_ISREG(statbuf.st_mode)) {
            // Проверяем, что это аудио файл
            if (is_audio_file(entry->d_name)) {
                if (playlist->count >= MAX_PLAYLIST_SIZE) {
                    fprintf(stderr, "[WARNING] Playlist is full, skipping remaining files\n");
                    break;
                }

                // Добавляем в плейлист
                strncpy(playlist->tracks[playlist->count].filepath,
                        full_path, MAX_PATH_LENGTH - 1);
                strncpy(playlist->tracks[playlist->count].filename,
                        entry->d_name, MAX_FILENAME_LENGTH - 1);

                playlist->tracks[playlist->count].filepath[MAX_PATH_LENGTH - 1] = '\0';
                playlist->tracks[playlist->count].filename[MAX_FILENAME_LENGTH - 1] = '\0';

                playlist->count++;
            }
        }
    }

    closedir(dir);

    if (playlist->count == 0) {
        fprintf(stderr, "[WARNING] No audio files found in directory: %s\n", directory);
        return 0;
    }

    printf("[INFO] Loaded %d tracks from %s\n", playlist->count, directory);
    return playlist->count;
}

Track* playlist_get_current(Playlist *playlist) {
    if (!playlist) {
        fprintf(stderr, "[ERROR] playlist_get_current: NULL pointer\n");
        return NULL;
    }

    if (playlist->count == 0) {
        fprintf(stderr, "[ERROR] Playlist is empty\n");
        return NULL;
    }

    if (playlist->current_index < 0 || playlist->current_index >= playlist->count) {
        fprintf(stderr, "[ERROR] Invalid current index: %d\n", playlist->current_index);
        return NULL;
    }

    return &playlist->tracks[playlist->current_index];
}

int playlist_next(Playlist *playlist) {
    if (!playlist) {
        fprintf(stderr, "[ERROR] playlist_next: NULL pointer\n");
        return -1;
    }

    if (playlist->count == 0) {
        fprintf(stderr, "[ERROR] Playlist is empty\n");
        return -1;
    }

    playlist->current_index++;
    if (playlist->current_index >= playlist->count) {
        playlist->current_index = 0; // Зацикливаем
    }

    return playlist->current_index;
}

int playlist_prev(Playlist *playlist) {
    if (!playlist) {
        fprintf(stderr, "[ERROR] playlist_prev: NULL pointer\n");
        return -1;
    }

    if (playlist->count == 0) {
        fprintf(stderr, "[ERROR] Playlist is empty\n");
        return -1;
    }

    playlist->current_index--;
    if (playlist->current_index < 0) {
        playlist->current_index = playlist->count - 1; // Зацикливаем
    }

    return playlist->current_index;
}

void playlist_display(Playlist *playlist) {
    if (!playlist) {
        fprintf(stderr, "[ERROR] playlist_display: NULL pointer\n");
        return;
    }

    if (playlist->count == 0) {
        printf("Playlist is empty\n");
        return;
    }

    printf("\n=== Playlist (%d tracks) ===\n", playlist->count);
    for (int i = 0; i < playlist->count; i++) {
        char marker = (i == playlist->current_index) ? '>' : ' ';
        printf("%c %3d. %s\n", marker, i + 1, playlist->tracks[i].filename);
    }
    printf("==========================\n\n");
}
