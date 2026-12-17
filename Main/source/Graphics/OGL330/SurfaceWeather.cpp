#include "stdafx.h"
#include "SurfaceWeather.h"
#include "ZzzCharacter.h"
#include "ZzzInterface.h"
#include "ZzzLodTerrain.h"
#include "CharacterManager.h"
#include "MapManager.h"
#include "OGL330Context.h"
#include <vector>
#include <fstream>
#include <sstream>
#include <string>
#include <cmath>

namespace
{
    struct SurfaceConfig
    {
        bool enabled = true;
        bool snowCover = true;
        bool tracks = true;
        bool shelter = true;
        bool wetness = true;
        float accumulationSeconds = 7.0f;
        float meltSeconds = 180.0f;
        float deviasBaseCover = 0.34f;
        float coverRadiusTiles = 20.0f;
        float trackLifetime = 34.0f;
        float trackSpacing = 42.0f;
        float trackOpacity = 0.50f;
        float trackWidthScale = 1.0f;
        float trackLengthScale = 1.0f;
    } cfg;

    struct TrackProfile
    {
        bool valid = false;
        float width = 18.0f;
        float length = 30.0f;
        float pressure = 1.0f;
        int feet = 2;
    } playerProfiles[7];

    struct Footprint
    {
        float x, y, z;
        float angle;
        float width, length;
        ULONGLONG born;
    };

    std::vector<Footprint> tracks;
    bool profilesLoaded = false;
    ULONGLONG nextConfigRead = 0;
    int currentWorld = -1;
    float snowCover = 0.0f;
    float wetness = 0.0f;
    float snowfall = 0.0f;
    bool playerExposed = true;
    bool haveTrackAnchor = false;
    float lastTrackX = 0.0f, lastTrackY = 0.0f;
    int nextFoot = 0;

    float Clamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
    float SmoothStep(float a, float b, float x)
    {
        if (a == b) return x < a ? 0.0f : 1.0f;
        float t = Clamp((x - a) / (b - a), 0.0f, 1.0f);
        return t * t * (3.0f - 2.0f * t);
    }
    float Hash01(unsigned x)
    {
        x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
        return (x & 0x00FFFFFFU) / 16777215.0f;
    }
    float ReadFloat(const char* name, float def, float lo, float hi)
    {
        char fallback[32], text[64];
        sprintf_s(fallback, "%.3f", def);
        GetPrivateProfileStringA("WeatherSurface", name, fallback, text, sizeof(text), ".\\config.ini");
        float v = static_cast<float>(atof(text));
        if (!std::isfinite(v)) return def;
        return Clamp(v, lo, hi);
    }

    bool IsDeviasExposedTile(int tx, int ty)
    {
        const int x = tx & TERRAIN_SIZE_MASK;
        const int y = ty & TERRAIN_SIZE_MASK;
        const int idx = y * TERRAIN_SIZE + x;
        const unsigned char layer = TerrainMappingLayer1[idx];
        // This is the same outdoors rule already used by original Pegasus for
        // Devias wind/snow leaves/walk-snow sound.
        return layer != 3 && layer < 10;
    }

    bool IsTileExposed(int worldId, int tx, int ty)
    {
        if (!cfg.shelter) return true;
        if (worldId == WD_2DEVIAS) return IsDeviasExposedTile(tx, ty);
        return true;
    }

    void LoadProfiles()
    {
        if (profilesLoaded) return;
        profilesLoaded = true;
        for (int i=0;i<7;++i) playerProfiles[i] = TrackProfile();

        std::ifstream file("Data/Shaders/PegasusPost/NCEmWeather/SurfaceTrackProfiles.txt");
        std::string line;
        while (std::getline(file, line))
        {
            if (line.empty() || line[0]=='/' || line[0]=='#') continue;
            std::istringstream ss(line);
            std::string domain, profile, approval;
            int id=0, variant=0, feet=0, b0=0,b1=0,b2=0,b3=0,flags=0;
            float width=0.f,length=0.f,pressure=0.f,clearance=0.f;
            ss >> domain >> id >> variant >> profile >> approval >> feet
               >> b0 >> b1 >> b2 >> b3 >> width >> length >> pressure >> clearance >> flags;
            if (!ss || domain != "PLAYER_CLASS" || id < 0 || id >= 7 || approval != "APPROVED") continue;
            playerProfiles[id].valid = true;
            playerProfiles[id].feet = feet;
            playerProfiles[id].width = width;
            playerProfiles[id].length = length;
            playerProfiles[id].pressure = pressure;
        }
        OGL330_Log("SurfaceWeather: NCEm SurfaceTrackProfiles loaded");
    }

