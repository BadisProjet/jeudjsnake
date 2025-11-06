#include <ncurses.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <stdbool.h>
#include <fcntl.h>
#include <locale.h>

#define WIDTH 20
#define HEIGHT 20
#define MAX_LENGTH (WIDTH * HEIGHT)

typedef struct { int x, y; } Position;

Position snake[MAX_LENGTH];
Position food[3];
int length = 1;
int score = 0;
int speed = 100000;
bool game_over = false;
char dir = 'd';

void save_game() {
    int fd = open("dj_snake_save.dat", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    write(fd, &length, sizeof(int));
    write(fd, &score, sizeof(int));
    write(fd, &speed, sizeof(int));
    write(fd, &dir, sizeof(char));
    write(fd, snake, length * sizeof(Position));
    write(fd, food, 3 * sizeof(Position));
    close(fd);
    attron(COLOR_PAIR(2));
    mvprintw(HEIGHT + 2, 1, "Partie sauvegardée !          ");
    attroff(COLOR_PAIR(2));
    refresh();
}

void load_game() {
    int fd = open("dj_snake_save.dat", O_RDONLY);
    if (fd == -1) {
        attron(COLOR_PAIR(2));
        mvprintw(HEIGHT + 2, 1, "Aucune sauvegarde trouvée.    ");
        attroff(COLOR_PAIR(2));
        return;
    }
    read(fd, &length, sizeof(int));
    read(fd, &score, sizeof(int));
    read(fd, &speed, sizeof(int));
    read(fd, &dir, sizeof(char));
    read(fd, snake, length * sizeof(Position));
    read(fd, food, 3 * sizeof(Position));
    close(fd);
    attron(COLOR_PAIR(2));
    mvprintw(HEIGHT + 2, 1, "Partie chargée !              ");
    attroff(COLOR_PAIR(2));
    refresh();
}

void generate_food() {
    for (int i = 0; i < 3; i++) {
        food[i].x = rand() % WIDTH;
        food[i].y = rand() % HEIGHT;
    }
}

bool collision(int x, int y) {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT)
        return true;
    for (int i = 1; i < length; i++)
        if (snake[i].x == x && snake[i].y == y)
            return true;
    return false;
}

void update() {
    Position head = snake[0];
    switch (dir) {
        case 'g': head.x--; break;
        case 'd': head.x++; break;
        case 'h': head.y--; break;
        case 'b': head.y++; break;
    }
    if (collision(head.x, head.y)) {
        game_over = true;
        return;
    }
    for (int i = length - 1; i > 0; i--)
        snake[i] = snake[i - 1];
    snake[0] = head;
    for (int i = 0; i < 3; i++) {
        if (snake[0].x == food[i].x && snake[0].y == food[i].y) {
            length++;
            score++;
            food[i].x = -1;
        }
    }
    bool all_eaten = true;
    for (int i = 0; i < 3; i++) {
        if (food[i].x != -1)
            all_eaten = false;
    }
    if (all_eaten)
        generate_food();
}

void draw_border() {
    attron(COLOR_PAIR(3));
    for (int x = 0; x < WIDTH + 2; x++) {
        mvprintw(0, x, "=");
        mvprintw(HEIGHT + 1, x, "=");
    }
    for (int y = 0; y < HEIGHT + 2; y++) {
        mvprintw(y, 0, "|");
        mvprintw(y, WIDTH + 1, "|");
    }
    mvprintw(0, 0, "+");
    mvprintw(0, WIDTH + 1, "+");
    mvprintw(HEIGHT + 1, 0, "+");
    mvprintw(HEIGHT + 1, WIDTH + 1, "+");
    attroff(COLOR_PAIR(3));
}

void draw() {
    clear();
    draw_border();

    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            bool is_head = (x == snake[0].x && y == snake[0].y);
            bool is_body = false;
            for (int i = 1; i < length; i++) {
                if (x == snake[i].x && y == snake[i].y) {
                    is_body = true;
                    break;
                }
            }
            bool is_food = false;
            for (int i = 0; i < 3; i++) {
                if (x == food[i].x && y == food[i].y) {
                    is_food = true;
                    break;
                }
            }

            if (is_head) {
                attron(COLOR_PAIR(1));
                mvprintw(y + 1, x + 1, "O");
                attroff(COLOR_PAIR(1));
            } else if (is_body) {
                attron(COLOR_PAIR(1));
                mvprintw(y + 1, x + 1, "o");
                attroff(COLOR_PAIR(1));
            } else if (is_food) {
                attron(COLOR_PAIR(2));
                // Utilisation de printw au lieu de addch pour les caractères multi-octets
                mvprintw(y + 1, x + 1, "");
                attroff(COLOR_PAIR(2));
            }
        }
    }

    attron(COLOR_PAIR(2));
    mvprintw(HEIGHT + 2, 1, "Score: %d", score);
    mvprintw(HEIGHT + 3, 1, "Flèches: déplacer | S: sauvegarder | L: charger | +: vitesse");
    if (game_over)
        mvprintw(HEIGHT + 4, 1, "GAME OVER ! Appuyez sur ESPACE pour relancer ou Q pour quitter.");
    attroff(COLOR_PAIR(2));
    refresh();
}

void reset_game() {
    length = 1;
    score = 0;
    speed = 100000;
    dir = 'd';
    snake[0].x = WIDTH / 2;
    snake[0].y = HEIGHT / 2;
    generate_food();
    game_over = false;
}

int main() {
    // Active le support des caractères Unicode
    setlocale(LC_ALL, "en_US.UTF-8");

    srand(time(0));
    initscr();
    start_color();
    init_pair(1, COLOR_GREEN, COLOR_BLACK);
    init_pair(2, COLOR_YELLOW, COLOR_BLACK);
    init_pair(3, COLOR_CYAN, COLOR_BLACK);
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    halfdelay(1);

    mvprintw(HEIGHT / 2, WIDTH / 2 - 10, "Appuyez sur E pour jouer à DJ Snake");
    refresh();

    int key;
    do {
        key = getch();
    } while (key != 'e' && key != 'E');

    reset_game();

    while (true) {
        draw();
        int c = getch();
        switch (c) {
            case KEY_LEFT:  if (dir != 'd') dir = 'g'; break;
            case KEY_RIGHT: if (dir != 'g') dir = 'd'; break;
            case KEY_UP:    if (dir != 'b') dir = 'h'; break;
            case KEY_DOWN:  if (dir != 'h') dir = 'b'; break;
            case 's': save_game(); break;
            case 'l': load_game(); break;
            case '+': speed = (speed == 100000) ? 50000 : 100000; break;
            case ' ':
                if (game_over) {
                    reset_game();
                    halfdelay(1);
                }
                break;
            case 'q':
            case 'Q':
                endwin();
                return 0;
        }
        if (!game_over) {
            update();
            usleep(speed);
        } else {
            nodelay(stdscr, FALSE);
            int c;
            while ((c = getch()) != ' ' && c != 'q' && c != 'Q');
            if (c == ' ') {
                reset_game();
                halfdelay(1);
            } else {
                endwin();
                return 0;
            }
        }
    }
}
