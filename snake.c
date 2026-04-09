/*
 * SNAKE INTELIGENTE - Versao com BFS v3.0
 * Windows Console com UTF-8 + Unicode + Emoji
 *
 * Compile: gcc snake_bfs.c -o snake_bfs.exe
 * Requer: Windows com terminal moderno (Windows Terminal recomendado)
 *
 * MODOS:
 *  - MANUAL:    jogador controla, BFS mostra caminho sugerido
 *  - AUTOMATICO: cobra se move sozinha via BFS
 *
 * CONTROLES:
 *  WASD / Setas  - Mover (modo manual)
 *  T             - Alternar Manual / Automatico
 *  V             - Mostrar/ocultar caminho BFS no tabuleiro
 *  G             - Mostrar/ocultar celulas visitadas pelo BFS
 *  P             - Pausar / Retomar
 *  Q             - Voltar ao menu
 *
 * FRUTAS:
 *  @ Maca   (+10)  - comum
 *  $ Uva    (+20)  - incomum
 *  > Cereja (+30)  - raro
 *  * Estrela(+50)  - muito raro
 *  # Gema   (+80)  - rarissimo
 *
 * ESTRUTURAS DE DADOS:
 *  - Tabuleiro (board[][]) = Grafo implicito
 *  - Fila (BfsNode queue[]) = Motor da BFS
 *  - visited[][] = Hash espacial (evita loops)
 *  - parent[][] = Lista encadeada implicita (reconstroi caminho)
 *  - dx[]/dy[]  = Adjacencia implicita (4 direcoes)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <conio.h>
#include <windows.h>

/* ========================= DIMENSOES ========================= */

#define WIDTH        40
#define HEIGHT       26
#define TOP           3

#define ARENA_LEFT    1
#define ARENA_RIGHT  (ARENA_LEFT + WIDTH*2 + 1)

#define PANEL_X      (ARENA_RIGHT + 3)
#define PANEL_W       24

#define CON_COLS     (PANEL_X + PANEL_W + 2)
#define CON_ROWS      35

/* ========================= JOGO ========================= */

#define FRUIT_COUNT      6
#define MAX_SNAKE      800
#define MAX_RANKING      5
#define RANKING_FILE   "ranking.txt"
#define OBSTACLE_COUNT  20

#define INITIAL_SPEED  140
#define MIN_SPEED       50
#define LEVEL_STEP      80

/* ========================= BFS ========================= */

#define BFS_MAX  (WIDTH * HEIGHT)

typedef struct { int x, y; } BfsNode;

BfsNode bfs_queue[BFS_MAX];
int     bfs_front = 0;
int     bfs_rear  = 0;

int     bfs_visited[WIDTH + 1][HEIGHT + 1];
BfsNode bfs_parent[WIDTH + 1][HEIGHT + 1];

BfsNode bfs_path[BFS_MAX];
int     bfs_path_len = 0;

BfsNode bfs_visited_cells[BFS_MAX];
int     bfs_visited_count = 0;

/* Direcoes: cima, direita, baixo, esquerda */
int dx[4] = {  0, 1,  0, -1 };
int dy[4] = { -1, 0,  1,  0 };

/* ========================= SIMBOLOS / CORES ========================= */

/* Cobra */
#define SYM_HEAD       'O'
#define SYM_HEAD_AUTO  'A'
#define SYM_BODY       'o'
#define SYM_TAIL       'o'

/* Bordas */
#define BOX_TL  '\xC9'
#define BOX_TR  '\xBB'
#define BOX_BL  '\xC8'
#define BOX_BR  '\xBC'
#define BOX_H   '\xCD'
#define BOX_V   '\xBA'
#define BOX_LM  '\xCC'
#define BOX_RM  '\xB9'
#define BOX_TLS '\xDA'
#define BOX_TRS '\xBF'
#define BOX_BLS '\xC0'
#define BOX_BRS '\xD9'
#define BOX_HS  '\xC4'
#define BOX_VS  '\xB3'
#define BLOCK   '\xB2'
#define DOT_BG  '\xFA'
#define BAR_FULL '\xDB'
#define BAR_HALF '\xB0'

/* Cores console */
#define C_RESET      7
#define C_BORDER     11
#define C_PANEL_HDR  14
#define C_PANEL_VAL  15
#define C_SCORE      14
#define C_LEVEL      10
#define C_TIME       13
#define C_SPEED      12
#define C_RECORD     10
#define C_BG          8
#define C_TITLE      14
#define C_NORMAL      7
#define C_FLASH      15
#define C_GAMEOVER   12
#define C_BEST       10
#define C_COMBO      12
#define C_BAR_FILL   10
#define C_BAR_EMPTY   8
#define C_BFS_PATH    9
#define C_BFS_VISIT   2
#define C_OBSTACLE    4
#define C_MODE_MAN   10
#define C_MODE_AUTO   9
#define C_BFS_INFO    3
#define C_PAUSED     12

/* Cores borda por nivel */
static int BORDER_COLORS[] = { 11, 10, 14, 12, 13 };

/* ========================= TIPOS ========================= */

typedef struct { int x, y; } Segment;

typedef struct {
    int         x, y, value, color, rarity;
    char        symbol;
} Fruit;

typedef struct {
    char name[32];
    int  score;
} RankEntry;

typedef enum {
    STATE_MENU = 0,
    STATE_PLAYING,
    STATE_RANKING,
    STATE_GAMEOVER,
    STATE_EXIT
} GameState;

typedef enum {
    DIR_UP = 0, DIR_RIGHT, DIR_DOWN, DIR_LEFT
} Direction;

/* ========================= GLOBAIS ========================= */

HANDLE hConsole;

Segment   snake[MAX_SNAKE];
Fruit     fruits[FRUIT_COUNT];
RankEntry ranking[MAX_RANKING];

Segment obstacles[OBSTACLE_COUNT];
int     obstacleCount = 0;

int       snakeLen   = 0;
Direction dir        = DIR_RIGHT;
Direction nextDir    = DIR_RIGHT;

int score        = 0;
int level        = 1;
int speedMs      = INITIAL_SPEED;
int paused       = 0;
int gameOver     = 0;
int fruitsEaten  = 0;
int comboCount   = 0;

int menuIndex      = 0;
int gameOverIndex  = 0;

static int menuNeedsRedraw     = 1;
static int menuLastIndex       = -1;
static int gameoverNeedsRedraw = 1;
static int gameoverLastIndex   = -1;
static int rankingNeedsRedraw  = 1;

time_t startTime;
time_t pauseStart;
int    pausedSeconds = 0;