    void ReadConfig()
    {
        const ULONGLONG now = GetTickCount64();
        if (now < nextConfigRead) return;
        nextConfigRead = now + 750;
        cfg.enabled = GetPrivateProfileIntA("WeatherSurface", "Enabled", 1, ".\\config.ini") != 0;
        cfg.snowCover = GetPrivateProfileIntA("WeatherSurface", "SnowCover", 1, ".\\config.ini") != 0;
        cfg.tracks = GetPrivateProfileIntA("WeatherSurface", "Footprints", 1, ".\\config.ini") != 0;
        cfg.shelter = GetPrivateProfileIntA("WeatherSurface", "Shelter", 1, ".\\config.ini") != 0;
        cfg.wetness = GetPrivateProfileIntA("WeatherSurface", "Wetness", 1, ".\\config.ini") != 0;
        cfg.accumulationSeconds = ReadFloat("SnowAccumulationSeconds", 7.f, .5f, 120.f);
        cfg.meltSeconds = ReadFloat("SnowMeltSeconds", 180.f, 5.f, 3600.f);
        cfg.deviasBaseCover = ReadFloat("DeviasBaseSnow", .34f, 0.f, 1.f);
        cfg.coverRadiusTiles = ReadFloat("SnowCoverRadiusTiles", 20.f, 6.f, 40.f);
        cfg.trackLifetime = ReadFloat("FootprintLifetime", 34.f, 3.f, 180.f);
        cfg.trackSpacing = ReadFloat("FootprintSpacing", 42.f, 12.f, 120.f);
        cfg.trackOpacity = ReadFloat("FootprintOpacity", .50f, .05f, .95f);
        cfg.trackWidthScale = ReadFloat("FootprintWidthScale", 1.f, .5f, 2.f);
        cfg.trackLengthScale = ReadFloat("FootprintLengthScale", 1.f, .5f, 2.f);
    }

    float NativeBaseSnow(int worldId)
    {
        if (worldId == WD_2DEVIAS) return cfg.deviasBaseCover;
        if (worldId == WD_57ICECITY || worldId == WD_58ICECITY_BOSS) return .42f;
        if (worldId == WD_62SANTA_TOWN) return .48f;
        return 0.f;
    }

    void AddFootprint()
    {
        if (!Hero || !cfg.tracks || snowCover < .12f || !playerExposed) return;

        const float x = Hero->Object.Position[0];
        const float y = Hero->Object.Position[1];
        const float ground = RequestTerrainHeight(x,y);
        if (std::fabs(Hero->Object.Position[2] - ground) > 85.f) return;

        const int baseClass = gCharacterManager.GetBaseClass(Hero->Class);
        TrackProfile p;
        if (baseClass >= 0 && baseClass < 7 && playerProfiles[baseClass].valid)
            p = playerProfiles[baseClass];

        const float angleDeg = Hero->Object.Angle[2];
        const float a = angleDeg * Q_PI / 180.f;
        const float rightX = cosf(a);
        const float rightY = sinf(a);
        const float side = nextFoot ? 1.f : -1.f;
        nextFoot ^= 1;

        Footprint fp = {};
        fp.width = p.width * cfg.trackWidthScale;
        fp.length = p.length * cfg.trackLengthScale;
        fp.x = x + rightX * side * fp.width * .48f;
        fp.y = y + rightY * side * fp.width * .48f;
        fp.z = RequestTerrainHeight(fp.x, fp.y) + 2.2f;
        fp.angle = angleDeg;
        fp.born = GetTickCount64();
        tracks.push_back(fp);
        if (tracks.size() > 320) tracks.erase(tracks.begin(), tracks.begin() + (tracks.size()-320));
    }

