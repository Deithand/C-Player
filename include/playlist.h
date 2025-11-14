#ifndef PLAYLIST_H
#define PLAYLIST_H

#define MAX_PATH_LENGTH 512
#define MAX_FILENAME_LENGTH 256
#define MAX_PLAYLIST_SIZE 1000

typedef struct {
    char filepath[MAX_PATH_LENGTH];
    char filename[MAX_FILENAME_LENGTH];
} Track;

typedef struct {
    Track tracks[MAX_PLAYLIST_SIZE];
    int count;
    int current_index;
} Playlist;

// Инициализация плейлиста
void playlist_init(Playlist *playlist);

// Загрузка файлов из директории
int playlist_load_from_directory(Playlist *playlist, const char *directory);

// Получение текущего трека
Track* playlist_get_current(Playlist *playlist);

// Переход к следующему треку
int playlist_next(Playlist *playlist);

// Переход к предыдущему треку
int playlist_prev(Playlist *playlist);

// Вывод списка треков
void playlist_display(Playlist *playlist);

#endif // PLAYLIST_H