static int lastElapsed = -1;
static int lastLevel   = -1;
static int lastScore   = -1;
static int lastFruits  = -1;
static int lastCombo   = -1;

int autoMode     = 0;
int showBfsPath  = 1;
int showBfsVisit = 0;

/* ========================= CONSOLE ========================= */

void gotoxy(int x, int y) {
    COORD c = { (SHORT)x, (SHORT)y };
    SetConsoleCursorPosition(hConsole, c);
}

void set_color(int color) {
    SetConsoleTextAttribute(hConsole, color);
}

void hide_cursor(void) {
    CONSOLE_CURSOR_INFO ci = { 1, FALSE };
    SetConsoleCursorInfo(hConsole, &ci);
}

void show_cursor(void) {
    CONSOLE_CURSOR_INFO ci = { 20, TRUE };
    SetConsoleCursorInfo(hConsole, &ci);
}

void clear_screen(void) { system("cls"); }

void write_at(int x, int y, int color, const char *text) {
    gotoxy(x, y);
    set_color(color);
    printf("%s", text);
    set_color(C_RESET);
    fflush(stdout);
}

void fill_spaces(int x, int y, int n) {
    gotoxy(x, y);
    for (int i = 0; i < n; i++) putchar(' ');
    fflush(stdout);
}

void trim_newline(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r')) s[--n] = '\0';
}

/* ========================= CAIXAS ========================= */

void draw_box_double(int left, int top, int right, int bottom, int color) {
    set_color(color);
    gotoxy(left, top);
    putchar(BOX_TL);
    for (int x = left+1; x < right; x++) putchar(BOX_H);
    putchar(BOX_TR);
    for (int y = top+1; y < bottom; y++) {
        gotoxy(left,  y); putchar(BOX_V);
        gotoxy(right, y); putchar(BOX_V);
    }
    gotoxy(left, bottom);
    putchar(BOX_BL);
    for (int x = left+1; x < right; x++) putchar(BOX_H);
    putchar(BOX_BR);
    set_color(C_RESET);
    fflush(stdout);
}

void draw_box_single(int left, int top, int right, int bottom, int color) {
    set_color(color);
    gotoxy(left, top);
    putchar(BOX_TLS);
    for (int x = left+1; x < right; x++) putchar(BOX_HS);
    putchar(BOX_TRS);
    for (int y = top+1; y < bottom; y++) {
        gotoxy(left,  y); putchar(BOX_VS);
        gotoxy(right, y); putchar(BOX_VS);
    }
    gotoxy(left, bottom);
    putchar(BOX_BLS);
    for (int x = left+1; x < right; x++) putchar(BOX_HS);
    putchar(BOX_BRS);
    set_color(C_RESET);
    fflush(stdout);
}

void draw_separator(int left, int y, int right, int color) {
    set_color(color);
    gotoxy(left, y);
    putchar(BOX_LM);
    for (int x = left+1; x < right; x++) putchar(BOX_H);
    putchar(BOX_RM);
    set_color(C_RESET);
    fflush(stdout);
}

void clear_inside_box(int left, int top, int right, int bottom) {
    for (int y = top+1; y < bottom; y++) {
        gotoxy(left+1, y);
        for (int x = left+1; x < right; x++) putchar(' ');
    }
    fflush(stdout);
}

void print_centered(int left, int right, int y, int color, const char *text) {
    int w = right - left - 1;
    int len = (int)strlen(text);
    int x = left + 1 + (w - len) / 2;
    if (x < left+1) x = left+1;
    write_at(x, y, color, text);
}

/* ========================= RANKING ========================= */

void load_ranking(int *count) {
    FILE *f = fopen(RANKING_FILE, "r");
    *count = 0;
    if (!f) return;
    while (*count < MAX_RANKING &&
           fscanf(f, "%31[^;];%d\n", ranking[*count].name, &ranking[*count].score) == 2)
        (*count)++;
    fclose(f);
}

void save_ranking(int count) {
    FILE *f = fopen(RANKING_FILE, "w");
    if (!f) return;
    for (int i = 0; i < count; i++)
        fprintf(f, "%s;%d\n", ranking[i].name, ranking[i].score);
    fclose(f);
}

int best_score(void) {
    int count = 0;
    load_ranking(&count);
    return count ? ranking[0].score : 0;
}

void insert_ranking(const char *name, int sc) {
    int count = 0;
    load_ranking(&count);
    if (count < MAX_RANKING) {
        strncpy(ranking[count].name, name, 31);
        ranking[count].score = sc;
        count++;
    } else if (sc > ranking[count-1].score) {
        strncpy(ranking[count-1].name, name, 31);
        ranking[count-1].score = sc;
    } else return;
    for (int i = 0; i < count-1; i++)
        for (int j = i+1; j < count; j++)
            if (ranking[j].score > ranking[i].score) {
                RankEntry t = ranking[i]; ranking[i] = ranking[j]; ranking[j] = t;
            }
    if (count > MAX_RANKING) count = MAX_RANKING;
    save_ranking(count);
}

/* ========================= UTIL ========================= */

int is_on_snake(int x, int y) {
    for (int i = 0; i < snakeLen; i++)
        if (snake[i].x == x && snake[i].y == y) return 1;
    return 0;
}

int is_obstacle(int x, int y) {
    for (int i = 0; i < obstacleCount; i++)
        if (obstacles[i].x == x && obstacles[i].y == y) return 1;
    return 0;
}

int fruit_at(int x, int y) {
    for (int i = 0; i < FRUIT_COUNT; i++)
        if (fruits[i].x == x && fruits[i].y == y) return i;
    return -1;
}

static int arena_col(int lx) {
    return ARENA_LEFT + 1 + (lx - 1) * 2;
}

int is_free_for_bfs(int x, int y) {
    if (x < 1 || x > WIDTH || y <= TOP || y >= HEIGHT) return 0;
    if (is_obstacle(x, y)) return 0;
    for (int i = 1; i < snakeLen; i++)
        if (snake[i].x == x && snake[i].y == y) return 0;
    return 1;
}

int border_color(void) {
    return BORDER_COLORS[(level - 1) % 5];
}

/* ========================= BFS ========================= */

void bfs_enqueue(int x, int y) {
    bfs_queue[bfs_rear].x = x;
    bfs_queue[bfs_rear].y = y;
    bfs_rear++;
}

BfsNode bfs_dequeue(void) {
    return bfs_queue[bfs_front++];
}

