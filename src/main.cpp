#include "raylib.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <vector>

struct Enemy { Vector3 p; float hp=100, attack=0; bool alive=true; };
static float MaxMaxClamp(float x,float a,float b){ return std::max(a,std::min(x,b)); }
static Vector3 FlatNorm(Vector3 v){ v.y=0; return Vector3Length(v)>0.001f?Vector3Normalize(v):Vector3{0,0,0}; }

int main(){
    SetConfigFlags(FLAG_MSAA_4X_HINT|FLAG_VSYNC_HINT|FLAG_WINDOW_RESIZABLE);
    InitWindow(1600,900,"PROJECT MAX: NIGHTFALL");
    InitAudioDevice(); SetTargetFPS(120); DisableCursor();
    Camera3D cam{}; cam.up={0,1,0}; cam.fovy=66; cam.projection=CAMERA_PERSPECTIVE;
    Vector3 player={0,0,0}, velocity={0,0,0};
    float yaw=0,pitch=-0.08f,hp=100,armor=75,stamina=100,fireCd=0,dashCd=0,overdrive=0,missionTime=0;
    int ammo=24,spare=120,kills=0,cash=0,grenades=3;
    bool cache=false,carrying=false,complete=false,dead=false,paused=false;
    Vector3 cachePos={25,0,-24},extract={-28,0,27};
    std::vector<Enemy> enemies;
    auto spawn=[&](int count){ for(int i=0;i<count;i++){ float a=(float)GetRandomValue(0,6283)/1000.0f,d=(float)GetRandomValue(220,380)/10.0f; enemies.push_back({{player.x+cosf(a)*d,0,player.z+sinf(a)*d},GetRandomValue(0,2)==0?160.0f:100.0f,0,true}); }};
    spawn(8);
    while(!WindowShouldClose()){
        float dt=std::min(GetFrameTime(),0.033f);
        if(IsKeyPressed(KEY_ESCAPE)){paused=!paused;if(paused)EnableCursor();else DisableCursor();}
        if(paused){BeginDrawing();ClearBackground(Color{8,12,20,255});DrawText("PAUSED",GetScreenWidth()/2-85,GetScreenHeight()/2-20,36,RAYWHITE);DrawText("ESC TO RESUME",GetScreenWidth()/2-80,GetScreenHeight()/2+30,18,GRAY);EndDrawing();continue;}
        if(dead||complete){
            if(IsKeyPressed(KEY_ENTER)){player={0,0,0};hp=100;armor=75;stamina=100;ammo=24;spare=120;kills=0;cash=0;cache=false;carrying=false;dead=false;complete=false;missionTime=0;enemies.clear();spawn(8);}
            BeginDrawing();ClearBackground(Color{7,10,16,255});DrawText(complete?"JOB COMPLETE":"OPERATION FAILED",GetScreenWidth()/2-220,GetScreenHeight()/2-45,38,complete?Color{90,232,181,255}:RED);DrawText(TextFormat("KILLS %d   CASH $%d",kills,cash),GetScreenWidth()/2-100,GetScreenHeight()/2+10,20,WHITE);DrawText("ENTER TO RESTART",GetScreenWidth()/2-95,GetScreenHeight()/2+55,18,GRAY);EndDrawing();continue;
        }
        missionTime+=dt; fireCd=std::max(0.0f,fireCd-dt);dashCd=std::max(0.0f,dashCd-dt);overdrive=std::max(0.0f,overdrive-dt);
        Vector2 md=GetMouseDelta();yaw-=md.x*0.0024f;pitch=MaxClamp(pitch-md.y*0.002f,-0.8f,0.5f);
        Vector3 f={sinf(yaw),0,-cosf(yaw)},r={cosf(yaw),0,sinf(yaw)},wish={0,0,0};
        if(IsKeyDown(KEY_W))wish=Vector3Add(wish,f);if(IsKeyDown(KEY_S))wish=Vector3Subtract(wish,f);
        if(IsKeyDown(KEY_D))wish=Vector3Add(wish,r);if(IsKeyDown(KEY_A))wish=Vector3Subtract(wish,r);
        wish=FlatNorm(wish);bool sprint=IsKeyDown(KEY_LEFT_SHIFT)&&stamina>0&&Vector3Length(wish)>0.1f;
        stamina=MaxClamp(stamina+(sprint?-26:17)*dt,0,100);
        float speed=sprint?8.2f:5.0f;if(overdrive>0)speed*=1.35f;
        velocity=Vector3Lerp(velocity,Vector3Scale(wish,speed),MaxClamp(dt*9,0,1));player=Vector3Add(player,Vector3Scale(velocity,dt));
        player.x=MaxClamp(player.x,-82,82);player.z=MaxClamp(player.z,-82,82);
        if(IsKeyPressed(KEY_Q)&&dashCd<=0&&stamina>=25){player=Vector3Add(player,Vector3Scale(Vector3Length(wish)>0.1f?wish:f,7));stamina-=25;dashCd=2;}
        if(IsKeyPressed(KEY_E)&&overdrive<=0)overdrive=6;
        if(IsKeyPressed(KEY_R)&&ammo<24&&spare>0){int n=std::min(24-ammo,spare);ammo+=n;spare-=n;}
        if(IsKeyPressed(KEY_G)&&grenades>0){grenades--;for(auto &e:enemies)if(e.alive&&Vector3Distance(e.p,Vector3Add(player,Vector3Scale(f,8)))<9){e.hp-=125;if(e.hp<=0){e.alive=false;kills++;cash+=300;}}}
        if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)&&fireCd<=0&&ammo>0){
            ammo--;fireCd=overdrive>0?0.09f:0.14f;
            Vector3 aim={sinf(yaw)*cosf(pitch),sinf(pitch),-cosf(yaw)*cosf(pitch)};
            int best=-1;float bestAlong=55,bestSide=1.6f;
            for(int i=0;i<(int)enemies.size();i++)if(enemies[i].alive){Vector3 d=Vector3Subtract(Vector3Add(enemies[i].p,{0,1.2f,0}),Vector3Add(player,{0,1.4f,0}));float along=Vector3DotProduct(d,aim);if(along<=0)continue;float side=Vector3Length(Vector3Subtract(d,Vector3Scale(aim,along)));if(side<bestSide&&along<bestAlong){best=i;bestAlong=along;bestSide=side;}}
            if(best>=0){enemies[best].hp-=overdrive>0?48:34;if(enemies[best].hp<=0){enemies[best].alive=false;kills++;cash+=250;}}
        }
        for(auto &e:enemies)if(e.alive){e.attack-=dt;float d=Vector3Distance(e.p,player);if(d>1.8f){e.p=Vector3Add(e.p,Vector3Scale(FlatNorm(Vector3Subtract(player,e.p)),1.9f*dt));}else if(e.attack<=0){float damage=10;if(armor>0){float absorb=std::min(armor,damage*0.7f);armor-=absorb;hp-=damage-absorb;}else hp-=damage;e.attack=1.25f;}}
        if(!cache&&Vector3Distance(player,cachePos)<3.2f&&IsKeyPressed(KEY_F)){cache=true;carrying=true;cash+=1500;}
        if(carrying&&Vector3Distance(player,extract)<4.0f&&IsKeyPressed(KEY_F)){complete=true;cash+=2500;}
        if(IsKeyPressed(KEY_H)&&hp<100)hp=std::min(100.0f,hp+35);
        if(hp<=0){hp=0;dead=true;EnableCursor();}
        cam.target=Vector3Add(player,{0,1.2f,0});cam.position=Vector3Add(cam.target,Vector3Add(Vector3Scale(r,8),Vector3Add(Vector3{0,3,0},Vector3Scale(f,-3))));
        BeginDrawing();ClearBackground(Color{8,12,19,255});BeginMode3D(cam);
        DrawPlane({0,-0.12f,0},{220,220},Color{25,31,40,255});
        for(int x=-7;x<=7;x++)for(int z=-7;z<=7;z++){if(abs(x)<2&&abs(z)<2)continue;if((x*13+z*7)%5==0)continue;float h=6+(abs(x*x+z*z+37)%11)*1.2f;Vector3 p={x*13.0f,h/2,z*13.0f};DrawCubeV(p,{8.5f,h,8.5f},Color{35,43,57,255});}
        DrawCylinder({cachePos.x,.3f,cachePos.z},.8f,.8f,.6f,16,Color{224,156,56,255});
        DrawCylinder({extract.x,.1f,extract.z},3.4f,3.4f,.12f,32,Color{36,166,132,180});
        for(auto &e:enemies)if(e.alive){DrawCubeV(Vector3Add(e.p,{0,1,0}),{.65f,1.9f,.42f},Color{145,53,61,255});DrawSphere(Vector3Add(e.p,{0,2.1f,0}),.25f,Color{183,143,119,255});}
        DrawCubeV(Vector3Add(player,{0,1,0}),{.65f,1.9f,.42f},Color{43,75,105,255});DrawSphere(Vector3Add(player,{0,2.1f,0}),.25f,Color{190,153,132,255});
        EndMode3D();
        DrawRectangle(18,18,350,135,Color{7,12,20,225});DrawText("PROJECT MAX / NIGHTFALL",32,28,21,RAYWHITE);
        DrawText(TextFormat("HEALTH %03.0f",hp),32,64,16,Color{235,100,95,255});DrawRectangle(150,67,190,10,DARKGRAY);DrawRectangle(150,67,(int)(190*hp/100),10,RED);
        DrawText(TextFormat("ARMOR %03.0f",armor),32,88,16,SKYBLUE);DrawText(TextFormat("STAMINA %03.0f",stamina),32,111,16,GREEN);
        DrawRectangle(GetScreenWidth()-260,18,242,100,Color{7,12,20,225});DrawText(TextFormat("CASH $%d",cash),GetScreenWidth()-242,30,19,GOLD);DrawText(TextFormat("KILLS %d   AMMO %d/%d",kills,ammo,spare),GetScreenWidth()-242,60,15,RAYWHITE);DrawText(TextFormat("TIME %02d:%02d",(int)missionTime/60,(int)missionTime%60),GetScreenWidth()-242,84,15,GRAY);
        DrawRectangle(GetScreenWidth()/2-2,GetScreenHeight()/2-2,4,4,RAYWHITE);
        DrawRectangle(18,GetScreenHeight()-74,430,54,Color{7,12,20,225});DrawText(carrying?"OBJECTIVE: REACH EXTRACTION":"OBJECTIVE: FIND THE CACHE",32,GetScreenHeight()-63,17,GOLD);DrawText("WASD MOVE | SHIFT SPRINT | MOUSE FIRE | Q DASH | E OVERDRIVE | F INTERACT",32,GetScreenHeight()-35,12,GRAY);
        EndDrawing();
    }
    EnableCursor();CloseAudioDevice();CloseWindow();return 0;
}
