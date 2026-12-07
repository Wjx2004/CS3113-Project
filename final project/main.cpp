/**

* Author: Junxiao Wang

* Assignment: Project 5: Student’s Choice(The Spirit Herb Trial)

* Date due: 12 / 14 /2026, 2:00pm

* I pledge that I have completed this assignment without

* collaborating with anyone else, in conformance with the

* NYU School of Engineering Policies and Procedures on

* Academic Misconduct.

**/


#include "raylib.h"
#include "CS3113/Scene.h"
#include "CS3113/ShaderProgram.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

constexpr int WINDOW_WIDTH = 1100;
constexpr int WINDOW_HEIGHT = 720;
constexpr int TILE_SIZE = 48;
constexpr int MAP_COLUMNS = 30;
constexpr int MAP_ROWS = 18;
constexpr int WORLD_WIDTH = MAP_COLUMNS * TILE_SIZE;
constexpr int WORLD_HEIGHT = MAP_ROWS * TILE_SIZE;
constexpr int TERRAIN_COLUMNS = 16;
constexpr int TERRAIN_ROWS = 13;
constexpr int SPRITE_ROWS[] = {6, 4, 2, 0}; // LEFT, UP, RIGHT, DOWN

enum LevelId { TITLE, HUT, OUTER_GROVE, INNER_GROVE, SHRINE, MOONLIT_PASS, VICTORY };
enum ItemType {HEAL_PILL, FORMULA_SCROLL, SPIRIT_CORE, VITALITY_MANUAL, SWORD_MANUAL, BREATH_MANUAL, WARD_TALISMAN };
enum EnemyState { PATROL, CHASE, WINDUP, DASH, RECOVER };
enum VineState { VINE_IDLE, VINE_WARN, VINE_STRIKE, VINE_REST };
enum SoundType {SOUND_SLASH, SOUND_HIT, SOUND_PICKUP, SOUND_GROWL, SOUND_CHEST, SOUND_BREW, SOUND_HURT, SOUND_WIN, SOUND_COUNT };

enum TileType : unsigned int { OPEN_TILE, BAMBOO_WALL, ROCK_WALL };

static void initialiseEntity(Entity &entity, EntityType type, float radius, int speed = Entity::DEFAULT_SPEED)
{
    entity.setEntityType(type);
    entity.setColliderDimensions({radius * 2, radius * 2});
    entity.setSpeed(speed);
    entity.setAIType(WANDERER);
    entity.setAIState(IDLE);
}

struct Herb { Vector2 position; bool isHidden; bool isCollected; };
struct Chest { Vector2 position; int health; ItemType item; bool isHidden; bool isOpen; };
struct Pickup { Vector2 position; ItemType type; float timeOnGround; };
struct Particle { Vector2 position; Vector2 velocity; float timeLeft; float totalTime; Color color; };
struct Note { Vector2 position; const char *text; bool wasRead; };

struct Vine : Entity {
    VineState state = VINE_IDLE;
    float timer = 0.0f;
    int health = 2;
    Vector2 startPosition;
    float patrolDirection = 1.0f;

    explicit Vine(Vector2 position) : startPosition(position)
    {
        initialiseEntity(*this, NPC, 14.0f);
        setPosition(position);
    }
};

struct Enemy : Entity {
    Vector2 startPosition;
    Vector2 moveDirection;
    EnemyState state;

    float timer;
    float health;
    float maxHealth;
    bool isElite;
    bool isBoss;
};

struct Player : Entity {
    int health = 0;
    int maxHealth = 0;
    int swordDamage = 0;
    int healingPills = 0;
    float attackCooldown = 0.0f;
    float attackAnimationTimeLeft = 0.0f;
    float invulnerabilityTimeLeft = 0.0f;
    bool isMoving = false;

    Player()
    {
        initialiseEntity(*this, PLAYER, 13.0f, 178);
        setDirection(DOWN);
    }
};

struct FlyingSword : Entity {
    Vector2 startPosition;
    float patrolDirection = 1.0f;
    float timer = 0.0f;
    int health = 2;

    explicit FlyingSword(Vector2 position) : startPosition(position)
    {
        initialiseEntity(*this, NPC, 12.0f);
        setPosition(position);
    }
};

struct Game;

class GameScene : public Scene {
public:
    std::vector<Herb> herbs;
    std::vector<Chest> chests;
    std::vector<Pickup> pickups;
    std::vector<Enemy> enemies;
    std::vector<Vine> vines;
    std::vector<FlyingSword> swords;
    std::vector<Note> notes;

    GameScene() : Scene({WORLD_WIDTH / 2.0f, WORLD_HEIGHT / 2.0f}, "#CCD7B6")
    {
        mGameState = {};
    }
    ~GameScene() { shutdown(); }
    GameScene(const GameScene &) = delete;
    GameScene &operator=(const GameScene &) = delete;

    void setGame(Game &game, LevelId level) { owner = &game; levelId = level; }
    void initialise() override;
    void update(float deltaTime) override;
    void render() override;
    void shutdown() override;

    Map *getMap() const { return mGameState.map; }
    bool isMenu() const { return levelId == TITLE; }
    bool isVictory() const { return levelId == VICTORY; }

private:
    Game *owner = nullptr;
    LevelId levelId = TITLE;
    unsigned int tiles[MAP_ROWS * MAP_COLUMNS] = {};
};

struct Input {
    bool enter = false, restart = false, pause = false, help = false;
    bool journal = false, tutorial = false, sword = false;
    bool pill = false, interact = false;
};

struct Audio {
    Music music = {};
    bool hasMusic = false;
    Sound sound[SOUND_COUNT] = {};
    bool hasSound[SOUND_COUNT] = {};
};

struct Game {
    explicit Game(bool graphics = false) : graphics(graphics)
    {
        for (int i = TITLE; i <= VICTORY; ++i)
        {
            scenes[i].setGame(*this, static_cast<LevelId>(i));
            scenes[i].initialise();
        }
    }

    const bool graphics;
    LevelId level = TITLE;
    GameScene scenes[VICTORY + 1];
    Input input;
    std::vector<Particle> particles;
    Player player;


    Audio audio;
    Texture2D heroTexture = {};
    Texture2D heroWalkTexture = {};
    Texture2D heroAttackTexture = {};
    Texture2D swordFxTexture = {};
    Texture2D bitmapFontTexture = {};

    ShaderProgram spiritShader;

    Texture2D wolfTexture = {};
    Texture2D crateTexture = {};
    Texture2D cauldronTexture = {};
    Texture2D herbTexture = {};
    Texture2D bambooTexture = {};
    Texture2D bambooBackground[4] = {};
    Texture2D peachTexture = {};
    Texture2D pineTexture = {};
    Texture2D boulderTexture = {};
    Texture2D spireTexture = {};
    Texture2D giantSwordTexture = {};
    Texture2D steleTexture = {};
    Texture2D itemTextures[7] = {};

    int herbsCollected = 0;
    int chestsOpened = 0;
    int hitsTaken = 0;
    int healingPillsDropped = 0;
    int notesRead = 0;


    bool hasFormula = false;
    bool hasCore = false;
    bool pillBrewed = false;
    bool sealBroken = false;
    bool bossDefeated = false;
    bool wolfChestDropped = false;
    bool jadeBodyLearned = false;
    bool swiftSwordLearned = false;
    bool quietBreathLearned = false;
    bool hasShield = false;
    bool spiritSight = false;
    bool paused = false;
    bool journal = false;
    bool helpOpen = false;
    bool tutorialHidden = false;


    int tutorialStep = 0;
    float tutorialWalk = 0.0f;
    float playTime = 0.0f;
    float messageTimeLeft = 0.0f;
    float respawnTimeLeft = 0.0f;

    std::string message;
};

void GameScene::initialise()
{
    mGameState.xochitl = &owner->player;
    mGameState.nextSceneID = NO_SCENE;
    if (isMenu() || isVictory()) return;

    const char *atlas = owner->graphics ? "assets/art/jianghu_terrain.png" : nullptr;
    mGameState.map = new Map(MAP_COLUMNS, MAP_ROWS, tiles, atlas, TILE_SIZE,
                             TERRAIN_COLUMNS, TERRAIN_ROWS, getOrigin());
}

void GameScene::shutdown()
{
    delete mGameState.map;
    mGameState.map = nullptr;
}

static void gatherInput(Input &input)
{
    input.enter |= IsKeyPressed(KEY_ENTER);
    input.restart |= IsKeyPressed(KEY_R);
    input.pause |= IsKeyPressed(KEY_P);
    input.help |= IsKeyPressed(KEY_H);
    input.journal |= IsKeyPressed(KEY_TAB);
    input.tutorial |= IsKeyPressed(KEY_T);
    input.sword |= IsKeyPressed(KEY_SPACE);
    input.pill |= IsKeyPressed(KEY_Q);
    input.interact |= IsKeyPressed(KEY_F);
}

static Vector2 makeVector(float x, float y) { return { x, y }; }
static Vector2 normalizeVector(Vector2 vector)


{
    if (GetLength(vector) <= 0.001f) return makeVector(0, 0);
    Normalise(&vector);
    return vector;
}
static Vector2 tileCenter(int x, int y) { return makeVector((x + 0.5f) * TILE_SIZE, (y + 0.5f) * TILE_SIZE); }
static Color makeColor(int red, int green, int blue, int alpha = 255) { return Color{(unsigned char)red, (unsigned char)green, (unsigned char)blue, (unsigned char)alpha}; }


static int tileVariation(int x, int y) { return ((x * 73856093) ^ (y * 19349663)) & 255; }

static bool isColliding(const Vector2 *positionA, const Vector2 *scaleA, const Vector2 *positionB, const Vector2 *scaleB)
{
    float xDistance = fabs(positionA->x - positionB->x) - ((scaleA->x + scaleB->x) / 2.0f);
    float yDistance = fabs(positionA->y - positionB->y) - ((scaleA->y + scaleB->y) / 2.0f);
    return xDistance < 0.0f && yDistance < 0.0f;
}

static bool rectanglesOverlap(Rectangle firstRectangle, Rectangle secondRectangle)
{
    Vector2 positionA = makeVector(firstRectangle.x + firstRectangle.width / 2.0f, firstRectangle.y + firstRectangle.height / 2.0f);
    Vector2 positionB = makeVector(secondRectangle.x + secondRectangle.width / 2.0f, secondRectangle.y + secondRectangle.height / 2.0f);
    Vector2 scaleA = makeVector(firstRectangle.width, firstRectangle.height);
    Vector2 scaleB = makeVector(secondRectangle.width, secondRectangle.height);


    return isColliding(&positionA, &scaleA, &positionB, &scaleB);
}

static void drawCircle(int centerX, int centerY, float radius, Color color)
{
    int pixelRadius = (int)std::ceil(radius);
    for (int rowOffset = -pixelRadius; rowOffset <= pixelRadius; rowOffset += 2)
    {
        float width = std::sqrt(std::max(0.0f, radius * radius - (float)(rowOffset * rowOffset)));
        int halfWidth = (int)width;

        DrawRectangle(centerX - halfWidth, centerY + rowOffset, 2 * halfWidth + 1, 2, color);
    }
}

static void drawCircleOutline(int centerX, int centerY, float radius, Color color)
{
    int steps = radius > 40.0f ? 128 : 64;

    for (int i = 0; i < steps; ++i)
    {
        float angle = (float)i / (float)steps * 6.2831853f;
        DrawRectangle(centerX + (int)(std::cos(angle) * radius), centerY + (int)(std::sin(angle) * radius), 2, 2, color);
    }
}

static void drawEllipse(int centerX, int centerY, float radiusX, float radiusY, Color color)
{
    int maxRowOffset = (int)std::ceil(radiusY);
    for (int rowOffset = -maxRowOffset; rowOffset <= maxRowOffset; rowOffset += 2)
    {
        float fraction = radiusY > 0 ? 1.0f - (float)(rowOffset * rowOffset) / (radiusY * radiusY) : 0.0f;
        int width = (int)(radiusX * std::sqrt(std::max(0.0f, fraction)));

        DrawRectangle(centerX - width, centerY + rowOffset, 2 * width + 1, 2, color);
    }
}

static void drawLine(int startX, int startY, int endX, int endY, Color color)
{
    int steps = std::max(std::abs(endX - startX), std::abs(endY - startY));
    for (int i = 0; i <= steps; ++i)
    {
        float progress = steps ? (float)i / (float)steps : 0.0f;
        DrawRectangle((int)(startX + (endX - startX) * progress),(int)(startY + (endY - startY) * progress), 2, 2, color);
    }
}

static void drawRectangleBorder(Rectangle rectangle, float thickness, Color color)
{
    int x = (int)rectangle.x, y = (int)rectangle.y;
    int width = (int)rectangle.width, height = (int)rectangle.height;
    int borderWidth = std::max(1, (int)thickness);

    DrawRectangle(x, y, width, borderWidth, color);
    DrawRectangle(x, y + height - borderWidth, width, borderWidth, color);
    DrawRectangle(x, y, borderWidth, height, color);
    DrawRectangle(x + width - borderWidth, y, borderWidth, height, color);
}