int run_bfs(int sx, int sy, int fx, int fy) {
    bfs_front = 0; bfs_rear = 0;
    bfs_path_len = 0; bfs_visited_count = 0;
    memset(bfs_visited, 0, sizeof(bfs_visited));

    bfs_enqueue(sx, sy);
    bfs_visited[sx][sy] = 1;
    bfs_visited_cells[bfs_visited_count].x = sx;
    bfs_visited_cells[bfs_visited_count].y = sy;
    bfs_visited_count++;

    while (bfs_front != bfs_rear) {
        BfsNode cur = bfs_dequeue();

        if (cur.x == fx && cur.y == fy) {
            BfsNode temp[BFS_MAX];
            int     tlen = 0;
            BfsNode node = { fx, fy };
            while (!(node.x == sx && node.y == sy)) {
                temp[tlen++] = node;
                node = bfs_parent[node.x][node.y];
            }
            bfs_path_len = 0;
            for (int i = tlen-1; i >= 0; i--)
                bfs_path[bfs_path_len++] = temp[i];
            return 1;
        }

        for (int i = 0; i < 4; i++) {
            int nx = cur.x + dx[i];
            int ny = cur.y + dy[i];
            if (nx >= 1 && ny > TOP && nx <= WIDTH && ny < HEIGHT &&
                !bfs_visited[nx][ny] && is_free_for_bfs(nx, ny)) {
                bfs_enqueue(nx, ny);
                bfs_visited[nx][ny] = 1;
                bfs_parent[nx][ny] = cur;
                if (bfs_visited_count < BFS_MAX) {
                    bfs_visited_cells[bfs_visited_count].x = nx;
                    bfs_visited_cells[bfs_visited_count].y = ny;
                    bfs_visited_count++;
                }
            }
        }
    }
    return 0;
}

int find_nearest_fruit_bfs(void) {
    int best_len = 999999, best_idx = -1;
    BfsNode best_path[BFS_MAX];
    int     best_path_len = 0;
    BfsNode best_vis[BFS_MAX];
    int     best_vis_count = 0;

    for (int i = 0; i < FRUIT_COUNT; i++) {
        if (run_bfs(snake[0].x, snake[0].y, fruits[i].x, fruits[i].y)) {
            if (bfs_path_len < best_len) {
                best_len = bfs_path_len;
                best_idx = i;
                best_path_len = bfs_path_len;
                memcpy(best_path, bfs_path, sizeof(BfsNode) * bfs_path_len);
                best_vis_count = bfs_visited_count;
                memcpy(best_vis, bfs_visited_cells, sizeof(BfsNode) * bfs_visited_count);
            }
        }
    }

    if (best_idx >= 0) {
        bfs_path_len = best_path_len;
        memcpy(bfs_path, best_path, sizeof(BfsNode) * best_path_len);
        bfs_visited_count = best_vis_count;
        memcpy(bfs_visited_cells, best_vis, sizeof(BfsNode) * best_vis_count);
        return 1;
    }
    bfs_path_len = 0;
    bfs_visited_count = 0;
    return 0;
}

int is_on_bfs_path(int x, int y) {
    for (int i = 0; i < bfs_path_len; i++)
        if (bfs_path[i].x == x && bfs_path[i].y == y) return 1;
    return 0;
}

/* ========================= BARRA DE PROGRESSO ========================= */

void draw_progress_bar(int x, int y, int bar_w, int value, int maxval) {
    if (maxval <= 0) maxval = 1;
    int filled = (value * bar_w) / maxval;
    if (filled > bar_w) filled = bar_w;
    gotoxy(x, y);
    set_color(C_BAR_FILL);
    for (int i = 0; i < filled; i++) putchar(BAR_FULL);
    set_color(C_BAR_EMPTY);
    for (int i = filled; i < bar_w; i++) putchar(BAR_HALF);
    set_color(C_RESET);
    fflush(stdout);
}

/* ========================= OBSTACULOS ========================= */

void spawn_obstacles(void) {
    obstacleCount = 0;
    int mx = WIDTH / 2, my = (TOP + HEIGHT) / 2;
    for (int i = 0; i < OBSTACLE_COUNT; i++) {
        int x, y, ok, att = 0;
        do {
            ok = 1;
            x = rand() % WIDTH + 1;
            y = rand() % (HEIGHT - TOP - 1) + TOP + 1;
            if (abs(x - mx) <= 5 && abs(y - my) <= 2) { ok = 0; continue; }
            if (is_on_snake(x, y)) { ok = 0; continue; }
            if (is_obstacle(x, y)) { ok = 0; continue; }
            att++;
            if (att > 200) break;
        } while (!ok);
        if (att <= 200) {
            obstacles[obstacleCount].x = x;
            obstacles[obstacleCount].y = y;
            obstacleCount++;
        }
    }
}

void draw_obstacle(int x, int y) {
    gotoxy(arena_col(x), y);
    set_color(C_OBSTACLE);
    printf("%c ", BLOCK);
    set_color(C_RESET);
    fflush(stdout);
}

void draw_all_obstacles(void) {
    for (int i = 0; i < obstacleCount; i++)
        draw_obstacle(obstacles[i].x, obstacles[i].y);
}

/* ========================= FUNDO DA ARENA ========================= */

void draw_board_border(void) {
    int bc = border_color();
    set_color(bc);
    gotoxy(ARENA_LEFT, TOP);
    putchar(BOX_TLS);
    for (int x = 0; x < WIDTH*2; x++) putchar(BOX_HS);
    putchar(BOX_TRS);
    for (int y = TOP+1; y < HEIGHT; y++) {
        gotoxy(ARENA_LEFT,  y); putchar(BLOCK);
        gotoxy(ARENA_RIGHT, y); putchar(BLOCK);
    }
    gotoxy(ARENA_LEFT, HEIGHT);
    putchar(BOX_BLS);
    for (int x = 0; x < WIDTH*2; x++) putchar(BOX_HS);
    putchar(BOX_BRS);
    set_color(C_RESET);
    fflush(stdout);
}

void draw_board_background(void) {
    for (int y = TOP+1; y < HEIGHT; y++) {
        gotoxy(ARENA_LEFT+1, y);
        set_color(C_BG);
        for (int x = 0; x < WIDTH; x++) {
            if ((x + y) % 4 == 0) printf("%c ", DOT_BG);
            else printf("  ");
        }
    }
    set_color(C_RESET);
    fflush(stdout);
}

/* ========================= BFS OVERLAY ========================= */

