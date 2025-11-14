#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include "player.h"

#define BUFFER_SIZE 4096

static pthread_t playback_thread;
static int thread_running = 0;

// Структура для передачи данных в поток
typedef struct {
    Player *player;
} PlaybackThreadData;

// Поток воспроизведения
static void* playback_thread_func(void *arg) {
    PlaybackThreadData *data = (PlaybackThreadData*)arg;
    Player *player = data->player;

    unsigned char buffer[BUFFER_SIZE];
    size_t done;
    int err;
    ao_sample_format format;
    int channels, encoding;
    long rate;

    // Получаем формат аудио
    mpg123_getformat(player->mh, &rate, &channels, &encoding);

    // Настройка формата для libao
    format.bits = mpg123_encsize(encoding) * 8;
    format.rate = rate;
    format.channels = channels;
    format.byte_format = AO_FMT_NATIVE;
    format.matrix = 0;

    // Открываем устройство вывода
    player->device = ao_open_live(player->driver_id, &format, NULL);
    if (!player->device) {
        fprintf(stderr, "[ERROR] Failed to open audio device\n");
        player->state = STATE_STOPPED;
        return NULL;
    }

    printf("[INFO] Playing: %s (%ld Hz, %d channels)\n",
           player->current_file, rate, channels);

    // Основной цикл воспроизведения
    while (thread_running && player->state == STATE_PLAYING) {
        err = mpg123_read(player->mh, buffer, BUFFER_SIZE, &done);

        if (err == MPG123_DONE) {
            // Конец файла
            break;
        }

        if (err != MPG123_OK && err != MPG123_NEW_FORMAT) {
            fprintf(stderr, "[ERROR] Decoding error: %s\n",
                    mpg123_strerror(player->mh));
            break;
        }

        if (done > 0) {
            ao_play(player->device, (char*)buffer, done);
        }
    }

    // Закрываем устройство
    if (player->device) {
        ao_close(player->device);
        player->device = NULL;
    }

    if (player->state == STATE_PLAYING) {
        player->state = STATE_STOPPED;
        printf("[INFO] Playback finished\n");
    }

    thread_running = 0;
    return NULL;
}

int player_init(Player *player) {
    if (!player) {
        fprintf(stderr, "[ERROR] player_init: NULL pointer\n");
        return -1;
    }

    // Инициализация mpg123
    int err = mpg123_init();
    if (err != MPG123_OK) {
        fprintf(stderr, "[ERROR] Failed to initialize mpg123: %s\n",
                mpg123_plain_strerror(err));
        return -1;
    }

    // Создание mpg123 handle
    player->mh = mpg123_new(NULL, &err);
    if (!player->mh) {
        fprintf(stderr, "[ERROR] Failed to create mpg123 handle: %s\n",
                mpg123_plain_strerror(err));
        mpg123_exit();
        return -1;
    }

    // Инициализация libao
    ao_initialize();
    player->driver_id = ao_default_driver_id();
    if (player->driver_id < 0) {
        fprintf(stderr, "[ERROR] Failed to get default audio driver\n");
        mpg123_delete(player->mh);
        mpg123_exit();
        return -1;
    }

    player->device = NULL;
    player->state = STATE_STOPPED;
    memset(player->current_file, 0, sizeof(player->current_file));

    printf("[INFO] Player initialized successfully\n");
    return 0;
}

int player_load(Player *player, const char *filepath) {
    if (!player || !filepath) {
        fprintf(stderr, "[ERROR] player_load: NULL pointer\n");
        return -1;
    }

    // Останавливаем текущее воспроизведение
    if (player->state != STATE_STOPPED) {
        player_stop(player);
    }

    // Открываем файл
    int err = mpg123_open(player->mh, filepath);
    if (err != MPG123_OK) {
        fprintf(stderr, "[ERROR] Failed to open file %s: %s\n",
                filepath, mpg123_strerror(player->mh));
        return -1;
    }

    strncpy(player->current_file, filepath, sizeof(player->current_file) - 1);
    player->current_file[sizeof(player->current_file) - 1] = '\0';

    printf("[INFO] Loaded: %s\n", filepath);
    return 0;
}

int player_play(Player *player) {
    if (!player) {
        fprintf(stderr, "[ERROR] player_play: NULL pointer\n");
        return -1;
    }

    if (strlen(player->current_file) == 0) {
        fprintf(stderr, "[ERROR] No file loaded\n");
        return -1;
    }

    if (player->state == STATE_PLAYING) {
        printf("[INFO] Already playing\n");
        return 0;
    }

    if (player->state == STATE_PAUSED) {
        // Возобновление после паузы (в этой простой реализации просто продолжаем)
        player->state = STATE_PLAYING;
        printf("[INFO] Resumed playback\n");
        return 0;
    }

    // Запускаем поток воспроизведения
    player->state = STATE_PLAYING;
    thread_running = 1;

    PlaybackThreadData *data = malloc(sizeof(PlaybackThreadData));
    data->player = player;

    if (pthread_create(&playback_thread, NULL, playback_thread_func, data) != 0) {
        fprintf(stderr, "[ERROR] Failed to create playback thread\n");
        player->state = STATE_STOPPED;
        free(data);
        return -1;
    }

    pthread_detach(playback_thread);

    return 0;
}

int player_pause(Player *player) {
    if (!player) {
        fprintf(stderr, "[ERROR] player_pause: NULL pointer\n");
        return -1;
    }

    if (player->state == STATE_PLAYING) {
        player->state = STATE_PAUSED;
        printf("[INFO] Playback paused\n");
        return 0;
    } else if (player->state == STATE_PAUSED) {
        player->state = STATE_PLAYING;
        printf("[INFO] Playback resumed\n");
        return 0;
    }

    printf("[INFO] Nothing to pause\n");
    return 0;
}

int player_stop(Player *player) {
    if (!player) {
        fprintf(stderr, "[ERROR] player_stop: NULL pointer\n");
        return -1;
    }

    if (player->state == STATE_STOPPED) {
        printf("[INFO] Already stopped\n");
        return 0;
    }

    player->state = STATE_STOPPED;
    thread_running = 0;

    // Ждем завершения потока
    usleep(100000); // 100ms

    // Закрываем текущий файл
    mpg123_close(player->mh);

    printf("[INFO] Playback stopped\n");
    return 0;
}

int player_is_playing(Player *player) {
    if (!player) {
        return 0;
    }
    return (player->state == STATE_PLAYING);
}

void player_cleanup(Player *player) {
    if (!player) {
        fprintf(stderr, "[ERROR] player_cleanup: NULL pointer\n");
        return;
    }

    // Останавливаем воспроизведение
    if (player->state != STATE_STOPPED) {
        player_stop(player);
    }

    // Закрываем устройство
    if (player->device) {
        ao_close(player->device);
        player->device = NULL;
    }

    // Очистка mpg123
    if (player->mh) {
        mpg123_close(player->mh);
        mpg123_delete(player->mh);
        player->mh = NULL;
    }

    mpg123_exit();
    ao_shutdown();

    printf("[INFO] Player cleaned up\n");
}
