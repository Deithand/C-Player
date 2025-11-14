#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ui.h"

#define COLOR_RESET   "\033[0m"
#define COLOR_RED     "\033[31m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_BLUE    "\033[34m"
#define COLOR_MAGENTA "\033[35m"
#define COLOR_CYAN    "\033[36m"

void ui_init(void) {
    // Инициализация UI (если нужно)
}

void ui_print_menu(void) {
    printf("\n");
    printf(COLOR_CYAN "╔═══════════════════════════════════════╗\n" COLOR_RESET);
    printf(COLOR_CYAN "║       " COLOR_MAGENTA "C MUSIC PLAYER" COLOR_CYAN "                ║\n" COLOR_RESET);
    printf(COLOR_CYAN "╠═══════════════════════════════════════╣\n" COLOR_RESET);
    printf(COLOR_CYAN "║ " COLOR_RESET "Commands:                           " COLOR_CYAN "║\n" COLOR_RESET);
    printf(COLOR_CYAN "║ " COLOR_GREEN "  p" COLOR_RESET " - Play/Resume                     " COLOR_CYAN "║\n" COLOR_RESET);
    printf(COLOR_CYAN "║ " COLOR_YELLOW "  s" COLOR_RESET " - Pause                           " COLOR_CYAN "║\n" COLOR_RESET);
    printf(COLOR_CYAN "║ " COLOR_RED "  x" COLOR_RESET " - Stop                            " COLOR_CYAN "║\n" COLOR_RESET);
    printf(COLOR_CYAN "║ " COLOR_BLUE "  n" COLOR_RESET " - Next track                      " COLOR_CYAN "║\n" COLOR_RESET);
    printf(COLOR_CYAN "║ " COLOR_BLUE "  b" COLOR_RESET " - Previous track                  " COLOR_CYAN "║\n" COLOR_RESET);
    printf(COLOR_CYAN "║ " COLOR_CYAN "  l" COLOR_RESET " - Show playlist                   " COLOR_CYAN "║\n" COLOR_RESET);
    printf(COLOR_CYAN "║ " COLOR_MAGENTA "  i" COLOR_RESET " - Show current track info         " COLOR_CYAN "║\n" COLOR_RESET);
    printf(COLOR_CYAN "║ " COLOR_RED "  q" COLOR_RESET " - Quit                            " COLOR_CYAN "║\n" COLOR_RESET);
    printf(COLOR_CYAN "╚═══════════════════════════════════════╝\n" COLOR_RESET);
    printf("\n");
}

void ui_print_current_track(Playlist *playlist) {
    if (!playlist) {
        ui_print_error("Invalid playlist");
        return;
    }

    Track *track = playlist_get_current(playlist);
    if (!track) {
        ui_print_error("No track selected");
        return;
    }

    printf("\n");
    printf(COLOR_CYAN "┌─────────────────────────────────────────┐\n" COLOR_RESET);
    printf(COLOR_CYAN "│ " COLOR_MAGENTA "Now Playing:" COLOR_RESET "                          " COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "│ " COLOR_RESET);

    // Обрезаем имя файла, если оно слишком длинное
    char display_name[40];
    strncpy(display_name, track->filename, 39);
    display_name[39] = '\0';

    printf(COLOR_GREEN "%s" COLOR_RESET, display_name);

    // Добавляем пробелы для выравнивания
    int padding = 39 - strlen(display_name);
    for (int i = 0; i < padding; i++) {
        printf(" ");
    }

    printf(COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "│ " COLOR_RESET "Track: " COLOR_YELLOW "%d/%d" COLOR_RESET,
           playlist->current_index + 1, playlist->count);

    // Выравнивание
    char track_info[40];
    snprintf(track_info, sizeof(track_info), "Track: %d/%d",
             playlist->current_index + 1, playlist->count);
    padding = 39 - strlen(track_info);
    for (int i = 0; i < padding; i++) {
        printf(" ");
    }

    printf(COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "└─────────────────────────────────────────┘\n" COLOR_RESET);
    printf("\n");
}

void ui_print_player_state(Player *player) {
    if (!player) {
        ui_print_error("Invalid player");
        return;
    }

    const char *state_str;
    const char *color;

    switch (player->state) {
        case STATE_PLAYING:
            state_str = "PLAYING";
            color = COLOR_GREEN;
            break;
        case STATE_PAUSED:
            state_str = "PAUSED";
            color = COLOR_YELLOW;
            break;
        case STATE_STOPPED:
            state_str = "STOPPED";
            color = COLOR_RED;
            break;
        default:
            state_str = "UNKNOWN";
            color = COLOR_RESET;
    }

    printf("[" COLOR_BLUE "STATE" COLOR_RESET "] %s%s%s\n", color, state_str, COLOR_RESET);
}

void ui_print_error(const char *message) {
    if (!message) {
        return;
    }
    printf("[" COLOR_RED "ERROR" COLOR_RESET "] %s\n", message);
}

void ui_print_info(const char *message) {
    if (!message) {
        return;
    }
    printf("[" COLOR_BLUE "INFO" COLOR_RESET "] %s\n", message);
}

void ui_clear_screen(void) {
    // ANSI escape code для очистки экрана
    printf("\033[2J\033[H");
}