void draw_bfs_visited_overlay(void) {
    if (!showBfsVisit) return;
    for (int i = 0; i < bfs_visited_count; i++) {
        int x = bfs_visited_cells[i].x;
        int y = bfs_visited_cells[i].y;
        if (is_on_snake(x, y)) continue;
        if (fruit_at(x, y) >= 0) continue;
        if (is_obstacle(x, y)) continue;
        if (is_on_bfs_path(x, y)) continue;
        gotoxy(arena_col(x), y);
        set_color(C_BFS_VISIT);
        printf(". ");
        set_color(C_RESET);
    }
    fflush(stdout);
}

void draw_bfs_path_overlay(void) {
    if (!showBfsPath) return;
    for (int i = 0; i < bfs_path_len; i++) {
        int x = bfs_path[i].x;
        int y = bfs_path[i].y;
        if (is_on_snake(x, y)) continue;
        if (fruit_at(x, y) >= 0) continue;
        if (is_obstacle(x, y)) continue;
        gotoxy(arena_col(x), y);
        set_color(C_BFS_PATH);
        printf(". ");
        set_color(C_RESET);
    }
    fflush(stdout);
}

void clear_bfs_overlay(void) {
    for (int i = 0; i < bfs_visited_count; i++) {
        int x = bfs_visited_cells[i].x;
        int y = bfs_visited_cells[i].y;
        if (is_on_snake(x, y)) continue;
        if (fruit_at(x, y) >= 0) continue;
        if (is_obstacle(x, y)) continue;
        gotoxy(arena_col(x), y);
        set_color(C_BG);
        if ((x + y) % 4 == 0) printf("%c ", DOT_BG);
        else printf("  ");
    }
    set_color(C_RESET);
    fflush(stdout);
}

/* ========================= PAINEL LATERAL ========================= */

void draw_side_panel_frame(void) {
    int L = PANEL_X, R = PANEL_X + PANEL_W;
    draw_box_double(L, TOP, R, HEIGHT, C_BORDER);
    print_centered(L, R, TOP+1, C_TITLE,      "** SNAKE BFS **");
    draw_separator(L, TOP+2, R, C_BORDER);
    write_at(L+2, TOP+3,  C_PANEL_HDR, "SCORE");
    write_at(L+2, TOP+5,  C_PANEL_HDR, "NIVEL");
    write_at(L+2, TOP+7,  C_PANEL_HDR, "SPEED");
    write_at(L+2, TOP+9,  C_PANEL_HDR, "TEMPO");
    write_at(L+2, TOP+11, C_PANEL_HDR, "RECORDE");
    draw_separator(L, TOP+13, R, C_BORDER);
    write_at(L+2, TOP+14, C_PANEL_HDR, "MODO");
    draw_separator(L, TOP+16, R, C_BORDER);
    write_at(L+2, TOP+17, C_PANEL_HDR, "[ BFS INFO ]");
    draw_separator(L, TOP+21, R, C_BORDER);
    write_at(L+2, TOP+22, C_PANEL_HDR, "[ CONTROLES ]");
}

void update_side_panel(void) {
    int L = PANEL_X;
    char buf[64];

    if (lastScore != score) {
        snprintf(buf, sizeof(buf), "%06d", score);
        write_at(L+2, TOP+4, C_SCORE, buf);
        lastScore = score;
    }

    if (lastLevel != level) {
        snprintf(buf, sizeof(buf), "%d  ", level);
        write_at(L+2, TOP+6, C_LEVEL, buf);
        int base = (level-1)*LEVEL_STEP, next = level*LEVEL_STEP;
        draw_progress_bar(L+2, TOP+7, PANEL_W-3, score-base, next-base);
        lastLevel = level;
    } else {
        int base = (level-1)*LEVEL_STEP, next = level*LEVEL_STEP;
        if (next > base) draw_progress_bar(L+2, TOP+7, PANEL_W-3, score-base, next-base);
    }

    const char *spd_lbl = speedMs > 110 ? "DEVAGAR" :
                          speedMs >  85 ? "NORMAL " :
                          speedMs >  65 ? "RAPIDO " : "INSANO ";
    snprintf(buf, sizeof(buf), "%s", spd_lbl);
    write_at(L+2, TOP+8, C_SPEED, buf);

    int elapsed = (int)(time(NULL) - startTime) - pausedSeconds;
    if (paused) elapsed = (int)(pauseStart - startTime) - pausedSeconds;
    if (elapsed < 0) elapsed = 0;
    if (elapsed != lastElapsed) {
        snprintf(buf, sizeof(buf), "%02d:%02d", elapsed/60, elapsed%60);
        write_at(L+2, TOP+10, C_TIME, buf);
        lastElapsed = elapsed;
    }

    int rec = best_score();
    snprintf(buf, sizeof(buf), "%06d", rec);
    write_at(L+2, TOP+12, (score > 0 && score >= rec) ? C_BEST : C_PANEL_VAL, buf);
    if (score > 0 && score >= rec)
        write_at(L+10, TOP+12, C_BEST, "[REC!]");
    else
        write_at(L+10, TOP+12, C_RESET, "      ");

    if (autoMode) {
        snprintf(buf, sizeof(buf), "[AUTOMATICO BFS]");
        write_at(L+2, TOP+15, C_MODE_AUTO, buf);
    } else {
        snprintf(buf, sizeof(buf), "[MANUAL]        ");
        write_at(L+2, TOP+15, C_MODE_MAN, buf);
    }

    snprintf(buf, sizeof(buf), "Caminho: %3d    ", bfs_path_len);
    write_at(L+2, TOP+18, C_BFS_INFO, buf);
    snprintf(buf, sizeof(buf), "Visitados: %3d  ", bfs_visited_count);
    write_at(L+2, TOP+19, C_BFS_INFO, buf);
    snprintf(buf, sizeof(buf), "Frutas:  %d     ", fruitsEaten);
    write_at(L+2, TOP+20, C_PANEL_VAL, buf);

    write_at(L+2, TOP+23, C_NORMAL, "WASD/Setas Mover");
    write_at(L+2, TOP+24, C_NORMAL, "T  Trocar modo  ");
    write_at(L+2, TOP+25, C_NORMAL, "V  Caminho BFS  ");
    write_at(L+2, TOP+26, C_NORMAL, "G  Visitados BFS");
    write_at(L+2, TOP+27, C_NORMAL, "P  Pausar       ");
    write_at(L+2, TOP+28, C_NORMAL, "Q  Menu         ");

    if (paused) {
        snprintf(buf, sizeof(buf), ">> PAUSADO <<");
        write_at(L+2, TOP+29, C_PAUSED, buf);
    } else {
        fill_spaces(L+2, TOP+29, 14);
    }
}

/* ========================= COBRA ========================= */