static void drawTriangle(Vector2 firstPoint, Vector2 secondPoint, Vector2 thirdPoint, Color color)
{
    int topRow = (int)std::floor(std::min(firstPoint.y, std::min(secondPoint.y, thirdPoint.y)));
    int bottomRow = (int)std::ceil(std::max(firstPoint.y, std::max(secondPoint.y, thirdPoint.y)));
    Vector2 vertices[3] = {firstPoint, secondPoint, thirdPoint};
    for (int y = topRow; y <= bottomRow; ++y)
    {
        float intersections[3];
        int intersectionCount = 0;
        for (int edge = 0; edge < 3; ++edge)
        {
            Vector2 start = vertices[edge], end = vertices[(edge + 1) % 3];
            if ((start.y <= y && end.y > y) || (end.y <= y && start.y > y))
                intersections[intersectionCount++] = start.x + ((float)y - start.y) * (end.x - start.x) / (end.y - start.y);
        }
        if (intersectionCount == 2)
        {
            int left = (int)std::ceil(std::min(intersections[0], intersections[1]));
            int right = (int)std::floor(std::max(intersections[0], intersections[1]));
            if (right >= left) DrawRectangle(left, y, right - left + 1, 1, color);
        }
    }
}
static bool hasTexture(const Texture2D &texture)
{
    return texture.width > 0 && texture.height > 0;
}

static void drawBitmapText(const Game &game, const char *text, int x, int y,int height, Color tint)
{
    if (!hasTexture(game.bitmapFontTexture) || text == nullptr) return;
    float advance = height * 0.60f;
    float left = (float)x;
    for (const unsigned char *character = (const unsigned char *)text; *character; ++character)
    {
        if (*character == '\n') { left = (float)x; y += height; continue; }
        if (*character != ' ' && *character < 128)
        {
            Rectangle source = getUVRectangle(&game.bitmapFontTexture, *character, 16, 16);
            DrawTexturePro(game.bitmapFontTexture, source,
                           {left, (float)y, advance, (float)height}, makeVector(0, 0), 0, tint);
        }


        left += advance;
    }
}

static void showMessage(Game &game, const std::string &message, float seconds = 4.0f)
{
    game.message = message;

    game.messageTimeLeft = seconds;
}

static void playSoundEffect(Game &game, SoundType soundType)
{
    if (game.audio.hasSound[soundType]) PlaySound(game.audio.sound[soundType]);
}

static void loadAudio(Audio &audio)
{
    InitAudioDevice();
    audio.music = LoadMusicStream("assets/audio/forest.ogg");
    audio.hasMusic = audio.music.ctxData != nullptr;


    if (audio.hasMusic)
    {
        audio.music.looping = true;
        SetMusicVolume(audio.music, 0.22f);
        PlayMusicStream(audio.music);
    }
    const char *files[SOUND_COUNT] = {
        "slash.ogg", "hit.ogg", "pickup.ogg", "growl.mp3","chest.ogg", "brew.ogg", "hurt.ogg", "win.ogg"};
    for (int i = 0; i < SOUND_COUNT; ++i)
    {
        std::string path = std::string("assets/audio/") + files[i];
        audio.sound[i] = LoadSound(path.c_str());
        audio.hasSound[i] = audio.sound[i].stream.buffer != nullptr;
        if (audio.hasSound[i])
        {
            SetSoundVolume(audio.sound[i], i == SOUND_GROWL ? 0.45f : 0.6f);
        }
    }
}

static void unloadAudio(Audio &audio)
{
    for (int i = 0; i < SOUND_COUNT; ++i) if (audio.hasSound[i]) UnloadSound(audio.sound[i]);
    if (audio.hasMusic) UnloadMusicStream(audio.music);
    CloseAudioDevice();
}

static Texture2D loadArt(const char *name)
{
    std::string path = std::string("assets/art/") + name;
    return LoadTexture(path.c_str());
}

static void unloadArt(Texture2D &texture)
{
    UnloadTexture(texture);
    texture = {};
}

static void loadVisuals(Game &game)
{
    game.heroTexture = loadArt("hero_idle.png");
    game.heroWalkTexture = loadArt("hero_walk.png");
    game.heroAttackTexture = loadArt("hero_attack.png");
    game.swordFxTexture = loadArt("flying_sword.png");
    game.bitmapFontTexture = loadArt("font_8x12.png");
    game.wolfTexture = loadArt("wolf.png");
    game.crateTexture = loadArt("golden_chest.png");
    game.cauldronTexture = loadArt("alchemy_cauldron.png");
    game.herbTexture = loadArt("lingzhi.png");

    game.bambooTexture = loadArt("bamboo_objects.png");
    game.bambooBackground[0] = loadArt("bamboo_layer_1.png");
    game.bambooBackground[1] = loadArt("bamboo_layer_2.png");
    game.bambooBackground[2] = loadArt("bamboo_layer_3.png");
    game.bambooBackground[3] = loadArt("bamboo_layer_4.png");

    game.peachTexture = loadArt("peach_tree.png");
    game.pineTexture = loadArt("pine_tree.png");
    game.boulderTexture = loadArt("mossy_boulder.png");
    game.spireTexture = loadArt("rock_spire.png");
    game.giantSwordTexture = loadArt("giant_sword.png");
    game.steleTexture = loadArt("cloud_stele.png");

    const char *itemFiles[7] = {"icon_pill.png", "icon_jade_slip.png",
        "icon_stone.png", "icon_jade_slip.png", "icon_sword.png",
        "icon_jade_slip.png", "icon_talisman.png"};
    for (int i = 0; i < 7; ++i) game.itemTextures[i] = loadArt(itemFiles[i]);
    game.spiritShader.load("shaders/vertex.glsl", "shaders/spirit_sight.glsl");
}

static void unloadVisuals(Game &game)
{
    game.spiritShader.unload();
    unloadArt(game.heroTexture);
    unloadArt(game.heroWalkTexture);
    unloadArt(game.heroAttackTexture);
    unloadArt(game.swordFxTexture);
    unloadArt(game.bitmapFontTexture);
    unloadArt(game.wolfTexture);
    unloadArt(game.crateTexture);
    unloadArt(game.cauldronTexture);
    unloadArt(game.herbTexture);
    unloadArt(game.bambooTexture);

    for (int i = 0; i < 4; ++i) unloadArt(game.bambooBackground[i]);

    unloadArt(game.peachTexture);
    unloadArt(game.pineTexture);
    unloadArt(game.boulderTexture);
    unloadArt(game.spireTexture);
    unloadArt(game.giantSwordTexture);
    unloadArt(game.steleTexture);

    for (int i = 0; i < 7; ++i) unloadArt(game.itemTextures[i]);
}

static void setMapBorders(Map &map, TileType border)
{
    const int columns = map.getMapColumns();
    const int rows = map.getMapRows();
    unsigned int *tiles = map.getLevelData();
    for (int y = 0; y < rows; ++y)
        for (int x = 0; x < columns; ++x)
            tiles[y * columns + x] = (x == 0 || y == 0 || x == columns - 1 || y == rows - 1) ? border : OPEN_TILE;
}

static void addWall(Map &map, int x, int y, int width, int height, TileType tile)
{
    const int columns = map.getMapColumns();
    const int rows = map.getMapRows();
    unsigned int *tiles = map.getLevelData();
    for (int row = y; row < y + height; ++row)
        for (int column = x; column < x + width; ++column)
            if (column > 0 && row > 0 && column < columns - 1 && row < rows - 1)
                tiles[row * columns + column] = tile;
}

static void makeMaps(Game &game)
{
    setMapBorders(*game.scenes[HUT].getMap(), ROCK_WALL);
    addWall(*game.scenes[HUT].getMap(), 7, 3, 4, 2, ROCK_WALL);
    addWall(*game.scenes[HUT].getMap(), 17, 4, 3, 2, ROCK_WALL);
    addWall(*game.scenes[HUT].getMap(), 12, 11, 3, 2, ROCK_WALL);

    setMapBorders(*game.scenes[OUTER_GROVE].getMap(), BAMBOO_WALL);
    addWall(*game.scenes[OUTER_GROVE].getMap(), 5, 9, 3, 3, BAMBOO_WALL);
    addWall(*game.scenes[OUTER_GROVE].getMap(), 10, 4, 3, 3, BAMBOO_WALL);
    addWall(*game.scenes[OUTER_GROVE].getMap(), 17, 8, 3, 3, BAMBOO_WALL);
    addWall(*game.scenes[OUTER_GROVE].getMap(), 22, 4, 3, 2, BAMBOO_WALL);
    addWall(*game.scenes[OUTER_GROVE].getMap(), 25, 11, 2, 3, BAMBOO_WALL);

    setMapBorders(*game.scenes[INNER_GROVE].getMap(), BAMBOO_WALL);
    addWall(*game.scenes[INNER_GROVE].getMap(), 5, 9, 3, 3, BAMBOO_WALL);
    addWall(*game.scenes[INNER_GROVE].getMap(), 10, 5, 3, 3, BAMBOO_WALL);
    addWall(*game.scenes[INNER_GROVE].getMap(), 15, 11, 3, 3, BAMBOO_WALL);
    addWall(*game.scenes[INNER_GROVE].getMap(), 20, 5, 3, 3, BAMBOO_WALL);
    addWall(*game.scenes[INNER_GROVE].getMap(), 24, 10, 3, 2, BAMBOO_WALL);
    addWall(*game.scenes[INNER_GROVE].getMap(), 4, 3, 2, 2, BAMBOO_WALL);

    setMapBorders(*game.scenes[SHRINE].getMap(), ROCK_WALL);
    addWall(*game.scenes[SHRINE].getMap(), 7, 6, 2, 3, ROCK_WALL);
    addWall(*game.scenes[SHRINE].getMap(), 20, 6, 2, 3, ROCK_WALL);
    addWall(*game.scenes[SHRINE].getMap(), 13, 11, 3, 2, ROCK_WALL);
    addWall(*game.scenes[SHRINE].getMap(), 5, 12, 2, 2, ROCK_WALL);
    addWall(*game.scenes[SHRINE].getMap(), 24, 12, 2, 2, ROCK_WALL);

    setMapBorders(*game.scenes[MOONLIT_PASS].getMap(), ROCK_WALL);

    addWall(*game.scenes[MOONLIT_PASS].getMap(), 9, 7, 9, 4, ROCK_WALL);
    addWall(*game.scenes[MOONLIT_PASS].getMap(), 21, 9, 3, 3, ROCK_WALL);
    addWall(*game.scenes[MOONLIT_PASS].getMap(), 5, 4, 2, 3, ROCK_WALL);
    addWall(*game.scenes[MOONLIT_PASS].getMap(), 24, 11, 2, 2, ROCK_WALL);
}

static bool isBlocked(Map &map, Rectangle area)
{
    const float mapX = map.getLeftBoundary();
    const float mapY = map.getTopBoundary();
    const float size = map.getTileSize();
    const int left = static_cast<int>(std::floor((area.x - mapX) / size));
    const int right = static_cast<int>(std::floor((area.x + area.width - 1 - mapX) / size));
    const int top = static_cast<int>(std::floor((area.y - mapY) / size));
    const int bottom = static_cast<int>(std::floor((area.y + area.height - 1 - mapY) / size));
    if (left < 0 || top < 0 || right >= map.getMapColumns() || bottom >= map.getMapRows()) return true;

    for (int y = top; y <= bottom; ++y)
        for (int x = left; x <= right; ++x)
        {
            Vector2 center = {mapX + (x + 0.5f) * size, mapY + (y + 0.5f) * size};
            float xOverlap = 0.0f, yOverlap = 0.0f;
            if (map.isSolidTileAt(center, &xOverlap, &yOverlap)) return true;
        }
    return false;
}

static Rectangle actorBounds(Vector2 center, float radius = 14.0f)
{
    return { center.x - radius, center.y - radius, radius * 2, radius * 2 };
}

static bool chestBlocks(const Game &game, Vector2 center)
{
    const float radius = game.player.getColliderDimensions().x / 2.0f;
    for (const Chest &chest : game.scenes[game.level].chests)
        if (!chest.isOpen && rectanglesOverlap(actorBounds(center, radius), {chest.position.x - 17, chest.position.y - 13, 34, 26})) return true;

    if (game.level == SHRINE && !game.sealBroken && rectanglesOverlap(actorBounds(center, radius), actorBounds(tileCenter(26, 2), 20))) return true;
    return false;
}

static bool moveEntity(Game &game, Entity &entity, Vector2 delta)
{
    Map &map = *game.scenes[game.level].getMap();
    const float radius = entity.getColliderDimensions().x / 2.0f;
    const bool isPlayer = entity.getEntityType() == PLAYER;
    Vector2 position = entity.getPosition();
    bool moved = false;
    Vector2 test = {position.x + delta.x, position.y};
    if (std::fabs(delta.x) > 0.0001f && !isBlocked(map, actorBounds(test, radius)) &&
        (!isPlayer || !chestBlocks(game, test)))
    {
        position.x = test.x;
        moved = true;
    }
    test = {position.x, position.y + delta.y};
    if (std::fabs(delta.y) > 0.0001f && !isBlocked(map, actorBounds(test, radius)) &&
        (!isPlayer || !chestBlocks(game, test)))
    {
        position.y = test.y;
        moved = true;
    }

    entity.setPosition(position);
    return moved;
}

static void addHerb(Game &game, LevelId level, int x, int y, bool isHidden)
{game.scenes[level].herbs.push_back({tileCenter(x, y), isHidden, false});}

static void addChest(Game &game, LevelId level, Vector2 position, ItemType item, bool isHidden)
{game.scenes[level].chests.push_back({position, 2, item, isHidden, false});}

static Enemy makeEnemy(int x, int y, bool isElite = false, bool isBoss = false)
{
    Enemy enemy = {};

    initialiseEntity(enemy, NPC, isBoss ? 25.0f : 17.0f);
    enemy.startPosition = tileCenter(x, y);
    enemy.setPosition(enemy.startPosition);
    enemy.moveDirection = makeVector(1, 0);
    enemy.state = PATROL;
    enemy.timer = 1.5f;
    enemy.maxHealth = isBoss ? 16.0f : (isElite ? 4.0f : 2.0f);
    enemy.health = enemy.maxHealth;
    enemy.isElite = isElite;
    enemy.isBoss = isBoss;

    return enemy;
}

