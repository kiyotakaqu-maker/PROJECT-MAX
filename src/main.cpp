#include "raylib.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace {
constexpr int SCREEN_W = 1600;
constexpr int SCREEN_H = 900;
constexpr float PI_F = 3.14159265358979323846f;

enum class GameState { Menu, Apartment, City, Paused };

struct Player {
    Vector3 position{0.0f, 0.0f, 0.0f};
    Vector3 velocity{0.0f, 0.0f, 0.0f};
    float yaw = 0.0f;
    float verticalVelocity = 0.0f;
    float stamina = 100.0f;
    float health = 100.0f;
    bool grounded = true;
};

float ClampF(float v, float lo, float hi) { return std::max(lo, std::min(v, hi)); }
float SmoothAngle(float a, float b, float t) {
    float d = std::remainder(b - a, 2.0f*PI_F);
    return a + d*ClampF(t, 0.0f, 1.0f);
}

struct AnimationSet {
    ModelAnimation *items = nullptr;
    unsigned int count = 0;
    float clock = 0.0f;
    int current = -1;
    bool valid = false;
    void Load(const char *path) {
        items = LoadModelAnimations(path, &count);
        valid = items != nullptr && count > 0;
        if (valid) for (unsigned int i=0; i<count; ++i)
            TraceLog(LOG_INFO, "Animation %u: %s (%d frames)", i, items[i].name, items[i].frameCount);
    }
    int Find(const char *name) const {
        if (!valid) return -1;
        for (unsigned int i=0; i<count; ++i)
            if (TextIsEqual(items[i].name, name)) return (int)i;
        return -1;
    }
    void Play(Model &model, const char *name, float dt, bool loop=true) {
        int idx = Find(name);
        if (idx < 0) return;
        if (idx != current) { current = idx; clock = 0.0f; }
        ModelAnimation &a = items[idx];
        if (a.frameCount <= 0) return;
        clock += dt*30.0f;
        int f = (int)clock;
        if (loop) f %= a.frameCount;
        else f = std::min(f, a.frameCount-1);
        UpdateModelAnimation(model, a, f);
    }
    void Unload() {
        if (items) UnloadModelAnimations(items, count);
        items = nullptr; count = 0; valid = false;
    }
};

void DrawBar(int x, int y, int w, float value, Color color) {
    DrawRectangle(x,y,w,9,Color{28,32,40,230});
    DrawRectangle(x,y,(int)(w*ClampF(value/100.0f,0,1)),9,color);
}

void DrawApartment() {
    DrawCube({0,1.5f,0},{9,3,9},Color{43,47,58,255});
    DrawCube({0,0.02f,0},{9.2f,0.12f,9.2f},Color{91,74,62,255});
    DrawCube({0,3.05f,0},{9.2f,0.12f,9.2f},Color{34,38,47,255});
    DrawCube({0,1.65f,-4.42f},{9,2.7f,0.12f},Color{48,55,67,255});
    DrawCube({-4.42f,1.65f,0},{0.12f,2.7f,9},Color{48,55,67,255});
    DrawCube({4.42f,1.65f,0},{0.12f,2.7f,9},Color{48,55,67,255});
    DrawCube({0,1.75f,4.42f},{9,2.5f,0.12f},Color{48,55,67,255});
    DrawCube({-1.6f,1.95f,-4.33f},{3.1f,1.75f,0.04f},Color{43,83,112,255});
    DrawCube({-1.6f,1.95f,-4.29f},{0.07f,1.9f,0.08f},Color{155,166,178,255});
    DrawCube({-1.6f,1.95f,-4.29f},{3.2f,0.07f,0.08f},Color{155,166,178,255});
    DrawCube({2.5f,0.55f,-2.5f},{1.6f,0.9f,0.9f},Color{66,48,42,255});
    DrawCube({2.5f,1.05f,-2.5f},{1.65f,0.08f,0.95f},Color{100,77,64,255});
    DrawCube({-2.7f,0.45f,1.7f},{2.1f,0.75f,1.2f},Color{65,73,83,255});
    DrawCube({-2.7f,0.86f,1.7f},{2.15f,0.12f,1.25f},Color{91,102,117,255});
    DrawCube({3.55f,1.1f,3.0f},{0.8f,2.2f,0.12f},Color{80,57,47,255});
    DrawCube({3.55f,2.1f,3.0f},{0.9f,0.1f,0.2f},Color{117,85,66,255});
    DrawCube({0.7f,0.55f,1.1f},{1.2f,0.65f,0.7f},Color{48,52,61,255});
    DrawCube({0.7f,0.91f,1.1f},{1.25f,0.08f,0.75f},Color{111,88,67,255});
}

