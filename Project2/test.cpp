// ============================================================================
// 2D PLATFORMER SHOOTER - ULTIMATE EDITION
// ============================================================================
// A full-featured side-scrolling platformer shooter with physics, particles,
// enemies, and a procedurally generated chiptune soundtrack.
//
// PLATFORMER FEATURES: Gravity, jump, double jump, variable jump height,
//   coyote time, jump buffering, wall slide, wall jump, grappling hook,
//   jump pads, moving/crumbling/ice platforms
// COMBAT: 3 weapons, wave spawner, 4 enemy types, pickups, combo system
// ENVIRONMENT: Parallax backgrounds, decorations (grass, mushrooms, crystals,
//   flowers, hanging lights), weather (rain, lightning, fog, wind)
// AUDIO: Procedural synth - square/triangle/sine/saw/noise waves,
//   chiptune melody + bass + arpeggio, sound effects for all actions
//
// CONTROLS:
//   A/D or Left/Right  - Move
//   W/Up/Space          - Jump (again in air = double jump)
//   Left Click          - Shoot
//   Right Click         - Grappling hook (hold to stay attached)
//   1/2/3               - Switch weapons (Pistol/Shotgun/Rifle)
//   R                   - Restart when dead
//   ESC                 - Quit
// ============================================================================

#include <SDL3/SDL.h>
#include <iostream>
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <string>
#include <cstring>

const int WINDOW_WIDTH = 1024;
const int WINDOW_HEIGHT = 768;
const float WORLD_WIDTH = 4000.0f;
const float WORLD_HEIGHT = 2500.0f;
const float PI = 3.14159265358979f;

// ======================== PLATFORMER PHYSICS ================================
// These define how the platformer "feels". Tweak them!
const float GRAVITY = 1800.0f;
const float PLAYER_MOVE_SPEED = 350.0f;
const float PLAYER_FRICTION_GROUND = 0.85f;
const float PLAYER_FRICTION_AIR = 0.95f;
const float JUMP_FORCE = -620.0f;
const float DOUBLE_JUMP_FORCE = -520.0f;
const float JUMP_CUT_MULTIPLIER = 0.4f;  // Release jump early = cut velocity
const float MAX_FALL_SPEED = 900.0f;
const float COYOTE_TIME = 0.12f;         // Can still jump briefly after leaving ledge
const float JUMP_BUFFER_TIME = 0.1f;     // Press jump slightly early, still works on land

// Wall mechanics
const float WALL_SLIDE_SPEED = 80.0f;
const float WALL_JUMP_FORCE_X = 400.0f;
const float WALL_JUMP_FORCE_Y = -550.0f;

// Grappling hook
const float HOOK_SPEED = 1500.0f;
const float HOOK_MAX_LENGTH = 500.0f;
const float HOOK_PULL_FORCE = 2000.0f;
const float HOOK_SWING_DAMPING = 0.98f;

// Combat
const int PLAYER_MAX_HP = 100;
const float IFRAMES_DURATION = 1.0f;
const float ENEMY_KNOCKBACK = 400.0f;

// ============================================================================
// MATH
// ============================================================================
struct Vector2 {
    float x = 0, y = 0;
    Vector2 operator+(const Vector2& o) const { return { x + o.x, y + o.y }; }
    Vector2 operator-(const Vector2& o) const { return { x - o.x, y - o.y }; }
    Vector2 operator*(float s) const { return { x * s, y * s }; }
    Vector2& operator+=(const Vector2& o) { x += o.x; y += o.y; return *this; }
    Vector2& operator-=(const Vector2& o) { x -= o.x; y -= o.y; return *this; }
    float Length() const { return std::sqrt(x * x + y * y); }
    float LengthSquared() const { return x * x + y * y; }
    Vector2 Normalized() const {
        float l = Length();
        return (l > 0.0001f) ? Vector2{ x / l, y / l } : Vector2{ 0, 0 };
    }
    float Dot(const Vector2& o) const { return x * o.x + y * o.y; }
};

struct Color { Uint8 r, g, b, a; };

const Color COL_WHITE = { 255,255,255,255 }, COL_RED = { 255,70,70,255 }, COL_GREEN = { 70,255,70,255 };
const Color COL_BLUE = { 100,150,255,255 }, COL_YELLOW = { 255,255,60,255 }, COL_ORANGE = { 255,165,40,255 };
const Color COL_CYAN = { 60,255,255,255 }, COL_PURPLE = { 180,80,255,255 }, COL_PINK = { 255,120,200,255 };
const Color COL_LIME = { 180,255,60,255 }, COL_MAGENTA = { 255,60,180,255 }, COL_GOLD = { 255,215,0,255 };
const Color COL_CORAL = { 255,127,80,255 };

float RandomFloat(float mn, float mx) {
    return mn + static_cast<float>(rand()) / (static_cast<float>(RAND_MAX / (mx - mn)));
}
int RandomInt(int mn, int mx) { return (mx <= mn) ? mn : mn + rand() % (mx - mn + 1); }
float Lerp(float a, float b, float t) { return a + (b - a) * t; }
float Clamp(float v, float mn, float mx) { return (v < mn) ? mn : (v > mx) ? mx : v; }
Color LerpColor(Color a, Color b, float t) {
    return { (Uint8)Clamp(Lerp(a.r,b.r,t),0,255), (Uint8)Clamp(Lerp(a.g,b.g,t),0,255),
             (Uint8)Clamp(Lerp(a.b,b.b,t),0,255), (Uint8)Clamp(Lerp(a.a,b.a,t),0,255) };
}

// ============================================================================
// AUDIO SYSTEM - Procedural Synth (no external files needed!)
// ============================================================================
// SDL3 audio callback fills a buffer with mathematically generated waveforms.
// We create square/triangle/sine/saw/noise waves for a chiptune feel.

const int AUDIO_SAMPLE_RATE = 44100;
const int MAX_VOICES = 16;

namespace Notes {
    const float C3 = 130.81f, D3 = 146.83f, E3 = 164.81f, F3 = 174.61f, G3 = 196.0f, A3 = 220.0f, B3 = 246.94f;
    const float C4 = 261.63f, D4 = 293.66f, E4 = 329.63f, F4 = 349.23f, G4 = 392.0f, A4 = 440.0f, B4 = 493.88f;
    const float C5 = 523.25f, D5 = 587.33f, E5 = 659.25f, G5 = 783.99f, A5 = 880.0f;
    const float REST = 0.0f;
}

enum class WaveType { SQUARE, TRIANGLE, SINE, NOISE, SAW };

struct SynthVoice {
    bool active = false;
    WaveType waveType = WaveType::SQUARE;
    float frequency = 440, phase = 0, volume = 0.3f, duration = 0, elapsed = 0;
    float attack = 0.01f, decay = 0.1f, pitchSlide = 0;

    float Sample() {
        if (!active) return 0;
        elapsed += 1.0f / AUDIO_SAMPLE_RATE;
        if (elapsed >= duration) { active = false; return 0; }
        frequency += pitchSlide / AUDIO_SAMPLE_RATE;
        if (frequency < 20) frequency = 20;
        phase += frequency / AUDIO_SAMPLE_RATE;
        if (phase >= 1.0f) phase -= 1.0f;
        float s = 0;
        switch (waveType) {
        case WaveType::SQUARE:   s = (phase < 0.5f) ? 1.0f : -1.0f; break;
        case WaveType::TRIANGLE: s = (phase < 0.5f) ? (4 * phase - 1) : (3 - 4 * phase); break;
        case WaveType::SINE:     s = std::sin(phase * 2 * PI); break;
        case WaveType::NOISE:    s = RandomFloat(-1, 1); break;
        case WaveType::SAW:      s = 2 * phase - 1; break;
        }
        float env = 1.0f;
        if (elapsed < attack) env = elapsed / attack;
        float tl = duration - elapsed;
        if (tl < decay) env *= tl / decay;
        return s * volume * env;
    }
};

struct MusicNote { float frequency, duration; };

struct AudioState {
    SynthVoice voices[MAX_VOICES];
    float masterVolume = 0.25f;
    std::vector<MusicNote> melody, bassline, arpeggio;
    int melodyIdx = 0, bassIdx = 0, arpIdx = 0;
    float melodyTimer = 0, bassTimer = 0, arpTimer = 0, bpm = 140;
    bool musicEnabled = true;

    float BeatDur() const { return 60.0f / bpm; }

    int FindFree() {
        for (int i = 0; i < MAX_VOICES; i++) if (!voices[i].active) return i;
        float oldest = 0; int oi = 0;
        for (int i = 0; i < MAX_VOICES; i++) if (voices[i].elapsed > oldest) { oldest = voices[i].elapsed; oi = i; }
        return oi;
    }

    void Play(float freq, float dur, WaveType w = WaveType::SQUARE, float vol = 0.15f, float slide = 0) {
        int i = FindFree(); auto& v = voices[i];
        v = { true, w, freq, 0, vol, dur, 0, 0.005f, dur * 0.3f, slide };
    }
    void PlayJump() { Play(400, 0.12f, WaveType::SQUARE, 0.10f, 800); }
    void PlayDoubleJump() { Play(600, 0.15f, WaveType::SQUARE, 0.10f, 1000); }
    void PlayShoot() { Play(200, 0.08f, WaveType::NOISE, 0.08f, -500); }
    void PlayHit() { Play(150, 0.15f, WaveType::SAW, 0.10f, -300); }
    void PlayExplosion() { Play(80, 0.3f, WaveType::NOISE, 0.12f, -60); }
    void PlayPickup() { Play(800, 0.1f, WaveType::SINE, 0.08f, 400); }
    void PlayBounce() { Play(300, 0.15f, WaveType::TRIANGLE, 0.12f, 600); }
    void PlayGrapple() { Play(500, 0.1f, WaveType::SAW, 0.08f, -200); }
    void PlayWallJump() { Play(500, 0.12f, WaveType::SQUARE, 0.10f, 600); }
    void PlayDeath() { Play(200, 0.5f, WaveType::SAW, 0.15f, -150); }
};

AudioState g_audio;

void AudioCallback(void* ud, SDL_AudioStream* stream, int additional, int total) {
    if (additional <= 0) return;
    int n = additional / sizeof(float);
    std::vector<float> buf(n, 0);
    AudioState* a = (AudioState*)ud;
    float bd = a->BeatDur();

    for (int i = 0; i < n; i++) {
        float dt = 1.0f / AUDIO_SAMPLE_RATE;
        if (a->musicEnabled) {
            // Melody
            a->melodyTimer -= dt;
            if (a->melodyTimer <= 0 && !a->melody.empty()) {
                auto& note = a->melody[a->melodyIdx % a->melody.size()];
                if (note.frequency > 0) {
                    int vi = a->FindFree(); auto& v = a->voices[vi];
                    v = { true,WaveType::SQUARE,note.frequency,0,0.06f,note.duration * bd * 0.9f,0,0.01f,
                       note.duration * bd * 0.4f,0 };
                }
                a->melodyTimer = note.duration * bd;
                a->melodyIdx++;
            }
            // Bass
            a->bassTimer -= dt;
            if (a->bassTimer <= 0 && !a->bassline.empty()) {
                auto& note = a->bassline[a->bassIdx % a->bassline.size()];
                if (note.frequency > 0) {
                    int vi = a->FindFree(); auto& v = a->voices[vi];
                    v = { true,WaveType::TRIANGLE,note.frequency,0,0.07f,note.duration * bd * 0.8f,0,0.01f,
                       note.duration * bd * 0.3f,0 };
                }
                a->bassTimer = note.duration * bd;
                a->bassIdx++;
            }
            // Arpeggio
            a->arpTimer -= dt;
            if (a->arpTimer <= 0 && !a->arpeggio.empty()) {
                auto& note = a->arpeggio[a->arpIdx % a->arpeggio.size()];
                if (note.frequency > 0) {
                    int vi = a->FindFree(); auto& v = a->voices[vi];
                    v = { true,WaveType::SINE,note.frequency,0,0.04f,note.duration * bd * 0.5f,0,0.005f,
                       note.duration * bd * 0.5f,0 };
                }
                a->arpTimer = note.duration * bd;
                a->arpIdx++;
            }
        }
        float mix = 0;
        for (int v = 0; v < MAX_VOICES; v++) mix += a->voices[v].Sample();
        buf[i] = std::tanh(mix * a->masterVolume);
    }
    SDL_PutAudioStreamData(stream, buf.data(), n * sizeof(float));
}