static void populateEnemies(Game &game, LevelId level)
{
    game.scenes[level].enemies.clear();
    if (level == OUTER_GROVE)
    {
        game.scenes[level].enemies.push_back(makeEnemy(15, 11));
    }
    else if (level == INNER_GROVE)
    {
        game.scenes[level].enemies.push_back(makeEnemy(12, 11));

        game.scenes[level].enemies.push_back(makeEnemy(23, 8));
    }
    else if (level == SHRINE)
    {
        if (!game.hasCore && !game.pillBrewed) game.scenes[level].enemies.push_back(makeEnemy(15, 9, true));
    }
    else if (level == MOONLIT_PASS)
    {
        game.scenes[level].enemies.push_back(makeEnemy(11, 13));
        game.scenes[level].enemies.push_back(makeEnemy(20, 13));

        if (!game.bossDefeated) game.scenes[level].enemies.push_back(makeEnemy(24, 5, false, true));
    }
}

static Vector2 levelStartPosition(LevelId level)
{
    if (level == HUT) return tileCenter(3, 14);
    if (level == OUTER_GROVE || level == INNER_GROVE || level == SHRINE || level == MOONLIT_PASS)
        return tileCenter(2, 15);
    return tileCenter(2, 15);
}

static void enterLevel(Game &game, LevelId level)
{
    game.level = level;
    game.player.setPosition(levelStartPosition(level));
    game.player.invulnerabilityTimeLeft = 0.5f;
    game.spiritSight = false;
    game.journal = false;

    if (level == HUT) showMessage(game, "Master's note: three herbs, the lost recipe, and a wolf core. Return to the shrine.", 7);

    if (level == OUTER_GROVE) showMessage(game, "Outer Grove: the first herb grows beside the pale stone path.", 5);

    if (level == INNER_GROVE) showMessage(game, "Mist Grove: Spirit Sight reveals two herbs and the hidden recipe chest.", 6);

    if (level == SHRINE) showMessage(game, "Shrine: claim a spirit core, then press F beside the furnace.", 6);

    if (level == MOONLIT_PASS) showMessage(game, "Moonlit Pass: follow a safe upper path or risk the wolf-filled shortcut below.", 7);
}

static void resetAdventure(Game &game)
{
    game.herbsCollected = 0;
    game.chestsOpened = 0;
    game.hitsTaken = 0;
    game.healingPillsDropped = 0;
    game.notesRead = 0;


    game.hasFormula = false;
    game.hasCore = false;
    game.pillBrewed = false;
    game.sealBroken = false;
    game.bossDefeated = false;
    game.wolfChestDropped = false;
    game.jadeBodyLearned = false;
    game.swiftSwordLearned = false;
    game.quietBreathLearned = false;
    game.hasShield = false;
    game.spiritSight = false;
    game.paused = false;
    game.journal = false;
    game.helpOpen = false;
    game.tutorialHidden = false;

    game.tutorialStep = 0;
    game.tutorialWalk = 0;
    game.playTime = 0;
    game.respawnTimeLeft = 0;
    game.messageTimeLeft = 0;
    game.message.clear();
    game.particles.clear();
    game.player = Player{};
    game.player.health = 3;
    game.player.maxHealth = 3;
    game.player.swordDamage = 1;
    for (int i = TITLE; i <= VICTORY; ++i)
    {
        game.scenes[i].herbs.clear();
        game.scenes[i].chests.clear();
        game.scenes[i].pickups.clear();
        game.scenes[i].enemies.clear();
        game.scenes[i].vines.clear();
        game.scenes[i].swords.clear();
        game.scenes[i].notes.clear();
    }
    makeMaps(game);
    addHerb(game, OUTER_GROVE, 8, 6, false);
    addHerb(game, INNER_GROVE, 8, 4, true);
    addHerb(game, INNER_GROVE, 23, 13, true);
    addChest(game, INNER_GROVE, tileCenter(17, 4), FORMULA_SCROLL, true);
    addChest(game, INNER_GROVE, tileCenter(4, 7), VITALITY_MANUAL, true);
    addChest(game, INNER_GROVE, tileCenter(25, 13), SWORD_MANUAL, true);
    addChest(game, SHRINE, tileCenter(5, 5), HEAL_PILL, false);
    addChest(game, MOONLIT_PASS, tileCenter(17, 4), BREATH_MANUAL, true);
    addChest(game, MOONLIT_PASS, tileCenter(23, 14), WARD_TALISMAN, true);

    game.scenes[INNER_GROVE].vines.emplace_back(tileCenter(17, 7));
    game.scenes[MOONLIT_PASS].vines.emplace_back(tileCenter(13, 5));
    game.scenes[MOONLIT_PASS].vines.emplace_back(tileCenter(18, 5));

    game.scenes[SHRINE].swords.emplace_back(tileCenter(18, 8));
    game.scenes[MOONLIT_PASS].swords.emplace_back(tileCenter(20, 4));

    game.scenes[HUT].notes.push_back({tileCenter(8, 8), "Master: a weak cultivator survives by observing first.", false});
    game.scenes[INNER_GROVE].notes.push_back({tileCenter(16, 3), "Old note: the pill recipe was sealed in a chest beneath the mist.", false});
    game.scenes[MOONLIT_PASS].notes.push_back({tileCenter(7, 13), "Master: after the pill, break the seal and face the Wolf King.", false});

    populateEnemies(game, OUTER_GROVE);
    populateEnemies(game, INNER_GROVE);
    populateEnemies(game, SHRINE);
    populateEnemies(game, MOONLIT_PASS);

    enterLevel(game, HUT);
}

static void addParticles(Game &game, Vector2 position, Color color, int count = 12)
{
    for (int i = 0; i < count; ++i)
    {
        float angle = (float)i / (float)count * 6.2831853f;
        float speed = 35.0f + (i % 4) * 18.0f;
        game.particles.push_back({position, makeVector(std::cos(angle) * speed, std::sin(angle) * speed),
                               0.45f + (i % 3) * 0.12f, 0.65f, color});
    }
}

static void dropItem(Game &game, Vector2 position, ItemType type)
{
    game.scenes[game.level].pickups.push_back({position, type, 0});
}

static const char *itemName(ItemType type)
{
    if (type == HEAL_PILL) return "a healing pill";


    if (type == FORMULA_SCROLL) return "the lost Meridian Pill recipe";
    if (type == SPIRIT_CORE) return "a spirit core";
    if (type == VITALITY_MANUAL) return "the Jade Body manual";
    if (type == SWORD_MANUAL) return "the Swift Sword manual";
    if (type == BREATH_MANUAL) return "the Quiet Breath manual";
    return "a ward talisman";
}

static int manualCount(const Game &game)
{
    return (int)game.jadeBodyLearned + (int)game.swiftSwordLearned + (int)game.quietBreathLearned;
}

static void enemyDefeated(Game &game, Enemy &enemy)
{
    enemy.deactivate();
    addParticles(game, enemy.getPosition(), enemy.isBoss ? makeColor(210, 70, 62) : makeColor(174, 127, 202), 18);
    if (enemy.isBoss)
    {
        game.bossDefeated = true;
        showMessage(game, "The Crimson Wolf King falls. Reach the mountain gate to finish your trial!", 8);
        playSoundEffect(game, SOUND_WIN);
    }
    else if (enemy.isElite)
    {
        dropItem(game, enemy.getPosition(), SPIRIT_CORE);
        showMessage(game, "The spirit wolf dropped a violet core. Walk over it to collect it.", 6);
    }
    else if (game.level == OUTER_GROVE && !game.wolfChestDropped)
    {
        addChest(game, game.level, enemy.getPosition(), HEAL_PILL, false);
        game.wolfChestDropped = true;
        showMessage(game, "A loot chest appeared! Strike the chest twice with your sword.", 6);
    }
    else if (game.healingPillsDropped < 2)
    {
        dropItem(game, enemy.getPosition(), HEAL_PILL);
        ++game.healingPillsDropped;
        showMessage(game, "The wolf dropped a healing pill.", 4);
    }
}

static Rectangle swordHitbox(const Player &player)
{
    const Vector2 position = player.getPosition();
    if (player.getDirection() == DOWN) return {position.x - 22, position.y + 8, 44, 43};
    if (player.getDirection() == LEFT) return {position.x - 51, position.y - 22, 43, 44};
    if (player.getDirection() == UP) return {position.x - 22, position.y - 51, 44, 43};
    return {position.x + 8, position.y - 22, 43, 44};
}

static void attack(Game &game)
{
    if (game.player.attackCooldown > 0) return;
    game.player.attackCooldown = game.pillBrewed ? 0.29f : 0.36f;
    game.player.attackAnimationTimeLeft = 0.30f;
    playSoundEffect(game, SOUND_SLASH);
    Rectangle area = swordHitbox(game.player);
    bool landed = false;
    size_t existingChests = game.scenes[game.level].chests.size();

    for (Enemy &enemy : game.scenes[game.level].enemies)
    {
        float enemyRadius = enemy.isBoss ? 31.0f : 20.0f;
        if (!enemy.isActive() || !rectanglesOverlap(area, actorBounds(enemy.getPosition(), enemyRadius))) continue;
        enemy.health -= (float)game.player.swordDamage;


        enemy.state = RECOVER;
        enemy.timer = 0.45f;
        Vector2 knockback = Vector2Scale(normalizeVector(Vector2Subtract(enemy.getPosition(), game.player.getPosition())), 10);
        enemy.setPosition(Vector2Add(enemy.getPosition(), knockback));

        addParticles(game, enemy.getPosition(), makeColor(255, 226, 155), 7);
        landed = true;
        if (enemy.health <= 0) enemyDefeated(game, enemy);
    }

    for (Vine &vine : game.scenes[game.level].vines)
    {
        if (!vine.isActive() || !rectanglesOverlap(area, actorBounds(vine.getPosition(), 22))) continue;
        vine.health -= game.player.swordDamage;
        landed = true;
        addParticles(game, vine.getPosition(), makeColor(125, 210, 139), 8);
        if (vine.health <= 0)
        {
            vine.deactivate();

            showMessage(game, "The spirit vine withers. The path is clear.", 4);
        }
        else showMessage(game, "The vine recoils from your sword.", 3);
    }

    for (FlyingSword &sword : game.scenes[game.level].swords)
    {
        if (!sword.isActive() || !rectanglesOverlap(area, actorBounds(sword.getPosition(), 19))) continue;
        sword.health -= game.player.swordDamage;
        landed = true;
        addParticles(game, sword.getPosition(), makeColor(181, 223, 235), 9);
        if (sword.health <= 0)
        {
            sword.deactivate();
            dropItem(game, sword.getPosition(), HEAL_PILL);
            showMessage(game, "The guardian sword shattered and released a healing pill.", 4);
        }
        else showMessage(game, "The guardian sword recoils.", 3);
    }

    if (game.level == SHRINE && !game.sealBroken &&
        rectanglesOverlap(area, actorBounds(tileCenter(26, 2), 21)))
    {
        landed = true;


        if (game.pillBrewed)
        {
            game.sealBroken = true;

            addParticles(game, tileCenter(26, 2), makeColor(134, 208, 166), 22);
            showMessage(game, "Your pill-enhanced sword shattered the seal. The Moonlit Pass is open!", 6);
        }
        else showMessage(game, "The jade seal resists you. Brew the Meridian Pill first.", 5);
    }


    for (size_t i = 0; i < existingChests; ++i)
    {
        Chest &chest = game.scenes[game.level].chests[i];
        if (chest.isOpen || !rectanglesOverlap(area, {chest.position.x - 18, chest.position.y - 14, 36, 28})) continue;
        --chest.health;
        landed = true;
        addParticles(game, chest.position, makeColor(232, 177, 93), 6);
        if (chest.health <= 0)
        {
            chest.isOpen = true;
            ++game.chestsOpened;
            dropItem(game, chest.position, chest.item);

            playSoundEffect(game, SOUND_CHEST);
            showMessage(game, std::string("The chest held ") + itemName(chest.item) + "! Walk over it to collect it.", 5);
        }
        else showMessage(game, "The chest cracked. One more sword strike will open it.", 3);
    }

    if (landed) playSoundEffect(game, SOUND_HIT);
}

static void hurtPlayer(Game &game)
{
    if (game.player.invulnerabilityTimeLeft > 0 || game.respawnTimeLeft > 0) return;


    if (game.hasShield)
    {
        game.hasShield = false;


        game.player.invulnerabilityTimeLeft = 0.95f;
        addParticles(game, game.player.getPosition(), makeColor(128, 223, 242), 17);
        playSoundEffect(game, SOUND_HIT);


        showMessage(game, "Your ward talisman blocked the hit and shattered.", 5);
        return;
    }

    --game.player.health;
    ++game.hitsTaken;
    game.player.invulnerabilityTimeLeft = 1.05f;
    addParticles(game, game.player.getPosition(), makeColor(231, 95, 84), 11);
    playSoundEffect(game, SOUND_HURT);
    if (game.player.health <= 0)
    {
        game.respawnTimeLeft = 2.0f;


        showMessage(game, "You were defeated. Rest at this area's entrance; your gathered items are safe.", 6);
    }
    else showMessage(game, "You were hit! Dodge when the wolf crouches and growls.", 3);
}

