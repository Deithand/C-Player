#ifndef PLAYER_H
#define PLAYER_H

#include <mpg123.h>
#include <ao/ao.h>

typedef enum {
    STATE_STOPPED,
    STATE_PLAYING,
    STATE_PAUSED
} PlayerState;

typedef struct {
    mpg123_handle *mh;
    ao_device *device;
    int driver_id;
    PlayerState state;
    char current_file[512];
} Player;

// Инициализация плеера
int player_init(Player *player);

// Загрузка файла
int player_load(Player *player, const char *filepath);

// Воспроизведение
int player_play(Player *player);

// Пауза
int player_pause(Player *player);

// Остановка
int player_stop(Player *player);

// Проверка, играет ли трек
int player_is_playing(Player *player);

// Очистка ресурсов
void player_cleanup(Player *player);

#endif // PLAYER_H