void draw_head_seg(int x, int y) {
    gotoxy(arena_col(x), y);
    set_color(autoMode ? C_MODE_AUTO : 10);
    printf("%c ", autoMode ? SYM_HEAD_AUTO : SYM_HEAD);
    set_color(C_RESET);
    fflush(stdout);
}

void draw_body_seg(int x, int y) {
    gotoxy(arena_col(x), y);
    set_color(2);
    printf("%c ", SYM_BODY);
    set_color(C_RESET);
    fflush(stdout);
}

void draw_tail_seg(int x, int y) {
    gotoxy(arena_col(x), y);
    set_color(2);
    printf("%c ", SYM_TAIL);
    set_color(C_RESET);
    fflush(stdout);
}

void erase_cell(int x, int y) {
    gotoxy(arena_col(x), y);
    set_color(C_BG);
    if ((x + y) % 4 == 0) printf("%c ", DOT_BG);
    else printf("  ");
    set_color(C_RESET);
    fflush(stdout);
}

/* ========================= FRUTAS ========================= */

static const struct {
    int  value;
    char symbol;
    int  color;
    int  rarity;
} FRUIT_TABLE[] = {
    { 10, '@', 12, 0 },
    { 20, '$', 14, 0 },
    { 30, '>', 11, 0 },
    { 50, '*', 14, 1 },
    { 80, '#', 11, 2 },
};
#define FRUIT_TABLE_LEN 5

void draw_fruit(int i) {
    gotoxy(arena_col(fruits[i].x), fruits[i].y);
    set_color(fruits[i].color);
    printf("%c ", fruits[i].symbol);
    set_color(C_RESET);
    fflush(stdout);
}

void spawn_fruit(int i) {
    int x, y, ok, att = 0;
    do {
        ok = 1;
        x = rand() % WIDTH + 1;
        y = rand() % (HEIGHT - TOP - 1) + TOP + 1;
        if (is_on_snake(x, y)) { ok = 0; continue; }
        if (is_obstacle(x, y)) { ok = 0; continue; }
        for (int j = 0; j < FRUIT_COUNT; j++)
            if (j != i && fruits[j].x == x && fruits[j].y == y) { ok = 0; break; }
        att++;
        if (att > 300) break;
    } while (!ok);

    int roll = rand() % 100;
    int fi = (roll < 10) ? 4 : (roll < 30) ? 3 : rand() % 3;

    fruits[i].x      = x;
    fruits[i].y      = y;
    fruits[i].value  = FRUIT_TABLE[fi].value;
    fruits[i].symbol = FRUIT_TABLE[fi].symbol;
    fruits[i].color  = FRUIT_TABLE[fi].color;
    fruits[i].rarity = FRUIT_TABLE[fi].rarity;

    /* mini animacao de spawn */
    for (int f = 0; f < 2; f++) {
        gotoxy(arena_col(x), y);
        set_color(C_FLASH);
        printf("* ");
        fflush(stdout);
        Sleep(40);
        erase_cell(x, y);
        Sleep(30);
    }
    draw_fruit(i);
}

/* ========================= EFEITOS ========================= */

void flash_eat(int rarity) {
    int flashes = rarity + 1;
    int fc = (rarity == 2) ? 11 : (rarity == 1 ? 14 : 10);
    for (int f = 0; f < flashes; f++) {
        draw_box_single(ARENA_LEFT, TOP, ARENA_RIGHT, HEIGHT, fc);
        Sleep(25);
        draw_box_single(ARENA_LEFT, TOP, ARENA_RIGHT, HEIGHT, border_color());
        Sleep(25);
    }
    draw_board_border();
}

void anim_death(void) {
    int cx = ARENA_LEFT + WIDTH;
    int cy = (TOP + HEIGHT) / 2;
    const char *msg = " *** GAME OVER *** ";
    for (int i = 0; i < 4; i++) {
        draw_box_single(ARENA_LEFT, TOP, ARENA_RIGHT, HEIGHT, C_GAMEOVER);
        if (i % 2 == 0) write_at(cx - (int)strlen(msg)/2, cy, C_GAMEOVER, msg);
        else fill_spaces(cx - (int)strlen(msg)/2, cy, (int)strlen(msg));
        Sleep(150);
    }
    draw_board_border();
}

void anim_level_up(void) {
    char msg[32];
    int cx = ARENA_LEFT + WIDTH;
    int cy = (TOP + HEIGHT) / 2;
    snprintf(msg, sizeof(msg), "  LEVEL %d!  ", level);
    for (int i = 0; i < 3; i++) {
        write_at(cx - (int)strlen(msg)/2, cy, C_FLASH, msg);
        Sleep(120);
        fill_spaces(cx - (int)strlen(msg)/2, cy, (int)strlen(msg));
        Sleep(80);
    }
    for (int x = 1; x <= WIDTH; x++) erase_cell(x, cy);
    for (int i = 0; i < FRUIT_COUNT; i++)
        if (fruits[i].y == cy) draw_fruit(i);
    for (int i = 0; i < obstacleCount; i++)
        if (obstacles[i].y == cy) draw_obstacle(obstacles[i].x, obstacles[i].y);
    for (int i = snakeLen-1; i >= 0; i--) {
        if (snake[i].y != cy) continue;
        if (i == 0) draw_head_seg(snake[i].x, snake[i].y);
        else        draw_body_seg(snake[i].x, snake[i].y);
    }
    draw_board_border();
}

/* ========================= PAUSA OVERLAY ========================= */

void draw_pause_overlay(void) {
    int arenaW = WIDTH * 2;
    int boxW = 20;
    int L = ARENA_LEFT + 1 + (arenaW - boxW) / 2;
    int R = L + boxW;
    int T = (TOP + HEIGHT) / 2 - 2;
    int B = T + 4;
    draw_box_double(L, T, R, B, C_PAUSED);
    clear_inside_box(L, T, R, B);
    print_centered(L, R, T+1, C_PAUSED, "*** PAUSADO ***");
    print_centered(L, R, T+2, C_NORMAL, "P para retomar");
}

void clear_pause_overlay(void) {
    int arenaW = WIDTH * 2;
    int boxW = 20;
    int L = ARENA_LEFT + 1 + (arenaW - boxW) / 2;
    int R = L + boxW;
    int T = (TOP + HEIGHT) / 2 - 2;
    int B = T + 4;
    for (int y = T; y <= B; y++) {
        gotoxy(L, y);
        for (int x = L; x <= R+1; x++) putchar(' ');
    }
    fflush(stdout);
    draw_board_border();
    for (int y = T; y <= B; y++)
        for (int lx = 1; lx <= WIDTH; lx++) {
            int col = arena_col(lx);
            if (col >= L && col <= R+1) erase_cell(lx, y);
        }
    draw_all_obstacles();
    for (int i = 0; i < FRUIT_COUNT; i++) draw_fruit(i);
    for (int i = snakeLen-1; i >= 0; i--) {
        if (i == 0) draw_head_seg(snake[i].x, snake[i].y);
        else        draw_body_seg(snake[i].x, snake[i].y);
    }
    draw_bfs_visited_overlay();
    draw_bfs_path_overlay();
}