static void updateEnemy(Game &game, Enemy &enemy, float deltaTime)
{
    if (!enemy.isActive()) return;
    float distanceToPlayer = Vector2Distance(enemy.getPosition(), game.player.getPosition());
    float detectionRange = enemy.isBoss ? 420.0f : (game.spiritSight ? (game.quietBreathLearned ? 270.0f : 350.0f) : 195.0f);

    if (enemy.state == PATROL)
    {
        enemy.timer -= deltaTime;
        if (enemy.timer <= 0)
        {
            enemy.timer = 1.4f + (enemy.isElite ? 0.4f : 0.0f);
            enemy.moveDirection.x = -enemy.moveDirection.x;
            if (Vector2Distance(enemy.getPosition(), enemy.startPosition) > 100) enemy.moveDirection = normalizeVector(Vector2Subtract(enemy.startPosition, enemy.getPosition()));
        }


        if (!moveEntity(game, enemy, Vector2Scale(enemy.moveDirection, 34.0f * deltaTime)))
            enemy.moveDirection.x = -enemy.moveDirection.x;
        if (distanceToPlayer < detectionRange) enemy.state = CHASE;
    }
    else if (enemy.state == CHASE)
    {
        if (distanceToPlayer > detectionRange * 1.7f && !enemy.isBoss)
        {
            enemy.state = PATROL;


            enemy.timer = 1.5f;
        }
        else if (distanceToPlayer < (enemy.isBoss ? 150.0f : 105.0f))
        {
            enemy.state = WINDUP;


            enemy.timer = enemy.isBoss && enemy.health <= enemy.maxHealth / 2 ? 0.48f : 0.72f;
            playSoundEffect(game, SOUND_GROWL);
        }
        else
        {
            enemy.moveDirection = normalizeVector(Vector2Subtract(game.player.getPosition(), enemy.getPosition()));
            float speed = enemy.isBoss ? 110.0f : (enemy.isElite ? 86.0f : 70.0f);
            moveEntity(game, enemy, Vector2Scale(enemy.moveDirection, speed * deltaTime));
        }
    }
    else if (enemy.state == WINDUP)
    {
        enemy.timer -= deltaTime;
        if (enemy.timer <= 0)
        {
            enemy.state = DASH;
            enemy.timer = enemy.isBoss ? 0.44f : 0.36f;
            enemy.moveDirection = normalizeVector(Vector2Subtract(game.player.getPosition(), enemy.getPosition()));
        }
    }
    else if (enemy.state == DASH)
    {
        enemy.timer -= deltaTime;
        float speed = enemy.isBoss ? (enemy.health <= enemy.maxHealth / 2 ? 380.0f : 325.0f) : (enemy.isElite ? 300.0f : 255.0f);
        if (!moveEntity(game, enemy, Vector2Scale(enemy.moveDirection, speed * deltaTime)))
            enemy.timer = 0;
        if (Vector2Distance(enemy.getPosition(), game.player.getPosition()) < (enemy.isBoss ? 52.0f : 35.0f)) hurtPlayer(game);

        if (enemy.timer <= 0)
        {
            enemy.state = RECOVER;
            enemy.timer = enemy.isBoss ? 0.78f : 0.9f;
        }
    }
    else if (enemy.state == RECOVER)
    {
        enemy.timer -= deltaTime;
        if (enemy.timer <= 0) enemy.state = CHASE;
    }

    if (enemy.state == CHASE && distanceToPlayer < (enemy.isBoss ? 42.0f : 30.0f)) hurtPlayer(game);
}

static void updateVine(Game &game, Vine &vine, float deltaTime)
{
    if (!vine.isActive()) return;
    float distanceToPlayer = Vector2Distance(vine.getPosition(), game.player.getPosition());

    if (vine.state == VINE_IDLE)
    {
        if (std::fabs(vine.getPosition().x - vine.startPosition.x) > 27.0f) vine.patrolDirection = -vine.patrolDirection;
        if (!moveEntity(game, vine, makeVector(vine.patrolDirection * 19.0f * deltaTime, 0)))
            vine.patrolDirection = -vine.patrolDirection;
        if (distanceToPlayer < 76.0f) { vine.state = VINE_WARN; vine.timer = 0.75f; }
    }
    else if (vine.state == VINE_WARN)
    {
        vine.timer -= deltaTime;
        if (vine.timer <= 0)
        {
            vine.state = VINE_STRIKE;

            vine.timer = 0.16f;
            if (distanceToPlayer < 72.0f) hurtPlayer(game);
        }
    }
    else if (vine.state == VINE_STRIKE)
    {
        vine.timer -= deltaTime;
        if (vine.timer <= 0) { vine.state = VINE_REST; vine.timer = 1.3f; }
    }
    else
    {
        vine.timer -= deltaTime;
        if (vine.timer <= 0) vine.state = VINE_IDLE;
    }
}

static void updateFlyingSword(Game &game, FlyingSword &sword, float deltaTime)
{
    if (!sword.isActive()) return;
    float distanceToPlayer = Vector2Distance(sword.getPosition(), game.player.getPosition());
    Vector2 motion = makeVector(0, 0);

    if (distanceToPlayer < 185.0f)
    {
        motion = Vector2Scale(normalizeVector(Vector2Subtract(game.player.getPosition(), sword.getPosition())), 94.0f * deltaTime);


        sword.timer += deltaTime;
        if (distanceToPlayer < 29.0f) hurtPlayer(game);
    }
    else if (Vector2Distance(sword.getPosition(), sword.startPosition) > 72.0f)
        motion = Vector2Scale(normalizeVector(Vector2Subtract(sword.startPosition, sword.getPosition())), 70.0f * deltaTime);
    else
    {
        if (std::fabs(sword.getPosition().x - sword.startPosition.x) > 45.0f) sword.patrolDirection = -sword.patrolDirection;
        motion = makeVector(sword.patrolDirection * 48.0f * deltaTime, 0);
    }

    moveEntity(game, sword, motion);
}

static void collectItems(Game &game, float deltaTime)
{
    for (Herb &herb : game.scenes[game.level].herbs)
    {
        if (!herb.isCollected && Vector2Distance(herb.position, game.player.getPosition()) < 28.0f)
        {
            herb.isCollected = true;


            ++game.herbsCollected;
            addParticles(game, herb.position, makeColor(255, 222, 105), 13);
            playSoundEffect(game, SOUND_PICKUP);
            char herbMessage[96];
            std::snprintf(herbMessage, sizeof(herbMessage), "Spirit herb collected: %d / 3", game.herbsCollected);
            showMessage(game, herbMessage, 4);
        }
    }

    std::vector<Pickup> &items = game.scenes[game.level].pickups;
    for (int i = (int)items.size() - 1; i >= 0; --i)
    {
        items[i].timeOnGround += deltaTime;
        if (Vector2Distance(items[i].position, game.player.getPosition()) >= 30.0f) continue;
        ItemType type = items[i].type;


        if (type == HEAL_PILL)
        {
            ++game.player.healingPills;
            showMessage(game, "Healing pill collected. Press Q when you need to recover one heart.", 5);
        }
        else if (type == FORMULA_SCROLL)
        {
            game.hasFormula = true;

            showMessage(game, "You learned the Meridian Pill recipe. Find all three herbs and a wolf core.", 6);
        }
        else if (type == SPIRIT_CORE)
        {
            game.hasCore = true;
            showMessage(game, "Spirit core collected! Return to the furnace with the recipe and herbs.", 6);
        }
        else if (type == VITALITY_MANUAL)
        {
            if (!game.jadeBodyLearned)
            {
                game.jadeBodyLearned = true;
                ++game.player.maxHealth;
                ++game.player.health;
            }

            showMessage(game, "Jade Body learned: maximum health +1. The pill's bonus will add to it.", 6);
        }
        else if (type == SWORD_MANUAL)
        {
            if (!game.swiftSwordLearned) { game.swiftSwordLearned = true; ++game.player.swordDamage; }


            showMessage(game, "Swift Sword learned: sword damage +1. The pill's bonus will add to it.", 6);
        }
        else if (type == BREATH_MANUAL)
        {
            game.quietBreathLearned = true;

            showMessage(game, "Quiet Breath learned: wolves sense you less while Spirit Sight is active.", 6);
        }
        else
        {
            game.hasShield = true;


            showMessage(game, "Ward talisman equipped: it will automatically block the next hit.", 6);
        }

        addParticles(game, items[i].position, makeColor(252, 226, 156), 12);
        playSoundEffect(game, SOUND_PICKUP);
        items.erase(items.begin() + i);
    }
}

static void interact(Game &game)
{
    for (Note &note : game.scenes[game.level].notes)
    {
        if (Vector2Distance(game.player.getPosition(), note.position) < 70.0f)
        {
            if (!note.wasRead) { note.wasRead = true; ++game.notesRead; }
            showMessage(game, note.text, 8);
            return;
        }
    }


    if (game.level == SHRINE && Vector2Distance(game.player.getPosition(), tileCenter(14, 5)) < 86.0f)
    {
        if (game.pillBrewed) showMessage(game, "The furnace is quiet. Break the jade seal by the eastern gate.", 5);
        else if (game.herbsCollected < 3 || !game.hasFormula || !game.hasCore)
            showMessage(game, "To brew: 3 spirit herbs, the recipe scroll, and 1 wolf core are required.", 5);
        else
        {
            game.pillBrewed = true;
            game.player.maxHealth += 2;
            game.player.health = game.player.maxHealth;


            ++game.player.swordDamage;
            addParticles(game, tileCenter(14, 5), makeColor(247, 202, 83), 30);

            playSoundEffect(game, SOUND_BREW);
            showMessage(game, "Meridian Pill: max health +2 and sword damage +1. Now cut the eastern seal.", 9);
        }
        return;
    }

    Vector2 gate = game.level == HUT ? tileCenter(27, 15) : tileCenter(27, 2);
    if (Vector2Distance(game.player.getPosition(), gate) > 75.0f) return;

    if (game.level == HUT) enterLevel(game, OUTER_GROVE);
    else if (game.level == OUTER_GROVE)
    {
        if (game.herbsCollected < 1) showMessage(game, "Find the first spirit herb before entering the mist.", 4);
        else enterLevel(game, INNER_GROVE);
    }
    else if (game.level == INNER_GROVE)
    {
        if (game.herbsCollected < 3 || !game.hasFormula)
            showMessage(game, "The shrine path needs three herbs and the lost recipe scroll.", 5);
        else enterLevel(game, SHRINE);
    }
    else if (game.level == SHRINE)
    {
        if (!game.pillBrewed) showMessage(game, "Brew and drink your pill at the furnace before leaving.", 4);
        else if (!game.sealBroken) showMessage(game, "Strike the jade seal beside this gate with your sword.", 5);
        else enterLevel(game, MOONLIT_PASS);
    }
    else if (game.level == MOONLIT_PASS)
    {
        if (!game.bossDefeated) showMessage(game, "The Crimson Wolf King guards this gate.", 4);
        else { game.level = VICTORY; playSoundEffect(game, SOUND_WIN); }
    }
}

static void updateParticles(Game &game, float deltaTime)
{
    for (int i = (int)game.particles.size() - 1; i >= 0; --i)
    {
        Particle &particle = game.particles[i];
        particle.position = Vector2Add(particle.position, Vector2Scale(particle.velocity, deltaTime));
        particle.velocity = Vector2Scale(particle.velocity, 0.96f);
        particle.timeLeft -= deltaTime;
        if (particle.timeLeft <= 0) game.particles.erase(game.particles.begin() + i);
    }
}

static void advanceTutorial(Game &game, float distanceMoved, bool usedSight, bool usedSword)
{
    if (game.tutorialStep >= 5) return;


    if (game.level != HUT) { game.tutorialStep = 5; return; }

    if (game.tutorialStep == 0)
    {
        game.tutorialWalk += distanceMoved;
        if (game.tutorialWalk >= 72.0f) game.tutorialStep = 1;
    }
    else if (game.tutorialStep == 1 && usedSight) game.tutorialStep = 2;
    else if (game.tutorialStep == 2 && usedSword) game.tutorialStep = 3;
    else if (game.tutorialStep == 3 && game.scenes[HUT].notes[0].wasRead) game.tutorialStep = 4;
}

static void updateGame(Game &game, float deltaTime, const Input &input)
{
    game.input = input;
    Scene &scene = game.scenes[game.level];
    scene.update(deltaTime);
}