// ============================================================================
// CAMERA, PARTICLES, GAME OBJECTS
// ============================================================================

struct Camera {
    Vector2 position = { 0,0 };
    float smoothSpeed = 6, trauma = 0, traumaDecay = 2.5f, maxShake = 12;
    Vector2 shakeOffset = { 0,0 };

    void Update(Vector2 target, float dt) {
        float tx = target.x - WINDOW_WIDTH / 2.0f, ty = target.y - WINDOW_HEIGHT / 2.0f - 50;
        float t = Clamp(smoothSpeed * dt, 0, 1);
        position.x = Lerp(position.x, tx, t); position.y = Lerp(position.y, ty, t);
        position.x = Clamp(position.x, 0, WORLD_WIDTH - WINDOW_WIDTH);
        position.y = Clamp(position.y, 0, WORLD_HEIGHT - WINDOW_HEIGHT);
        if (trauma > 0) {
            trauma -= traumaDecay * dt; if (trauma < 0)trauma = 0;
            float s = trauma * trauma;
            shakeOffset = { RandomFloat(-1,1) * maxShake * s,RandomFloat(-1,1) * maxShake * s };
        }
        else shakeOffset = { 0,0 };
    }
    void AddTrauma(float a) { trauma = Clamp(trauma + a, 0, 1); }
    Vector2 W2S(Vector2 w) const { return { w.x - position.x + shakeOffset.x,w.y - position.y + shakeOffset.y }; }
};

struct Particle {
    Vector2 position, velocity; Color color;
    float lifetime, maxLifetime, size, drag = 0.98f;
    bool glow = false, gravity = false; float gravScale = 1;
};

struct ParticleSystem {
    std::vector<Particle> particles;
    void Emit(Vector2 p, Vector2 v, Color c, float lt, float sz, float dr = 0.98f, bool gl = false, bool gv = false, float gs = 1) {
        particles.push_back({ p,v,c,lt,lt,sz,dr,gl,gv,gs });
    }
    void Burst(Vector2 p, int n, float spd, Color c, float lt, float sz, float ba = 0, float sp = 2 * PI,
        float dr = 0.96f, bool gl = false, bool gv = false) {
        for (int i = 0; i < n; i++) {
            float a = ba - sp / 2 + RandomFloat(0, sp), s = spd * RandomFloat(0.3f, 1);
            Emit(p, { std::cos(a) * s,std::sin(a) * s }, c, lt * RandomFloat(0.5f, 1), sz * RandomFloat(0.5f, 1.5f), dr, gl, gv);
        }
    }
    void Update(float dt) {
        for (auto& p : particles) {
            if (p.gravity)p.velocity.y += GRAVITY * p.gravScale * dt;
            p.velocity.x *= p.drag; p.velocity.y *= p.drag;
            p.position += p.velocity * dt; p.lifetime -= dt;
        }
        particles.erase(std::remove_if(particles.begin(), particles.end(),
            [](const Particle& p) {return p.lifetime <= 0; }), particles.end());
    }
    void Render(SDL_Renderer* r, const Camera& cam) {
        for (auto& p : particles) {
            float lr = p.lifetime / p.maxLifetime;
            Uint8 a = (Uint8)(lr * p.color.a);
            Vector2 s = cam.W2S(p.position);
            if (s.x<-30 || s.x>WINDOW_WIDTH + 30 || s.y<-30 || s.y>WINDOW_HEIGHT + 30)continue;
            if (p.glow && p.size > 1) {
                SDL_SetRenderDrawColor(r, p.color.r, p.color.g, p.color.b, (Uint8)(a * 0.25f));
                float g = p.size * 3; SDL_FRect gr = { s.x - g,s.y - g,g * 2,g * 2 }; SDL_RenderFillRect(r, &gr);
            }
            SDL_SetRenderDrawColor(r, p.color.r, p.color.g, p.color.b, a);
            SDL_FRect rect = { s.x - p.size,s.y - p.size,p.size * 2,p.size * 2 }; SDL_RenderFillRect(r, &rect);
        }
    }
};

// Platform types
enum class PlatformType { GRASS, STONE, METAL, ICE, MOVING, CRUMBLING };
struct Platform {
    float x, y, w, h;
    PlatformType type = PlatformType::GRASS;
    float moveSpeed = 60, moveRange = 150, originalX = 0;
    bool movingRight = true;
    float crumbleTimer = 0, crumbleDuration = 0.8f;
    bool crumbleTriggered = false, crumbled = false;
    float respawnTimer = 0, respawnTime = 5;
};

// Jump pads
struct JumpPad {
    float x, y, w, h;
    float launchForce = -1000;
    float cooldown = 0;
    Color color = COL_LIME;
};

// Grappling hook
struct GrapplingHook {
    bool firing = false, attached = false;
    Vector2 position, velocity, anchor;
    float ropeLength = 0, maxRopeLength = HOOK_MAX_LENGTH, reelSpeed = 200;
    void Fire(Vector2 from, Vector2 dir) { firing = true; attached = false; position = from; velocity = dir.Normalized() * HOOK_SPEED; }
    void Detach() { firing = false; attached = false; }
};

// Decorations
enum class DecoType { GRASS_TUFT, MUSHROOM, CRYSTAL, FLOWER, HANGING_LIGHT };
struct Decoration { Vector2 position; DecoType type; Color color; float size = 1, swayPhase = 0; };

// Weather
struct RainDrop { Vector2 position, velocity; float length, alpha; };
struct WeatherSystem {
    bool raining = false; float rainIntensity = 0, rainTarget = 0;
    std::vector<RainDrop> drops;
    float wind = 0, windTarget = 0, lightningTimer = 0, lightningFlash = 0;
    bool lightningActive = false;
    float fogDensity = 0, fogTarget = 0, weatherTimer = 0, weatherCooldown = 15;

    void Update(float dt) {
        weatherTimer += dt;
        if (weatherTimer >= weatherCooldown) {
            weatherTimer = 0; weatherCooldown = RandomFloat(10, 25);
            float r = RandomFloat(0, 1);
            if (r < 0.3f) { rainTarget = 0; fogTarget = RandomFloat(0, 0.15f); }
            else if (r < 0.6f) { rainTarget = RandomFloat(0.2f, 0.5f); fogTarget = RandomFloat(0.05f, 0.2f); }
            else if (r < 0.85f) { rainTarget = RandomFloat(0.6f, 1); fogTarget = RandomFloat(0.1f, 0.3f); lightningActive = true; }
            else { rainTarget = RandomFloat(0, 0.2f); fogTarget = RandomFloat(0.3f, 0.5f); }
            windTarget = RandomFloat(-100, 100);
        }
        rainIntensity = Lerp(rainIntensity, rainTarget, dt * 0.5f);
        wind = Lerp(wind, windTarget, dt * 0.3f);
        fogDensity = Lerp(fogDensity, fogTarget, dt * 0.3f);
        raining = (rainIntensity > 0.05f);
        if (raining) {
            int n = (int)(rainIntensity * 15);
            for (int i = 0; i < n; i++) {
                float spd = RandomFloat(500, 800) * rainIntensity;
                drops.push_back({ {RandomFloat(-50,(float)WINDOW_WIDTH + 50),RandomFloat(-20,-5)},
                    {wind * 2,spd},RandomFloat(8,20) * rainIntensity,RandomFloat(0.2f,0.6f) * rainIntensity });
            }
        }
        for (auto& d : drops) d.position += d.velocity * dt;
        drops.erase(std::remove_if(drops.begin(), drops.end(),
            [](const RainDrop& d) {return d.position.y > WINDOW_HEIGHT + 20; }), drops.end());
        if (lightningActive && rainIntensity > 0.4f) {
            lightningTimer += dt;
            if (lightningTimer > RandomFloat(3, 8)) { lightningTimer = 0; lightningFlash = 1; }
        }
        else lightningActive = false;
        if (lightningFlash > 0) { lightningFlash -= dt * 4; if (lightningFlash < 0)lightningFlash = 0; }
    }
    void Render(SDL_Renderer* r) {
        for (auto& d : drops) {
            SDL_SetRenderDrawColor(r, 180, 200, 255, (Uint8)(d.alpha * 255));
            SDL_RenderLine(r, d.position.x, d.position.y, d.position.x - d.velocity.x * 0.02f, d.position.y - d.length);
        }
        if (lightningFlash > 0.01f) {
            SDL_SetRenderDrawColor(r, 255, 255, 255, (Uint8)(lightningFlash * 100));
            SDL_FRect fs = { 0,0,(float)WINDOW_WIDTH,(float)WINDOW_HEIGHT }; SDL_RenderFillRect(r, &fs);
        }
        if (fogDensity > 0.01f) {
            for (int i = 0; i < 3; i++) {
                float y = WINDOW_HEIGHT - 200 + i * 80;
                SDL_SetRenderDrawColor(r, 200, 210, 230, (Uint8)(fogDensity * 40 * (3 - i)));
                SDL_FRect fr = { 0,y,(float)WINDOW_WIDTH,WINDOW_HEIGHT - y }; SDL_RenderFillRect(r, &fr);
            }
        }
    }
};

// Bullet
struct Bullet {
    Vector2 position, velocity; float radius = 3, lifetime = 2; int damage = 10;
    Color color = COL_YELLOW; bool isPlayerBullet = true, hasGravity = false; float gravScale = 0.3f;
};

// Weapon
enum class WeaponType { PISTOL, SHOTGUN, RIFLE };
struct Weapon {
    WeaponType type = WeaponType::PISTOL;
    float fireRate = 0.25f, bulletSpeed = 1200, recoilForce = 120, spread = 0.03f, bulletSize = 3, screenShake = 0.1f;
    int damage = 15, pellets = 1; Color bulletColor = COL_YELLOW;
    const char* name = "Pistol"; int maxAmmo = -1, currentAmmo = -1;
    static Weapon Pistol() { Weapon w; w.name = "Pistol"; return w; }
    static Weapon Shotgun() {
        Weapon w; w.type = WeaponType::SHOTGUN; w.fireRate = 0.6f; w.bulletSpeed = 900; w.damage = 8;
        w.recoilForce = 300; w.spread = 0.3f; w.pellets = 7; w.bulletSize = 2.5f; w.bulletColor = COL_ORANGE;
        w.screenShake = 0.25f; w.name = "Shotgun"; w.maxAmmo = 30; w.currentAmmo = 30; return w;
    }
    static Weapon Rifle() {
        Weapon w; w.type = WeaponType::RIFLE; w.fireRate = 0.08f; w.bulletSpeed = 1500; w.damage = 7;
        w.recoilForce = 40; w.spread = 0.07f; w.bulletSize = 2; w.bulletColor = COL_CYAN;
        w.screenShake = 0.04f; w.name = "Rifle"; w.maxAmmo = 120; w.currentAmmo = 120; return w;
    }
};