    void UpdateTracks(float dt)
    {
        if (!Hero || !cfg.tracks || !cfg.enabled)
        {
            haveTrackAnchor = false;
            return;
        }
        const float x=Hero->Object.Position[0], y=Hero->Object.Position[1];
        if (!haveTrackAnchor)
        {
            lastTrackX=x; lastTrackY=y; haveTrackAnchor=true; return;
        }
        const float dx=x-lastTrackX, dy=y-lastTrackY;
        const float dist2=dx*dx+dy*dy;
        if (dist2 >= cfg.trackSpacing*cfg.trackSpacing)
        {
            AddFootprint();
            lastTrackX=x; lastTrackY=y;
        }

        const ULONGLONG now=GetTickCount64();
        const float refill = 1.f + snowfall * 2.5f;
        for (size_t i=0;i<tracks.size();)
        {
            const float age = static_cast<float>(now-tracks[i].born)*.001f;
            if (age >= cfg.trackLifetime/refill) tracks.erase(tracks.begin()+i);
            else ++i;
        }
    }

    void RenderSnowTile(int tx, int ty)
    {
        if (tx < 0 || ty < 0 || tx >= TERRAIN_SIZE_MASK || ty >= TERRAIN_SIZE_MASK) return;
        if (!IsTileExposed(currentWorld,tx,ty)) return;
        const int x0=tx, y0=ty;
        const int idx=y0*TERRAIN_SIZE+x0;
        if ((TerrainWall[idx] & TW_NOGROUND) == TW_NOGROUND) return;

        const float nz=TerrainNormal[idx][2];
        const float up=SmoothStep(.26f,.82f,nz);
        if (up < .02f) return;
        float macro=Hash01(static_cast<unsigned>(x0*73856093u) ^ static_cast<unsigned>(y0*19349663u));
        macro=.76f + macro*(1.08f-.76f);
        const float mask=Clamp(snowCover*up*macro,0.f,1.f);
        if(mask<.025f) return;

        const float x=(float)tx*TERRAIN_SCALE;
        const float y=(float)ty*TERRAIN_SCALE;
        const float s=TERRAIN_SCALE;
        const float z0=RequestTerrainHeight(x,y)+1.4f;
        const float z1=RequestTerrainHeight(x+s,y)+1.4f;
        const float z2=RequestTerrainHeight(x+s,y+s)+1.4f;
        const float z3=RequestTerrainHeight(x,y+s)+1.4f;

        // NCEm's snow shade is blue-white, retaining a little underlying detail.
        const float alpha=.62f*mask;
        glColor4f(.90f,.94f,1.00f,alpha);
        glVertex3f(x,y,z0); glVertex3f(x+s,y,z1); glVertex3f(x+s,y+s,z2); glVertex3f(x,y+s,z3);
    }

    void RenderSnowCover()
    {
        if(!cfg.enabled || !cfg.snowCover || snowCover<.02f || !Hero) return;
        const int cx=(int)(Hero->Object.Position[0]/TERRAIN_SCALE);
        const int cy=(int)(Hero->Object.Position[1]/TERRAIN_SCALE);
        const int r=(int)cfg.coverRadiusTiles;
        glBegin(GL_QUADS);
        for(int dy=-r;dy<=r;++dy)
        {
            for(int dx=-r;dx<=r;++dx)
            {
                if(dx*dx+dy*dy>r*r) continue;
                RenderSnowTile(cx+dx,cy+dy);
            }
        }
        glEnd();
    }

    void RenderFootprint(const Footprint& fp, float fade)
    {
        const float a=fp.angle*Q_PI/180.f;
        const float rx=cosf(a), ry=sinf(a);
        const float fx=sinf(a), fy=-cosf(a);
        const float hw=fp.width*.50f, hl=fp.length*.50f;
        const int segments=14;
        glColor4f(.18f,.22f,.28f,cfg.trackOpacity*fade*Clamp(snowCover*1.4f,0.f,1.f));
        for(int i=0;i<segments;++i)
        {
            const float t0=(float)i/(float)segments*Q_PI*2.f;
            const float t1=(float)(i+1)/(float)segments*Q_PI*2.f;
            const float sy0=sinf(t0), sy1=sinf(t1);
            const float toe0=sy0>0.f ? 1.08f : .82f;
            const float toe1=sy1>0.f ? 1.08f : .82f;
            const float lx0=cosf(t0)*hw*toe0, ly0=sy0*hl;
            const float lx1=cosf(t1)*hw*toe1, ly1=sy1*hl;
            glVertex3f(fp.x,fp.y,fp.z);
            glVertex3f(fp.x+rx*lx0+fx*ly0, fp.y+ry*lx0+fy*ly0, fp.z);
            glVertex3f(fp.x+rx*lx1+fx*ly1, fp.y+ry*lx1+fy*ly1, fp.z);
        }
    }