void GameScene::update(float deltaTime)
{
    Game &game = *owner;
    const Input &input = game.input;
    if (isMenu())
    {
        if (input.enter) resetAdventure(game);
        return;
    }
    if (isVictory())
    {
        if (input.restart) resetAdventure(game);
        return;
    }

    if (input.pause) game.paused = !game.paused;
    if (game.paused) return;
    if (input.help) game.helpOpen = !game.helpOpen;
    if (game.helpOpen) return;
    if (input.journal) game.journal = !game.journal;
    if (game.journal) return;

    if (input.tutorial) game.tutorialHidden = !game.tutorialHidden;

    deltaTime = std::min(deltaTime, 0.05f);
    game.player.attackCooldown = std::max(0.0f, game.player.attackCooldown - deltaTime);

    game.player.attackAnimationTimeLeft = std::max(0.0f, game.player.attackAnimationTimeLeft - deltaTime);
    game.player.invulnerabilityTimeLeft = std::max(0.0f, game.player.invulnerabilityTimeLeft - deltaTime);
    game.messageTimeLeft = std::max(0.0f, game.messageTimeLeft - deltaTime);
    updateParticles(game, deltaTime);

    if (game.respawnTimeLeft > 0)
    {
        game.respawnTimeLeft -= deltaTime;
        if (game.respawnTimeLeft <= 0)
        {
            game.player.health = game.player.maxHealth;
            game.player.setPosition(levelStartPosition(game.level));
            game.player.invulnerabilityTimeLeft = 1.0f;
            populateEnemies(game, game.level);
            showMessage(game, "You return to the entrance. Your gathered ingredients are safe.", 5);
        }
        return;
    }

    game.playTime += deltaTime;
    game.spiritSight = IsKeyDown(KEY_E);

    Vector2 movement = makeVector(0, 0);
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) movement.y -= 1;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) movement.y += 1;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) movement.x -= 1;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) movement.x += 1;
    game.player.isMoving = GetLength(movement) > 0;
    float distanceMoved = 0.0f;
    if (game.player.isMoving)
    {
        movement = normalizeVector(movement);
        Entity &player = *mGameState.xochitl;
        if (std::fabs(movement.x) > std::fabs(movement.y)) player.setDirection(movement.x < 0 ? LEFT : RIGHT);
        else if (movement.y != 0) player.setDirection(movement.y < 0 ? UP : DOWN);
        Vector2 previousPosition = player.getPosition();

        moveEntity(game, player, Vector2Scale(movement, player.getSpeed() * deltaTime));
        distanceMoved = Vector2Distance(previousPosition, player.getPosition());
    }

    bool usedSword = input.sword;
    if (usedSword) attack(game);
    if (input.pill && game.player.healingPills > 0 && game.player.health < game.player.maxHealth)
    {
        --game.player.healingPills;
        ++game.player.health;
        addParticles(game, game.player.getPosition(), makeColor(231, 98, 117), 12);

        playSoundEffect(game, SOUND_PICKUP);
        showMessage(game, "You used a healing pill and recovered one heart.", 4);
    }

    if (input.interact) interact(game);
    if (game.level == VICTORY) return;

    advanceTutorial(game, distanceMoved, game.spiritSight, usedSword);
    GameScene &scene = game.scenes[game.level];
    for (Enemy &enemy : scene.enemies) updateEnemy(game, enemy, deltaTime);
    for (Vine &vine : scene.vines) updateVine(game, vine, deltaTime);
    for (FlyingSword &sword : scene.swords) updateFlyingSword(game, sword, deltaTime);
    collectItems(game, deltaTime);
}

static const char *levelName(LevelId level)
{
    if (level == HUT) return "MOUNTAIN HUT";
    if (level == OUTER_GROVE) return "OUTER BAMBOO GROVE";
    if (level == INNER_GROVE) return "MIST BAMBOO GROVE";
    if (level == SHRINE) return "RUINED MOUNTAIN SHRINE";
    if (level == MOONLIT_PASS) return "MOONLIT PASS";
    return "THE SPIRIT HERB TRIAL";
}

static const char *objectiveText(const Game &game)
{
    if (game.level == HUT) return "GOAL: Read the master's note (F), then cross the eastern gate (F).";
    if (game.level == OUTER_GROVE)
        return game.herbsCollected < 1 ? "GOAL: Find the first lingzhi herb beside the stone path." :
               "GOAL: Go to the eastern gate. Defeat the wolf for an optional chest.";
    if (game.level == INNER_GROVE)
        return game.herbsCollected < 3 ? "GOAL: Find two more herbs. Spirit Sight (E) reveals hidden loot." :
               !game.hasFormula ? "GOAL: Find the hidden recipe chest; strike it twice with SPACE." :
               "GOAL: Cross the eastern gate. Search for martial manuals if you like.";
    if (game.level == SHRINE)
        return !game.hasCore ? "GOAL: Defeat the guardian wolf and collect its spirit core." :
               !game.pillBrewed ? "GOAL: Press F near the furnace to brew and drink the pill." :
               !game.sealBroken ? "GOAL: Strike the jade seal beside the eastern gate." :
               "GOAL: Press F at the eastern gate to enter the Moonlit Pass.";
    if (game.level == MOONLIT_PASS)
        return !game.bossDefeated ? "GOAL: Choose a route, defeat the Wolf King, then reach the gate." :
               "GOAL: Press F at the eastern gate to finish the trial.";
    return "";
}

static bool pathTile(LevelId level, int x, int y)
{
    if (level == HUT) return (x >= 5 && x <= 25 && y >= 7 && y <= 10) ||
                            (x >= 8 && x <= 27 && y >= 11 && y <= 15);
    if (level == SHRINE) return x >= 6 && x <= 23 && y >= 3 && y <= 13;
    if (level == MOONLIT_PASS)
        return (y >= 3 && y <= 4 && x >= 7 && x <= 27) ||
               (y >= 13 && y <= 14 && x >= 2 && x <= 27) ||
               (x >= 25 && x <= 26 && y >= 5 && y <= 14) ||
               (x >= 7 && x <= 8 && y >= 5 && y <= 14);
    float mainPath = 14.5f - x * 0.35f + std::sin(x * 0.38f) * 1.8f;
    if (level == INNER_GROVE) mainPath += std::sin(x * 0.82f) * 0.7f;
    return std::fabs(y - mainPath) < 1.1f ||
           (level == OUTER_GROVE && x >= 6 && x <= 9 && y >= 5 && y <= 10) ||
           (level == INNER_GROVE && x >= 15 && x <= 18 && y >= 3 && y <= 8);
}

static void drawMap(const Game &game)
{
    LevelId level = game.level;
    const Map &map = *game.scenes[level].getMap();
    const Texture2D terrain = map.getTextureAtlas();
    const unsigned int *tiles = map.getLevelData();
    const int edgeX[16] = {0, 96, 0, 32, 0, 96, 64, 96,
                           32, 0, 32, 64, 96, 64, 32, 64};
    const int edgeY[16] = {96, 96, 64, 64, 0, 64, 96, 32,
                           96, 32, 0, 64, 0, 0, 32, 32};
    auto rockCorner = [level](int cornerColumn, int cornerRow) {
        for (int row = cornerRow - 1; row <= cornerRow; ++row)
            for (int column = cornerColumn - 1; column <= cornerColumn; ++column)
                if (column >= 0 && row >= 0 && column < MAP_COLUMNS && row < MAP_ROWS &&
                    pathTile(level, column, row)) return true;
        return false;
    };

    for (int y = 0; y < MAP_ROWS; ++y)
    {
        for (int x = 0; x < MAP_COLUMNS; ++x)
        {
            int pixelX = x * TILE_SIZE, pixelY = y * TILE_SIZE;
            int variation = tileVariation(x, y);
            bool path = pathTile(level, x, y);
            if (hasTexture(terrain))
            {
                int mask = (rockCorner(x, y) ? 1 : 0) |
                           (rockCorner(x + 1, y) ? 2 : 0) |
                           (rockCorner(x, y + 1) ? 4 : 0) |
                           (rockCorner(x + 1, y + 1) ? 8 : 0);
                Rectangle source = mask == 0 ?
                    Rectangle{(float)((variation % 5) * 32), 288, 32, 32} :
                    mask == 15 ?
                    Rectangle{(float)((variation % 11) * 32), 256, 32, 32} :
                    Rectangle{(float)edgeX[mask], (float)edgeY[mask], 32, 32};
                Color tint = level == MOONLIT_PASS ? makeColor(218, 241, 244) :
                             level == INNER_GROVE ? makeColor(225, 249, 227) :
                             level == HUT ? makeColor(255, 244, 214) :
                             level == SHRINE ? makeColor(255, 244, 218) :
                             makeColor(255, 251, 229);
                DrawTexturePro(terrain, source,
                               {(float)pixelX, (float)pixelY, TILE_SIZE, TILE_SIZE}, makeVector(0, 0), 0, tint);
            }
            else DrawRectangle(pixelX, pixelY, TILE_SIZE, TILE_SIZE, path ? makeColor(199, 193, 163) : makeColor(134, 172, 117));

            unsigned int wallKind = tiles[y * map.getMapColumns() + x];
            if (wallKind == BAMBOO_WALL)
            {
                if (variation % 7 == 0 && hasTexture(game.peachTexture))
                {
                    DrawTexturePro(game.peachTexture, {0, 0, 64, 96},
                                   {pixelX - 9.0f, pixelY - 42.0f, 68, 100}, makeVector(0, 0), 0, WHITE);
                }
                else if (variation % 5 == 0 && hasTexture(game.pineTexture))
                {
                    DrawTexturePro(game.pineTexture, {0, 0, 96, 96},
                                   {pixelX - 14.0f, pixelY - 33.0f, 78, 78}, makeVector(0, 0), 0,
                                   makeColor(235, 255, 227));
                }
                else if (hasTexture(game.bambooTexture))
                {
                    DrawTexturePro(game.bambooTexture, {0, 44, 125, 116},
                                   {pixelX - 15.0f, pixelY - 40.0f, 79, 98}, makeVector(0, 0), 0,
                                   level == MOONLIT_PASS ? makeColor(223, 243, 244) : WHITE);
                }
            }
            else if (wallKind == ROCK_WALL)
            {
                if ((level == SHRINE && variation % 5 == 1) ||
                    (level == MOONLIT_PASS && variation % 13 == 0))
                {
                    if (hasTexture(game.peachTexture))
                    {
                        DrawTexturePro(game.peachTexture, {0, 0, 64, 96},
                                       {pixelX - 10.0f, pixelY - 42.0f, 68, 99}, makeVector(0, 0), 0, WHITE);
                        continue;
                    }
                }
                Texture2D stone = (level == SHRINE || level == MOONLIT_PASS) && variation % 4 == 0 ?
                                  game.spireTexture : game.boulderTexture;
                if (hasTexture(stone))
                {
                    DrawTexturePro(stone, {0, 0, (float)stone.width, (float)stone.height},
                                   {pixelX - 5.0f, pixelY - 10.0f, 58, 62}, makeVector(0, 0), 0, WHITE);
                }
            }
        }
    }
}

static void drawSceneDecor(const Game &game)
{
    if (game.level == HUT)
    {
        Vector2 position = tileCenter(8, 8);
        if (hasTexture(game.bambooTexture))
            DrawTexturePro(game.bambooTexture, {130, 48, 98, 107},
                           {position.x - 98, position.y - 115, 196, 214}, makeVector(0, 0), 0, WHITE);
    }

    if (game.level == SHRINE)
    {
        Vector2 altar = tileCenter(14, 5);
        if (hasTexture(game.giantSwordTexture))
            DrawTexturePro(game.giantSwordTexture,
                           {0, 0, (float)game.giantSwordTexture.width, (float)game.giantSwordTexture.height},
                           {altar.x - 42, altar.y - 144, 84, 138}, makeVector(0, 0), 0, WHITE);
        for (int x : {7, 20})
        {
            Vector2 position = tileCenter(x, 6);
            if (hasTexture(game.steleTexture))
                DrawTexturePro(game.steleTexture,
                               {0, 0, (float)game.steleTexture.width, (float)game.steleTexture.height},
                               {position.x - 33, position.y - 70, 66, 78}, makeVector(0, 0), 0, WHITE);
        }
    }
}

static void drawGate(const Game &game)
{
    Vector2 gatePosition = game.level == HUT ? tileCenter(27, 15) : tileCenter(27, 2);
    bool locked = (game.level == SHRINE && !game.sealBroken) ||
                  (game.level == MOONLIT_PASS && !game.bossDefeated);
    if (hasTexture(game.bambooTexture))
        DrawTexturePro(game.bambooTexture, {130, 48, 98, 107},
                       {gatePosition.x - 58, gatePosition.y - 76, 116, 126}, makeVector(0, 0), 0, WHITE);
    if (locked && hasTexture(game.itemTextures[WARD_TALISMAN]))
        DrawTexturePro(game.itemTextures[WARD_TALISMAN], {0, 0, 32, 32},
                       {gatePosition.x - 18, gatePosition.y - 17, 36, 36}, makeVector(0, 0), 0, WHITE);
    if (Vector2Distance(game.player.getPosition(), gatePosition) < 88)
        drawBitmapText(game, "F: GATE", (int)gatePosition.x - 38, (int)gatePosition.y + 46, 17, makeColor(72, 58, 43));
}

static void drawFurnace(const Game &game)
{
    if (game.level != SHRINE) return;
    Vector2 furnacePosition = tileCenter(14, 5);
    if (hasTexture(game.cauldronTexture))
    {
        int frame = (int)(GetTime() * 8.0f) % 8;
        DrawTexturePro(game.cauldronTexture, {(float)(frame * 48), 0, 48, 48},
                       {furnacePosition.x - 49, furnacePosition.y - 50, 98, 98}, makeVector(0, 0), 0,
                       game.pillBrewed ? makeColor(255, 229, 161) : WHITE);
    }
    if (Vector2Distance(game.player.getPosition(), furnacePosition) < 95)
        drawBitmapText(game, game.pillBrewed ? "MERIDIAN PILL BREWED" : "F: BREW MERIDIAN PILL",
                 (int)furnacePosition.x - 116, (int)furnacePosition.y - 64, 17, makeColor(79, 62, 47));
}

static void drawSeal(const Game &game)
{
    if (game.level != SHRINE || game.sealBroken) return;
    Vector2 sealPosition = tileCenter(26, 2);
    drawCircle((int)sealPosition.x, (int)sealPosition.y, 31, makeColor(119, 198, 165, 58));
    Texture2D stone = game.itemTextures[SPIRIT_CORE];
    if (hasTexture(stone))
        DrawTexturePro(stone, {0, 0, (float)stone.width, (float)stone.height},
                       {sealPosition.x - 28, sealPosition.y - 32, 56, 56}, makeVector(0, 0), 0, WHITE);
    if (Vector2Distance(game.player.getPosition(), sealPosition) < 100)
        drawBitmapText(game, "SPACE: BREAK SEAL", (int)sealPosition.x - 97, (int)sealPosition.y + 39, 17, makeColor(64, 80, 61));
}