// Enemy
enum class EnemyType { WALKER, FLYER, TURRET, JUMPER };
struct Enemy {
    Vector2 position, velocity = { 0,0 }; float radius = 14, speed = 120;
    int hp = 30, maxHp = 30, damage = 10; EnemyType type = EnemyType::WALKER;
    Color color = COL_RED; bool alive = true, onGround = false;
    float shootTimer = 0, shootInterval = 2, jumpTimer = 0, jumpCooldown = 2.5f;
    Vector2 knockbackVel = { 0,0 }; int facingDir = 1; float aiTimer = 0, patrolL = 0, patrolR = 0;

    static Enemy Walker(Vector2 p) {
        Enemy e; e.position = p; e.speed = RandomFloat(80, 150); e.hp = e.maxHp = 30;
        e.patrolL = p.x - 150; e.patrolR = p.x + 150; return e;
    }
    static Enemy Flyer(Vector2 p) {
        Enemy e; e.position = p; e.speed = 80; e.hp = e.maxHp = 20; e.damage = 8; e.radius = 12;
        e.type = EnemyType::FLYER; e.color = COL_PURPLE; return e;
    }
    static Enemy Turret(Vector2 p) {
        Enemy e; e.position = p; e.speed = 0; e.hp = e.maxHp = 50; e.damage = 5; e.radius = 16;
        e.type = EnemyType::TURRET; e.color = COL_ORANGE; e.shootInterval = 1.5f; return e;
    }
    static Enemy Jumper(Vector2 p) {
        Enemy e; e.position = p; e.speed = 100; e.hp = e.maxHp = 25; e.damage = 12; e.radius = 13;
        e.type = EnemyType::JUMPER; e.color = COL_MAGENTA; return e;
    }
};

enum class PickupType { HEALTH, AMMO, SCORE };
struct Pickup { Vector2 position; PickupType type; float radius = 10, lifetime = 20, bobPhase = 0; bool alive = true; };
struct FloatingText { Vector2 position; float vy = -70, lifetime = 0.8f, maxLifetime = 0.8f; int value; Color color; };

struct WaveSpawner {
    int wave = 0, remaining = 0, toSpawn = 0;
    float spawnTimer = 0, spawnInterval = 1.5f, breakTimer = 0, breakDuration = 3;
    bool inBreak = true;
    void Next() {
        wave++; toSpawn = 3 + wave * 2; remaining = toSpawn; spawnTimer = 0;
        spawnInterval = std::max(0.4f, 1.5f - wave * 0.08f); inBreak = false;
    }
};

// Player
struct Player {
    Vector2 position, velocity = { 0,0 }; float radius = 14;
    int hp = PLAYER_MAX_HP; bool alive = true; float iframeTimer = 0;
    bool onGround = false, wasOnGround = false; int jumpsLeft = 2;
    float coyoteTimer = 0, jumpBufferTimer = 0;
    bool touchWallL = false, touchWallR = false, wallSliding = false;
    int wallDir = 0;
    GrapplingHook hook;
    Weapon weapons[3]; int curWeapon = 0; float shootCD = 0;
    float gunAngle = 0, gunLength = 24;
    int score = 0, combo = 1, kills = 0; float comboTimer = 0, comboDecay = 3;
    int facingDir = 1; float squash = 1, squashTimer = 0;

    void Init() {
        position = { WORLD_WIDTH / 2,WORLD_HEIGHT / 2 }; velocity = { 0,0 };
        hp = PLAYER_MAX_HP; alive = true; iframeTimer = 0; onGround = false; jumpsLeft = 2;
        coyoteTimer = 0; jumpBufferTimer = 0; wallSliding = false; hook.Detach();
        weapons[0] = Weapon::Pistol(); weapons[1] = Weapon::Shotgun(); weapons[2] = Weapon::Rifle();
        curWeapon = 0; shootCD = 0; score = 0; combo = 1; comboTimer = 0; kills = 0; squash = 1;
    }
};