    void RenderTracks()
    {
        if(!cfg.enabled || !cfg.tracks || tracks.empty()) return;
        const ULONGLONG now=GetTickCount64();
        const float refill=1.f+snowfall*2.5f;
        glBegin(GL_TRIANGLES);
        for(size_t i=0;i<tracks.size();++i)
        {
            const float age=static_cast<float>(now-tracks[i].born)*.001f;
            const float life=cfg.trackLifetime/refill;
            const float fade=Clamp(1.f-age/life,0.f,1.f);
            if(fade>.001f) RenderFootprint(tracks[i],fade);
        }
        glEnd();
    }
}

bool SurfaceWeather_IsSnowNativeMap(int worldId)
{
    return worldId==WD_2DEVIAS || worldId==WD_57ICECITY || worldId==WD_58ICECITY_BOSS || worldId==WD_62SANTA_TOWN;
}

bool SurfaceWeather_IsPlayerExposed()
{
    if(!Hero) return true;
    if(!cfg.shelter) return true;
    if(currentWorld==WD_2DEVIAS) return HeroTile!=3 && HeroTile<10;
    return true;
}

bool SurfaceWeather_IsPositionExposed(float worldX, float worldY)
{
    if(!cfg.shelter) return true;

    const int tx = static_cast<int>(worldX / TERRAIN_SCALE);
    const int ty = static_cast<int>(worldY / TERRAIN_SCALE);

    return IsTileExposed(currentWorld, tx, ty);
}

void SurfaceWeather_Update(int worldId, float rain, float storm, float snow, float blizzard, float dt)
{
    ReadConfig();
    LoadProfiles();
    if(worldId!=currentWorld)
    {
        currentWorld=worldId;
        tracks.clear(); haveTrackAnchor=false; nextFoot=0;
        snowCover=NativeBaseSnow(worldId);
        wetness=0.f;
    }
    playerExposed=SurfaceWeather_IsPlayerExposed();
    snowfall=Clamp(snow+blizzard,0.f,1.f);

    if(!cfg.enabled)
    {
        snowCover=0.f; wetness=0.f; tracks.clear(); return;
    }

    const float base=NativeBaseSnow(worldId);
    float snowTarget=base;
    if(snowfall>0.f) snowTarget=Clamp(base+(1.f-base)*snowfall,0.f,1.f);
    const float snowTime=(snowTarget>snowCover)?cfg.accumulationSeconds:cfg.meltSeconds;
    const float snowStep=Clamp(dt/snowTime,0.f,1.f);
    snowCover += (snowTarget-snowCover)*snowStep;

    const float wetTarget=cfg.wetness?Clamp(rain+storm,0.f,1.f):0.f;
    const float wetTime=wetTarget>wetness?4.f:22.f;
    wetness += (wetTarget-wetness)*Clamp(dt/wetTime,0.f,1.f);

    UpdateTracks(dt);
}

void SurfaceWeather_Render()
{
    if(!cfg.enabled || !Hero) return;
    if(snowCover<.02f && tracks.empty()) return;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.f,-1.f);
    RenderSnowCover();
    RenderTracks();
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDepthMask(GL_TRUE);
    glPopAttrib();
}

bool SurfaceWeather_GetState(SurfaceWeatherState* state)
{
    if(!state) return false;
    state->snowCover=snowCover;
    state->wetness=wetness;
    state->snowfall=snowfall;
    state->playerExposed=playerExposed;
    return cfg.enabled;
}

void SurfaceWeather_Shutdown()
{
    tracks.clear(); currentWorld=-1; snowCover=0.f; wetness=0.f; snowfall=0.f;
    playerExposed=true; haveTrackAnchor=false; nextFoot=0; nextConfigRead=0;
}