static void drawNotes(const Game &game)
{
    for (const Note &note : game.scenes[game.level].notes)
    {
        int x = (int)note.position.x, y = (int)note.position.y;
        if (hasTexture(game.itemTextures[FORMULA_SCROLL]))
            DrawTexturePro(game.itemTextures[FORMULA_SCROLL], {0, 0, 32, 32},
                           {(float)x - 19, (float)y - 24, 38, 38}, makeVector(0, 0), 0,
                           note.wasRead ? makeColor(190, 190, 183) : WHITE);
        if (Vector2Distance(game.player.getPosition(), note.position) < 85)
            drawBitmapText(game, "F: READ NOTE", x - 59, y - 37, 16, RAYWHITE);
    }
}

static void drawTutorialTrail(const Game &game)
{
    if (game.level != HUT || game.tutorialHidden || game.tutorialStep < 3 || game.tutorialStep > 4) return;
    Vector2 goal = game.tutorialStep == 3 ? game.scenes[HUT].notes[0].position : tileCenter(27, 15);

    Vector2 line = Vector2Subtract(goal, game.player.getPosition());

    int count = std::min(35, (int)(GetLength(line) / 34.0f));
    for (int i = 1; i <= count; ++i)
    {
        float progress = (float)i / (float)(count + 1);
        Vector2 trailPoint = Vector2Add(game.player.getPosition(), Vector2Scale(line, progress));
        drawCircle((int)trailPoint.x, (int)trailPoint.y, 3, makeColor(245, 208, 87, 190));
    }
    drawCircleOutline((int)goal.x, (int)goal.y,
                    35 + (int)(std::sin(GetTime() * 4) * 4), makeColor(238, 179, 61));
    drawBitmapText(game, game.tutorialStep == 3 ? "READ NOTE: F" : "GATE: F",
             (int)goal.x - 52, (int)goal.y + 48, 17, makeColor(103, 72, 38));
}

static void drawSpiritSightTrail(const Game &game)
{
    if (!game.spiritSight) return;
    if (game.level == INNER_GROVE)
    {
        for (int i = 0; i < 9; ++i)
        {
            Vector2 trailPoint = tileCenter(11 + i, i < 5 ? 3 : 4);
            drawCircle((int)trailPoint.x, (int)trailPoint.y, 4, makeColor(250, 222, 131, 205));
        }
    }
    if (game.level == MOONLIT_PASS)
    {
        for (int i = 0; i < 19; ++i)
        {
            int x = 7 + i;
            Vector2 trailPoint = tileCenter(x, x < 9 ? 6 : 3);

            drawCircle((int)trailPoint.x, (int)trailPoint.y, 5, makeColor(251, 229, 145, 215));
            drawCircle((int)trailPoint.x + 8, (int)trailPoint.y - 8, 2, makeColor(250, 235, 172, 195));
        }
        drawBitmapText(game, "UPPER PATH: QUIETER", 16 * TILE_SIZE - 80, 2 * TILE_SIZE, 18, makeColor(64, 104, 75));
    }
}

static void drawVine(const Game &game, Vine &vine, bool spiritSight)
{
    if (!vine.isActive()) return;
    int x = (int)vine.getPosition().x, y = (int)vine.getPosition().y;
    if (spiritSight || vine.state == VINE_WARN || vine.state == VINE_STRIKE)
        drawCircle(x, y, 72, vine.state == VINE_WARN ? makeColor(239, 168, 75, 83) :
                   vine.state == VINE_STRIKE ? makeColor(226, 123, 51, 105) : makeColor(141, 206, 124, 37));
    if (hasTexture(game.bambooTexture))
        DrawTexturePro(game.bambooTexture, {268, 44, 39, 42},
                       {(float)x - 30, (float)y - 34, 60, 60}, makeVector(0, 0), 0,
                       vine.state == VINE_STRIKE ? makeColor(255, 183, 135) : WHITE);
    if (vine.state == VINE_WARN) drawBitmapText(game, "!", x - 6, y - 50, 30, makeColor(184, 92, 39));
}

static void drawFlyingSword(const Game &game, FlyingSword &sword)
{
    if (!sword.isActive()) return;


    int x = (int)sword.getPosition().x, y = (int)sword.getPosition().y;
    drawEllipse(x, y + 21, 28, 7, Fade(BLACK, 0.18f));
    drawCircle(x, y, 26, makeColor(152, 207, 222, 65));
    if (hasTexture(game.swordFxTexture))
    {
        int frame = ((int)(GetTime() * 8.0f)) % 8;
        DrawTexturePro(game.swordFxTexture, {(float)(frame * 32), 0, 32, 16},
                       {(float)x - 27, (float)y - 29, 54, 54}, makeVector(0, 0), 0, WHITE);
    }
    else drawLine(x - 19, y + 19, x + 19, y - 19, makeColor(189, 220, 231));
    DrawRectangle(x - 20, y - 40, 40, 4, makeColor(73, 84, 78));
    DrawRectangle(x - 20, y - 40, 20 * sword.health, 4, makeColor(135, 197, 221));
}

static void drawHerb(const Game &game, const Herb &herb)
{
    if (herb.isCollected) return;
    float animationTime = (float)GetTime();
    if (game.spiritSight) drawCircle((int)herb.position.x, (int)herb.position.y, 28 + (int)(std::sin(animationTime * 4) * 3), makeColor(255, 226, 116, 65));
    if (hasTexture(game.herbTexture))
        DrawTexturePro(game.herbTexture, {0, 0, (float)game.herbTexture.width, (float)game.herbTexture.height},
                       {herb.position.x - 24, herb.position.y - 29, 48, 48}, makeVector(0, 0), 0,
                       herb.isHidden && !game.spiritSight ? makeColor(143, 177, 131, 190) : WHITE);
    else
    {
        Color leaf = herb.isHidden && !game.spiritSight ? makeColor(66, 119, 72) : makeColor(255, 214, 102);
        drawLine((int)herb.position.x, (int)herb.position.y + 12, (int)herb.position.x, (int)herb.position.y - 8, makeColor(53, 91, 54));
        drawEllipse((int)herb.position.x - 8, (int)herb.position.y - 5, 9, 4, leaf);
        drawEllipse((int)herb.position.x + 8, (int)herb.position.y - 10, 9, 4, leaf);
        drawCircle((int)herb.position.x, (int)herb.position.y - 11, 4, leaf);
    }
    if (game.spiritSight) drawBitmapText(game, "HERB", (int)herb.position.x - 22, (int)herb.position.y - 48, 15, makeColor(114, 81, 32));
}

static void drawChest(const Game &game, const Chest &chest)
{
    float alpha = chest.isHidden && !game.spiritSight ? 0.72f : 1.0f;
    if (chest.isHidden && game.spiritSight)
        drawCircle((int)chest.position.x, (int)chest.position.y, 32, makeColor(255, 218, 111, 65));
    if (hasTexture(game.crateTexture))
    {
        int frame = chest.isOpen ? 5 : 0;
        DrawTexturePro(game.crateTexture, {(float)(frame * 48), 0, 48, 48},
                       {chest.position.x - 31, chest.position.y - 39, 62, 62}, makeVector(0, 0), 0,
                       Fade(chest.health == 1 && !chest.isOpen ? makeColor(255, 199, 166) : WHITE, alpha));
    }
    else DrawRectangle((int)chest.position.x - 20, (int)chest.position.y - 20, 40, 35, makeColor(174, 116, 52));
    if (!chest.isOpen && (!chest.isHidden || game.spiritSight) && Vector2Distance(game.player.getPosition(), chest.position) < 100.0f)
        drawBitmapText(game, chest.health == 1 ? "SPACE: ONE MORE HIT" : "SPACE: BREAK CHEST",
                 (int)chest.position.x - 88, (int)chest.position.y - 50, 16, makeColor(93, 68, 41));
}

static void drawPickup(const Game &game, const Pickup &item)
{
    float bobOffset = std::sin((float)GetTime() * 4 + item.position.x) * 4;
    int x = (int)item.position.x, y = (int)(item.position.y + bobOffset);
    drawCircle(x, y, 22, makeColor(246, 226, 155, 64));
    Texture2D icon = game.itemTextures[item.type];

    if (hasTexture(icon))
    {
        Color tint = item.type == VITALITY_MANUAL ? makeColor(211, 248, 192) :
                     item.type == BREATH_MANUAL ? makeColor(197, 226, 255) : WHITE;
        DrawTexturePro(icon, {0, 0, (float)icon.width, (float)icon.height},
                       {(float)x - 20, (float)y - 22, 40, 40}, makeVector(0, 0), 0, tint);
    }
    else drawCircle(x, y, 11, makeColor(194, 134, 103));
}

static Rectangle playerSpriteFrame(Direction direction, int frame)
{
    return {(float)(frame * 40), (float)(SPRITE_ROWS[direction] * 40), 40, 40};
}

static Rectangle wolfSpriteFrame(Direction direction)
{
    int frame = ((int)(GetTime() * 8.0f)) % 12;
    return {(float)(frame * 56), (float)(SPRITE_ROWS[direction] * 56), 56, 56};
}

static void drawEnemy(const Game &game, Enemy &enemy)
{
    if (!enemy.isActive()) return;
    int x = (int)enemy.getPosition().x, y = (int)enemy.getPosition().y;


    int size = enemy.isBoss ? 38 : (enemy.isElite ? 27 : 22);
    if (game.spiritSight) drawCircleOutline(x, y, enemy.isBoss ? 62 : 40, makeColor(211, 163, 74, 110));
    if (hasTexture(game.wolfTexture))
    {
        Direction direction = std::fabs(enemy.moveDirection.x) >= std::fabs(enemy.moveDirection.y) ?
                    (enemy.moveDirection.x < 0 ? LEFT : RIGHT) : (enemy.moveDirection.y < 0 ? UP : DOWN);
        float spriteSize = enemy.isBoss ? 112.0f : enemy.isElite ? 88.0f : 72.0f;
        drawEllipse(x, y + 15, (int)(spriteSize * 0.34f), 9, Fade(BLACK, 0.20f));
        DrawTexturePro(game.wolfTexture, wolfSpriteFrame(direction),
                       {x - spriteSize / 2, y - spriteSize * 0.72f, spriteSize, spriteSize}, makeVector(0, 0), 0,
                       enemy.isBoss ? makeColor(255, 223, 198) : WHITE);
    }
    else
    {
        Color furColor = enemy.isBoss ? makeColor(154, 92, 59) :
                    (enemy.isElite ? makeColor(116, 120, 105) : makeColor(143, 132, 103));
        drawEllipse(x, y + size / 2, size + 4, size / 3, Fade(BLACK, 0.28f));
        drawEllipse(x, y, size, size * 0.65f, furColor);


        drawTriangle(makeVector(x - size + 7.0f, y - size / 2.0f), makeVector(x - size + 4.0f, y - size),
                     makeVector(x - size / 3.0f, y - size / 2.0f), furColor);
        drawTriangle(makeVector(x + size - 7.0f, y - size / 2.0f), makeVector(x + size - 4.0f, y - size),
                     makeVector(x + size / 3.0f, y - size / 2.0f), furColor);
        DrawRectangle(x - size + 4, y + size / 3, 8, 11, furColor);
        DrawRectangle(x + size - 12, y + size / 3, 8, 11, furColor);
        drawCircle(x - size / 3, y - 3, enemy.isBoss ? 4 : 3, makeColor(61, 48, 38));

        drawCircle(x + size / 3, y - 3, enemy.isBoss ? 4 : 3, makeColor(61, 48, 38));
        drawCircle(x, y + 7, enemy.isBoss ? 4 : 3, makeColor(58, 47, 39));
    }

    int barWidth = hasTexture(game.wolfTexture) ? (enemy.isBoss ? 100 : enemy.isElite ? 72 : 60) : size * 2;
    int barY = hasTexture(game.wolfTexture) ? y - (enemy.isBoss ? 80 : enemy.isElite ? 64 : 56) : y - size - 17;

    if (enemy.state == WINDUP)
    {
        drawCircleOutline(x, y, size + 12, makeColor(207, 123, 59));
        drawBitmapText(game, "!", x - 6, barY - 35, 32, makeColor(176, 78, 38));
    }

    if (enemy.state == DASH) drawCircleOutline(x, y, size + 7, makeColor(196, 106, 57));
    if (enemy.state == RECOVER) drawBitmapText(game, "...", x - 12, barY - 25, 19, makeColor(86, 71, 52));


    DrawRectangle(x - barWidth / 2, barY, barWidth, 5, makeColor(78, 70, 55));
    DrawRectangle(x - barWidth / 2, barY, (int)(barWidth * enemy.health / enemy.maxHealth), 5,
                  enemy.isBoss ? makeColor(174, 67, 49) : makeColor(182, 107, 72));
}