/* ========================= ESTADO DO JOGO ========================= */

void init_game(void) {
    snakeLen      = 5;
    score         = 0;
    level         = 1;
    speedMs       = INITIAL_SPEED;
    paused        = 0;
    gameOver      = 0;
    pausedSeconds = 0;
    lastElapsed   = -1;
    lastLevel     = -1;
    lastScore     = -1;
    lastFruits    = -1;
    lastCombo     = -1;
    fruitsEaten   = 0;
    comboCount    = 0;
    bfs_path_len  = 0;
    bfs_visited_count = 0;

    int mx = WIDTH / 2, my = (TOP + HEIGHT) / 2;
    for (int i = 0; i < snakeLen; i++) {
        snake[i].x = mx - i;
        snake[i].y = my;
    }
    dir = DIR_RIGHT; nextDir = DIR_RIGHT;

    clear_screen();
    spawn_obstacles();
    draw_board_border();
    draw_board_background();
    draw_all_obstacles();
    draw_side_panel_frame();

    for (int i = snakeLen-1; i >= 0; i--) {
        if (i == 0)             draw_head_seg(snake[i].x, snake[i].y);
        else if (i==snakeLen-1) draw_tail_seg(snake[i].x, snake[i].y);
        else                    draw_body_seg(snake[i].x, snake[i].y);
    }

    for (int i = 0; i < FRUIT_COUNT; i++) spawn_fruit(i);

    find_nearest_fruit_bfs();
    draw_bfs_visited_overlay();
    draw_bfs_path_overlay();

    startTime = time(NULL);
    update_side_panel();
}

/* ========================= UPDATE ========================= */

void update_game(void) {
    if (paused || gameOver) return;

    clear_bfs_overlay();

    /* Modo automatico: BFS decide a direcao */
    if (autoMode) {
        find_nearest_fruit_bfs();
        if (bfs_path_len > 0) {
            int ddx = bfs_path[0].x - snake[0].x;
            int ddy = bfs_path[0].y - snake[0].y;
            if      (ddy == -1) nextDir = DIR_UP;
            else if (ddx ==  1) nextDir = DIR_RIGHT;
            else if (ddy ==  1) nextDir = DIR_DOWN;
            else if (ddx == -1) nextDir = DIR_LEFT;
        }
    }

    dir = nextDir;

    int nx = snake[0].x, ny = snake[0].y;
    if      (dir == DIR_UP)    ny--;
    else if (dir == DIR_RIGHT) nx++;
    else if (dir == DIR_DOWN)  ny++;
    else if (dir == DIR_LEFT)  nx--;

    /* Colisoes */
    if (nx < 1 || nx > WIDTH || ny <= TOP || ny >= HEIGHT) { gameOver = 1; return; }
    if (is_obstacle(nx, ny)) { gameOver = 1; return; }

    int fi = fruit_at(nx, ny);
    if (fi == -1) {
        for (int i = 0; i < snakeLen-1; i++)
            if (snake[i].x == nx && snake[i].y == ny) { gameOver = 1; return; }
    } else {
        for (int i = 0; i < snakeLen; i++)
            if (snake[i].x == nx && snake[i].y == ny) { gameOver = 1; return; }
    }

    draw_body_seg(snake[0].x, snake[0].y);

    Segment oldTail = snake[snakeLen-1];
    for (int i = snakeLen; i > 0; i--) snake[i] = snake[i-1];
    snake[0].x = nx; snake[0].y = ny;

    if (fi != -1) {
        int rarity = fruits[fi].rarity;
        score += fruits[fi].value;
        snakeLen++;
        if (snakeLen >= MAX_SNAKE) snakeLen = MAX_SNAKE - 1;
        fruitsEaten++;
        comboCount++;
        if (score > 0) {
            int newLevel = score / LEVEL_STEP + 1;
            if (newLevel > level) {
                level   = newLevel;
                speedMs -= 8;
                if (speedMs < MIN_SPEED) speedMs = MIN_SPEED;
                spawn_fruit(fi);
                draw_tail_seg(snake[snakeLen-1].x, snake[snakeLen-1].y);
                draw_head_seg(nx, ny);
                find_nearest_fruit_bfs();
                draw_bfs_visited_overlay();
                draw_bfs_path_overlay();
                update_side_panel();
                flash_eat(rarity);
                anim_level_up();
                draw_board_border();
                return;
            }
        }
        spawn_fruit(fi);
        draw_tail_seg(snake[snakeLen-1].x, snake[snakeLen-1].y);
        draw_head_seg(nx, ny);
        find_nearest_fruit_bfs();
        draw_bfs_visited_overlay();
        draw_bfs_path_overlay();
        update_side_panel();
        flash_eat(rarity);
    } else {
        erase_cell(oldTail.x, oldTail.y);
        draw_tail_seg(snake[snakeLen-1].x, snake[snakeLen-1].y);
        draw_head_seg(nx, ny);
        find_nearest_fruit_bfs();
        draw_bfs_visited_overlay();
        draw_bfs_path_overlay();
        int elapsed = (int)(time(NULL) - startTime) - pausedSeconds;
        if (elapsed != lastElapsed || lastScore != score)
            update_side_panel();
    }
}

/* ========================= TELA DE MENU ========================= */

