#ifndef UI_H
#define UI_H

#include "playlist.h"
#include "player.h"

// Инициализация UI
void ui_init(void);

// Вывод главного меню
void ui_print_menu(void);

// Вывод информации о текущем треке
void ui_print_current_track(Playlist *playlist);

// Вывод состояния плеера
void ui_print_player_state(Player *player);

// Вывод сообщения об ошибке
void ui_print_error(const char *message);

// Вывод информационного сообщения
void ui_print_info(const char *message);

// Очистка экрана
void ui_clear_screen(void);

#endif // UI_H
