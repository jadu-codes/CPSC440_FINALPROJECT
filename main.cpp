#include <allegro5/allegro.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_acodec.h>
#include <allegro5/allegro_primitives.h>

#include <cmath>
#include <vector>
#include <string>
#include <cstdlib>

using namespace std;

const int SCREEN_W = 960;
const int SCREEN_H = 640;
const int TILE = 48;
const float PLAYER_SPEED = 3.2f;

enum GameState {
    INTRO,
    PLAYING,
    ENDING
};

struct Player {
    float x, y;
    int w = 34;
    int h = 42;
    int health = 3;
    bool hasKey = false;
    bool damaged = false;
    float damageTimer = 0;
    int frame = 0;
    float animTimer = 0;
};

struct Enemy {
    float x, y;
    float startX;
    float speed;
    int dir;
    int frame = 0;
    float animTimer = 0;
};

struct Level {
    vector<string> map;
    int timeLimit;
};

ALLEGRO_DISPLAY* display = nullptr;
ALLEGRO_EVENT_QUEUE* queue = nullptr;
ALLEGRO_TIMER* timer = nullptr;

ALLEGRO_BITMAP* playerSheet = nullptr;
ALLEGRO_BITMAP* enemySheet = nullptr;
ALLEGRO_BITMAP* keyImg = nullptr;
ALLEGRO_BITMAP* doorImg = nullptr;

ALLEGRO_FONT* font = nullptr;
ALLEGRO_FONT* smallFont = nullptr;

ALLEGRO_SAMPLE* bgMusic = nullptr;
ALLEGRO_SAMPLE* collectSfx = nullptr;
ALLEGRO_SAMPLE* hitSfx = nullptr;
ALLEGRO_SAMPLE* winSfx = nullptr;
ALLEGRO_SAMPLE* loseSfx = nullptr;
ALLEGRO_SAMPLE_INSTANCE* musicInstance = nullptr;

bool keys[ALLEGRO_KEY_MAX] = { false };

GameState state = INTRO;
Player player;
vector<Enemy> enemies;
vector<Level> levels;
int currentLevel = 0;
int score = 0;
float gameTime = 0;
float levelTime = 0;
bool wonGame = false;

float cameraX = 0;
float cameraY = 0;

ALLEGRO_COLOR WHITE = al_map_rgb(255, 255, 255);
ALLEGRO_COLOR BLACK = al_map_rgb(0, 0, 0);
ALLEGRO_COLOR RED = al_map_rgb(220, 50, 50);
ALLEGRO_COLOR GREEN = al_map_rgb(50, 220, 100);
ALLEGRO_COLOR BLUE = al_map_rgb(60, 120, 220);
ALLEGRO_COLOR GOLD = al_map_rgb(255, 210, 60);
ALLEGRO_COLOR WALL = al_map_rgb(55, 65, 90);
ALLEGRO_COLOR FLOOR = al_map_rgb(25, 28, 38);

bool isWall(char c) {
    return c == '#';
}