void render_menu_screen(void) {
    if (menuNeedsRedraw) {
        clear_screen();
        int L = 12, R = 67, T = 1, B = 30;
        draw_box_double(L, T, R, B, 10);
        clear_inside_box(L, T, R, B);

        /* Titulo ASCII */
        const char *art[] = {
            "  ____  _   _    _    _  _______",
            " / ___|| \\ | |  / \\  | |/ / ____|",
            " \\___ \\|  \\| | / _ \\ | ' /|  _|  ",
            "  ___) | |\\  |/ ___ \\| . \\| |___ ",
            " |____/|_| \\_/_/   \\_\\_|\\_\\_____|",
        };
        for (int r = 0; r < 5; r++) {
            int len = (int)strlen(art[r]);
            int x = (L+R)/2 - len/2;
            write_at(x, T+2+r, (r < 2) ? 10 : (r < 4) ? 11 : 10, art[r]);
        }

        print_centered(L, R, T+8,  8,  "- - - - - - - - - - - - -");
        print_centered(L, R, T+9,  3,  "Cobra Inteligente com BFS");
        print_centered(L, R, T+10, 8,  "- - - - - - - - - - - - -");

        draw_separator(L, B-2, R, 2);
        print_centered(L, R, B-1, 8, "W/S  MOVER      ENTER  CONFIRMAR");

        menuNeedsRedraw = 0;
        menuLastIndex   = -1;
    }

    if (menuLastIndex != menuIndex) {
        int L = 12, R = 67, T = 1;
        const char *labels[] = {
            "JOGAR MANUAL",
            "JOGAR AUTO (BFS)",
            "RANKING",
            "SAIR"
        };
        int hiCol[] = { 10, 9, 14, 12 };

        for (int i = 0; i < 4; i++) {
            int oy = T + 13 + i * 3;
            gotoxy(L+2, oy);
            for (int x = L+2; x < R-1; x++) putchar(' ');
            if (i == menuIndex) {
                char line[48];
                snprintf(line, sizeof(line), "[ %s ]", labels[i]);
                gotoxy(L+3, oy); set_color(hiCol[i]); printf("<<");
                gotoxy(R-4, oy); set_color(hiCol[i]); printf(">>");
                print_centered(L, R, oy, hiCol[i], line);
            } else {
                print_centered(L, R, oy, 8, labels[i]);
            }
        }

        int rs = best_score();
        char rec[40];
        snprintf(rec, sizeof(rec), "HIGH SCORE: %06d", rs);
        gotoxy(L+2, T+26);
        for (int x = L+2; x < R-1; x++) putchar(' ');
        print_centered(L, R, T+26, rs > 0 ? 14 : 8, rec);

        menuLastIndex = menuIndex;
    }
    fflush(stdout);
}

/* ========================= TELA DE RANKING ========================= */

void render_ranking_screen(void) {
    if (!rankingNeedsRedraw) return;
    clear_screen();
    int L = 12, R = 67, T = 2, B = 28;
    draw_box_double(L, T, R, B, 14);
    clear_inside_box(L, T, R, B);
    print_centered(L, R, T+1, 14, "HALL OF FAME");
    draw_separator(L, T+2, R, 14);
    print_centered(L, R, T+3, 8, "#      NOME                     SCORE");
    draw_separator(L, T+4, R, 8);

    int count = 0;
    load_ranking(&count);

    if (count == 0) {
        print_centered(L, R, T+13, 8, "- - - SEM SCORES - - -");
    } else {
        const char *pos[]  = { "1ST","2ND","3RD","4TH","5TH" };
        int posCol[]       = {   14,   11,   13,    7,    7  };
        for (int i = 0; i < count; i++) {
            char line[64];
            int y = T + 6 + i * 3;
            snprintf(line, sizeof(line), "[%s]   %-18s   %06d",
                     pos[i], ranking[i].name, ranking[i].score);
            print_centered(L, R, y, posCol[i], line);
        }
    }
    draw_separator(L, B-2, R, 14);
    print_centered(L, R, B-1, 8, "ENTER / ESC  VOLTAR AO MENU");
    rankingNeedsRedraw = 0;
    fflush(stdout);
}

/* ========================= TELA DE GAME OVER ========================= */

void render_gameover_screen(void) {
    if (gameoverNeedsRedraw) {
        clear_screen();
        int L = 12, R = 67, T = 2, B = 28;
        draw_box_double(L, T, R, B, 12);
        clear_inside_box(L, T, R, B);
        print_centered(L, R, T+1, 12, "G A M E   O V E R");
        draw_separator(L, T+2, R, 12);

        int elapsed = (int)(pauseStart > startTime ? pauseStart - startTime : time(NULL) - startTime) - pausedSeconds;
        if (elapsed < 0) elapsed = 0;
        char buf[48];

        snprintf(buf, sizeof(buf), "SCORE    >>  %06d", score);
        print_centered(L, R, T+4, 14, buf);
        snprintf(buf, sizeof(buf), "NIVEL    >>  %d", level);
        print_centered(L, R, T+6, 10, buf);
        snprintf(buf, sizeof(buf), "TEMPO    >>  %02d:%02d", elapsed/60, elapsed%60);
        print_centered(L, R, T+8, 13, buf);
        snprintf(buf, sizeof(buf), "FRUTAS   >>  %d", fruitsEaten);
        print_centered(L, R, T+10, 11, buf);
        snprintf(buf, sizeof(buf), "MODO     >>  %s", autoMode ? "BFS AUTO" : "MANUAL");
        print_centered(L, R, T+12, autoMode ? 9 : 10, buf);

        if (score > 0 && score >= best_score()) {
            draw_separator(L, T+14, R, 14);
            print_centered(L, R, T+15, 14, "** NOVO RECORDE! **");
        }

        draw_separator(L, B-3, R, 12);
        print_centered(L, R, B-2, 8, "W/S  MOVER      ENTER  CONFIRMAR");

        gameoverNeedsRedraw = 0;
        gameoverLastIndex   = -1;
    }

    if (gameoverLastIndex != gameOverIndex) {
        int L = 12, R = 67, B = 28;
        const char *opts[] = { "JOGAR NOVAMENTE", "VOLTAR AO MENU" };
        int hiCol[] = { 10, 8 };
        for (int i = 0; i < 2; i++) {
            int oy = B - 5 + i * 2;
            gotoxy(L+2, oy);
            for (int x = L+2; x < R-1; x++) putchar(' ');
            if (i == gameOverIndex) {
                char line[40];
                snprintf(line, sizeof(line), "[ %s ]", opts[i]);
                gotoxy(L+3, oy); set_color(hiCol[i]); printf("<<");
                gotoxy(R-4, oy); set_color(hiCol[i]); printf(">>");
                print_centered(L, R, oy, hiCol[i], line);
            } else {
                print_centered(L, R, oy, 8, opts[i]);
            }
        }
        gameoverLastIndex = gameOverIndex;
        fflush(stdout);
    }
}

/* ========================= INPUT ========================= */