// ============================================================================
// DRAWING HELPERS
// ============================================================================
void DrawCircle(SDL_Renderer* r, float cx, float cy, float rad, int seg = 24) {
    float st = 2 * PI / seg;
    for (int i = 0; i < seg; i++) {
        float a1 = i * st, a2 = (i + 1) * st;
        SDL_RenderLine(r, cx + std::cos(a1) * rad, cy + std::sin(a1) * rad, cx + std::cos(a2) * rad, cy + std::sin(a2) * rad);
    }
}
void DrawFilledCircle(SDL_Renderer* r, float cx, float cy, float rad) {
    for (float dy = -rad; dy <= rad; dy += 1) {
        float dx = std::sqrt(rad * rad - dy * dy);
        SDL_RenderLine(r, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}
void DrawDigit(SDL_Renderer* r, int d, float x, float y, float sc = 1) {
    float w = 6 * sc, h = 10 * sc;
    bool s[10][7] = { {1,1,1,0,1,1,1},{0,0,1,0,0,1,0},{1,0,1,1,1,0,1},{1,0,1,1,0,1,1},
        {0,1,1,1,0,1,0},{1,1,0,1,0,1,1},{1,1,0,1,1,1,1},{1,0,1,0,0,1,0},{1,1,1,1,1,1,1},{1,1,1,1,0,1,1} };
    if (d < 0 || d>9)return;
    if (s[d][0])SDL_RenderLine(r, x, y, x + w, y);
    if (s[d][1])SDL_RenderLine(r, x, y, x, y + h / 2);
    if (s[d][2])SDL_RenderLine(r, x + w, y, x + w, y + h / 2);
    if (s[d][3])SDL_RenderLine(r, x, y + h / 2, x + w, y + h / 2);
    if (s[d][4])SDL_RenderLine(r, x, y + h / 2, x, y + h);
    if (s[d][5])SDL_RenderLine(r, x + w, y + h / 2, x + w, y + h);
    if (s[d][6])SDL_RenderLine(r, x, y + h, x + w, y + h);
}
void DrawNumber(SDL_Renderer* r, int n, float x, float y, float sc = 1) {
    if (n < 0)n = 0; std::string st = std::to_string(n);
    for (size_t i = 0; i < st.size(); i++)DrawDigit(r, st[i] - '0', x + i * 8 * sc, y, sc);
}
void DrawLetter(SDL_Renderer* r, char c, float x, float y, float sc = 1) {
    float w = 6 * sc, h = 10 * sc;
    switch (c) {
    case'W':SDL_RenderLine(r, x, y, x, y + h); SDL_RenderLine(r, x, y + h, x + w / 2, y + h * 0.7f);
        SDL_RenderLine(r, x + w / 2, y + h * 0.7f, x + w, y + h); SDL_RenderLine(r, x + w, y + h, x + w, y); break;
    case'A':SDL_RenderLine(r, x, y + h, x + w / 2, y); SDL_RenderLine(r, x + w / 2, y, x + w, y + h);
        SDL_RenderLine(r, x + w * 0.2f, y + h * 0.6f, x + w * 0.8f, y + h * 0.6f); break;
    case'V':SDL_RenderLine(r, x, y, x + w / 2, y + h); SDL_RenderLine(r, x + w / 2, y + h, x + w, y); break;
    case'E':SDL_RenderLine(r, x, y, x, y + h); SDL_RenderLine(r, x, y, x + w, y);
        SDL_RenderLine(r, x, y + h / 2, x + w * 0.7f, y + h / 2); SDL_RenderLine(r, x, y + h, x + w, y + h); break;
    case'S':SDL_RenderLine(r, x + w, y, x, y); SDL_RenderLine(r, x, y, x, y + h / 2); SDL_RenderLine(r, x, y + h / 2, x + w, y + h / 2);
        SDL_RenderLine(r, x + w, y + h / 2, x + w, y + h); SDL_RenderLine(r, x + w, y + h, x, y + h); break;
    case'C':SDL_RenderLine(r, x + w, y, x, y); SDL_RenderLine(r, x, y, x, y + h); SDL_RenderLine(r, x, y + h, x + w, y + h); break;
    case'O':SDL_RenderLine(r, x, y, x + w, y); SDL_RenderLine(r, x + w, y, x + w, y + h);
        SDL_RenderLine(r, x + w, y + h, x, y + h); SDL_RenderLine(r, x, y + h, x, y); break;
    case'R':SDL_RenderLine(r, x, y, x, y + h); SDL_RenderLine(r, x, y, x + w, y); SDL_RenderLine(r, x + w, y, x + w, y + h / 2);
        SDL_RenderLine(r, x + w, y + h / 2, x, y + h / 2); SDL_RenderLine(r, x + w * 0.3f, y + h / 2, x + w, y + h); break;
    case'H':SDL_RenderLine(r, x, y, x, y + h); SDL_RenderLine(r, x + w, y, x + w, y + h); SDL_RenderLine(r, x, y + h / 2, x + w, y + h / 2); break;
    case'P':SDL_RenderLine(r, x, y, x, y + h); SDL_RenderLine(r, x, y, x + w, y);
        SDL_RenderLine(r, x + w, y, x + w, y + h / 2); SDL_RenderLine(r, x + w, y + h / 2, x, y + h / 2); break;
    case'K':SDL_RenderLine(r, x, y, x, y + h); SDL_RenderLine(r, x + w, y, x, y + h / 2); SDL_RenderLine(r, x, y + h / 2, x + w, y + h); break;
    case'I':SDL_RenderLine(r, x + w / 2, y, x + w / 2, y + h); SDL_RenderLine(r, x, y, x + w, y); SDL_RenderLine(r, x, y + h, x + w, y + h); break;
    case'L':SDL_RenderLine(r, x, y, x, y + h); SDL_RenderLine(r, x, y + h, x + w, y + h); break;
    case'D':SDL_RenderLine(r, x, y, x, y + h); SDL_RenderLine(r, x, y, x + w * 0.7f, y);
        SDL_RenderLine(r, x + w * 0.7f, y, x + w, y + h * 0.3f); SDL_RenderLine(r, x + w, y + h * 0.3f, x + w, y + h * 0.7f);
        SDL_RenderLine(r, x + w, y + h * 0.7f, x + w * 0.7f, y + h); SDL_RenderLine(r, x + w * 0.7f, y + h, x, y + h); break;
    case'X':SDL_RenderLine(r, x, y, x + w, y + h); SDL_RenderLine(r, x + w, y, x, y + h); break;
    case'N':SDL_RenderLine(r, x, y + h, x, y); SDL_RenderLine(r, x, y, x + w, y + h); SDL_RenderLine(r, x + w, y + h, x + w, y); break;
    case'G':SDL_RenderLine(r, x + w, y, x, y); SDL_RenderLine(r, x, y, x, y + h); SDL_RenderLine(r, x, y + h, x + w, y + h);
        SDL_RenderLine(r, x + w, y + h, x + w, y + h / 2); SDL_RenderLine(r, x + w, y + h / 2, x + w * 0.5f, y + h / 2); break;
    case'U':SDL_RenderLine(r, x, y, x, y + h); SDL_RenderLine(r, x, y + h, x + w, y + h); SDL_RenderLine(r, x + w, y + h, x + w, y); break;
    case'T':SDL_RenderLine(r, x, y, x + w, y); SDL_RenderLine(r, x + w / 2, y, x + w / 2, y + h); break;
    case'M':SDL_RenderLine(r, x, y + h, x, y); SDL_RenderLine(r, x, y, x + w / 2, y + h * 0.4f);
        SDL_RenderLine(r, x + w / 2, y + h * 0.4f, x + w, y); SDL_RenderLine(r, x + w, y, x + w, y + h); break;
    case'F':SDL_RenderLine(r, x, y, x, y + h); SDL_RenderLine(r, x, y, x + w, y); SDL_RenderLine(r, x, y + h / 2, x + w * 0.7f, y + h / 2); break;
    default:break;
    }
}
void DrawString(SDL_Renderer* r, const char* s, float x, float y, float sc = 1) {
    float cw = 8 * sc;
    for (int i = 0; s[i]; i++) {
        if (s[i] >= '0' && s[i] <= '9')DrawDigit(r, s[i] - '0', x + i * cw, y, sc);
        else if (s[i] != ' ')DrawLetter(r, s[i], x + i * cw, y, sc);
    }
}
void DrawHealthBar(SDL_Renderer* r, const Camera& cam, Vector2 wp, float w, float yo, int cur, int mx) {
    Vector2 s = cam.W2S(wp); float bx = s.x - w / 2, by = s.y + yo, ratio = (float)cur / mx;
    SDL_SetRenderDrawColor(r, 30, 30, 30, 200);
    SDL_FRect bg = { bx - 1,by - 1,w + 2,6 }; SDL_RenderFillRect(r, &bg);
    SDL_SetRenderDrawColor(r, (Uint8)((1 - ratio) * 255), (Uint8)(ratio * 255), 40, 255);
    SDL_FRect fg = { bx,by,w * ratio,4 }; SDL_RenderFillRect(r, &fg);
}

// ============================================================================
// LEVEL GENERATION
// ============================================================================
void GenerateLevel(std::vector<Platform>& plats, std::vector<JumpPad>& pads,
    std::vector<Decoration>& decos, std::vector<Enemy>& enemies) {
    plats.clear(); pads.clear(); decos.clear(); enemies.clear();
    // Ground
    plats.push_back({ 0,WORLD_HEIGHT - 40,WORLD_WIDTH,60,PlatformType::GRASS });
    float sections = 12, sw = WORLD_WIDTH / sections;
    for (int sec = 0; sec < (int)sections; sec++) {
        float sx = sec * sw;
        int pc = RandomInt(2, 4);
        for (int p = 0; p < pc; p++) {
            float px = sx + RandomFloat(20, sw - 120), py = WORLD_HEIGHT - RandomFloat(120, WORLD_HEIGHT - 200);
            float pw = RandomFloat(80, 200), ph = RandomFloat(16, 30);
            float tr = RandomFloat(0, 1); PlatformType t;
            if (tr < 0.35f)t = PlatformType::GRASS; else if (tr < 0.55f)t = PlatformType::STONE;
            else if (tr < 0.7f)t = PlatformType::METAL; else if (tr < 0.8f)t = PlatformType::ICE;
            else if (tr < 0.9f)t = PlatformType::MOVING; else t = PlatformType::CRUMBLING;
            Platform pl; pl.x = px; pl.y = py; pl.w = pw; pl.h = ph; pl.type = t;
            if (t == PlatformType::MOVING) { pl.originalX = px; pl.moveSpeed = RandomFloat(30, 80); pl.moveRange = RandomFloat(80, 200); }
            plats.push_back(pl);
            // Decorations
            int dc = RandomInt(0, 3);
            for (int d = 0; d < dc; d++) {
                Decoration dec; dec.position = { px + RandomFloat(10,pw - 10),py - 5 }; dec.swayPhase = RandomFloat(0, 2 * PI);
                float dr = RandomFloat(0, 1);
                if (dr < 0.3f) { dec.type = DecoType::GRASS_TUFT; dec.color = { (Uint8)RandomInt(60,120),(Uint8)RandomInt(180,255),(Uint8)RandomInt(40,100),255 }; }
                else if (dr < 0.5f) { dec.type = DecoType::MUSHROOM; Color cs[] = { COL_RED,COL_PURPLE,COL_ORANGE,COL_PINK }; dec.color = cs[RandomInt(0, 3)]; }
                else if (dr < 0.65f) { dec.type = DecoType::CRYSTAL; Color cs[] = { COL_CYAN,COL_PURPLE,COL_PINK,COL_LIME }; dec.color = cs[RandomInt(0, 3)]; }
                else if (dr < 0.8f) { dec.type = DecoType::FLOWER; Color cs[] = { COL_PINK,COL_YELLOW,COL_CORAL,COL_MAGENTA }; dec.color = cs[RandomInt(0, 3)]; }
                else { dec.type = DecoType::HANGING_LIGHT; dec.color = COL_GOLD; dec.position.y = py + ph + 5; }
                dec.size = RandomFloat(0.7f, 1.3f); decos.push_back(dec);
            }
            // Jump pads
            if (RandomFloat(0, 1) < 0.15f) {
                JumpPad jp; jp.x = px + pw / 2 - 15; jp.y = py - 12; jp.w = 30; jp.h = 12;
                jp.launchForce = RandomFloat(-1100, -850);
                Color cs[] = { COL_LIME,COL_CYAN,COL_YELLOW,COL_MAGENTA }; jp.color = cs[RandomInt(0, 3)];
                pads.push_back(jp);
            }
            // Enemies
            if (RandomFloat(0, 1) < 0.25f && p > 0) {
                float ex = px + pw / 2, ey = py - 20; float er = RandomFloat(0, 1);
                if (er < 0.35f)enemies.push_back(Enemy::Walker({ ex,ey }));
                else if (er < 0.55f)enemies.push_back(Enemy::Flyer({ ex,ey - 40 }));
                else if (er < 0.75f)enemies.push_back(Enemy::Turret({ ex,ey }));
                else enemies.push_back(Enemy::Jumper({ ex,ey }));
            }
        }
    }
    // Wall columns
    for (int i = 0; i < 8; i++) {
        float wx = RandomFloat(200, WORLD_WIDTH - 200), wy = WORLD_HEIGHT - RandomFloat(200, 600);
        plats.push_back({ wx,wy,25,RandomFloat(150,400),PlatformType::STONE });
    }
}
Uint64 lastTime = SDL_GetTicks(); float deltaTime = 0, gameTime = 0, wallSlidePartTimer = 0;
bool running = true; SDL_Event event;

while (running) {
    Uint64 ct = SDL_GetTicks(); deltaTime = (ct - lastTime) / 1000.0f; lastTime = ct;
    if (deltaTime > 0.05f)deltaTime = 0.05f; gameTime += deltaTime;

    // === EVENTS ===
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT)running = false;
        if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
            auto k = event.key.scancode;
            if (k == SDL_SCANCODE_ESCAPE)running = false;
            if (k == SDL_SCANCODE_R && !player.alive) {
                player.Init(); enemies.clear(); bullets.clear(); pickups.clear();
                floatTexts.clear(); particles.particles.clear(); spawner = WaveSpawner();
                GenerateLevel(platforms, jumpPads, decorations, enemies);
                spawner.remaining = (int)enemies.size();
            }
            if (player.alive) {
                if (k == SDL_SCANCODE_1)player.curWeapon = 0;
                if (k == SDL_SCANCODE_2)player.curWeapon = 1;
                if (k == SDL_SCANCODE_3)player.curWeapon = 2;
                if (k == SDL_SCANCODE_SPACE || k == SDL_SCANCODE_W || k == SDL_SCANCODE_UP)
                    player.jumpBufferTimer = JUMP_BUFFER_TIME;
            }
        }
        // Variable jump height: release = cut velocity
        if (event.type == SDL_EVENT_KEY_UP && player.alive) {
            auto k = event.key.scancode;
            if ((k == SDL_SCANCODE_SPACE || k == SDL_SCANCODE_W || k == SDL_SCANCODE_UP) && player.velocity.y < 0)
                player.velocity.y *= JUMP_CUT_MULTIPLIER;
        }
        // Shoot
        if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && player.alive) {
            if (event.button.button == SDL_BUTTON_LEFT && player.shootCD <= 0) {
                Weapon& w = player.weapons[player.curWeapon];
                if (w.currentAmmo != 0) {
                    player.shootCD = w.fireRate; if (w.currentAmmo > 0)w.currentAmmo--;
                    g_audio.PlayShoot();
                    for (int i = 0; i < w.pellets; i++) {
                        float sp = RandomFloat(-w.spread, w.spread), a = player.gunAngle + sp;
                        Vector2 mp = player.position + Vector2{ std::cos(player.gunAngle) * player.gunLength,
                            std::sin(player.gunAngle) * player.gunLength };
                        Bullet b; b.position = mp; b.velocity = { std::cos(a) * w.bulletSpeed,std::sin(a) * w.bulletSpeed };
                        b.damage = w.damage; b.radius = w.bulletSize; b.color = w.bulletColor; b.isPlayerBullet = true;
                        b.hasGravity = (w.type == WeaponType::SHOTGUN); bullets.push_back(b);
                    }
                    player.velocity.x += -std::cos(player.gunAngle) * w.recoilForce;
                    player.velocity.y += -std::sin(player.gunAngle) * w.recoilForce;
                    Vector2 mp = player.position + Vector2{ std::cos(player.gunAngle) * player.gunLength,
                        std::sin(player.gunAngle) * player.gunLength };
                    particles.Burst(mp, 6 * w.pellets, 250, COL_YELLOW, 0.15f, 3, player.gunAngle, PI * 0.4f, 0.9f, true);
                    camera.AddTrauma(w.screenShake);
                }
            }
            // Grappling hook
            if (event.button.button == SDL_BUTTON_RIGHT && !player.hook.attached && !player.hook.firing) {
                float mx, my; SDL_GetMouseState(&mx, &my);
                float wmx = mx + camera.position.x - camera.shakeOffset.x;
                float wmy = my + camera.position.y - camera.shakeOffset.y;
                player.hook.Fire(player.position, { wmx - player.position.x,wmy - player.position.y });
                g_audio.PlayGrapple();
            }
        }
        if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_RIGHT)
            player.hook.Detach();
    }

    // === CONTINUOUS INPUT ===
    if (player.alive) {
        const bool* ks = SDL_GetKeyboardState(nullptr);
        float mi = 0;
        if (ks[SDL_SCANCODE_A] || ks[SDL_SCANCODE_LEFT])mi -= 1;
        if (ks[SDL_SCANCODE_D] || ks[SDL_SCANCODE_RIGHT])mi += 1;
        if (mi != 0)player.facingDir = (mi > 0) ? 1 : -1;
        float fric = player.onGround ? PLAYER_FRICTION_GROUND : PLAYER_FRICTION_AIR;
        player.velocity.x += mi * PLAYER_MOVE_SPEED * deltaTime;
        player.velocity.x *= fric;

        // Rifle auto-fire
        float mx, my; Uint32 mb = SDL_GetMouseState(&mx, &my);
        if ((mb & SDL_BUTTON_LMASK) && player.shootCD <= 0) {
            Weapon& w = player.weapons[player.curWeapon];
            if (w.type == WeaponType::RIFLE && w.currentAmmo != 0) {
                player.shootCD = w.fireRate; if (w.currentAmmo > 0)w.currentAmmo--;
                float a = player.gunAngle + RandomFloat(-w.spread, w.spread);
                Vector2 mp = player.position + Vector2{ std::cos(player.gunAngle) * player.gunLength,
                    std::sin(player.gunAngle) * player.gunLength };
                Bullet b; b.position = mp; b.velocity = { std::cos(a) * w.bulletSpeed,std::sin(a) * w.bulletSpeed };
                b.damage = w.damage; b.radius = w.bulletSize; b.color = w.bulletColor; b.isPlayerBullet = true;
                bullets.push_back(b);
                player.velocity.x += -std::cos(player.gunAngle) * w.recoilForce * 0.2f;
                player.velocity.y += -std::sin(player.gunAngle) * w.recoilForce * 0.2f;
                camera.AddTrauma(w.screenShake * 0.4f);
            }
        }
        float wmx = mx + camera.position.x - camera.shakeOffset.x;
        float wmy = my + camera.position.y - camera.shakeOffset.y;
        player.gunAngle = std::atan2(wmy - player.position.y, wmx - player.position.x);
    }

    // === PLAYER PHYSICS ===
    if (player.alive) {
        // Gravity (with wall slide limiting)
        if (!player.hook.attached) {
            if (player.wallSliding) {
                player.velocity.y += GRAVITY * deltaTime;
                if (player.velocity.y > WALL_SLIDE_SPEED)player.velocity.y = WALL_SLIDE_SPEED;
            }
            else {
                player.velocity.y += GRAVITY * deltaTime;
                if (player.velocity.y > MAX_FALL_SPEED)player.velocity.y = MAX_FALL_SPEED;
            }
        }

        // Grappling hook
        if (player.hook.firing) {
            player.hook.position += player.hook.velocity * deltaTime;
            for (auto& pl : platforms) {
                if (pl.crumbled)continue;
                if (player.hook.position.x >= pl.x && player.hook.position.x <= pl.x + pl.w &&
                    player.hook.position.y >= pl.y && player.hook.position.y <= pl.y + pl.h) {
                    player.hook.attached = true; player.hook.firing = false;
                    player.hook.anchor = player.hook.position;
                    player.hook.ropeLength = (player.position - player.hook.anchor).Length();
                    if (player.hook.ropeLength > player.hook.maxRopeLength)
                        player.hook.ropeLength = player.hook.maxRopeLength;
                    particles.Burst(player.hook.anchor, 8, 150, COL_GOLD, 0.3f, 2, 0, 2 * PI, 0.9f, true);
                    break;
                }
            }
            if ((player.hook.position - player.position).Length() > HOOK_MAX_LENGTH)player.hook.Detach();
        }
        if (player.hook.attached) {
            Vector2 toA = player.hook.anchor - player.position;
            float dist = toA.Length(); Vector2 dir = toA.Normalized();
            player.hook.ropeLength -= player.hook.reelSpeed * deltaTime;
            if (player.hook.ropeLength < 40)player.hook.ropeLength = 40;
            if (dist > player.hook.ropeLength) {
                player.position = player.hook.anchor - dir * player.hook.ropeLength;
                float dot = player.velocity.Dot(dir);
                if (dot < 0)player.velocity = player.velocity - dir * dot;
                player.velocity += dir * HOOK_PULL_FORCE * deltaTime;
            }
            player.velocity = player.velocity * HOOK_SWING_DAMPING;
        }

        // Jump (with coyote time + jump buffer)
        if (player.onGround) { player.coyoteTimer = COYOTE_TIME; player.jumpsLeft = 2; }
        else player.coyoteTimer -= deltaTime;

        if (player.jumpBufferTimer > 0) {
            player.jumpBufferTimer -= deltaTime;
            bool canJump = false, isWall = false;
            if (player.coyoteTimer > 0 && player.jumpsLeft >= 2)canJump = true;
            else if (player.wallSliding) { canJump = true; isWall = true; }
            else if (player.jumpsLeft > 0)canJump = true;

            if (canJump) {
                player.jumpBufferTimer = 0;
                if (isWall) {
                    player.velocity.y = WALL_JUMP_FORCE_Y;
                    player.velocity.x = -player.wallDir * WALL_JUMP_FORCE_X;
                    player.wallSliding = false; player.jumpsLeft = 1; g_audio.PlayWallJump();
                    Vector2 wp = player.position + Vector2{ (float)player.wallDir * player.radius,0 };
                    particles.Burst(wp, 10, 200, COL_WHITE, 0.3f, 3, -player.wallDir * PI / 2, PI * 0.6f, 0.93f, false, true);
                }
                else if (player.coyoteTimer > 0 && player.jumpsLeft >= 2) {
                    player.velocity.y = JUMP_FORCE; player.coyoteTimer = 0; player.jumpsLeft = 1;
                    g_audio.PlayJump();
                    particles.Burst(player.position + Vector2{ 0,player.radius }, 6, 100,
                        { 180,180,180,200 }, 0.3f, 3, -PI / 2, PI, 0.9f, false, true);
                }
                else {
                    player.velocity.y = DOUBLE_JUMP_FORCE; player.jumpsLeft = 0; g_audio.PlayDoubleJump();
                    particles.Burst(player.position, 16, 180, COL_CYAN, 0.35f, 2.5f, 0, 2 * PI, 0.92f, true);
                }
                player.squash = 0.7f; player.squashTimer = 0.15f; player.hook.Detach();
            }
        }

        // Position update
        player.position += player.velocity * deltaTime;

        // Platform collision
        player.wasOnGround = player.onGround; player.onGround = false;
        player.touchWallL = false; player.touchWallR = false;
        for (auto& pl : platforms) {
            if (pl.crumbled)continue;
            float pL = player.position.x - player.radius, pR = player.position.x + player.radius;
            float pT = player.position.y - player.radius, pB = player.position.y + player.radius;
            if (pR > pl.x && pL<pl.x + pl.w && pB>pl.y && pT < pl.y + pl.h) {
                float oL = pR - pl.x, oR = (pl.x + pl.w) - pL, oT = pB - pl.y, oB = (pl.y + pl.h) - pT;
                float mn = std::min({ oL,oR,oT,oB });
                if (mn == oT && player.velocity.y >= 0) {
                    player.position.y = pl.y - player.radius; player.velocity.y = 0; player.onGround = true;
                    if (!player.wasOnGround) {
                        player.squash = 1.4f; player.squashTimer = 0.12f;
                        particles.Burst(player.position + Vector2{ 0,player.radius }, 8, 80,
                            { 180,180,180,200 }, 0.25f, 2.5f, -PI / 2, PI, 0.9f, false, true);
                    }
                    if (pl.type == PlatformType::CRUMBLING && !pl.crumbleTriggered) { pl.crumbleTriggered = true; pl.crumbleTimer = 0; }
                    if (pl.type == PlatformType::MOVING) { float pv = pl.movingRight ? pl.moveSpeed : -pl.moveSpeed; player.position.x += pv * deltaTime; }
                    if (pl.type == PlatformType::ICE)player.velocity.x *= 0.97f;
                }
                else if (mn == oB && player.velocity.y < 0) {
                    player.position.y = pl.y + pl.h + player.radius; player.velocity.y = 0;
                }
                else if (mn == oL) {
                    player.position.x = pl.x - player.radius; player.touchWallR = true; player.wallDir = 1;
                    if (player.velocity.x > 0)player.velocity.x = 0;
                }
                else if (mn == oR) {
                    player.position.x = pl.x + pl.w + player.radius; player.touchWallL = true; player.wallDir = -1;
                    if (player.velocity.x < 0)player.velocity.x = 0;
                }
            }
        }

        // Wall sliding
        const bool* ks2 = SDL_GetKeyboardState(nullptr);
        bool hL = ks2[SDL_SCANCODE_A] || ks2[SDL_SCANCODE_LEFT];
        bool hR = ks2[SDL_SCANCODE_D] || ks2[SDL_SCANCODE_RIGHT];
        player.wallSliding = false;
        if (!player.onGround && player.velocity.y > 0) {
            if ((player.touchWallL && hL) || (player.touchWallR && hR)) {
                player.wallSliding = true; player.jumpsLeft = 1;
            }
        }
        if (player.wallSliding) {
            wallSlidePartTimer += deltaTime;
            if (wallSlidePartTimer > 0.05f) {
                wallSlidePartTimer = 0;
                Vector2 wp = player.position + Vector2{ (float)player.wallDir * player.radius,RandomFloat(-5,5) };
                particles.Emit(wp, { RandomFloat(-20,20),RandomFloat(-40,-10) }, { 200,200,200,150 }, 0.3f, 2, 0.95f, false, true, 0.3f);
            }
        }

        // Jump pads
        for (auto& jp : jumpPads) {
            if (jp.cooldown > 0) { jp.cooldown -= deltaTime; continue; }
            if (player.position.x + player.radius > jp.x && player.position.x - player.radius<jp.x + jp.w &&
                player.position.y + player.radius>jp.y && player.position.y - player.radius < jp.y + jp.h &&
                player.velocity.y >= 0) {
                player.velocity.y = jp.launchForce; player.jumpsLeft = 2; player.onGround = false;
                jp.cooldown = 0.3f; g_audio.PlayBounce(); camera.AddTrauma(0.15f);
                particles.Burst({ jp.x + jp.w / 2,jp.y }, 15, 250, jp.color, 0.4f, 3, -PI / 2, PI * 0.7f, 0.93f, true, true);
                player.squash = 0.6f; player.squashTimer = 0.2f;
            }
        }

        // World bounds
        player.position.x = Clamp(player.position.x, player.radius, WORLD_WIDTH - player.radius);
        if (player.position.y > WORLD_HEIGHT + 100) { player.hp = 0; player.alive = false; g_audio.PlayDeath(); }

        // Timers
        if (player.shootCD > 0)player.shootCD -= deltaTime;
        if (player.iframeTimer > 0)player.iframeTimer -= deltaTime;
        if (player.squashTimer > 0) { player.squashTimer -= deltaTime; player.squash = Lerp(player.squash, 1, deltaTime * 12); }
        else player.squash = Lerp(player.squash, 1, deltaTime * 8);
        if (player.comboTimer > 0)player.comboTimer -= deltaTime;
        else if (player.combo > 1)player.combo = 1;
    }

    // === UPDATE PLATFORMS ===
    for (auto& pl : platforms) {
        if (pl.type == PlatformType::MOVING) {
            if (pl.movingRight) { pl.x += pl.moveSpeed * deltaTime; if (pl.x > pl.originalX + pl.moveRange)pl.movingRight = false; }
            else { pl.x -= pl.moveSpeed * deltaTime; if (pl.x < pl.originalX - pl.moveRange)pl.movingRight = true; }
        }
        if (pl.type == PlatformType::CRUMBLING && pl.crumbleTriggered && !pl.crumbled) {
            pl.crumbleTimer += deltaTime;
            if (pl.crumbleTimer >= pl.crumbleDuration) {
                pl.crumbled = true; pl.respawnTimer = 0;
                particles.Burst({ pl.x + pl.w / 2,pl.y + pl.h / 2 }, 15, 120, { 160,140,100,255 }, 0.5f, 4, 0, 2 * PI, 0.93f, false, true);
            }
        }
        if (pl.crumbled) { pl.respawnTimer += deltaTime; if (pl.respawnTimer >= pl.respawnTime) { pl.crumbled = false; pl.crumbleTriggered = false; } }
    }

    // === BULLETS ===
    for (auto& b : bullets) {
        if (b.hasGravity)b.velocity.y += GRAVITY * b.gravScale * deltaTime;
        b.position += b.velocity * deltaTime; b.lifetime -= deltaTime;
        if (RandomFloat(0, 1) < 0.4f)particles.Emit(b.position, { RandomFloat(-15,15),RandomFloat(-15,15) }, b.color, 0.12f, 1.5f, 0.95f);
        for (auto& pl : platforms) {
            if (pl.crumbled)continue;
            if (b.position.x >= pl.x && b.position.x <= pl.x + pl.w && b.position.y >= pl.y && b.position.y <= pl.y + pl.h) {
                b.lifetime = 0; particles.Burst(b.position, 4, 100, COL_YELLOW, 0.2f, 2); break;
            }
        }
    }
    bullets.erase(std::remove_if(bullets.begin(), bullets.end(),
        [](const Bullet& b) {return b.lifetime <= 0 || b.position.y > WORLD_HEIGHT + 50; }), bullets.end());

    // Bullet vs Enemy
    for (auto& b : bullets) {
        if (!b.isPlayerBullet)continue;
        for (auto& e : enemies) {
            if (!e.alive)continue;
            float d = (b.position - e.position).LengthSquared();
            if (d < (b.radius + e.radius) * (b.radius + e.radius)) {
                e.hp -= b.damage; b.lifetime = 0;
                e.knockbackVel += b.velocity.Normalized() * ENEMY_KNOCKBACK;
                g_audio.PlayHit();
                float ia = std::atan2(b.velocity.y, b.velocity.x);
                particles.Burst(b.position, 6, 200, { 255,200,100,255 }, 0.3f, 2, ia, PI * 0.5f, 0.94f);
                particles.Burst(b.position, 3, 80, e.color, 0.3f, 3, ia + PI, PI * 0.5f, 0.92f, false, true);
                FloatingText ft; ft.position = e.position + Vector2{ RandomFloat(-8,8),-e.radius - 5 };
                ft.value = b.damage; ft.color = COL_WHITE; floatTexts.push_back(ft);
                if (e.hp <= 0) {
                    e.alive = false; spawner.remaining--; g_audio.PlayExplosion();
                    particles.Burst(e.position, 20, 220, e.color, 0.5f, 4, 0, 2 * PI, 0.93f, true, true);
                    particles.Burst(e.position, 10, 150, COL_YELLOW, 0.3f, 2, 0, 2 * PI, 0.9f, true);
                    int base; switch (e.type) {
                    case EnemyType::WALKER:base = 100; break; case EnemyType::FLYER:base = 150; break;
                    case EnemyType::TURRET:base = 200; break; default:base = 175;
                    }
                    int pts = base * player.combo; player.score += pts; player.kills++;
                    player.combo = std::min(player.combo + 1, 10); player.comboTimer = player.comboDecay;
                    FloatingText sf; sf.position = e.position + Vector2{ 0,-e.radius - 15 };
                    sf.value = pts; sf.color = COL_GOLD; sf.maxLifetime = 1; sf.lifetime = 1; floatTexts.push_back(sf);
                    if (RandomFloat(0, 1) < 0.35f) {
                        Pickup pk; pk.position = e.position; pk.bobPhase = RandomFloat(0, 2 * PI);
                        float r = RandomFloat(0, 1); pk.type = (r < 0.4f) ? PickupType::HEALTH : (r < 0.7f) ? PickupType::AMMO : PickupType::SCORE;
                        pickups.push_back(pk);
                    }
                    camera.AddTrauma(0.15f);
                }
                break;
            }
        }
    }
    enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const Enemy& e) {return!e.alive; }), enemies.end());

    // === ENEMY AI ===
    for (auto& e : enemies) {
        Vector2 toP = player.position - e.position; float distP = toP.Length(); Vector2 dirP = toP.Normalized();
        switch (e.type) {
        case EnemyType::WALKER:
            if (distP < 300) { e.velocity.x = dirP.x * e.speed * 1.5f; e.facingDir = (dirP.x > 0) ? 1 : -1; }
            else {
                e.aiTimer += deltaTime; if (e.position.x > e.patrolR || e.aiTimer > 3) { e.facingDir = -1; e.aiTimer = 0; }
                if (e.position.x < e.patrolL) { e.facingDir = 1; e.aiTimer = 0; }e.velocity.x = e.facingDir * e.speed;
            }
            e.velocity.y += GRAVITY * deltaTime; if (e.velocity.y > MAX_FALL_SPEED)e.velocity.y = MAX_FALL_SPEED; break;
        case EnemyType::FLYER:
            e.velocity = dirP * e.speed; e.velocity.y += std::sin(gameTime * 3 + e.position.x * 0.01f) * 100 * deltaTime; break;
        case EnemyType::TURRET:
            e.velocity = { 0,0 }; e.velocity.y += GRAVITY * deltaTime;
            e.shootTimer += deltaTime;
            if (e.shootTimer >= e.shootInterval && distP < 500) {
                e.shootTimer = 0;
                float ang = std::atan2(toP.y, toP.x) + RandomFloat(-0.1f, 0.1f);
                Bullet b; b.position = e.position; b.velocity = { std::cos(ang) * 500,std::sin(ang) * 500 };
                b.damage = 8; b.radius = 4; b.color = COL_ORANGE; b.isPlayerBullet = false; b.lifetime = 3;
                bullets.push_back(b); particles.Burst(e.position, 4, 120, COL_ORANGE, 0.2f, 2, ang, PI * 0.3f);
            }break;
        case EnemyType::JUMPER:
            e.velocity.x = dirP.x * e.speed * 0.5f; e.velocity.y += GRAVITY * deltaTime;
            e.jumpTimer += deltaTime;
            if (e.onGround && e.jumpTimer >= e.jumpCooldown && distP < 400) {
                e.velocity.y = -500; e.velocity.x = dirP.x * 300; e.jumpTimer = 0;
            }break;
        }
        e.velocity += e.knockbackVel; e.knockbackVel = e.knockbackVel * 0.85f;
        e.position += e.velocity * deltaTime;
        e.onGround = false;
        for (auto& pl : platforms) {
            if (pl.crumbled)continue;
            if (e.position.x + e.radius > pl.x && e.position.x - e.radius<pl.x + pl.w &&
                e.position.y + e.radius>pl.y && e.position.y + e.radius < pl.y + pl.h + 10 && e.velocity.y >= 0) {
                e.position.y = pl.y - e.radius; e.velocity.y = 0; e.onGround = true;
            }
        }
        e.position.x = Clamp(e.position.x, e.radius, WORLD_WIDTH - e.radius);
        if (e.position.y > WORLD_HEIGHT + 50) { e.alive = false; spawner.remaining--; }
        // Contact damage
        if (player.alive && player.iframeTimer <= 0) {
            float d2 = (player.position - e.position).LengthSquared();
            if (d2 < (player.radius + e.radius) * (player.radius + e.radius)) {
                player.hp -= e.damage; player.iframeTimer = IFRAMES_DURATION;
                Vector2 kd = (player.position - e.position).Normalized();
                player.velocity += kd * 400; player.velocity.y = std::min(player.velocity.y, -200.0f);
                g_audio.PlayHit(); particles.Burst(player.position, 8, 180, COL_RED, 0.4f, 3); camera.AddTrauma(0.25f);
                FloatingText ft; ft.position = player.position + Vector2{ 0,-20 }; ft.value = e.damage; ft.color = COL_RED; floatTexts.push_back(ft);
                if (player.hp <= 0) {
                    player.hp = 0; player.alive = false; g_audio.PlayDeath();
                    particles.Burst(player.position, 35, 280, COL_BLUE, 0.7f, 5, 0, 2 * PI, 0.93f, true, true); camera.AddTrauma(0.7f);
                }
            }
        }
        // Enemy bullets vs player
        for (auto& b : bullets) {
            if (b.isPlayerBullet || !player.alive || player.iframeTimer > 0)continue;
            float d2 = (b.position - player.position).LengthSquared();
            if (d2 < (b.radius + player.radius) * (b.radius + player.radius)) {
                player.hp -= b.damage; player.iframeTimer = IFRAMES_DURATION; b.lifetime = 0;
                g_audio.PlayHit(); camera.AddTrauma(0.2f);
                if (player.hp <= 0) { player.hp = 0; player.alive = false; g_audio.PlayDeath(); }
            }
        }
    }

    // === WAVE SPAWNER ===
    if (player.alive) {
        if (spawner.inBreak) {
            spawner.breakTimer += deltaTime;
            if (spawner.breakTimer >= spawner.breakDuration) { spawner.breakTimer = 0; spawner.Next(); }
        }
        else {
            if (spawner.remaining <= 0 && spawner.toSpawn <= 0) { spawner.inBreak = true; spawner.breakTimer = 0; }
            if (spawner.toSpawn > 0) {
                spawner.spawnTimer += deltaTime;
                if (spawner.spawnTimer >= spawner.spawnInterval) {
                    spawner.spawnTimer = 0; spawner.toSpawn--;
                    if (platforms.size() > 1) {
                        int pi = RandomInt(1, (int)platforms.size() - 1); auto& sp = platforms[pi];
                        if (!sp.crumbled) {
                            Vector2 pos = { sp.x + sp.w / 2,sp.y - 20 }; float r = RandomFloat(0, 1);
                            if (r < 0.3f)enemies.push_back(Enemy::Walker(pos));
                            else if (r < 0.5f)enemies.push_back(Enemy::Flyer(pos));
                            else if (r < 0.7f)enemies.push_back(Enemy::Turret(pos));
                            else enemies.push_back(Enemy::Jumper(pos));
                            particles.Burst(pos, 8, 100, COL_RED, 0.4f, 3);
                        }
                    }
                }
            }
        }
    }

    // === PICKUPS ===
    for (auto& pk : pickups) {
        pk.lifetime -= deltaTime; pk.bobPhase += deltaTime * 3; pk.position.y += 50 * deltaTime;
        for (auto& pl : platforms) {
            if (!pl.crumbled && pk.position.x > pl.x && pk.position.x<pl.x + pl.w &&
                pk.position.y + pk.radius>pl.y && pk.position.y + pk.radius < pl.y + 20)pk.position.y = pl.y - pk.radius;
        }
        if (pk.lifetime <= 0) { pk.alive = false; continue; }
        if (player.alive) {
            float d = (player.position - pk.position).LengthSquared();
            if (d < (player.radius + pk.radius) * (player.radius + pk.radius)) {
                pk.alive = false; g_audio.PlayPickup();
                switch (pk.type) {
                case PickupType::HEALTH:player.hp = std::min(player.hp + 25, PLAYER_MAX_HP);
                    particles.Burst(pk.position, 8, 100, COL_GREEN, 0.4f, 3); break;
                case PickupType::AMMO:for (int i = 0; i < 3; i++)if (player.weapons[i].maxAmmo > 0)
                    player.weapons[i].currentAmmo = std::min(player.weapons[i].currentAmmo + player.weapons[i].maxAmmo / 3,
                        player.weapons[i].maxAmmo); particles.Burst(pk.position, 8, 100, COL_CYAN, 0.4f, 3); break;
                case PickupType::SCORE:player.score += 50 * player.combo;
                    particles.Burst(pk.position, 8, 100, COL_GOLD, 0.4f, 3); break;
                }
            }
        }
    }
    pickups.erase(std::remove_if(pickups.begin(), pickups.end(), [](const Pickup& p) {return!p.alive; }), pickups.end());

    for (auto& ft : floatTexts) { ft.position.y += ft.vy * deltaTime; ft.lifetime -= deltaTime; }
    floatTexts.erase(std::remove_if(floatTexts.begin(), floatTexts.end(),
        [](const FloatingText& f) {return f.lifetime <= 0; }), floatTexts.end());

    particles.Update(deltaTime); camera.Update(player.position, deltaTime); weather.Update(deltaTime);

    // === RENDERING ===
    // Gradient sky
    {float cycle = std::sin(gameTime * 0.05f) * 0.5f + 0.5f;
    Color st = LerpColor({ 15,10,40,255 }, { 40,60,120,255 }, cycle);
    Color sb = LerpColor({ 30,20,50,255 }, { 80,40,100,255 }, cycle);
    for (int y = 0; y < WINDOW_HEIGHT; y += 4) {
        float t = (float)y / WINDOW_HEIGHT; Color c = LerpColor(st, sb, t);
        SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, 255);
        SDL_FRect ln = { 0,(float)y,(float)WINDOW_WIDTH,4 }; SDL_RenderFillRect(renderer, &ln);
    }}

    // Stars
    for (auto& s : stars) {
        float tw = (std::sin(gameTime * s.twinkle + s.x) + 1) * 0.5f;
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, (Uint8)(s.bri * tw * 255));
        SDL_FRect sr = { s.x,s.y,2,2 }; SDL_RenderFillRect(renderer, &sr);
    }

    // Parallax
    for (auto& l : bgLayers) {
        SDL_SetRenderDrawColor(renderer, l.color.r, l.color.g, l.color.b, l.color.a);
        float off = camera.position.x * l.factor; int cnt = (int)l.heights.size(); if (!cnt)continue;
        float sw = (float)WINDOW_WIDTH / std::min(cnt, 60);
        for (int i = 0; i < std::min(cnt, 60); i++) {
            float hx = i * sw - std::fmod(off, sw);
            int hi = ((int)(i + off / sw)) % cnt; if (hi < 0)hi += cnt;
            SDL_FRect r = { hx,l.yBase - l.heights[hi],sw + 1,l.heights[hi] + (WINDOW_HEIGHT - l.yBase) };
            SDL_RenderFillRect(renderer, &r);
        }
    }

    // Platforms
    for (auto& pl : platforms) {
        if (pl.crumbled)continue;
        Vector2 tl = camera.W2S({ pl.x,pl.y }), br = camera.W2S({ pl.x + pl.w,pl.y + pl.h });
        if (br.x<-10 || tl.x>WINDOW_WIDTH + 10 || br.y<-10 || tl.y>WINDOW_HEIGHT + 10)continue;
        Color bc, tc;
        switch (pl.type) {
        case PlatformType::GRASS:bc = { 80,60,40,255 }; tc = { 60,160,60,255 }; break;
        case PlatformType::STONE:bc = { 90,85,80,255 }; tc = { 120,115,110,255 }; break;
        case PlatformType::METAL:bc = { 60,70,80,255 }; tc = { 100,180,200,255 }; break;
        case PlatformType::ICE:bc = { 140,200,230,180 }; tc = { 200,240,255,220 }; break;
        case PlatformType::MOVING:bc = { 100,80,120,255 }; tc = { 180,130,255,255 }; break;
        case PlatformType::CRUMBLING:
            if (pl.crumbleTriggered) {
                float sh = (1 - pl.crumbleTimer / pl.crumbleDuration) * 3;
                tl.x += RandomFloat(-sh, sh); tl.y += RandomFloat(-sh, sh);
            }
            bc = { 120,100,60,255 }; tc = { 180,150,80,255 }; break;
        default:bc = { 80,80,80,255 }; tc = { 120,120,120,255 }; break;
        }
        float pw = br.x - tl.x, ph = br.y - tl.y;
        SDL_SetRenderDrawColor(renderer, bc.r, bc.g, bc.b, bc.a);
        SDL_FRect body = { tl.x,tl.y,pw,ph }; SDL_RenderFillRect(renderer, &body);
        SDL_SetRenderDrawColor(renderer, tc.r, tc.g, tc.b, tc.a);
        SDL_FRect top = { tl.x,tl.y,pw,std::min(4.0f,ph) }; SDL_RenderFillRect(renderer, &top);
        SDL_SetRenderDrawColor(renderer, (Uint8)(tc.r / 2), (Uint8)(tc.g / 2), (Uint8)(tc.b / 2), 200);
        SDL_RenderRect(renderer, &body);
    }

    // Decorations
    for (auto& d : decorations) {
        Vector2 s = camera.W2S(d.position);
        if (s.x<-20 || s.x>WINDOW_WIDTH + 20 || s.y<-20 || s.y>WINDOW_HEIGHT + 20)continue;
        float sw = std::sin(gameTime * 2 + d.swayPhase) * 3 * d.size;
        SDL_SetRenderDrawColor(renderer, d.color.r, d.color.g, d.color.b, d.color.a);
        switch (d.type) {
        case DecoType::GRASS_TUFT:
            for (int i = -2; i <= 2; i++)SDL_RenderLine(renderer, s.x + i * 3, s.y, s.x + i * 3 + sw, s.y - 8 * d.size - std::abs(i)); break;
        case DecoType::MUSHROOM:
            SDL_SetRenderDrawColor(renderer, 200, 200, 180, 255);
            {SDL_FRect st = { s.x - 2,s.y - 6 * d.size,4,6 * d.size }; SDL_RenderFillRect(renderer, &st); }
            SDL_SetRenderDrawColor(renderer, d.color.r, d.color.g, d.color.b, 255);
            DrawFilledCircle(renderer, s.x, s.y - 8 * d.size, 5 * d.size); break;
        case DecoType::CRYSTAL: {
            float gl = (std::sin(gameTime * 3 + d.swayPhase) + 1) * 0.3f + 0.4f;
            SDL_SetRenderDrawColor(renderer, d.color.r, d.color.g, d.color.b, (Uint8)(gl * 60));
            SDL_FRect gr = { s.x - 8,s.y - 16 * d.size,16,16 * d.size }; SDL_RenderFillRect(renderer, &gr);
            SDL_SetRenderDrawColor(renderer, d.color.r, d.color.g, d.color.b, 255);
            SDL_RenderLine(renderer, s.x, s.y, s.x - 3, s.y - 12 * d.size);
            SDL_RenderLine(renderer, s.x, s.y, s.x + 3, s.y - 12 * d.size);
            SDL_RenderLine(renderer, s.x + 4, s.y, s.x + 6, s.y - 8 * d.size); break; }
        case DecoType::FLOWER: {
            SDL_SetRenderDrawColor(renderer, 60, 140, 60, 255);
            SDL_RenderLine(renderer, s.x, s.y, s.x + sw * 0.5f, s.y - 10 * d.size);
            SDL_SetRenderDrawColor(renderer, d.color.r, d.color.g, d.color.b, 255);
            float fy = s.y - 10 * d.size, fx = s.x + sw * 0.5f;
            for (int p = 0; p < 5; p++) {
                float a = p * (2 * PI / 5);
                SDL_FRect pt = { fx + std::cos(a) * 3 - 1,fy + std::sin(a) * 3 - 1,3,3 }; SDL_RenderFillRect(renderer, &pt);
            }break; }
        case DecoType::HANGING_LIGHT: {
            SDL_SetRenderDrawColor(renderer, 100, 100, 100, 200);
            SDL_RenderLine(renderer, s.x, s.y - 10, s.x, s.y + sw);
            float gl = (std::sin(gameTime * 2 + d.swayPhase) + 1) * 0.3f + 0.5f;
            SDL_SetRenderDrawColor(renderer, d.color.r, d.color.g, d.color.b, (Uint8)(gl * 80));
            SDL_FRect gr = { s.x - 10,s.y + sw - 10,20,20 }; SDL_RenderFillRect(renderer, &gr);
            SDL_SetRenderDrawColor(renderer, d.color.r, d.color.g, d.color.b, 255);
            DrawFilledCircle(renderer, s.x, s.y + sw, 3); break; }
        }
    }

    // Jump pads
    for (auto& jp : jumpPads) {
        Vector2 s = camera.W2S({ jp.x,jp.y });
        float p = (std::sin(gameTime * 5) + 1) * 0.3f + 0.5f;
        SDL_SetRenderDrawColor(renderer, jp.color.r, jp.color.g, jp.color.b, (Uint8)(p * 60));
        SDL_FRect gl = { s.x - 5,s.y - 10,jp.w + 10,jp.h + 20 }; SDL_RenderFillRect(renderer, &gl);
        SDL_SetRenderDrawColor(renderer, jp.color.r, jp.color.g, jp.color.b, 255);
        SDL_FRect bd = { s.x,s.y,jp.w,jp.h }; SDL_RenderFillRect(renderer, &bd);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, (Uint8)(p * 200));
        float cx = s.x + jp.w / 2, bn = std::sin(gameTime * 6) * 3;
        SDL_RenderLine(renderer, cx, s.y - 8 + bn, cx - 5, s.y - 3 + bn);
        SDL_RenderLine(renderer, cx, s.y - 8 + bn, cx + 5, s.y - 3 + bn);
    }

    // Pickups
    for (auto& pk : pickups) {
        Vector2 s = camera.W2S(pk.position);
        if (s.x<-20 || s.x>WINDOW_WIDTH + 20)continue; float bob = std::sin(pk.bobPhase) * 4;
    Color cl; switch (pk.type) { case PickupType::HEALTH:cl = COL_GREEN; break; case PickupType::AMMO:cl = COL_CYAN; break; default:cl = COL_GOLD; }
                                                        SDL_SetRenderDrawColor(renderer, cl.r, cl.g, cl.b, 80);
                                                        SDL_FRect gl = { s.x - 10,s.y + bob - 10,20,20 }; SDL_RenderFillRect(renderer, &gl);
                                                        SDL_SetRenderDrawColor(renderer, cl.r, cl.g, cl.b, 255);
                                                        DrawFilledCircle(renderer, s.x, s.y + bob, 6);
    }

    // Enemies
    for (auto& e : enemies) {
        Vector2 s = camera.W2S(e.position);
        if (s.x<-40 || s.x>WINDOW_WIDTH + 40 || s.y<-40 || s.y>WINDOW_HEIGHT + 40)continue;
        SDL_SetRenderDrawColor(renderer, e.color.r, e.color.g, e.color.b, e.color.a);
        switch (e.type) {
        case EnemyType::WALKER:DrawCircle(renderer, s.x, s.y, e.radius); DrawCircle(renderer, s.x, s.y, e.radius * 0.5f);
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            {SDL_FRect eye = { s.x + e.facingDir * 4 - 2,s.y - 4,3,3 }; SDL_RenderFillRect(renderer, &eye); }break;
        case EnemyType::FLYER:
            SDL_RenderLine(renderer, s.x - 15, s.y, s.x, s.y - 10); SDL_RenderLine(renderer, s.x, s.y - 10, s.x + 15, s.y);
            SDL_RenderLine(renderer, s.x - 15, s.y, s.x, s.y + 6); SDL_RenderLine(renderer, s.x, s.y + 6, s.x + 15, s.y);
            DrawCircle(renderer, s.x, s.y, 5); break;
        case EnemyType::TURRET: {
            SDL_FRect tb = { s.x - e.radius,s.y - e.radius,e.radius * 2,e.radius * 2 }; SDL_RenderFillRect(renderer, &tb);
            float ta = std::atan2(player.position.y - e.position.y, player.position.x - e.position.x);
            SDL_SetRenderDrawColor(renderer, 200, 150, 50, 255);
            SDL_RenderLine(renderer, s.x, s.y, s.x + std::cos(ta) * 20, s.y + std::sin(ta) * 20); break; }
        case EnemyType::JUMPER:
            SDL_RenderLine(renderer, s.x, s.y - e.radius, s.x + e.radius, s.y + e.radius);
            SDL_RenderLine(renderer, s.x + e.radius, s.y + e.radius, s.x - e.radius, s.y + e.radius);
            SDL_RenderLine(renderer, s.x - e.radius, s.y + e.radius, s.x, s.y - e.radius); break;
        }
        if (e.hp < e.maxHp)DrawHealthBar(renderer, camera, e.position, e.radius * 2, -e.radius - 10, e.hp, e.maxHp);
    }

    // Grappling hook
    if (player.hook.firing || player.hook.attached) {
        Vector2 hs = camera.W2S(player.hook.attached ? player.hook.anchor : player.hook.position);
        Vector2 ps = camera.W2S(player.position);
        Vector2 prev = ps;
        for (int i = 1; i <= 12; i++) {
            float t = (float)i / 12;
            Vector2 pt = { Lerp(ps.x,hs.x,t),Lerp(ps.y,hs.y,t) };
            pt.y += std::sin(t * PI) * 15 * (1 - t * 0.5f);
            SDL_SetRenderDrawColor(renderer, 200, 180, 100, 200);
            SDL_RenderLine(renderer, prev.x, prev.y, pt.x, pt.y); prev = pt;
        }
        SDL_SetRenderDrawColor(renderer, 255, 220, 100, 255);
        DrawFilledCircle(renderer, hs.x, hs.y, 4);
    }

    // Player
    if (player.alive) {
        Vector2 ps = camera.W2S(player.position);
        bool vis = (player.iframeTimer <= 0) || ((int)(gameTime * 20) % 2 == 0);
        if (vis) {
            float sx = 1.0f / player.squash, sy = player.squash;
            float rx = player.radius * sx, ry = player.radius * sy;
            SDL_SetRenderDrawColor(renderer, COL_BLUE.r, COL_BLUE.g, COL_BLUE.b, 255);
            for (float dy = -ry; dy <= ry; dy += 1) {
                float t = dy / ry; float dx = rx * std::sqrt(std::max(0.0f, 1 - t * t));
                SDL_RenderLine(renderer, ps.x - dx, ps.y + dy, ps.x + dx, ps.y + dy);
            }
            SDL_SetRenderDrawColor(renderer, 180, 220, 255, 255); DrawCircle(renderer, ps.x, ps.y, player.radius);
            // Eyes
            float ex = ps.x + player.facingDir * 5;
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            {SDL_FRect eye = { ex - 2,ps.y - 4,4,4 }; SDL_RenderFillRect(renderer, &eye); }
            SDL_SetRenderDrawColor(renderer, 20, 20, 40, 255);
            {SDL_FRect pup = { ex + player.facingDir - 1,ps.y - 3,2,2 }; SDL_RenderFillRect(renderer, &pup); }
            // Gun
            float gx = ps.x + std::cos(player.gunAngle) * player.gunLength;
            float gy = ps.y + std::sin(player.gunAngle) * player.gunLength;
            SDL_SetRenderDrawColor(renderer, 220, 200, 150, 255);
            SDL_RenderLine(renderer, ps.x, ps.y, gx, gy);
            SDL_SetRenderDrawColor(renderer, 255, 230, 180, 255);
            {SDL_FRect gt = { gx - 2,gy - 2,4,4 }; SDL_RenderFillRect(renderer, &gt); }
            // Wall slide sparks
            if (player.wallSliding) {
                SDL_SetRenderDrawColor(renderer, 200, 200, 255, 150);
                float wx = ps.x + player.wallDir * player.radius;
                for (int i = 0; i < 3; i++) { SDL_FRect sp = { wx - 1,ps.y - 5 + i * 5.0f,3,3 }; SDL_RenderFillRect(renderer, &sp); }
            }
            // Jump dots
            for (int j = 0; j < player.jumpsLeft; j++) {
                SDL_SetRenderDrawColor(renderer, 100, 255, 255, 200);
                SDL_FRect dt = { ps.x - 4 + j * 6.0f,ps.y + player.radius + 4,3,3 }; SDL_RenderFillRect(renderer, &dt);
            }
        }
    }

    // Bullets
    for (auto& b : bullets) {
        Vector2 s = camera.W2S(b.position); if (s.x<-10 || s.x>WINDOW_WIDTH + 10)continue;
        SDL_SetRenderDrawColor(renderer, b.color.r, b.color.g, b.color.b, 80);
        SDL_FRect gl = { s.x - b.radius * 2,s.y - b.radius * 2,b.radius * 4,b.radius * 4 }; SDL_RenderFillRect(renderer, &gl);
        SDL_SetRenderDrawColor(renderer, b.color.r, b.color.g, b.color.b, 255);
        SDL_FRect co = { s.x - b.radius,s.y - b.radius,b.radius * 2,b.radius * 2 }; SDL_RenderFillRect(renderer, &co);
    }

    particles.Render(renderer, camera);

    // Floating text
    for (auto& ft : floatTexts) {
        float a = ft.lifetime / ft.maxLifetime;
        SDL_SetRenderDrawColor(renderer, ft.color.r, ft.color.g, ft.color.b, (Uint8)(a * 255));
        Vector2 s = camera.W2S(ft.position); DrawNumber(renderer, ft.value, s.x - 10, s.y);
    }

    weather.Render(renderer);

    // Crosshair
    {float mx, my; SDL_GetMouseState(&mx, &my);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 150);
    SDL_RenderLine(renderer, mx - 11, my, mx - 3, my); SDL_RenderLine(renderer, mx + 3, my, mx + 11, my);
    SDL_RenderLine(renderer, mx, my - 11, mx, my - 3); SDL_RenderLine(renderer, mx, my + 3, mx, my + 11);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 200);
    SDL_RenderLine(renderer, mx - 10, my, mx - 4, my); SDL_RenderLine(renderer, mx + 4, my, mx + 10, my);
    SDL_RenderLine(renderer, mx, my - 10, mx, my - 4); SDL_RenderLine(renderer, mx, my + 4, mx, my + 10); }

    // === HUD ===
    {float bx = 20, by = 20, bw = 180, bh = 12, ratio = (float)player.hp / PLAYER_MAX_HP;
    SDL_SetRenderDrawColor(renderer, 20, 20, 20, 180);
    SDL_FRect bg = { bx - 1,by - 1,bw + 2,bh + 2 }; SDL_RenderFillRect(renderer, &bg);
    SDL_SetRenderDrawColor(renderer, (Uint8)((1 - ratio) * 255), (Uint8)(ratio * 255), 40, 255);
    SDL_FRect fg = { bx,by,bw * ratio,bh }; SDL_RenderFillRect(renderer, &fg);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    DrawString(renderer, "HP", bx, by - 13, 0.7f); DrawNumber(renderer, player.hp, bx + 20, by - 13, 0.7f); }
    {Weapon& w = player.weapons[player.curWeapon];
    SDL_SetRenderDrawColor(renderer, 200, 200, 200, 255); DrawString(renderer, w.name, 20, 46, 0.9f);
    if (w.maxAmmo > 0)DrawNumber(renderer, w.currentAmmo, 20, 60, 0.8f);
    for (int i = 0; i < 3; i++) {
        Uint8 br = (i == player.curWeapon) ? 255 : 80;
        SDL_SetRenderDrawColor(renderer, br, br, br, 255); DrawNumber(renderer, i + 1, 20 + i * 18.0f, 75, 0.6f);
    }}
    {SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    DrawString(renderer, "SCORE", WINDOW_WIDTH - 130, 15, 0.8f);
    DrawNumber(renderer, player.score, WINDOW_WIDTH - 90, 30, 1.2f);
    if (player.combo > 1) {
        SDL_SetRenderDrawColor(renderer, COL_GOLD.r, COL_GOLD.g, COL_GOLD.b, 255);
        DrawString(renderer, "X", WINDOW_WIDTH - 70, 50, 0.9f); DrawNumber(renderer, player.combo, WINDOW_WIDTH - 60, 50, 0.9f);
    }}
    {SDL_SetRenderDrawColor(renderer, 200, 200, 200, 255);
    DrawString(renderer, "WAVE", WINDOW_WIDTH / 2 - 30, 15, 0.9f);
    DrawNumber(renderer, spawner.wave, WINDOW_WIDTH / 2 + 15, 15, 1.1f);
    if (spawner.inBreak && spawner.wave > 0) {
        SDL_SetRenderDrawColor(renderer, 100, 255, 100, 200);
        DrawString(renderer, "CLEAR", WINDOW_WIDTH / 2 - 22, 32, 0.7f);
    }}
    {SDL_SetRenderDrawColor(renderer, 180, 160, 100, 200); DrawString(renderer, "HOOK", 20, WINDOW_HEIGHT - 25, 0.6f);
    if (player.hook.attached) {
        SDL_SetRenderDrawColor(renderer, COL_GOLD.r, COL_GOLD.g, COL_GOLD.b, 255);
        DrawString(renderer, "ON", 55, WINDOW_HEIGHT - 25, 0.6f);
    }
    else { SDL_SetRenderDrawColor(renderer, 100, 200, 100, 200); DrawString(renderer, "OK", 55, WINDOW_HEIGHT - 25, 0.6f); }}
    // Minimap
    {float mw = 130, mh = 80, mmx = WINDOW_WIDTH - mw - 10, mmy = WINDOW_HEIGHT - mh - 10;
    float sx = mw / WORLD_WIDTH, sy = mh / WORLD_HEIGHT;
    SDL_SetRenderDrawColor(renderer, 10, 10, 20, 160);
    SDL_FRect mbg = { mmx,mmy,mw,mh }; SDL_RenderFillRect(renderer, &mbg);
    SDL_SetRenderDrawColor(renderer, 50, 50, 70, 255); SDL_RenderRect(renderer, &mbg);
    SDL_SetRenderDrawColor(renderer, 60, 60, 80, 200);
    for (auto& p : platforms) {
        if (p.crumbled)continue;
        SDL_FRect pr = { mmx + p.x * sx,mmy + p.y * sy,std::max(2.0f,p.w * sx),std::max(1.0f,p.h * sy) };
        SDL_RenderFillRect(renderer, &pr);
    }
    SDL_SetRenderDrawColor(renderer, 255, 60, 60, 200);
    for (auto& e : enemies) {
        SDL_FRect ed = { mmx + e.position.x * sx - 1,mmy + e.position.y * sy - 1,3,3 };
        SDL_RenderFillRect(renderer, &ed);
    }
    SDL_SetRenderDrawColor(renderer, 100, 200, 255, 255);
    SDL_FRect pd = { mmx + player.position.x * sx - 2,mmy + player.position.y * sy - 2,5,5 };
    SDL_RenderFillRect(renderer, &pd); }

    // Death screen
    if (!player.alive) {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 160);
        SDL_FRect ov = { 0,0,(float)WINDOW_WIDTH,(float)WINDOW_HEIGHT }; SDL_RenderFillRect(renderer, &ov);
        SDL_SetRenderDrawColor(renderer, 255, 60, 60, 255);
        DrawString(renderer, "DEAD", WINDOW_WIDTH / 2 - 30, WINDOW_HEIGHT / 2 - 30, 2.5f);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        DrawString(renderer, "SCORE:", WINDOW_WIDTH / 2 - 50, WINDOW_HEIGHT / 2 + 20, 1.1f);
        DrawNumber(renderer, player.score, WINDOW_WIDTH / 2 + 20, WINDOW_HEIGHT / 2 + 20, 1.1f);
        DrawString(renderer, "WAVE:", WINDOW_WIDTH / 2 - 45, WINDOW_HEIGHT / 2 + 42, 0.9f);
        DrawNumber(renderer, spawner.wave, WINDOW_WIDTH / 2 + 10, WINDOW_HEIGHT / 2 + 42, 0.9f);
        SDL_SetRenderDrawColor(renderer, 180, 180, 180, (Uint8)(150 + 100 * std::sin(gameTime * 3)));
        DrawString(renderer, "PRESS R", WINDOW_WIDTH / 2 - 40, WINDOW_HEIGHT / 2 + 75, 1.0f);
    }

    SDL_RenderPresent(renderer); SDL_Delay(16);
}

SDL_ShowCursor(); if (audioStream)SDL_DestroyAudioStream(audioStream);
SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window); SDL_Quit(); return 0;
}