void DrawHud(const Player &p, const char *objective) {
    int sw=GetScreenWidth(), sh=GetScreenHeight();
    DrawRectangle(24,24,330,116,Color{8,12,20,210});
    DrawText("NIGHTFALL",42,38,24,RAYWHITE);
    DrawText("MELONY  /  CITY DOSSIER",42,68,12,Color{151,166,184,255});
    DrawText("HEALTH",42,91,12,Color{224,112,118,255});
    DrawBar(115,94,205,p.health,Color{203,72,82,255});
    DrawText("STAMINA",42,113,12,Color{120,197,173,255});
    DrawBar(115,116,205,p.stamina,Color{78,177,143,255});
    DrawRectangle(24,sh-102,sw-48,76,Color{8,12,20,215});
    DrawText("CURRENT OBJECTIVE",42,sh-88,11,Color{137,157,179,255});
    DrawText(objective,42,sh-66,20,Color{235,218,180,255});
    const char *help="WASD MOVE   SHIFT RUN   SPACE JUMP   E INTERACT   ESC PAUSE   MOUSE LOOK";
    int tw=MeasureText(help,13);
    DrawText(help,sw-tw-42,sh-87,13,Color{177,187,199,255});
    DrawCircle(sw/2,sh/2,2,Color{235,235,230,220});
}
}

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT|FLAG_VSYNC_HINT|FLAG_WINDOW_RESIZABLE);
    InitWindow(SCREEN_W,SCREEN_H,"PROJECT MAX: NIGHTFALL");
    SetTargetFPS(120);
    DisableCursor();

    const char *cityPath="assets/city/scene.glb";
    const char *characterPath="assets/characters/Melony_Nightfall_Animated.glb";
    Model city={0}, character={0};
    bool cityReady=FileExists(cityPath);
    bool characterReady=FileExists(characterPath);
    if(cityReady) { city=LoadModel(cityPath); cityReady=city.meshCount>0; }
    if(characterReady) { character=LoadModel(characterPath); characterReady=character.meshCount>0; }
    AnimationSet animations;
    if(characterReady) animations.Load(characterPath);

    GameState state=GameState::Menu;
    Player player;
    Camera3D camera{};
    camera.up={0,1,0}; camera.fovy=58; camera.projection=CAMERA_PERSPECTIVE;
    Vector3 cameraTarget={0,1.0f,0}, cameraPosition={0,3.0f,5.5f};
    float mouseYaw=0.0f, mousePitch=0.12f;
    bool phoneRead=false, missionStarted=false;

    while(!WindowShouldClose()) {
        float dt=std::min(GetFrameTime(),0.033f);
        if(IsKeyPressed(KEY_ESCAPE)) {
            if(state==GameState::Paused) { state=GameState::City; DisableCursor(); }
            else if(state==GameState::City || state==GameState::Apartment) { state=GameState::Paused; EnableCursor(); }
        }

        if(state==GameState::Menu) {
            if(IsKeyPressed(KEY_ENTER)) { state=GameState::Apartment; EnableCursor(); }
        } else if(state==GameState::Apartment) {
            if(characterReady && animations.valid) animations.Play(character,"Idle",dt,true);
            if(IsKeyPressed(KEY_E)) {
                if(!phoneRead) phoneRead=true;
                else { state=GameState::City; player.position={0,0,0}; mouseYaw=0; mousePitch=0.13f; DisableCursor(); }
            }
        } else if(state==GameState::City) {
            Vector2 md=GetMouseDelta();
            mouseYaw-=md.x*0.0022f;
            mousePitch=ClampF(mousePitch-md.y*0.0018f,-0.28f,0.58f);
            Vector3 forward={sinf(mouseYaw),0,-cosf(mouseYaw)};
            Vector3 right={cosf(mouseYaw),0,sinf(mouseYaw)};
            Vector3 wish={0,0,0};
            if(IsKeyDown(KEY_W)) wish=Vector3Add(wish,forward);
            if(IsKeyDown(KEY_S)) wish=Vector3Subtract(wish,forward);
            if(IsKeyDown(KEY_D)) wish=Vector3Add(wish,right);
            if(IsKeyDown(KEY_A)) wish=Vector3Subtract(wish,right);
            if(Vector3Length(wish)>0.01f) wish=Vector3Normalize(wish);
            bool moving=Vector3Length(wish)>0.01f;
            bool sprint=IsKeyDown(KEY_LEFT_SHIFT)&&moving&&player.stamina>1;
            float targetSpeed=sprint?6.2f:(moving?3.4f:0.0f);
            player.stamina=ClampF(player.stamina+(sprint?-23.0f:14.0f)*dt,0,100);
            player.velocity=Vector3Lerp(player.velocity,Vector3Scale(wish,targetSpeed),ClampF((moving?10.0f:13.0f)*dt,0,1));
            player.position=Vector3Add(player.position,Vector3Scale(player.velocity,dt));
            player.position.x=ClampF(player.position.x,-118,118);
            player.position.z=ClampF(player.position.z,-118,118);
            if(moving) player.yaw=SmoothAngle(player.yaw,atan2f(wish.x,-wish.z),dt*11.0f);
            if(IsKeyPressed(KEY_SPACE)&&player.grounded) { player.verticalVelocity=5.1f; player.grounded=false; }
            if(!player.grounded) {
                player.verticalVelocity-=13.5f*dt;
                player.position.y+=player.verticalVelocity*dt;
                if(player.position.y<=0) { player.position.y=0; player.verticalVelocity=0; player.grounded=true; }
            }
            if(IsKeyPressed(KEY_E)) missionStarted=true;
            if(characterReady && animations.valid) {
                const char *anim="Idle";
                if(!player.grounded) anim=player.verticalVelocity>0?"Jump":"Land";
                else if(moving) anim=sprint?"Sprint":"Walk";
                animations.Play(character,anim,dt,true);
            }
            Vector3 focus=Vector3Add(player.position,{0,1.02f,0});
            Vector3 camForward={sinf(mouseYaw)*cosf(mousePitch),sinf(mousePitch),-cosf(mouseYaw)*cosf(mousePitch)};
            Vector3 desiredCam=Vector3Add(Vector3Subtract(focus,Vector3Scale(camForward,5.0f)),{0,1.05f,0});
            cameraPosition=Vector3Lerp(cameraPosition,desiredCam,ClampF(dt*7.5f,0,1));
            cameraTarget=Vector3Lerp(cameraTarget,focus,ClampF(dt*10.0f,0,1));
            camera.position=cameraPosition; camera.target=cameraTarget;
        }

        BeginDrawing();
        ClearBackground(Color{12,17,25,255});
        if(state==GameState::Menu) {
            DrawRectangleGradientV(0,0,GetScreenWidth(),GetScreenHeight(),Color{15,24,38,255},Color{4,7,13,255});
            DrawText("PROJECT MAX",80,GetScreenHeight()/2-130,24,Color{173,185,201,255});
            DrawText("NIGHTFALL",76,GetScreenHeight()/2-95,66,RAYWHITE);
            DrawText("A CITY STORY",82,GetScreenHeight()/2-15,19,Color{205,171,119,255});
            DrawText("ENTER  -  START",84,GetScreenHeight()/2+92,20,RAYWHITE);
            DrawText("WASD / MOUSE  -  THIRD-PERSON STORY ACTION",84,GetScreenHeight()/2+132,13,Color{139,153,172,255});
            if(!cityReady||!characterReady) DrawText("ASSET PACK NOT FOUND: place the NIGHTFALL assets beside the game",84,GetScreenHeight()-70,15,Color{240,170,120,255});
        } else if(state==GameState::Apartment) {
            Camera3D roomCam{};
            roomCam.position={0,2.2f,8.5f}; roomCam.target={0,1.25f,0}; roomCam.up={0,1,0}; roomCam.fovy=58; roomCam.projection=CAMERA_PERSPECTIVE;
            BeginMode3D(roomCam);
            DrawApartment();
            if(characterReady) DrawModelEx(character,{0,0,0},{0,1,0},180,{1,1,1},WHITE);
            EndMode3D();
            DrawRectangle(0,GetScreenHeight()-215,GetScreenWidth(),215,Color{5,9,15,205});
            DrawText("CHAPTER 0  /  THE MORNING AFTER",48,GetScreenHeight()-190,14,Color{207,171,119,255});
            if(!phoneRead) {
                DrawText("Melony wakes up in her apartment. Her phone is vibrating on the table.",48,GetScreenHeight()-151,23,RAYWHITE);
                DrawText("Press E to check the phone.",48,GetScreenHeight()-105,17,Color{171,188,207,255});
            } else {
                DrawText("UNKNOWN NUMBER: \"I have a job. No trouble, just a meeting.\"",48,GetScreenHeight()-151,21,RAYWHITE);
                DrawText("Press E to leave the apartment and enter the city.",48,GetScreenHeight()-105,17,Color{171,188,207,255});
            }
            DrawText("A quiet beginning. No combat.",48,GetScreenHeight()-61,14,Color{130,154,172,255});
        } else if(state==GameState::City) {
            BeginMode3D(camera);
            if(cityReady) DrawModel(city,{0,0,0},1.0f,WHITE);
            else { DrawPlane({0,-0.08f,0},{270,270},Color{36,43,52,255}); DrawGrid(54,5.0f); }
            if(characterReady) DrawModelEx(character,player.position,{0,1,0},player.yaw*RAD2DEG,{1,1,1},WHITE);
            EndMode3D();
            DrawHud(player,missionStarted?"Follow the phone message and reach the meeting point.":"Explore the district and find the meeting point.");
        } else if(state==GameState::Paused) {
            DrawRectangle(0,0,GetScreenWidth(),GetScreenHeight(),Color{5,8,14,225});
            DrawText("PAUSED",GetScreenWidth()/2-105,GetScreenHeight()/2-50,42,RAYWHITE);
            DrawText("ESC  -  RETURN TO GAME",GetScreenWidth()/2-130,GetScreenHeight()/2+15,18,Color{175,190,205,255});
        }
        EndDrawing();
    }

    animations.Unload();
    if(characterReady) UnloadModel(character);
    if(cityReady) UnloadModel(city);
    EnableCursor();
    CloseWindow();
    return 0;
}
