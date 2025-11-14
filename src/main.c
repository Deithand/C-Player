#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#include "playlist.h"
#include "player.h"
#include "ui.h"

// Функция для неблокирующего ввода
static struct termios old_tio, new_tio;

void init_keyboard(void) {
    tcgetattr(STDIN_FILENO, &old_tio);
    new_tio = old_tio;
    new_tio.c_lflag &= (~ICANON & ~ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &new_tio);
}

void restore_keyboard(void) {
    tcsetattr(STDIN_FILENO, TCSANOW, &old_tio);
}

int kbhit(void) {
    struct timeval tv = {0L, 0L};
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    return select(1, &fds, NULL, NULL, &tv) > 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s <directory_path>\n", argv[0]);
        printf("Example: %s /home/user/Music\n", argv[0]);
        return 1;
    }

    const char *music_dir = argv[1];

    // Инициализация
    Playlist playlist;
    Player player;

    playlist_init(&playlist);
    ui_init();

    // Загрузка плейлиста
    printf("Loading playlist from: %s\n", music_dir);
    int track_count = playlist_load_from_directory(&playlist, music_dir);

    if (track_count <= 0) {
        ui_print_error("No audio files found or unable to open directory");
        return 1;
    }

    // Инициализация плеера
    if (player_init(&player) != 0) {
        ui_print_error("Failed to initialize player");
        return 1;
    }

    // Загрузка первого трека
    Track *first_track = playlist_get_current(&playlist);
    if (first_track) {
        player_load(&player, first_track->filepath);
    }

    // Настройка клавиатуры для неблокирующего ввода
    init_keyboard();

    // Очистка экрана и вывод меню
    ui_clear_screen();
    ui_print_menu();
    ui_print_current_track(&playlist);

    printf("Press any command key...\n\n");

    // Главный цикл
    int running = 1;
    char command;

    while (running) {
        // Проверка нажатия клавиши
        if (kbhit()) {
            command = getchar();

            switch (command) {
                case 'p':
                case 'P':
                    // Play/Resume
                    if (player.state == STATE_STOPPED) {
                        Track *track = playlist_get_current(&playlist);
                        if (track) {
                            player_load(&player, track->filepath);
                            player_play(&player);
                            ui_print_current_track(&playlist);
                        }
                    } else {
                        player_play(&player);
                    }
                    break;

                case 's':
                case 'S':
                    // Pause
                    player_pause(&player);
                    ui_print_player_state(&player);
                    break;

                case 'x':
                case 'X':
                    // Stop
                    player_stop(&player);
                    ui_print_player_state(&player);
                    break;

                case 'n':
                case 'N':
                    // Next track
                    {
                        int was_playing = (player.state == STATE_PLAYING);
                        player_stop(&player);
                        playlist_next(&playlist);

                        Track *track = playlist_get_current(&playlist);
                        if (track) {
                            player_load(&player, track->filepath);
                            if (was_playing) {
                                player_play(&player);
                            }
                            ui_print_current_track(&playlist);
                        }
                    }
                    break;

                case 'b':
                case 'B':
                    // Previous track
                    {
                        int was_playing = (player.state == STATE_PLAYING);
                        player_stop(&player);
                        playlist_prev(&playlist);

                        Track *track = playlist_get_current(&playlist);
                        if (track) {
                            player_load(&player, track->filepath);
                            if (was_playing) {
                                player_play(&player);
                            }
                            ui_print_current_track(&playlist);
                        }
                    }
                    break;

                case 'l':
                case 'L':
                    // Show playlist
                    playlist_display(&playlist);
                    break;

                case 'i':
                case 'I':
                    // Show current track info
                    ui_print_current_track(&playlist);
                    ui_print_player_state(&player);
                    break;

                case 'q':
                case 'Q':
                    // Quit
                    printf("\nExiting...\n");
                    running = 0;
                    break;

                case '\n':
                case '\r':
                    // Ignore newlines
                    break;

                default:
                    printf("Unknown command: '%c'. Press 'l' to see menu.\n", command);
                    break;
            }
        }

        // Автоматический переход к следующему треку, если текущий закончился
        if (player.state == STATE_STOPPED && track_count > 0) {
            // Можно добавить логику автоматического перехода
            // на следующий трек, если нужно
        }

        // Небольшая задержка для снижения нагрузки на CPU
        usleep(50000); // 50ms
    }

    // Очистка
    printf("Stopping playback...\n");
    player_stop(&player);
    player_cleanup(&player);

    // Восстановление настроек клавиатуры
    restore_keyboard();

    printf("Goodbye!\n");
    return 0;
}