static void drawPlayer(const Game &game)
{
    const Player &player = game.player;
    if (player.invulnerabilityTimeLeft > 0 && ((int)(GetTime() * 12) % 2 == 0)) return;

    int x = (int)player.getPosition().x, y = (int)player.getPosition().y;

    if (game.pillBrewed) drawCircleOutline(x, y, 31, makeColor(213, 163, 61, 120));
    if (game.hasShield) drawCircleOutline(x, y, 34, makeColor(103, 176, 148));
    drawEllipse(x, y + 3, 20, 7, Fade(BLACK, 0.20f));
    if (hasTexture(game.heroTexture))
    {
        if (player.attackAnimationTimeLeft > 0 && hasTexture(game.heroAttackTexture))
        {
            int frame = std::min(9, (int)((0.30f - player.attackAnimationTimeLeft) * 30.0f));
            DrawTexturePro(game.heroAttackTexture,
                           {(float)(frame * 72), (float)(SPRITE_ROWS[player.getDirection()] * 72), 72, 72},
                           {x - 70.0f, y - 113.0f, 140, 140}, makeVector(0, 0), 0, WHITE);
        }
        else
        {
            bool walking = player.isMoving && hasTexture(game.heroWalkTexture);


            Texture2D texture = walking ? game.heroWalkTexture : game.heroTexture;
            int frame = walking ? ((int)(GetTime() * 9.0f) % 6) :
                        ((int)(GetTime() * 5.0f) % 4);
            DrawTexturePro(texture, playerSpriteFrame(player.getDirection(), frame),
                           {x - 40.0f, y - 76.0f, 80, 80}, makeVector(0, 0), 0, WHITE);
        }
    }
    else drawCircle(x, y - 18, 20, makeColor(210, 225, 204));

    if (player.attackAnimationTimeLeft > 0 && hasTexture(game.swordFxTexture))
    {
        Rectangle area = swordHitbox(player);


        float centerX = area.x + area.width / 2, centerY = area.y + area.height / 2;
        DrawTexturePro(game.swordFxTexture,
                       {(float)(SPRITE_ROWS[player.getDirection()] * 32), 0, 32, 16},
                       {centerX - 36, centerY - 18, 72, 36}, makeVector(0, 0), 0,
                       game.pillBrewed ? makeColor(255, 227, 147) : WHITE);
    }
}

static void drawParticles(const Game &game)
{
    for (const Particle &particle : game.particles)
    {
        float alpha = std::max(0.0f, std::min(1.0f, particle.timeLeft / particle.totalTime));
        drawCircle((int)particle.position.x, (int)particle.position.y, 3, Fade(particle.color, alpha));
    }
}

static void drawHeart(int x, int y, bool filled)
{
    Color heartColor = filled ? makeColor(224, 76, 91) : makeColor(77, 85, 81);
    drawCircle(x - 5, y - 2, 6, heartColor);
    drawCircle(x + 5, y - 2, 6, heartColor);
    drawTriangle(makeVector(x - 11.0f, y), makeVector(x + 11.0f, y), makeVector((float)x, y + 13.0f), heartColor);
}

static void drawStatusBar(const Game &game)
{
    DrawRectangle(0, 0, WINDOW_WIDTH, 76, makeColor(245, 231, 192, 249));


    DrawRectangle(0, 73, WINDOW_WIDTH, 3, makeColor(151, 77, 50));


    drawBitmapText(game, levelName(game.level), 25, 12, 25, makeColor(79, 65, 46));
    drawBitmapText(game, game.pillBrewed ? "MERIDIAN PILL ACTIVE" : "APPRENTICE SWORDSMAN", 26, 43, 15,
             game.pillBrewed ? makeColor(156, 85, 44) : makeColor(74, 118, 87));
    for (int i = 0; i < game.player.maxHealth; ++i) drawHeart(404 + i * 27, 27, i < game.player.health);
    char line[200];
    std::snprintf(line, sizeof(line), "HERBS %d/3   RECIPE %s   CORE %s", game.herbsCollected,
                  game.hasFormula ? "YES" : "NO", game.hasCore ? "YES" : "NO");
    drawBitmapText(game, line, 568, 12, 18, makeColor(64, 69, 52));
    std::snprintf(line, sizeof(line), "HEAL %d   DMG %d   MANUALS %d/3   WARD %s",
                  game.player.healingPills, game.player.swordDamage, manualCount(game), game.hasShield ? "ON" : "OFF");
    drawBitmapText(game, line, 568, 39, 17, makeColor(133, 75, 52));
    DrawRectangle(0, WINDOW_HEIGHT - 65, WINDOW_WIDTH, 65, makeColor(245, 231, 192, 249));
    DrawRectangle(0, WINDOW_HEIGHT - 65, WINDOW_WIDTH, 3, makeColor(151, 77, 50));
    if (game.messageTimeLeft > 0) drawBitmapText(game, game.message.c_str(), 24, WINDOW_HEIGHT - 56, 19, makeColor(92, 67, 44));
    else if (game.spiritSight) drawBitmapText(game, "SPIRIT SIGHT: hidden loot and upper-path clues glow; wolves sense you farther away.",
                             24, WINDOW_HEIGHT - 56, 18, makeColor(72, 117, 79));
    else drawBitmapText(game, objectiveText(game), 24, WINDOW_HEIGHT - 56, 18, makeColor(81, 86, 63));
    drawBitmapText(game, "WASD Move    E Spirit Sight    SPACE Sword    F Interact    Q Heal    TAB Journal    H Help",
             24, WINDOW_HEIGHT - 27, 16, makeColor(107, 103, 77));
}

static void drawTutorialCard(const Game &game)
{
    if (game.level != HUT || game.tutorialHidden || game.tutorialStep >= 5 || game.helpOpen) return;
    const char *title[5] = {
        "MOVE THROUGH THE HUT", "REVEAL SECRETS", "PRACTICE YOUR SWORD",
        "READ THE MASTER'S NOTE", "FIND THE MOUNTAIN GATE"
    };
    const char *instruction[5] = {
        "WASD or arrow keys: walk a short distance.",
        "Hold E to activate Spirit Sight.",
        "Press SPACE to swing in the direction you face.",
        "Follow gold dots to the note. Press F nearby.",
        "Follow gold dots to the east gate. Press F."
    };
    DrawRectangle(554, 92, 520, 126, makeColor(251, 242, 215, 249));
    drawRectangleBorder({554, 92, 520, 126}, 3, makeColor(151, 87, 56));
    DrawRectangle(554, 92, 520, 30, makeColor(163, 74, 52));
    char step[50];
    std::snprintf(step, sizeof(step), "FIRST STEPS   %d / 5", game.tutorialStep + 1);


    drawBitmapText(game, step, 574, 98, 20, makeColor(255, 236, 192));
    drawBitmapText(game, title[game.tutorialStep], 574, 132, 21, makeColor(80, 75, 52));
    drawBitmapText(game, instruction[game.tutorialStep], 574, 164, 17, makeColor(97, 83, 61));
    drawBitmapText(game, "T: hide guide      H: full controls", 574, 192, 15, makeColor(117, 113, 86));
}

static void drawHelp(const Game &game)
{
    if (!game.helpOpen) return;
    DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, makeColor(49, 64, 49, 174));
    DrawRectangle(91, 74, 918, 568, makeColor(251, 242, 215));
    drawRectangleBorder({91, 74, 918, 568}, 5, makeColor(143, 82, 54));
    drawBitmapText(game, "HOW TO PLAY", 139, 111, 40, makeColor(75, 80, 53));
    drawBitmapText(game, "YOUR FIRST STEPS", 139, 188, 24, makeColor(155, 72, 47));
    drawBitmapText(game, "1. Move: WASD or arrow keys", 139, 232, 20, makeColor(75, 73, 58));


    drawBitmapText(game, "2. Hold E: reveal hidden herbs and chests", 139, 267, 20, makeColor(75, 73, 58));
    drawBitmapText(game, "3. SPACE: swing your sword", 139, 302, 20, makeColor(75, 73, 58));
    drawBitmapText(game, "4. F: read notes, use gates and furnace", 139, 337, 20, makeColor(75, 73, 58));
    drawBitmapText(game, "5. Strike a chest twice, then collect its loot", 139, 372, 20, makeColor(75, 73, 58));


    drawBitmapText(game, "COMBAT & SURVIVAL", 139, 430, 24, makeColor(155, 72, 47));
    drawBitmapText(game, "Wolves pause before lunging: step aside, then attack.", 139, 469, 19, makeColor(75, 73, 58));
    drawBitmapText(game, "Q: use a healing pill. TAB: journal. P: pause.", 139, 503, 19, makeColor(75, 73, 58));
    drawBitmapText(game, "Follow the GOAL line at the bottom of the game.", 139, 537, 19, makeColor(75, 73, 58));
    drawBitmapText(game, "PRESS H TO CONTINUE", 374, 593, 21, makeColor(151, 73, 48));
}

static void drawJournal(const Game &game)
{
    DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, Fade(makeColor(54, 69, 52), 0.44f));
    DrawRectangle(94, 79, 912, 555, makeColor(232, 218, 180));
    drawRectangleBorder({94, 79, 912, 555}, 5, makeColor(112, 76, 54));
    drawBitmapText(game, "MASTER'S TRIAL", 141, 112, 34, makeColor(69, 57, 49));
    drawBitmapText(game, "Observe. Prepare. Survive.", 143, 156, 20, makeColor(103, 81, 63));
    char line[150];
    std::snprintf(line, sizeof(line), "%s  Gather three spirit herbs (%d/3)", game.herbsCollected >= 3 ? "[X]" : "[ ]", game.herbsCollected);

    drawBitmapText(game, line, 143, 212, 20, makeColor(59, 72, 58));
    drawBitmapText(game, game.hasFormula ? "[X]  Recover the hidden recipe scroll" : "[ ]  Recover the hidden recipe scroll",
             143, 250, 20, makeColor(59, 72, 58));
    drawBitmapText(game, game.hasCore ? "[X]  Claim a spirit wolf core" : "[ ]  Claim a spirit wolf core",
             143, 288, 20, makeColor(59, 72, 58));
    drawBitmapText(game, game.pillBrewed ? "[X]  Brew and drink the Meridian Pill" : "[ ]  Brew and drink the Meridian Pill",
             143, 326, 20, makeColor(59, 72, 58));
    drawBitmapText(game, game.sealBroken ? "[X]  Shatter the shrine seal" : "[ ]  Shatter the shrine seal",
             143, 364, 20, makeColor(59, 72, 58));
    drawBitmapText(game, game.bossDefeated ? "[X]  Defeat the Crimson Wolf King" : "[ ]  Defeat the Crimson Wolf King",
             143, 402, 20, makeColor(59, 72, 58));
    drawBitmapText(game, "FOUND MANUALS", 642, 212, 21, makeColor(86, 62, 67));
    drawBitmapText(game, game.jadeBodyLearned ? "[X] Jade Body: HP +1" : "[ ] Jade Body: HP +1",
             642, 253, 17, makeColor(59, 72, 58));
    drawBitmapText(game, game.swiftSwordLearned ? "[X] Swift Sword: DMG +1" : "[ ] Swift Sword: DMG +1",
             642, 290, 17, makeColor(59, 72, 58));
    drawBitmapText(game, game.quietBreathLearned ? "[X] Quiet Breath: stealth" : "[ ] Quiet Breath: stealth",
             642, 327, 17, makeColor(59, 72, 58));
    std::snprintf(line, sizeof(line), "Notes read: %d/3    Ward: %s", game.notesRead, game.hasShield ? "READY" : "NONE");
    drawBitmapText(game, line, 642, 392, 17, makeColor(86, 62, 67));
    drawBitmapText(game, "Hold E to reveal secrets and a quieter route. Wolves detect Spirit Sight.",
             143, 491, 18, makeColor(126, 70, 65));
    drawBitmapText(game, "Vines show an amber warning before striking. Sword attacks can cut them down.",
             143, 521, 18, makeColor(126, 70, 65));
    drawBitmapText(game, "Press TAB to return", 143, 576, 18, makeColor(104, 91, 76));
}

static void drawMenuBackground(const Game &game)
{
    ClearBackground(makeColor(189, 223, 167));

    for (int i : {3, 2, 1})
    {
        Texture2D layer = game.bambooBackground[i];
        if (hasTexture(layer))
            DrawTexturePro(layer, {0, 0, (float)layer.width, (float)layer.height},
                           {0, 0, WINDOW_WIDTH, WINDOW_HEIGHT}, makeVector(0, 0), 0,
                           i == 1 ? makeColor(255, 255, 255, 175) : WHITE);
    }
    if (hasTexture(game.peachTexture))
        DrawTexturePro(game.peachTexture, {0, 0, 64, 96},
                       {945, 471, 140, 210}, makeVector(0, 0), 0, WHITE);
}

static void drawTitle(const Game &game)
{
    drawMenuBackground(game);
    DrawRectangle(90, 88, 920, 543, makeColor(250, 244, 221, 236));
    drawRectangleBorder({90, 88, 920, 543}, 5, makeColor(142, 80, 54));
    DrawRectangle(951, 105, 37, 37, makeColor(176, 65, 50));
    drawLine(961, 117, 977, 117, makeColor(248, 216, 159));
    drawLine(961, 126, 977, 126, makeColor(248, 216, 159));
    drawBitmapText(game, "THE SPIRIT HERB TRIAL", 151, 142, 50, makeColor(68, 70, 50));
    drawBitmapText(game, "A sword and cultivation adventure", 154, 213, 25, makeColor(100, 138, 88));
    drawBitmapText(game, "A young swordsman enters the bamboo mountains.",
             154, 292, 22, makeColor(74, 70, 55));
    drawBitmapText(game, "Find herbs and the lost pill recipe.",
             154, 329, 22, makeColor(74, 70, 55));
    drawBitmapText(game, "Learn martial manuals and face the Wolf King.",
             154, 366, 22, makeColor(74, 70, 55));
    drawBitmapText(game, "Spirit Sight reveals hidden paths and treasure.",
             154, 403, 22, makeColor(74, 70, 55));
    if (hasTexture(game.heroTexture))
        DrawTexturePro(game.heroTexture, playerSpriteFrame(DOWN, 0),
                       {747, 257, 221, 221}, makeVector(0, 0), 0, WHITE);
    drawBitmapText(game, "WASD move   SPACE sword   E spirit sight   F interact", 172, 492, 20,
             makeColor(80, 91, 65));
    drawBitmapText(game, "Q heal   H full controls   TAB journal", 172, 523, 18,
             makeColor(80, 91, 65));
    drawBitmapText(game, "PRESS ENTER TO BEGIN", 235, 568, 29, makeColor(159, 72, 46));
}

