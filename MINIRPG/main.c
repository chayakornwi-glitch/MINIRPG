#include "raylib.h"
#include <stdlib.h>

#define MAX_ENEMY 3

typedef struct {
    Vector2 pos;
    int hp, maxHp;
    int atk;
    int level;
    int exp;
    Texture2D texture;
    int isBoss;
} Character;

typedef enum {
    STATE_MENU,
    STATE_MAP,
    STATE_BATTLE
} GameState;

// ===== HP BAR =====
void DrawHPBar(int x, int y, int width, int hp, int maxHp) {
    float ratio = (float)hp / maxHp;
    DrawRectangle(x, y, width, 10, GRAY);
    DrawRectangle(x, y, width * ratio, 10, GREEN);
    DrawRectangleLines(x, y, width, 10, BLACK);
}

// ===== SKILL =====
void UseSkill(Character *player, Character *enemy, int type) {
    if (type == 0) enemy->hp -= player->atk * 2;
    else if (type == 1) enemy->hp -= player->atk * 2 + 10;
    else if (type == 2) enemy->hp -= player->atk + 20;
}

// ===== LEVEL =====
void CheckLevelUp(Character *player) {
    if (player->exp >= 100) {
        player->level++;
        player->exp = 0;
        player->atk += 5;
        player->maxHp += 30;
        player->hp = player->maxHp;
    }
}