bool rectCollision(float ax, float ay, int aw, int ah, float bx, float by, int bw, int bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

ALLEGRO_BITMAP* makeFallbackBitmap(int w, int h, ALLEGRO_COLOR color) {
    ALLEGRO_BITMAP* bmp = al_create_bitmap(w, h);
    ALLEGRO_BITMAP* old = al_get_target_bitmap();

    al_set_target_bitmap(bmp);
    al_clear_to_color(al_map_rgba(0, 0, 0, 0));
    al_draw_filled_rectangle(0, 0, w, h, color);

    al_set_target_bitmap(old);
    return bmp;
}

void loadAssets() {
    playerSheet = al_load_bitmap("assets/player_sheet.png");
    enemySheet = al_load_bitmap("assets/enemy_sheet.png");
    keyImg = al_load_bitmap("assets/key.png");
    doorImg = al_load_bitmap("assets/door.png");

    if (!playerSheet) playerSheet = makeFallbackBitmap(128, 42, BLUE);
    if (!enemySheet) enemySheet = makeFallbackBitmap(128, 42, RED);
    if (!keyImg) keyImg = makeFallbackBitmap(32, 32, GOLD);
    if (!doorImg) doorImg = makeFallbackBitmap(48, 48, GREEN);

    font = al_load_ttf_font("assets/font.ttf", 34, 0);
    smallFont = al_load_ttf_font("assets/font.ttf", 20, 0);

    if (!font) font = al_create_builtin_font();
    if (!smallFont) smallFont = al_create_builtin_font();

    bgMusic = al_load_sample("assets/music.ogg");
    collectSfx = al_load_sample("assets/collect.wav");
    hitSfx = al_load_sample("assets/hit.wav");
    winSfx = al_load_sample("assets/win.wav");
    loseSfx = al_load_sample("assets/lose.wav");

    if (bgMusic) {
        musicInstance = al_create_sample_instance(bgMusic);
        al_set_sample_instance_playmode(musicInstance, ALLEGRO_PLAYMODE_LOOP);
        al_attach_sample_instance_to_mixer(musicInstance, al_get_default_mixer());
        al_play_sample_instance(musicInstance);
    }
}

void setupLevels() {
    levels.push_back({
        {
            "########################",
            "#P.....#...............#",
            "#.###..#.######.#####..#",
            "#...#..#......#.....#..#",
            "###.#..######.#####.#..#",
            "#...#.......#.....#.#..#",
            "#.#####.###.#####.#.#..#",
            "#.....#...#.....#.#....#",
            "#.###.###.#####.#.####.#",
            "#...#.....#...#.#......#",
            "###.#####.#.#.#.######.#",
            "#.....K...#.#...E....D.#",
            "########################"
        },
        60
        });

    levels.push_back({
        {
            "############################",
            "#P....#.............#......#",
            "#.##..#.###########.#.####.#",
            "#..#..#.....#.......#....#.#",
            "##.#.#####.#.#.########.#..#",
            "#....#.....#.#....E.....#..#",
            "#.####.#####.##########.##.#",
            "#......#.....#.............#",
            "######.#.#####.###########.#",
            "#......#.....#.....#.......#",
            "#.##########.#####.#.#####.#",
            "#..........#.....#.#.....#.#",
            "#.########.#####.#.#####.#.#",
            "#....K.....#.....#...E...D.#",
            "############################"
        },
        50
        });

    levels.push_back({
        {
            "################################",
            "#P.....#.............#.........#",
            "#####..#.###########.#.#######.#",
            "#......#.....#.......#.....#...#",
            "#.##########.#.###########.#.###",
            "#.#.........E#.....#.......#...#",
            "#.#.##############.#.#########.#",
            "#.#......#.........#.....#.....#",
            "#.######.#.#############.#.#####",
            "#......#.#.......#.......#.....#",
            "######.#.#######.#.##########.#",
            "#......#.....E...#......#.....#",
            "#.###########.#########.#.###.#",
            "#.....K.......#.........#...D.#",
            "################################"
        },
        40
        });
}

void loadLevel(int index) {
    enemies.clear();
    player.hasKey = false;
    player.health = 3;
    player.damaged = false;
    player.damageTimer = 0;
    levelTime = 0;

    Level& lvl = levels[index];

    for (int r = 0; r < (int)lvl.map.size(); r++) {
        for (int c = 0; c < (int)lvl.map[r].size(); c++) {
            char tile = lvl.map[r][c];

            if (tile == 'P') {
                player.x = c * TILE + 6;
                player.y = r * TILE + 3;
                lvl.map[r][c] = '.';
            }

            if (tile == 'E') {
                Enemy e;
                e.x = c * TILE + 8;
                e.y = r * TILE + 8;
                e.startX = e.x;
                e.speed = 1.5f + index * 0.7f;
                e.dir = 1;
                enemies.push_back(e);
                lvl.map[r][c] = '.';
            }
        }
    }
}

bool canMoveTo(float nx, float ny) {
    Level& lvl = levels[currentLevel];

    int left = (int)nx / TILE;
    int right = (int)(nx + player.w - 1) / TILE;
    int top = (int)ny / TILE;
    int bottom = (int)(ny + player.h - 1) / TILE;

    if (top < 0 || bottom >= (int)lvl.map.size()) return false;
    if (left < 0 || right >= (int)lvl.map[0].size()) return false;

    return !isWall(lvl.map[top][left]) &&
        !isWall(lvl.map[top][right]) &&
        !isWall(lvl.map[bottom][left]) &&
        !isWall(lvl.map[bottom][right]);
}

void updateCamera() {
    Level& lvl = levels[currentLevel];

    float mapW = lvl.map[0].size() * TILE;
    float mapH = lvl.map.size() * TILE;

    cameraX = player.x + player.w / 2 - SCREEN_W / 2;
    cameraY = player.y + player.h / 2 - SCREEN_H / 2;

    if (cameraX < 0) cameraX = 0;
    if (cameraY < 0) cameraY = 0;
    if (cameraX > mapW - SCREEN_W) cameraX = mapW - SCREEN_W;
    if (cameraY > mapH - SCREEN_H) cameraY = mapH - SCREEN_H;

    if (cameraX < 0) cameraX = 0;
    if (cameraY < 0) cameraY = 0;
}

void hurtPlayer() {
    if (player.damaged) return;

    player.health--;
    player.damaged = true;
    player.damageTimer = 1.0f;

    if (hitSfx) al_play_sample(hitSfx, 1, 0, 1, ALLEGRO_PLAYMODE_ONCE, nullptr);

    if (player.health <= 0) {
        wonGame = false;
        state = ENDING;
        if (loseSfx) al_play_sample(loseSfx, 1, 0, 1, ALLEGRO_PLAYMODE_ONCE, nullptr);
    }
}

void updateGame() {
    float dx = 0;
    float dy = 0;

    if (keys[ALLEGRO_KEY_UP] || keys[ALLEGRO_KEY_W]) dy -= PLAYER_SPEED;
    if (keys[ALLEGRO_KEY_DOWN] || keys[ALLEGRO_KEY_S]) dy += PLAYER_SPEED;
    if (keys[ALLEGRO_KEY_LEFT] || keys[ALLEGRO_KEY_A]) dx -= PLAYER_SPEED;
    if (keys[ALLEGRO_KEY_RIGHT] || keys[ALLEGRO_KEY_D]) dx += PLAYER_SPEED;

    if (dx != 0 && dy != 0) {
        dx *= 0.707f;
        dy *= 0.707f;
    }

    if (canMoveTo(player.x + dx, player.y)) player.x += dx;
    if (canMoveTo(player.x, player.y + dy)) player.y += dy;

    player.animTimer += 1.0f / 60.0f;
    if (player.animTimer > 0.15f) {
        player.frame = (player.frame + 1) % 4;
        player.animTimer = 0;
    }

    if (player.damaged) {
        player.damageTimer -= 1.0f / 60.0f;
        if (player.damageTimer <= 0) {
            player.damaged = false;
        }
    }

    for (Enemy& e : enemies) {
        e.x += e.speed * e.dir;

        if (fabs(e.x - e.startX) > 120) {
            e.dir *= -1;
        }

        e.animTimer += 1.0f / 60.0f;
        if (e.animTimer > 0.2f) {
            e.frame = (e.frame + 1) % 4;
            e.animTimer = 0;
        }

        if (rectCollision(player.x, player.y, player.w, player.h, e.x, e.y, 34, 34)) {
            hurtPlayer();
        }
    }

    Level& lvl = levels[currentLevel];

    int playerCol = (int)(player.x + player.w / 2) / TILE;
    int playerRow = (int)(player.y + player.h / 2) / TILE;

    char& tile = lvl.map[playerRow][playerCol];

    if (tile == 'K') {
        tile = '.';
        player.hasKey = true;
        score += 100;
        if (collectSfx) al_play_sample(collectSfx, 1, 0, 1, ALLEGRO_PLAYMODE_ONCE, nullptr);
    }

    if (tile == 'D' && player.hasKey) {
        score += 250;

        if (currentLevel + 1 < (int)levels.size()) {
            currentLevel++;
            loadLevel(currentLevel);
        }
        else {
            wonGame = true;
            state = ENDING;
            if (winSfx) al_play_sample(winSfx, 1, 0, 1, ALLEGRO_PLAYMODE_ONCE, nullptr);
        }
    }

    levelTime += 1.0f / 60.0f;
    gameTime += 1.0f / 60.0f;

    if (levelTime >= lvl.timeLimit) {
        wonGame = false;
        state = ENDING;
        if (loseSfx) al_play_sample(loseSfx, 1, 0, 1, ALLEGRO_PLAYMODE_ONCE, nullptr);
    }

    updateCamera();
}

void drawMap() {
    Level& lvl = levels[currentLevel];

    for (int r = 0; r < (int)lvl.map.size(); r++) {
        for (int c = 0; c < (int)lvl.map[r].size(); c++) {
            float x = c * TILE - cameraX;
            float y = r * TILE - cameraY;

            char tile = lvl.map[r][c];

            if (tile == '#') {
                al_draw_filled_rectangle(x, y, x + TILE, y + TILE, WALL);
                al_draw_rectangle(x, y, x + TILE, y + TILE, al_map_rgb(80, 90, 120), 2);
            }
            else {
                al_draw_filled_rectangle(x, y, x + TILE, y + TILE, FLOOR);
            }

            if (tile == 'K') {
                float angle = al_get_time() * 3;
                float scale = 1.0f + sin(al_get_time() * 4) * 0.15f;

                al_draw_scaled_rotated_bitmap(
                    keyImg,
                    al_get_bitmap_width(keyImg) / 2,
                    al_get_bitmap_height(keyImg) / 2,
                    x + TILE / 2,
                    y + TILE / 2,
                    scale,
                    scale,
                    angle,
                    0
                );
            }

            if (tile == 'D') {
                if (player.hasKey) {
                    al_draw_tinted_bitmap(doorImg, GREEN, x, y, 0);
                }
                else {
                    al_draw_tinted_bitmap(doorImg, al_map_rgb(120, 120, 120), x, y, 0);
                }
            }
        }
    }
}

void drawPlayer() {
    int frameW = al_get_bitmap_width(playerSheet) / 4;
    int frameH = al_get_bitmap_height(playerSheet);

    ALLEGRO_COLOR tint = player.damaged ? al_map_rgba(255, 80, 80, 160) : WHITE;

    al_draw_tinted_scaled_bitmap(
        playerSheet,
        tint,
        player.frame * frameW,
        0,
        frameW,
        frameH,
        player.x - cameraX,
        player.y - cameraY,
        player.w,
        player.h,
        0
    );
}

void drawEnemies() {
    int frameW = al_get_bitmap_width(enemySheet) / 4;
    int frameH = al_get_bitmap_height(enemySheet);

    for (Enemy& e : enemies) {
        al_draw_scaled_bitmap(
            enemySheet,
            e.frame * frameW,
            0,
            frameW,
            frameH,
            e.x - cameraX,
            e.y - cameraY,
            34,
            34,
            0
        );
    }
}

void drawStatusBar() {
    Level& lvl = levels[currentLevel];

    al_draw_filled_rectangle(0, 0, SCREEN_W, 54, al_map_rgba(0, 0, 0, 210));

    string status =
        "Level: " + to_string(currentLevel + 1) +
        "   Health: " + to_string(player.health) +
        "   Key: " + string(player.hasKey ? "YES" : "NO") +
        "   Score: " + to_string(score) +
        "   Time: " + to_string((int)(lvl.timeLimit - levelTime));

    al_draw_text(smallFont, WHITE, 20, 18, 0, status.c_str());
}

void drawIntro() {
    al_clear_to_color(al_map_rgb(15, 18, 28));

    al_draw_text(font, GOLD, SCREEN_W / 2, 100, ALLEGRO_ALIGN_CENTER, "MAPPY MAZE ESCAPE");

    al_draw_text(smallFont, WHITE, SCREEN_W / 2, 190, ALLEGRO_ALIGN_CENTER, "Purpose: collect the key, avoid enemies, and escape through the door.");
    al_draw_text(smallFont, WHITE, SCREEN_W / 2, 230, ALLEGRO_ALIGN_CENTER, "Controls: WASD or Arrow Keys to move.");
    al_draw_text(smallFont, WHITE, SCREEN_W / 2, 270, ALLEGRO_ALIGN_CENTER, "Each level gets harder and has less time.");
    al_draw_text(smallFont, WHITE, SCREEN_W / 2, 310, ALLEGRO_ALIGN_CENTER, "Touching enemies costs health.");
    al_draw_text(smallFont, GOLD, SCREEN_W / 2, 390, ALLEGRO_ALIGN_CENTER, "Press ENTER to start.");
}

void drawEnding() {
    al_clear_to_color(al_map_rgb(15, 18, 28));

    if (wonGame) {
        al_draw_text(font, GREEN, SCREEN_W / 2, 110, ALLEGRO_ALIGN_CENTER, "YOU ESCAPED");
    }
    else {
        al_draw_text(font, RED, SCREEN_W / 2, 110, ALLEGRO_ALIGN_CENTER, "GAME OVER");
    }

    string stats1 = "Final Score: " + to_string(score);
    string stats2 = "Total Time: " + to_string((int)gameTime) + " seconds";
    string stats3 = "Level Reached: " + to_string(currentLevel + 1);

    al_draw_text(smallFont, WHITE, SCREEN_W / 2, 220, ALLEGRO_ALIGN_CENTER, stats1.c_str());
    al_draw_text(smallFont, WHITE, SCREEN_W / 2, 260, ALLEGRO_ALIGN_CENTER, stats2.c_str());
    al_draw_text(smallFont, WHITE, SCREEN_W / 2, 300, ALLEGRO_ALIGN_CENTER, stats3.c_str());

    al_draw_text(smallFont, GOLD, SCREEN_W / 2, 390, ALLEGRO_ALIGN_CENTER, "Press R to restart or ESC to quit.");
}

void drawGame() {
    al_clear_to_color(BLACK);

    drawMap();
    drawEnemies();
    drawPlayer();
    drawStatusBar();
}

void restartGame() {
    currentLevel = 0;
    score = 0;
    gameTime = 0;
    wonGame = false;

    setupLevels();
    loadLevel(0);

    state = PLAYING;
}

int main() {
    al_init();
    al_install_keyboard();
    al_install_audio();

    al_init_image_addon();
    al_init_font_addon();
    al_init_ttf_addon();
    al_init_acodec_addon();
    al_init_primitives_addon();

    al_reserve_samples(16);

    display = al_create_display(SCREEN_W, SCREEN_H);
    timer = al_create_timer(1.0 / 60.0);
    queue = al_create_event_queue();

    al_set_window_title(display, "Mappy Maze Escape");

    al_register_event_source(queue, al_get_keyboard_event_source());
    al_register_event_source(queue, al_get_display_event_source(display));
    al_register_event_source(queue, al_get_timer_event_source(timer));

    loadAssets();
    setupLevels();
    loadLevel(0);

    bool running = true;
    bool redraw = true;

    al_start_timer(timer);

    while (running) {
        ALLEGRO_EVENT ev;
        al_wait_for_event(queue, &ev);

        if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            running = false;
        }

        if (ev.type == ALLEGRO_EVENT_KEY_DOWN) {
            keys[ev.keyboard.keycode] = true;

            if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                running = false;
            }

            if (state == INTRO && ev.keyboard.keycode == ALLEGRO_KEY_ENTER) {
                state = PLAYING;
            }

            if (state == ENDING && ev.keyboard.keycode == ALLEGRO_KEY_R) {
                levels.clear();
                restartGame();
            }
        }

        if (ev.type == ALLEGRO_EVENT_KEY_UP) {
            keys[ev.keyboard.keycode] = false;
        }

        if (ev.type == ALLEGRO_EVENT_TIMER) {
            if (state == PLAYING) {
                updateGame();
            }
            redraw = true;
        }

        if (redraw && al_is_event_queue_empty(queue)) {
            redraw = false;

            if (state == INTRO) drawIntro();
            else if (state == PLAYING) drawGame();
            else if (state == ENDING) drawEnding();

            al_flip_display();
        }
    }

    if (musicInstance) al_destroy_sample_instance(musicInstance);
    if (bgMusic) al_destroy_sample(bgMusic);
    if (collectSfx) al_destroy_sample(collectSfx);
    if (hitSfx) al_destroy_sample(hitSfx);
    if (winSfx) al_destroy_sample(winSfx);
    if (loseSfx) al_destroy_sample(loseSfx);

    if (playerSheet) al_destroy_bitmap(playerSheet);
    if (enemySheet) al_destroy_bitmap(enemySheet);
    if (keyImg) al_destroy_bitmap(keyImg);
    if (doorImg) al_destroy_bitmap(doorImg);

    if (font) al_destroy_font(font);
    if (smallFont && smallFont != font) al_destroy_font(smallFont);

    al_destroy_timer(timer);
    al_destroy_event_queue(queue);
    al_destroy_display(display);

    return 0;
}