static void drawVictory(const Game &game)
{
    drawMenuBackground(game);
    DrawRectangle(96, 82, 908, 555, makeColor(250, 242, 214, 246));
    drawRectangleBorder({96, 82, 908, 555}, 5, makeColor(142, 80, 54));
    drawBitmapText(game, "TRIAL COMPLETE", 295, 133, 56, makeColor(89, 91, 59));
    drawBitmapText(game, "The apprentice returns with a new meridian awakened.",
             155, 241, 22, makeColor(76, 73, 58));
    drawBitmapText(game, "Master: You survived by observing, preparing, and choosing your path.",
             155, 279, 18, makeColor(92, 127, 84));
    int minutes = (int)game.playTime / 60, seconds = (int)game.playTime % 60;
    char stats[180];


    std::snprintf(stats, sizeof(stats), "TIME %02d:%02d   HITS %d   CHESTS %d   MANUALS %d/3",
                  minutes, seconds, game.hitsTaken, game.chestsOpened, manualCount(game));
    drawBitmapText(game, stats, 201, 368, 23, makeColor(139, 77, 50));
    const char *rank = game.playTime < 600 && game.hitsTaken <= 2 && manualCount(game) == 3 ? "S" :
                       game.playTime < 900 && game.hitsTaken <= 5 ? "A" : "B";
    drawBitmapText(game, "TRIAL RANK", 423, 439, 24, makeColor(86, 119, 81));
    drawBitmapText(game, rank, 526, 470, 59, makeColor(176, 73, 46));
    drawBitmapText(game, "PRESS R TO PLAY AGAIN", 357, 577, 25, makeColor(106, 95, 71));
}

void GameScene::render()
{
    Game &game = *owner;
    BeginDrawing();
    if (isMenu()) { drawTitle(game); EndDrawing(); return; }

    if (isVictory()) { drawVictory(game); EndDrawing(); return; }
    ClearBackground(ColorFromHex(getBGColourHexCode()));

    Camera2D camera = {};
    camera.offset = makeVector(WINDOW_WIDTH / 2.0f, WINDOW_HEIGHT / 2.0f);
    Vector2 playerPosition = mGameState.xochitl->getPosition();
    camera.target = makeVector(std::max(WINDOW_WIDTH / 2.0f, std::min(playerPosition.x, WORLD_WIDTH - WINDOW_WIDTH / 2.0f)),
                      std::max(WINDOW_HEIGHT / 2.0f, std::min(playerPosition.y, WORLD_HEIGHT - WINDOW_HEIGHT / 2.0f)));
    camera.zoom = 1.0f;
    BeginMode2D(camera);

    drawMap(game);
    drawSceneDecor(game);
    drawSpiritSightTrail(game);
    drawTutorialTrail(game);
    drawGate(game);
    drawFurnace(game);
    drawSeal(game);
    drawNotes(game);


    for (const Herb &herb : herbs) drawHerb(game, herb);
    for (const Chest &chest : chests) drawChest(game, chest);


    for (const Pickup &pickup : pickups) drawPickup(game, pickup);
    for (Vine &vine : vines) drawVine(game, vine, game.spiritSight);
    for (FlyingSword &sword : swords) drawFlyingSword(game, sword);
    for (Enemy &enemy : enemies) drawEnemy(game, enemy);
    if (game.respawnTimeLeft <= 0) drawPlayer(game);
    drawParticles(game);

    if (game.spiritShader.isLoaded())
    {
        game.spiritShader.begin();
        game.spiritShader.setFloat("spiritSight", game.spiritSight ? 1.0f : 0.0f);
        // The fragment shader sets the overlay color and opacity.
        DrawRectangle(0, 0, WORLD_WIDTH, WORLD_HEIGHT, Fade(WHITE, 0.0f));
        game.spiritShader.end();
    }
    EndMode2D();

    drawStatusBar(game);
    drawTutorialCard(game);


    if (game.respawnTimeLeft > 0)
    {
        DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, makeColor(66, 69, 52, 160));
        drawBitmapText(game, "DEFEATED - REST AND RETURN", 202, 278, 42, makeColor(250, 233, 181));
        drawBitmapText(game, "You will return with your gathered items.", 320, 344, 23, makeColor(250, 242, 217));
    }

    if (game.paused)
    {
        DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, makeColor(66, 69, 52, 150));
        drawBitmapText(game, "PAUSED", 443, 286, 56, makeColor(250, 233, 181));
        drawBitmapText(game, "Press P to continue", 424, 359, 24, makeColor(250, 242, 217));
    }

    if (game.journal) drawJournal(game);
    drawHelp(game);
    EndDrawing();
}

static void renderGame(Game &game)
{
    Scene &scene = game.scenes[game.level];
    scene.render();
}

static bool smokeTest()
{
    Game game;


    resetAdventure(game);
    Map &hut = *game.scenes[HUT].getMap();
    if (!game.scenes[TITLE].isMenu() || game.scenes[HUT].isMenu() ||
        !isBlocked(hut, actorBounds(tileCenter(7, 3))) ||
        isBlocked(hut, actorBounds(levelStartPosition(HUT)))) return false;
    {
        Game swordTestGame;
        resetAdventure(swordTestGame);
        enterLevel(swordTestGame, SHRINE);


        if (swordTestGame.scenes[SHRINE].swords.size() != 1) return false;
        FlyingSword &sword = swordTestGame.scenes[SHRINE].swords[0];
        swordTestGame.player.setPosition(tileCenter(17, 8));
        Vector2 previousPosition = sword.getPosition();
        updateFlyingSword(swordTestGame, sword, 0.2f);
        if (Vector2Distance(sword.getPosition(), previousPosition) < 1.0f) return false;
        swordTestGame.player.setPosition(makeVector(sword.getPosition().x - 42, sword.getPosition().y));
        swordTestGame.player.setDirection(RIGHT);
        attack(swordTestGame);
        attack(swordTestGame);


        if (!sword.isActive() || sword.health != 1) return false;
        swordTestGame.player.attackCooldown = 0;
        attack(swordTestGame);
        if (sword.isActive()) return false;
    }

    auto openChest = [&](Chest &chest)
    {
        for (int i = 0; i < 2; ++i)
        {
            game.player.setPosition(makeVector(chest.position.x - 42, chest.position.y));
            game.player.setDirection(RIGHT);
            game.player.attackCooldown = 0;
            attack(game);
        }
        if (!chest.isOpen) return false;
        game.player.setPosition(chest.position);
        collectItems(game, 0.0f);


        return true;
    };
    if (game.level != HUT || game.player.maxHealth != 3) return false;
    if (game.tutorialStep != 0) return false;

    advanceTutorial(game, 80, false, false);
    advanceTutorial(game, 0, true, false);
    advanceTutorial(game, 0, false, true);
    if (game.tutorialStep != 3) return false;
    game.player.setPosition(game.scenes[HUT].notes[0].position);
    interact(game);
    if (game.notesRead != 1) return false;

    advanceTutorial(game, 0, false, false);
    if (game.tutorialStep != 4) return false;
    game.player.setPosition(tileCenter(27, 15));

    interact(game);
    advanceTutorial(game, 0, false, false);
    if (game.tutorialStep != 5) return false;

    if (game.level != OUTER_GROVE) return false;
    game.player.setPosition(game.scenes[OUTER_GROVE].herbs[0].position);
    collectItems(game, 0.0f);
    if (game.herbsCollected != 1) return false;
    Enemy &firstWolf = game.scenes[OUTER_GROVE].enemies[0];
    for (int i = 0; i < 2; ++i)
    {
        game.player.setPosition(makeVector(firstWolf.getPosition().x - 42, firstWolf.getPosition().y));
        game.player.setDirection(RIGHT);
        game.player.attackCooldown = 0;
        attack(game);
    }
    if (firstWolf.isActive() || game.scenes[OUTER_GROVE].chests.size() != 1) return false;

    if (!openChest(game.scenes[OUTER_GROVE].chests[0])) return false;
    if (game.player.healingPills != 1) return false;
    game.player.setPosition(tileCenter(27, 2));
    interact(game);

    if (game.level != INNER_GROVE) return false;
    for (Herb &herb : game.scenes[INNER_GROVE].herbs)
    {
        game.player.setPosition(herb.position);
        collectItems(game, 0.0f);
    }

    if (game.herbsCollected != 3) return false;
    game.player.setPosition(game.scenes[INNER_GROVE].notes[0].position);
    interact(game);
    if (game.notesRead != 2) return false;
    if (!openChest(game.scenes[INNER_GROVE].chests[0])) return false;
    if (!game.hasFormula) return false;
    if (!openChest(game.scenes[INNER_GROVE].chests[1])) return false;
    if (!game.jadeBodyLearned || game.player.maxHealth != 4 || game.player.health != 4) return false;
    if (!openChest(game.scenes[INNER_GROVE].chests[2])) return false;
    if (!game.swiftSwordLearned || game.player.swordDamage != 2) return false;


    game.player.setPosition(tileCenter(27, 2));

    interact(game);

    if (game.level != SHRINE) return false;
    Enemy &eliteWolf = game.scenes[SHRINE].enemies[0];
    for (int i = 0; i < 2; ++i)
    {
        game.player.setPosition(makeVector(eliteWolf.getPosition().x - 42, eliteWolf.getPosition().y));
        game.player.setDirection(RIGHT);
        game.player.attackCooldown = 0;


        attack(game);
    }
    if (eliteWolf.isActive()) return false;
    game.player.setPosition(eliteWolf.getPosition());
    collectItems(game, 0.0f);
    if (!game.hasCore) return false;
    game.player.setPosition(tileCenter(14, 5));


    interact(game);
    if (!game.pillBrewed || game.player.maxHealth != 6 || game.player.health != 6 || game.player.swordDamage != 3) return false;
    game.player.setPosition(makeVector(tileCenter(26, 2).x - 42, tileCenter(26, 2).y));
    game.player.setDirection(RIGHT);

    game.player.attackCooldown = 0;
    attack(game);
    if (!game.sealBroken) return false;

    game.player.setPosition(tileCenter(27, 2));
    interact(game);


    if (game.level != MOONLIT_PASS) return false;
    game.player.setPosition(game.scenes[MOONLIT_PASS].notes[0].position);
    interact(game);

    if (game.notesRead != 3) return false;
    if (!openChest(game.scenes[MOONLIT_PASS].chests[0])) return false;
    if (!game.quietBreathLearned || manualCount(game) != 3) return false;
    if (!openChest(game.scenes[MOONLIT_PASS].chests[1])) return false;
    if (!game.hasShield) return false;
    game.player.invulnerabilityTimeLeft = 0;
    hurtPlayer(game);
    if (game.hasShield || game.player.health != 6 || game.hitsTaken != 0) return false;
    Vine &vine = game.scenes[MOONLIT_PASS].vines[0];
    game.player.setPosition(vine.getPosition());
    game.player.invulnerabilityTimeLeft = 0;
    updateVine(game, vine, 0.01f);
    if (vine.state != VINE_WARN) return false;


    updateVine(game, vine, 0.8f);
    if (vine.state != VINE_STRIKE || game.player.health != 5) return false;
    for (int i = 0; i < 6; ++i)
    {
        Enemy &bossWolf = game.scenes[MOONLIT_PASS].enemies.back();
        game.player.setPosition(makeVector(bossWolf.getPosition().x - 42, bossWolf.getPosition().y));
        game.player.setDirection(RIGHT);
        game.player.attackCooldown = 0;
        attack(game);
    }

    if (!game.bossDefeated) return false;
    game.player.setPosition(tileCenter(27, 2));
    interact(game);
    return game.level == VICTORY;
}

int main(int argc, char **argv)
{
    if (argc > 1 && std::strcmp(argv[1], "--smoke-test") == 0)
    {
        bool passed = smokeTest();
        std::puts(passed ? "SMOKE TEST PASSED: scenes, map, three AI types, herbs, manuals, pill, seal, notes, ward, boss and victory."
                         : "SMOKE TEST FAILED");
        return passed ? 0 : 1;
    }

    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "The Spirit Herb Trial");
    SetTargetFPS(60);
    {
        Game game(true);
        loadAudio(game.audio);
        loadVisuals(game);

        const float fixedStep = 1.0f / 60.0f;
        float accumulator = 0.0f;


        float previousTime = (float)GetTime();
        Input pendingInput;

        while (!WindowShouldClose())
        {
            if (game.audio.hasMusic) UpdateMusicStream(game.audio.music);
            gatherInput(pendingInput);
            float currentTime = (float)GetTime();

            accumulator += std::min(std::max(0.0f, currentTime - previousTime), 0.25f);
            previousTime = currentTime;
            while (accumulator >= fixedStep)
            {
                updateGame(game, fixedStep, pendingInput);


                pendingInput = Input{};
                accumulator -= fixedStep;
            }

            renderGame(game);
        }

        unloadAudio(game.audio);
        unloadVisuals(game);
    }
    CloseWindow();
    return 0;
}