// ===== หา enemy ที่ยังไม่ตาย =====
int GetAliveEnemy(Character *enemies, int count) {
    for (int i=0;i<count;i++)
        if (enemies[i].hp > 0) return i;
    return -1;
}
int main() {

    InitWindow(800, 600, "Mini RPG");
    InitAudioDevice();
    SetTargetFPS(60);

    Texture2D charTex[3];
    charTex[0] = LoadTexture("knight.png");
    charTex[1] = LoadTexture("mage.png");
    charTex[2] = LoadTexture("archer.png");

    Texture2D enemyTex = LoadTexture("goblin.png");
    Texture2D bossTex = LoadTexture("boss.png");

    Sound hitSound = LoadSound("hit.wav");

    GameState state = STATE_MENU;

    Character *player = NULL;
    Character *enemies = NULL;

    int selected = 0;
    int stage = 1;
    int enemyCount = MAX_ENEMY;

    int inSkillMenu = 0;
    int targetEnemy = 0;

    int justExitedBattle = 0;
    while (!WindowShouldClose()) {

    if (state == STATE_MENU) {

        if (IsKeyPressed(KEY_ONE)) selected = 0;
        if (IsKeyPressed(KEY_TWO)) selected = 1;
        if (IsKeyPressed(KEY_THREE)) selected = 2;

        if (IsKeyPressed(KEY_ENTER)) {

            player = malloc(sizeof(Character));
            player->pos = (Vector2){100,100};
            player->hp = 100;
            player->maxHp = 100;
            player->atk = 10;
            player->level = 1;
            player->exp = 0;
            player->texture = charTex[selected];

            enemies = malloc(sizeof(Character)*enemyCount);

            for (int i=0;i<enemyCount;i++) {
                enemies[i].pos = (Vector2){ GetRandomValue(300,700), GetRandomValue(200,500) };
                enemies[i].hp = 40;
                enemies[i].maxHp = 40;
                enemies[i].atk = 3;
                enemies[i].texture = enemyTex;
                enemies[i].isBoss = 0;
            }

            state = STATE_MAP;
        }
    }
    else if (state == STATE_MAP) {

        if (IsKeyDown(KEY_W)) player->pos.y -= 3;
        if (IsKeyDown(KEY_S)) player->pos.y += 3;
        if (IsKeyDown(KEY_A)) player->pos.x -= 3;
        if (IsKeyDown(KEY_D)) player->pos.x += 3;

        Rectangle p = {player->pos.x, player->pos.y, 60,60};

        int colliding = 0;

        for (int i=0;i<enemyCount;i++) {

            if (enemies[i].hp <= 0) continue;

            Rectangle e = {enemies[i].pos.x, enemies[i].pos.y, 60,60};

            if (CheckCollisionRecs(p,e)) {
                colliding = 1;

                if (!justExitedBattle) {
                    state = STATE_BATTLE;
                }
            }
        }

        if (!colliding) {
            justExitedBattle = 0;
        }
    }
    else if (state == STATE_BATTLE) {

        if (IsKeyPressed(KEY_K))
            inSkillMenu = !inSkillMenu;

        // ATTACK
        if (!inSkillMenu && IsKeyPressed(KEY_SPACE)) {

            PlaySound(hitSound);

            int target = GetAliveEnemy(enemies, enemyCount);

            if (target != -1) {
                enemies[target].hp -= player->atk;

                if (enemies[target].hp <= 0) {
                    player->exp += enemies[target].isBoss ? 100 : 30;
                    CheckLevelUp(player);
                }
            }

            // enemy ตีคืน
            for (int i=0;i<enemyCount;i++) {
                if (enemies[i].hp > 0) {
                    player->hp -= enemies[i].atk;
                    break;
                }
            }
        }

        // SKILL
        if (inSkillMenu) {

            if (IsKeyPressed(KEY_RIGHT)) {
                do {
                    targetEnemy = (targetEnemy+1)%enemyCount;
                } while (enemies[targetEnemy].hp <= 0);
            }

            if (IsKeyPressed(KEY_LEFT)) {
                do {
                    targetEnemy--;
                    if (targetEnemy<0) targetEnemy=enemyCount-1;
                } while (enemies[targetEnemy].hp <= 0);
            }

            if (IsKeyPressed(KEY_ONE)) {

                int target = targetEnemy;

                if (enemies[target].hp <= 0)
                    target = GetAliveEnemy(enemies, enemyCount);

                if (target != -1) {
                    UseSkill(player,&enemies[target],selected);

                    if (enemies[target].hp <= 0) {
                        player->exp += enemies[target].isBoss ? 100 : 30;
                        CheckLevelUp(player);
                    }
                }

                inSkillMenu = 0;
            }
        }
        // แพ้
        if (player->hp <= 0) {
            player->hp = player->maxHp;
            player->pos = (Vector2){100,100};
            justExitedBattle = 1;
            state = STATE_MAP;
        }

        int alive = 0;
        for (int i=0;i<enemyCount;i++)
            if (enemies[i].hp > 0) alive++;

        // ชนะ
        if (alive == 0) {

            stage++;
            player->hp = player->maxHp;

            free(enemies);

            if (stage % 3 == 0) {
                enemyCount = 1;
                enemies = malloc(sizeof(Character));

                enemies[0].pos = (Vector2){500,250};
                enemies[0].hp = 150 + stage*20;
                enemies[0].maxHp = enemies[0].hp;
                enemies[0].atk = 8 + stage*2;
                enemies[0].texture = bossTex;
                enemies[0].isBoss = 1;
            }
            else {
                enemyCount = MAX_ENEMY;
                enemies = malloc(sizeof(Character)*enemyCount);

                for (int i=0;i<enemyCount;i++) {
                    enemies[i].pos = (Vector2){400+i*80,300};
                    enemies[i].hp = 40 + stage*10;
                    enemies[i].maxHp = enemies[i].hp;
                    enemies[i].atk = 3 + stage*2;
                    enemies[i].texture = enemyTex;
                    enemies[i].isBoss = 0;
                }
            }

            justExitedBattle = 1;
            state = STATE_MAP;
        }
    }
    BeginDrawing();
    ClearBackground(RAYWHITE);

    if (state == STATE_MENU) {
        DrawText("Select (1-3) + ENTER", 250,100,20,BLACK);

        for (int i=0;i<3;i++) {
            Rectangle dst = {150+i*200,250,150,150};

            if (i==selected)
                DrawRectangleLinesEx(dst,4,RED);

            DrawTexturePro(charTex[i],
                (Rectangle){0,0,charTex[i].width,charTex[i].height},
                dst,(Vector2){0,0},0,WHITE);
        }
    }

    else if (state == STATE_MAP) {

        DrawText(TextFormat("Stage: %d",stage),10,10,20,BLACK);

        DrawTexturePro(player->texture,
            (Rectangle){0,0,player->texture.width,player->texture.height},
            (Rectangle){player->pos.x,player->pos.y,60,60},
            (Vector2){0,0},0,WHITE);

        DrawHPBar(10,40,200,player->hp,player->maxHp);

        for (int i=0;i<enemyCount;i++) {
            if (enemies[i].hp <= 0) continue;

            DrawTexturePro(enemies[i].texture,
                (Rectangle){0,0,enemies[i].texture.width,enemies[i].texture.height},
                (Rectangle){enemies[i].pos.x,enemies[i].pos.y,60,60},
                (Vector2){0,0},0,WHITE);
        }
    }

    else if (state == STATE_BATTLE) {

        DrawText("BATTLE",350,50,30,RED);

        DrawTexturePro(player->texture,
            (Rectangle){0,0,player->texture.width,player->texture.height},
            (Rectangle){100,350,150,150},
            (Vector2){0,0},0,WHITE);

        DrawHPBar(100,320,150,player->hp,player->maxHp);
        DrawText(TextFormat("Lv %d",player->level),100,300,20,BLACK);

        for (int i=0;i<enemyCount;i++) {

            if (enemies[i].hp <= 0) continue;

            DrawTexturePro(enemies[i].texture,
                (Rectangle){0,0,enemies[i].texture.width,enemies[i].texture.height},
                (Rectangle){500+i*90,200,120,120},
                (Vector2){0,0},0,WHITE);

            DrawHPBar(500+i*90,180,100,
                enemies[i].hp,enemies[i].maxHp);
        }

        if (inSkillMenu && enemies[targetEnemy].hp > 0) {
            DrawRectangleLines(500+targetEnemy*90,200,120,120,RED);
        }

        if (inSkillMenu) {
            DrawRectangle(200,400,400,150, Fade(BLACK,0.7f));
            DrawText("Skill: Press 1",300,450,20,WHITE);
        }

        DrawText("SPACE=Attack | K=Skill",250,550,20,BLACK);
    }

    EndDrawing();
    }
    UnloadTexture(charTex[0]);
    UnloadTexture(charTex[1]);
    UnloadTexture(charTex[2]);
    UnloadTexture(enemyTex);
    UnloadTexture(bossTex);
    UnloadSound(hitSound);

    CloseAudioDevice();
    CloseWindow();

    return 0;
}