void input_menu(GameState *state) {
    if (!_kbhit()) return;
    int k = _getch();
    if (k == 0 || k == 224) {
        k = _getch();
        if      (k == 72) { menuIndex--; if (menuIndex < 0) menuIndex = 3; }
        else if (k == 80) { menuIndex++; if (menuIndex > 3) menuIndex = 0; }
        return;
    }
    if      (k=='w'||k=='W') { menuIndex--; if (menuIndex < 0) menuIndex = 3; }
    else if (k=='s'||k=='S') { menuIndex++; if (menuIndex > 3) menuIndex = 0; }
    else if (k == 13) {
        if      (menuIndex == 0) { autoMode = 0; init_game(); menuNeedsRedraw = 1; *state = STATE_PLAYING; }
        else if (menuIndex == 1) { autoMode = 1; init_game(); menuNeedsRedraw = 1; *state = STATE_PLAYING; }
        else if (menuIndex == 2) { rankingNeedsRedraw = 1; *state = STATE_RANKING; }
        else                     { *state = STATE_EXIT; }
    }
    else if (k == 27) { *state = STATE_EXIT; }
}

void input_ranking(GameState *state) {
    if (!_kbhit()) return;
    int k = _getch();
    if (k == 13 || k == 27 || k == 'm' || k == 'M') {
        menuNeedsRedraw = 1; *state = STATE_MENU;
    }
}

void input_game(GameState *state) {
    if (!_kbhit()) return;
    int k = _getch();

    if (k == 0 || k == 224) {
        k = _getch();
        if (!autoMode) {
            if      (k == 72 && dir != DIR_DOWN)  nextDir = DIR_UP;
            else if (k == 77 && dir != DIR_LEFT)  nextDir = DIR_RIGHT;
            else if (k == 80 && dir != DIR_UP)    nextDir = DIR_DOWN;
            else if (k == 75 && dir != DIR_RIGHT) nextDir = DIR_LEFT;
        }
        return;
    }

    if (!autoMode) {
        if      ((k=='w'||k=='W') && dir != DIR_DOWN)  nextDir = DIR_UP;
        else if ((k=='d'||k=='D') && dir != DIR_LEFT)  nextDir = DIR_RIGHT;
        else if ((k=='s'||k=='S') && dir != DIR_UP)    nextDir = DIR_DOWN;
        else if ((k=='a'||k=='A') && dir != DIR_RIGHT) nextDir = DIR_LEFT;
    }

    if (k == 'p' || k == 'P') {
        if (!paused) {
            paused = 1;
            pauseStart = time(NULL);
            update_side_panel();
            draw_pause_overlay();
        } else {
            paused = 0;
            pausedSeconds += (int)(time(NULL) - pauseStart);
            clear_pause_overlay();
            update_side_panel();
        }
    } else if (k == 'q' || k == 'Q') {
        menuNeedsRedraw = 1; *state = STATE_MENU;
    } else if (k == 'v' || k == 'V') {
        showBfsPath = !showBfsPath;
        if (!showBfsPath) {
            for (int i = 0; i < bfs_path_len; i++) {
                int px = bfs_path[i].x, py = bfs_path[i].y;
                if (!is_on_snake(px, py) && fruit_at(px, py) < 0 && !is_obstacle(px, py))
                    erase_cell(px, py);
            }
        } else {
            draw_bfs_path_overlay();
        }
    } else if (k == 'g' || k == 'G') {
        showBfsVisit = !showBfsVisit;
        if (!showBfsVisit) {
            clear_bfs_overlay();
            draw_all_obstacles();
            for (int i = 0; i < FRUIT_COUNT; i++) draw_fruit(i);
            for (int i = snakeLen-1; i >= 0; i--) {
                if (i == 0) draw_head_seg(snake[i].x, snake[i].y);
                else        draw_body_seg(snake[i].x, snake[i].y);
            }
            if (showBfsPath) draw_bfs_path_overlay();
        } else {
            draw_bfs_visited_overlay();
        }
    } else if (k == 't' || k == 'T') {
        autoMode = !autoMode;
        update_side_panel();
    }
}

void input_gameover(GameState *state) {
    if (!_kbhit()) return;
    int k = _getch();
    if (k == 0 || k == 224) {
        k = _getch();
        if      (k == 72) gameOverIndex = 0;
        else if (k == 80) gameOverIndex = 1;
        return;
    }
    if      (k=='w'||k=='W') gameOverIndex = 0;
    else if (k=='s'||k=='S') gameOverIndex = 1;
    else if (k == 13) {
        if (gameOverIndex == 0) {
            init_game(); gameoverNeedsRedraw = 1; menuNeedsRedraw = 1; *state = STATE_PLAYING;
        } else {
            menuNeedsRedraw = 1; gameoverNeedsRedraw = 1; *state = STATE_MENU;
        }
    }
}

/* ========================= MAIN ========================= */

int main(void) {
    hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hConsole == INVALID_HANDLE_VALUE) {
        printf("Erro ao obter o console.\n");
        return 1;
    }

    COORD bufSize = { (SHORT)CON_COLS, (SHORT)CON_ROWS };
    SetConsoleScreenBufferSize(hConsole, bufSize);

    SMALL_RECT winRect = { 0, 0, (SHORT)(CON_COLS - 1), (SHORT)(CON_ROWS - 1) };
    SetConsoleWindowInfo(hConsole, TRUE, &winRect);

    SetConsoleTitleA("SNAKE BFS - Cobra Inteligente");

    srand((unsigned int)time(NULL));
    hide_cursor();

    GameState state = STATE_MENU;

    while (state != STATE_EXIT) {

        if (state == STATE_MENU) {
            render_menu_screen();
            input_menu(&state);
            Sleep(30);
        }
        else if (state == STATE_RANKING) {
            render_ranking_screen();
            input_ranking(&state);
            Sleep(50);
        }
        else if (state == STATE_PLAYING) {
            input_game(&state);
            if (state != STATE_PLAYING) continue;

            if (!paused) {
                update_game();

                if (gameOver) {
                    anim_death();

                    char name[32];
                    show_cursor();
                    gotoxy(0, HEIGHT + 2);
                    set_color(C_TITLE);
                    printf("  Digite seu nome: ");
                    fflush(stdout);
                    set_color(C_PANEL_VAL);
                    if (fgets(name, sizeof(name), stdin) != NULL)
                        trim_newline(name);
                    else
                        strcpy(name, "Jogador");
                    if (strlen(name) == 0) strcpy(name, "Jogador");
                    insert_ranking(name, score);
                    hide_cursor();

                    gameOverIndex       = 0;
                    gameoverNeedsRedraw = 1;
                    state = STATE_GAMEOVER;
                } else {
                    int sp = autoMode ? (speedMs > 80 ? 80 : speedMs) : speedMs;
                    Sleep(sp);
                }
            } else {
                Sleep(50);
            }
        }
        else if (state == STATE_GAMEOVER) {
            render_gameover_screen();
            input_gameover(&state);
            Sleep(50);
        }
    }

    show_cursor();
    clear_screen();
    set_color(C_RESET);
    return 0;
}