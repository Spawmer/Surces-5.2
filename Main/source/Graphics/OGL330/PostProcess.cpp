#include "stdafx.h"
#include "PostProcess.h"
#include "ShaderProgram.h"
#include "OGL330Context.h"
#include "ZzzOpenglUtil.h"
#include "WeatherSystem.h"
#include "ViewDistance.h"
#include "SkySystem.h"
#include "SkyBox.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <cmath>

namespace {
ShaderProgram program;
ShaderProgram bloomProgram;
ShaderProgram worldProgram;
GLuint bloomFbo[2]={}, bloomTexture[2]={};
int bloomWidth=0, bloomHeight=0;
bool bloomFailed=false;
GLuint worldFbo=0, worldTexture=0;
int worldWidth=0, worldHeight=0;
bool worldFailed=false, worldAnnounced=false;
GLuint fbo=0, color=0, depth=0, stencil=0, vao=0, lut=0;
int width=0, height=0, lutSize=0;
GLint oldDraw=0, oldRead=0, oldBuffer=GL_BACK;
bool active=false, failed=false, announced=false;
bool uiModelPreview=false;
HGLRC owner=nullptr;
ULONGLONG nextConfig=0;
ULONGLONG nextWorldConfig=0;
int worldConfigMap=-9999;

struct Settings {
    bool enabled=true, bloom=true;
    float exposure=1.10f, contrast=1.18f, saturation=1.10f, gamma=2.2f, sharpen=.20f, lut=.20f;
    float bloomThreshold=.80f, bloomIntensity=.35f, bloomRadius=1.5f;
} cfg;

struct WorldSettings {
    bool enabled=true;
    bool fogEnabled=true;
    bool legacyModelLighting=true;
    bool legacyTerrainLighting=true;
    float lightingStrength=.45f;
    float ambient=.90f;
    float directional=.30f;
    float normalStrength=18.f;
    float legacyStrength=.75f;
    float legacyAmbient=.58f;
    float legacyDirectional=.85f;
    float tint[3]={1.f,1.f,1.f};
    float lightColor[3]={1.f,1.f,1.f};
    float lightDir[3]={-.45f,.30f,.84f};
    float fogColor[3]={.12f,.10f,.08f};
    float fogStart=.55f;
    float fogEnd=.98f;
    float fogOpacity=.25f;
} worldCfg;

// Static/map config is cached separately from the animated TOD/weather state.
// This lets TOD update EVERY FRAME while config.ini is still re-read only
// once per second.
WorldSettings worldBaseCfg;
bool worldBaseValid=false;

struct TODPreset {
    float sunColor[3];
    float sunIntensity;
    float ambientLevel;
    float ambientColor[3];
    float fogColor[3];
    float fogDensity;
    float dynamicLightIntensity;
};

struct TODSettings {
    bool enabled=true;
    bool autoCycle=false;
    bool useNCEmPresets=true;
    float configuredTime=18.f;
    float cycleMinutes=30.f;
    float strength=1.f;
    float currentTime=18.f;

    // Visual exposure of the WORLD only (HUD is rendered after this pass).
    // Anchors match Night, Dawn, Noon and Dusk.
    float phaseBrightness[4]={.52f,.88f,1.00f,.86f};

    // At midnight reduce legacy/screen directional lighting further so the
    // NCEm night preset actually reads as night instead of a dark dusk.
    float nightLighting=.55f;

    // Local emissive effects stay readable at night.
    float nightBloomBoost=1.35f;
} todCfg;

ULONGLONG nextTODConfig=0;
ULONGLONG todAnchorTick=0;
float todAnchorTime=18.f;
float todLastConfiguredTime=-999.f;
float todLastCycleMinutes=-999.f;
bool todLastAutoCycle=false;
bool todConfigInitialized=false;
float todBloomScale=1.f;
float todWorldBrightness=1.f;
int todLastLoggedHour=-1;

float ReadFloat(const char* name, float def, float lo, float hi) {
    char fallback[32], text[64]; sprintf_s(fallback,"%.3f",def);
    GetPrivateProfileStringA("PostProcess",name,fallback,text,sizeof(text),".\\config.ini");
    float v=static_cast<float>(atof(text));
    if(!std::isfinite(v)) return def;
    return v<lo?lo:(v>hi?hi:v);
}

float ReadFloatSection(const char* section,const char* name,float def,float lo,float hi) {
    char fallback[32], text[64]; sprintf_s(fallback,"%.3f",def);
    GetPrivateProfileStringA(section,name,fallback,text,sizeof(text),".\\config.ini");
    float v=static_cast<float>(atof(text));
    if(!std::isfinite(v)) return def;
    return v<lo?lo:(v>hi?hi:v);
}

void ReadVec3Section(const char* section,const char* name,float value[3],float lo,float hi) {
    char fallback[96], text[128];
    sprintf_s(fallback,"%.3f,%.3f,%.3f",value[0],value[1],value[2]);
    GetPrivateProfileStringA(section,name,fallback,text,sizeof(text),".\\config.ini");
    float x=value[0], y=value[1], z=value[2];
    if(sscanf_s(text,"%f,%f,%f",&x,&y,&z)==3 && std::isfinite(x) && std::isfinite(y) && std::isfinite(z)) {
        value[0]=x<lo?lo:(x>hi?hi:x);
        value[1]=y<lo?lo:(y>hi?hi:y);
        value[2]=z<lo?lo:(z>hi?hi:z);
    }
}


float ClampFloat(float v,float lo,float hi) {
    return v<lo?lo:(v>hi?hi:v);
}

float LerpFloat(float a,float b,float t) {
    return a+(b-a)*t;
}

float Smooth01(float t) {
    t=ClampFloat(t,0.f,1.f);
    return t*t*(3.f-2.f*t);
}

float Wrap24(float hour) {
    hour=fmodf(hour,24.f);
    if(hour<0.f) hour+=24.f;
    return hour;
}

bool FileExistsA(const char* path) {
    DWORD attr=GetFileAttributesA(path);
    return attr!=INVALID_FILE_ATTRIBUTES && (attr&FILE_ATTRIBUTE_DIRECTORY)==0;
}

float ReadIniFloatPath(const char* path,const char* section,const char* name,float fallback) {
    char text[96]={0};
    const char* missing="__PEGASUS_MISSING__";
    GetPrivateProfileStringA(section,name,missing,text,sizeof(text),path);
    if(strcmp(text,missing)==0) return fallback;
    float value=static_cast<float>(atof(text));
    return std::isfinite(value)?value:fallback;
}

void SetNCEmDefaultPreset(int index,TODPreset& p) {
    // Exact TOD values recovered from NCEm/Abyss Data/PostProcess/default.ini.
    if(index==0) { // Night
        p.sunColor[0]=.34f;p.sunColor[1]=.44f;p.sunColor[2]=.78f;
        p.sunIntensity=.78f;p.ambientLevel=.53f;
        p.ambientColor[0]=.30f;p.ambientColor[1]=.40f;p.ambientColor[2]=.72f;
        p.fogColor[0]=.06f;p.fogColor[1]=.08f;p.fogColor[2]=.16f;
        p.fogDensity=.22f;p.dynamicLightIntensity=2.2f;
    } else if(index==1) { // Dawn
        p.sunColor[0]=1.f;p.sunColor[1]=.62f;p.sunColor[2]=.35f;
        p.sunIntensity=.79f;p.ambientLevel=.19f;
        p.ambientColor[0]=.66f;p.ambientColor[1]=.70f;p.ambientColor[2]=.95f;
        p.fogColor[0]=.85f;p.fogColor[1]=.62f;p.fogColor[2]=.48f;
        p.fogDensity=.16f;p.dynamicLightIntensity=1.2f;
    } else if(index==2) { // Noon
        p.sunColor[0]=.939593f;p.sunColor[1]=1.f;p.sunColor[2]=.835443f;
        p.sunIntensity=.58f;p.ambientLevel=.40f;
        p.ambientColor[0]=.755435f;p.ambientColor[1]=.804316f;p.ambientColor[2]=.877637f;
        p.fogColor[0]=.966245f;p.fogColor[1]=.966245f;p.fogColor[2]=.966245f;
        p.fogDensity=.09f;p.dynamicLightIntensity=1.f;
    } else { // Dusk
        p.sunColor[0]=1.f;p.sunColor[1]=.45f;p.sunColor[2]=.22f;
        p.sunIntensity=.61f;p.ambientLevel=.31f;
        p.ambientColor[0]=.55f;p.ambientColor[1]=.56f;p.ambientColor[2]=.86f;
        p.fogColor[0]=.78f;p.fogColor[1]=.45f;p.fogColor[2]=.35f;
        p.fogDensity=.18f;p.dynamicLightIntensity=1.6f;
    }
}

void OverrideTODPresetFromIni(const char* path,const char* section,TODPreset& p) {
    if(!FileExistsA(path)) return;
    p.sunColor[0]=ReadIniFloatPath(path,section,"SunColorR",p.sunColor[0]);
    p.sunColor[1]=ReadIniFloatPath(path,section,"SunColorG",p.sunColor[1]);
    p.sunColor[2]=ReadIniFloatPath(path,section,"SunColorB",p.sunColor[2]);
    p.sunIntensity=ReadIniFloatPath(path,section,"SunIntensity",p.sunIntensity);
    p.ambientLevel=ReadIniFloatPath(path,section,"AmbientLevel",p.ambientLevel);
    p.ambientColor[0]=ReadIniFloatPath(path,section,"AmbientColorR",p.ambientColor[0]);
    p.ambientColor[1]=ReadIniFloatPath(path,section,"AmbientColorG",p.ambientColor[1]);
    p.ambientColor[2]=ReadIniFloatPath(path,section,"AmbientColorB",p.ambientColor[2]);
    p.fogColor[0]=ReadIniFloatPath(path,section,"FogColorR",p.fogColor[0]);
    p.fogColor[1]=ReadIniFloatPath(path,section,"FogColorG",p.fogColor[1]);
    p.fogColor[2]=ReadIniFloatPath(path,section,"FogColorB",p.fogColor[2]);
    p.fogDensity=ReadIniFloatPath(path,section,"FogDensity",p.fogDensity);
    p.dynamicLightIntensity=ReadIniFloatPath(path,section,"DynamicLightIntensity",p.dynamicLightIntensity);
}

void LoadTODPreset(int world,int index,TODPreset& p) {
    static const char* sections[4]={"TOD_Night","TOD_Dawn","TOD_Noon","TOD_Dusk"};
    SetNCEmDefaultPreset(index,p);
    if(!todCfg.useNCEmPresets) return;

    const char* defaultPath="Data\\Shaders\\PegasusPost\\NCEmTOD\\default.ini";
    OverrideTODPresetFromIni(defaultPath,sections[index],p);

    char mapPath[MAX_PATH];
    sprintf_s(mapPath,"Data\\Shaders\\PegasusPost\\NCEmTOD\\maps\\map%d.ini",world);
    OverrideTODPresetFromIni(mapPath,sections[index],p);
}

void ReadTODConfig() {
    ULONGLONG now=GetTickCount64();
    if(now<nextTODConfig) {
        if(todCfg.autoCycle && todConfigInitialized) {
            float elapsedMinutes=static_cast<float>(now-todAnchorTick)/60000.f;
            todCfg.currentTime=Wrap24(todAnchorTime + elapsedMinutes*(24.f/todCfg.cycleMinutes));
        } else {
            todCfg.currentTime=Wrap24(todCfg.configuredTime);
        }
        return;
    }
    nextTODConfig=now+1000;

    bool enabled=GetPrivateProfileIntA("TimeOfDay","Enabled",1,".\\config.ini")!=0;
    bool autoCycle=GetPrivateProfileIntA("TimeOfDay","AutoCycle",0,".\\config.ini")!=0;
    bool useNCEm=GetPrivateProfileIntA("TimeOfDay","UseNCEmPresets",1,".\\config.ini")!=0;
    float configured=ReadFloatSection("TimeOfDay","Time",18.f,0.f,24.f);
    if(configured>=24.f) configured=0.f;
    float cycle=ReadFloatSection("TimeOfDay","CycleMinutes",30.f,1.f,1440.f);
    float strength=ReadFloatSection("TimeOfDay","Strength",1.f,0.f,1.f);

    todCfg.phaseBrightness[0]=ReadFloatSection("TimeOfDay","NightBrightness",.52f,.15f,1.20f);
    todCfg.phaseBrightness[1]=ReadFloatSection("TimeOfDay","DawnBrightness",.88f,.30f,1.20f);
    todCfg.phaseBrightness[2]=ReadFloatSection("TimeOfDay","NoonBrightness",1.00f,.30f,1.30f);
    todCfg.phaseBrightness[3]=ReadFloatSection("TimeOfDay","DuskBrightness",.86f,.30f,1.20f);
    todCfg.nightLighting=ReadFloatSection("TimeOfDay","NightLighting",.55f,.20f,1.00f);
    todCfg.nightBloomBoost=ReadFloatSection("TimeOfDay","NightBloomBoost",1.35f,1.00f,1.80f);

    bool reanchor=!todConfigInitialized || autoCycle!=todLastAutoCycle ||
        fabsf(configured-todLastConfiguredTime)>.0001f ||
        fabsf(cycle-todLastCycleMinutes)>.0001f;

    todCfg.enabled=enabled;
    todCfg.autoCycle=autoCycle;
    todCfg.useNCEmPresets=useNCEm;
    todCfg.configuredTime=configured;
    todCfg.cycleMinutes=cycle;
    todCfg.strength=strength;

    if(reanchor) {
        todAnchorTick=now;
        todAnchorTime=configured;
        todLastConfiguredTime=configured;
        todLastCycleMinutes=cycle;
        todLastAutoCycle=autoCycle;
        todConfigInitialized=true;
    }

    if(todCfg.autoCycle) {
        float elapsedMinutes=static_cast<float>(now-todAnchorTick)/60000.f;
        todCfg.currentTime=Wrap24(todAnchorTime + elapsedMinutes*(24.f/todCfg.cycleMinutes));
    } else {
        todCfg.currentTime=Wrap24(todCfg.configuredTime);
    }
}

void BlendTODPreset(const TODPreset& a,const TODPreset& b,float t,TODPreset& out) {
    t=Smooth01(t);
    for(int c=0;c<3;++c) {
        out.sunColor[c]=LerpFloat(a.sunColor[c],b.sunColor[c],t);
        out.ambientColor[c]=LerpFloat(a.ambientColor[c],b.ambientColor[c],t);
        out.fogColor[c]=LerpFloat(a.fogColor[c],b.fogColor[c],t);
    }
    out.sunIntensity=LerpFloat(a.sunIntensity,b.sunIntensity,t);
    out.ambientLevel=LerpFloat(a.ambientLevel,b.ambientLevel,t);
    out.fogDensity=LerpFloat(a.fogDensity,b.fogDensity,t);
    out.dynamicLightIntensity=LerpFloat(a.dynamicLightIntensity,b.dynamicLightIntensity,t);
}

void GetTODLightDirection(float hour,float outDir[3]) {
    // NCEm's INI exposes TOD light colors/intensity but not the sun vector.
    // These four anchors recreate a continuous east -> overhead -> west cycle.
    static const float dirs[4][3]={
        { .35f,-.45f,.82f }, // night / moon
        {-.90f, .15f,.40f }, // dawn
        {-.35f, .20f,.92f }, // noon
        { .90f,-.10f,.38f }  // dusk
    };
    int a=0,b=1;
    float t=0.f;
    if(hour<6.f) {a=0;b=1;t=hour/6.f;}
    else if(hour<12.f) {a=1;b=2;t=(hour-6.f)/6.f;}
    else if(hour<18.f) {a=2;b=3;t=(hour-12.f)/6.f;}
    else {a=3;b=0;t=(hour-18.f)/6.f;}
    t=Smooth01(t);
    outDir[0]=LerpFloat(dirs[a][0],dirs[b][0],t);
    outDir[1]=LerpFloat(dirs[a][1],dirs[b][1],t);
    outDir[2]=LerpFloat(dirs[a][2],dirs[b][2],t);
    float len=sqrtf(outDir[0]*outDir[0]+outDir[1]*outDir[1]+outDir[2]*outDir[2]);
    if(len>.0001f) {
        outDir[0]/=len;outDir[1]/=len;outDir[2]/=len;
    }
}

void ApplyTimeOfDay(int world) {
    ReadTODConfig();
    todBloomScale=1.f;
    todWorldBrightness=1.f;
    if(!todCfg.enabled || todCfg.strength<=0.f) return;

    TODPreset presets[4];
    for(int i=0;i<4;++i) LoadTODPreset(world,i,presets[i]);

    float hour=todCfg.currentTime;
    int a=0,b=1;
    float t=0.f;
    const char* phase="Night->Dawn";
    if(hour<6.f) {a=0;b=1;t=hour/6.f;phase="Night->Dawn";}
    else if(hour<12.f) {a=1;b=2;t=(hour-6.f)/6.f;phase="Dawn->Noon";}
    else if(hour<18.f) {a=2;b=3;t=(hour-12.f)/6.f;phase="Noon->Dusk";}
    else {a=3;b=0;t=(hour-18.f)/6.f;phase="Dusk->Night";}

    TODPreset p;
    BlendTODPreset(presets[a],presets[b],t,p);
    float s=todCfg.strength;

    // Phase brightness is a world-only exposure curve. It deliberately leaves
    // 06:00/12:00/18:00 close to the already-good v1 look while making 00:00
    // unmistakably dark.
    float phaseBrightness=LerpFloat(todCfg.phaseBrightness[a],todCfg.phaseBrightness[b],Smooth01(t));
    todWorldBrightness=LerpFloat(1.f,phaseBrightness,s);

    // 1.0 at midnight, smoothly fading to 0.0 at 06:00 and 18:00.
    float nightFactor=0.f;
    if(hour<6.f) nightFactor=1.f-hour/6.f;
    else if(hour>=18.f) nightFactor=(hour-18.f)/6.f;
    nightFactor=Smooth01(nightFactor);

    float direction[3];
    GetTODLightDirection(hour,direction);
    for(int c=0;c<3;++c)
        worldCfg.lightDir[c]=LerpFloat(worldCfg.lightDir[c],direction[c],s);

    // Preserve each Pegasus map's base look while moving its chroma toward the
    // NCEm sun + ambient colors. Brightness is handled separately below.
    float ambientAvg=(p.ambientColor[0]+p.ambientColor[1]+p.ambientColor[2])/3.f;
    float sunAvg=(p.sunColor[0]+p.sunColor[1]+p.sunColor[2])/3.f;
    if(ambientAvg<.001f) ambientAvg=1.f;
    if(sunAvg<.001f) sunAvg=1.f;
    for(int c=0;c<3;++c) {
        float ambientChroma=p.ambientColor[c]/ambientAvg;
        float sunChroma=p.sunColor[c]/sunAvg;
        float chroma=ClampFloat(ambientChroma*.55f+sunChroma*.45f,.55f,1.45f);
        float targetTint=worldCfg.tint[c]*chroma;
        worldCfg.tint[c]=LerpFloat(worldCfg.tint[c],targetTint,s);
        worldCfg.lightColor[c]=LerpFloat(worldCfg.lightColor[c],p.sunColor[c],s);
        worldCfg.fogColor[c]=LerpFloat(worldCfg.fogColor[c],p.fogColor[c],s);
    }

    // Map NCEm's TOD intensities onto the legacy vertex-lighting ranges.
    float targetLegacyAmbient=ClampFloat(.25f+p.ambientLevel*.65f,.20f,.75f);
    float targetLegacyDirectional=ClampFloat(p.sunIntensity*1.05f,.25f,1.25f);

    // NCEm's raw night preset still carries a fairly high ambient/sun value.
    // Reduce only the midnight side of the cycle; Dawn/Noon/Dusk remain close
    // to v1 so the user's already-good 06/12/18 look is preserved.
    float nightLightScale=LerpFloat(1.f,todCfg.nightLighting,nightFactor);
    targetLegacyAmbient*=nightLightScale;
    targetLegacyDirectional*=nightLightScale;

    worldCfg.legacyAmbient=LerpFloat(worldCfg.legacyAmbient,targetLegacyAmbient,s);
    worldCfg.legacyDirectional=LerpFloat(worldCfg.legacyDirectional,targetLegacyDirectional,s);

    float targetScreenAmbient=ClampFloat(.72f+p.ambientLevel*.30f,.72f,1.02f);
    float targetScreenDirectional=ClampFloat(p.sunIntensity*.45f,.18f,.55f);
    targetScreenAmbient*=LerpFloat(1.f,.72f,nightFactor);
    targetScreenDirectional*=LerpFloat(1.f,.68f,nightFactor);
    worldCfg.ambient=LerpFloat(worldCfg.ambient,targetScreenAmbient,s);
    worldCfg.directional=LerpFloat(worldCfg.directional,targetScreenDirectional,s);

    // NCEm stores per-TOD FogDensity rather than separate start/end values.
    // Keep Pegasus map distances but increase atmospheric strength/distance
    // slightly as NCEm's density rises.
    float densityDelta=p.fogDensity-.09f;
    float targetFogOpacity=ClampFloat(.10f+p.fogDensity*1.30f,.14f,.46f);
    float targetFogStart=ClampFloat(worldCfg.fogStart-densityDelta*.80f,.25f,.80f);
    float targetFogEnd=ClampFloat(worldCfg.fogEnd-densityDelta*.35f,targetFogStart+.08f,1.f);
    worldCfg.fogOpacity=LerpFloat(worldCfg.fogOpacity,targetFogOpacity,s);
    worldCfg.fogStart=LerpFloat(worldCfg.fogStart,targetFogStart,s);
    worldCfg.fogEnd=LerpFloat(worldCfg.fogEnd,targetFogEnd,s);

    // NCEm boosts local/dynamic lights at night and dusk. Keep the scene dark
    // while emissive weapons, fire and skills remain visually alive.
    float dynamicBloom=ClampFloat(1.f+(p.dynamicLightIntensity-1.f)*.12f,1.f,1.18f);
    float nightBloom=LerpFloat(1.f,todCfg.nightBloomBoost,nightFactor);
    todBloomScale=LerpFloat(1.f,ClampFloat(dynamicBloom*nightBloom,1.f,1.55f),s);

    int hourInt=static_cast<int>(hour);
    if(hourInt!=todLastLoggedHour) {
        todLastLoggedHour=hourInt;
        OGL330_Log("TOD NCEm v2 map=%d time=%.2f phase=%s sun=%.2f ambient=%.2f fogDensity=%.3f brightness=%.2f bloom=%.2f auto=%d",
            world,hour,phase,p.sunIntensity,p.ambientLevel,p.fogDensity,todWorldBrightness,todBloomScale,todCfg.autoCycle?1:0);
    }
}


void ApplyWeatherVisuals()
{
    WeatherVisualState weather = {};
    if (!WeatherSystem_GetVisualState(&weather) || !weather.enabled) return;

    const float rain = ClampFloat(weather.rain, 0.f, 1.f);
    const float storm = ClampFloat(weather.storm, 0.f, 1.f);
    const float snow = ClampFloat(weather.snow, 0.f, 1.f);
    const float blizzard = ClampFloat(weather.blizzard, 0.f, 1.f);
    const float fog = ClampFloat(weather.fog, 0.f, 1.f);

    const float wet = ClampFloat(rain + storm, 0.f, 1.f);
    const float cold = ClampFloat(snow + blizzard, 0.f, 1.f);
    const float heavy = ClampFloat(storm + blizzard, 0.f, 1.f);

    // Rain / storm: cooler world, more atmosphere and less direct sunlight.
    if (wet > 0.f)
    {
        const float coolTint[3] = { .86f, .93f, 1.04f };
        const float rainFog[3] = { .22f, .27f, .34f };

        for (int c = 0; c < 3; ++c)
        {
            worldCfg.tint[c] = LerpFloat(worldCfg.tint[c], worldCfg.tint[c] * coolTint[c], wet * .55f);
            worldCfg.fogColor[c] = LerpFloat(worldCfg.fogColor[c], rainFog[c], wet * .55f);
        }

        worldCfg.legacyDirectional *= LerpFloat(1.f, .72f, wet);
        worldCfg.directional *= LerpFloat(1.f, .70f, wet);
        worldCfg.fogOpacity = ClampFloat(worldCfg.fogOpacity + .12f * wet, 0.f, .80f);
        worldCfg.fogStart = ClampFloat(worldCfg.fogStart - .08f * wet, .12f, .90f);
        worldCfg.fogEnd = ClampFloat(worldCfg.fogEnd - .08f * wet, worldCfg.fogStart + .08f, 1.f);
        todWorldBrightness *= LerpFloat(1.f, .90f, wet);
        todBloomScale *= LerpFloat(1.f, 1.08f, wet);
    }

    // Storm: strong darkening punctuated by lightning flashes.
    if (storm > 0.f)
    {
        const float flash = ClampFloat(weather.lightning, 0.f, 1.f);

        worldCfg.ambient *= LerpFloat(1.f, .82f, storm);
        worldCfg.legacyAmbient *= LerpFloat(1.f, .80f, storm);
        worldCfg.fogOpacity = ClampFloat(worldCfg.fogOpacity + .18f * storm, 0.f, .88f);
        worldCfg.fogStart = ClampFloat(worldCfg.fogStart - .10f * storm, .08f, .90f);
        worldCfg.fogEnd = ClampFloat(worldCfg.fogEnd - .14f * storm, worldCfg.fogStart + .07f, 1.f);

        todWorldBrightness *= LerpFloat(1.f, .76f, storm);
        todWorldBrightness = ClampFloat(todWorldBrightness + flash * .70f, .12f, 1.55f);
        todBloomScale *= 1.f + flash * .35f;

        if (flash > 0.f)
        {
            for (int c = 0; c < 3; ++c)
                worldCfg.lightColor[c] = LerpFloat(worldCfg.lightColor[c], 1.15f, flash * .80f);
            worldCfg.legacyDirectional += flash * .55f;
            worldCfg.directional += flash * .30f;
        }
    }

    // Snow / blizzard: pale atmospheric scattering and softer sunlight.
    if (cold > 0.f)
    {
        const float snowTint[3] = { .93f, .98f, 1.08f };
        const float snowFog[3] = { .72f, .80f, .90f };

        for (int c = 0; c < 3; ++c)
        {
            worldCfg.tint[c] = LerpFloat(worldCfg.tint[c], worldCfg.tint[c] * snowTint[c], cold * .60f);
            worldCfg.fogColor[c] = LerpFloat(worldCfg.fogColor[c], snowFog[c], cold * .65f);
        }

        worldCfg.legacyDirectional *= LerpFloat(1.f, .78f, cold);
        worldCfg.fogOpacity = ClampFloat(worldCfg.fogOpacity + .16f * cold, 0.f, .88f);
        todWorldBrightness *= LerpFloat(1.f, .94f, cold);
    }

    if (blizzard > 0.f)
    {
        worldCfg.fogOpacity = ClampFloat(worldCfg.fogOpacity + .28f * blizzard, 0.f, .94f);
        worldCfg.fogStart = ClampFloat(worldCfg.fogStart - .18f * blizzard, .05f, .85f);
        worldCfg.fogEnd = ClampFloat(worldCfg.fogEnd - .26f * blizzard, worldCfg.fogStart + .06f, .96f);
        worldCfg.ambient *= LerpFloat(1.f, .88f, blizzard);
        worldCfg.legacyAmbient *= LerpFloat(1.f, .86f, blizzard);
        todWorldBrightness *= LerpFloat(1.f, .84f, blizzard);
    }

    // Fog-only preset: no precipitation, just visibility reduction.
    if (fog > 0.f)
    {
        const float fogOnly[3] = { .46f, .48f, .50f };
        for (int c = 0; c < 3; ++c)
            worldCfg.fogColor[c] = LerpFloat(worldCfg.fogColor[c], fogOnly[c], fog * .65f);

        worldCfg.fogEnabled = true;
        worldCfg.fogOpacity = ClampFloat(worldCfg.fogOpacity + .45f * fog, 0.f, .94f);
        worldCfg.fogStart = ClampFloat(worldCfg.fogStart - .28f * fog, .04f, .80f);
        worldCfg.fogEnd = ClampFloat(worldCfg.fogEnd - .34f * fog, worldCfg.fogStart + .05f, .94f);
        todWorldBrightness *= LerpFloat(1.f, .88f, fog);
    }

    // Heavy weather gets a final visibility/contrast reduction.
    if (heavy > 0.f)
    {
        worldCfg.lightingStrength *= LerpFloat(1.f, .82f, heavy);
        worldCfg.normalStrength *= LerpFloat(1.f, .80f, heavy);
    }

    todWorldBrightness = ClampFloat(todWorldBrightness, .12f, 1.55f);
    todBloomScale = ClampFloat(todBloomScale, .75f, 1.75f);
}

void SetWorldDefaults(int world) {
    worldCfg=WorldSettings();

    // Neutral fallback for maps without a dedicated preset.
    worldCfg.lightingStrength=.38f;
    worldCfg.ambient=.92f;
    worldCfg.directional=.26f;
    worldCfg.normalStrength=18.f;
    worldCfg.fogOpacity=.18f;
    worldCfg.fogStart=.62f;
    worldCfg.fogEnd=.98f;

    switch(world) {
    case 0: // Lorencia
        worldCfg.lightingStrength=.55f;
        worldCfg.ambient=.88f;
        worldCfg.directional=.38f;
        worldCfg.tint[0]=1.07f; worldCfg.tint[1]=1.00f; worldCfg.tint[2]=.90f;
        worldCfg.lightColor[0]=1.14f; worldCfg.lightColor[1]=1.03f; worldCfg.lightColor[2]=.88f;
        worldCfg.fogColor[0]=.20f; worldCfg.fogColor[1]=.14f; worldCfg.fogColor[2]=.09f;
        worldCfg.fogStart=.52f; worldCfg.fogEnd=.96f; worldCfg.fogOpacity=.28f;
        break;
    case 1: // Dungeon
    case 4: // Lost Tower
        worldCfg.lightingStrength=.48f;
        worldCfg.ambient=.82f;
        worldCfg.directional=.30f;
        worldCfg.tint[0]=1.02f; worldCfg.tint[1]=.91f; worldCfg.tint[2]=.84f;
        worldCfg.lightColor[0]=1.10f; worldCfg.lightColor[1]=.86f; worldCfg.lightColor[2]=.72f;
        worldCfg.fogColor[0]=.07f; worldCfg.fogColor[1]=.05f; worldCfg.fogColor[2]=.045f;
        worldCfg.fogStart=.40f; worldCfg.fogEnd=.88f; worldCfg.fogOpacity=.38f;
        break;
    case 2: // Devias
        worldCfg.lightingStrength=.50f;
        worldCfg.ambient=.92f;
        worldCfg.directional=.30f;
        worldCfg.tint[0]=.90f; worldCfg.tint[1]=.98f; worldCfg.tint[2]=1.10f;
        worldCfg.lightColor[0]=.88f; worldCfg.lightColor[1]=1.00f; worldCfg.lightColor[2]=1.18f;
        worldCfg.fogColor[0]=.62f; worldCfg.fogColor[1]=.72f; worldCfg.fogColor[2]=.84f;
        worldCfg.fogStart=.42f; worldCfg.fogEnd=.90f; worldCfg.fogOpacity=.38f;
        break;
    case 3: // Noria
        worldCfg.lightingStrength=.46f;
        worldCfg.ambient=.90f;
        worldCfg.directional=.30f;
        worldCfg.tint[0]=.92f; worldCfg.tint[1]=1.07f; worldCfg.tint[2]=.94f;
        worldCfg.lightColor[0]=.90f; worldCfg.lightColor[1]=1.13f; worldCfg.lightColor[2]=.92f;
        worldCfg.fogColor[0]=.12f; worldCfg.fogColor[1]=.24f; worldCfg.fogColor[2]=.16f;
        worldCfg.fogStart=.52f; worldCfg.fogEnd=.94f; worldCfg.fogOpacity=.30f;
        break;
    case 7: // Atlans
        worldCfg.lightingStrength=.45f;
        worldCfg.ambient=.90f;
        worldCfg.directional=.24f;
        worldCfg.tint[0]=.84f; worldCfg.tint[1]=.97f; worldCfg.tint[2]=1.10f;
        worldCfg.lightColor[0]=.80f; worldCfg.lightColor[1]=1.02f; worldCfg.lightColor[2]=1.18f;
        worldCfg.fogColor[0]=.055f; worldCfg.fogColor[1]=.16f; worldCfg.fogColor[2]=.28f;
        worldCfg.fogStart=.38f; worldCfg.fogEnd=.86f; worldCfg.fogOpacity=.36f;
        break;
    case 8: // Tarkan
        worldCfg.lightingStrength=.48f;
        worldCfg.ambient=.88f;
        worldCfg.directional=.34f;
        worldCfg.tint[0]=1.06f; worldCfg.tint[1]=.98f; worldCfg.tint[2]=.84f;
        worldCfg.lightColor[0]=1.14f; worldCfg.lightColor[1]=1.00f; worldCfg.lightColor[2]=.78f;
        worldCfg.fogColor[0]=.28f; worldCfg.fogColor[1]=.22f; worldCfg.fogColor[2]=.14f;
        worldCfg.fogStart=.50f; worldCfg.fogEnd=.94f; worldCfg.fogOpacity=.28f;
        break;
    }
}

void ApplyWorldSection(const char* section) {
    worldCfg.enabled=GetPrivateProfileIntA(section,"Enabled",worldCfg.enabled?1:0,".\\config.ini")!=0;
    worldCfg.fogEnabled=GetPrivateProfileIntA(section,"FogEnabled",worldCfg.fogEnabled?1:0,".\\config.ini")!=0;
    worldCfg.legacyModelLighting=GetPrivateProfileIntA(section,"LegacyModelLighting",worldCfg.legacyModelLighting?1:0,".\\config.ini")!=0;
    worldCfg.legacyTerrainLighting=GetPrivateProfileIntA(section,"LegacyTerrainLighting",worldCfg.legacyTerrainLighting?1:0,".\\config.ini")!=0;
    worldCfg.lightingStrength=ReadFloatSection(section,"LightingStrength",worldCfg.lightingStrength,0.f,1.f);
    worldCfg.ambient=ReadFloatSection(section,"Ambient",worldCfg.ambient,.20f,1.50f);
    worldCfg.directional=ReadFloatSection(section,"Directional",worldCfg.directional,0.f,1.f);
    worldCfg.normalStrength=ReadFloatSection(section,"NormalStrength",worldCfg.normalStrength,0.f,80.f);
    worldCfg.legacyStrength=ReadFloatSection(section,"LegacyStrength",worldCfg.legacyStrength,0.f,1.f);
    worldCfg.legacyAmbient=ReadFloatSection(section,"LegacyAmbient",worldCfg.legacyAmbient,.05f,1.50f);
    worldCfg.legacyDirectional=ReadFloatSection(section,"LegacyDirectional",worldCfg.legacyDirectional,0.f,1.50f);
    worldCfg.fogStart=ReadFloatSection(section,"FogStart",worldCfg.fogStart,0.f,.99f);
    worldCfg.fogEnd=ReadFloatSection(section,"FogEnd",worldCfg.fogEnd,.01f,1.f);
    if(worldCfg.fogEnd<=worldCfg.fogStart+.01f) worldCfg.fogEnd=worldCfg.fogStart+.01f;
    if(worldCfg.fogEnd>1.f) worldCfg.fogEnd=1.f;
    worldCfg.fogOpacity=ReadFloatSection(section,"FogOpacity",worldCfg.fogOpacity,0.f,1.f);
    ReadVec3Section(section,"TintColor",worldCfg.tint,0.f,2.f);
    ReadVec3Section(section,"LightColor",worldCfg.lightColor,0.f,2.f);
    ReadVec3Section(section,"LightDirection",worldCfg.lightDir,-2.f,2.f);
    ReadVec3Section(section,"FogColor",worldCfg.fogColor,0.f,2.f);
}

void ReadWorldConfig(int world) {
    const ULONGLONG now=GetTickCount64();

    // Only expensive/static INI parsing is throttled to 1 second.
    const bool reloadBase =
        !worldBaseValid ||
        world!=worldConfigMap ||
        now>=nextWorldConfig;

    if(reloadBase) {
        if(world!=worldConfigMap) worldAnnounced=false;

        worldConfigMap=world;
        nextWorldConfig=now+1000;

        SetWorldDefaults(world);
        ApplyWorldSection("WorldLighting");

        char section[64];
        sprintf_s(section,"WorldLighting_%d",world);
        ApplyWorldSection(section);

        // Save the untouched map/static lighting. TOD + Weather are applied
        // from this clean base every frame so values never accumulate.
        worldBaseCfg=worldCfg;
        worldBaseValid=true;
    }

    // IMPORTANT: animated state is rebuilt every rendered frame.
    // ReadTODConfig() still reads config.ini only once/second internally,
    // but while AutoCycle=1 its currentTime is calculated continuously from
    // GetTickCount64(). This removes the old 1-second shadow/light stepping.
    worldCfg=worldBaseCfg;

    ApplyTimeOfDay(world);
    ApplyWeatherVisuals();

    // Normalize every frame after TOD/weather changed the direction.
    float dirLen=sqrtf(worldCfg.lightDir[0]*worldCfg.lightDir[0]+
                       worldCfg.lightDir[1]*worldCfg.lightDir[1]+
                       worldCfg.lightDir[2]*worldCfg.lightDir[2]);

    if(dirLen>0.0001f) {
        worldCfg.lightDir[0]/=dirLen;
        worldCfg.lightDir[1]/=dirLen;
        worldCfg.lightDir[2]/=dirLen;
    } else {
        worldCfg.lightDir[0]=0.f;
        worldCfg.lightDir[1]=0.f;
        worldCfg.lightDir[2]=1.f;
    }
}
void ReadConfig() {
    if(GetTickCount64()<nextConfig) return;
    nextConfig=GetTickCount64()+1000;
    cfg.enabled=GetPrivateProfileIntA("PostProcess","Enabled",1,".\\config.ini")!=0;
    cfg.exposure=ReadFloat("Exposure",1.10f,.25f,3.f);
    cfg.contrast=ReadFloat("Contrast",1.18f,.5f,1.6f);
    cfg.saturation=ReadFloat("Saturation",1.10f,0.f,1.6f);
    cfg.gamma=ReadFloat("Gamma",2.2f,1.4f,3.f);
    cfg.sharpen=ReadFloat("Sharpen",.20f,0.f,.5f);
    cfg.lut=ReadFloat("LUTStrength",.20f,0.f,1.f);
    cfg.bloom=GetPrivateProfileIntA("PostProcess","BloomEnabled",1,".\\config.ini")!=0;
    cfg.bloomThreshold=ReadFloat("BloomThreshold",.80f,0.f,1.5f);
    cfg.bloomIntensity=ReadFloat("BloomIntensity",.35f,0.f,1.f);
    cfg.bloomRadius=ReadFloat("BloomRadius",1.5f,.5f,3.f);
}
bool Errors(const char* where) {
    bool found=false;
    for(int i=0;i<32;++i) { GLenum e=glGetError(); if(!e) break; OGL330_Log("PostProcess GL error %s: 0x%x",where,e); found=true; }
    return found;
}
void LoadLut() {
    std::ifstream file("Data/Shaders/PegasusPost/look2.cube");
    std::string line; std::vector<float> values; int size=0;
    while(std::getline(file,line)) {
        std::istringstream row(line); std::string key;
        if(line.find("LUT_3D_SIZE")==0) { row>>key>>size; if(size<2||size>64) return; }
        else { float r,g,b; if(row>>r>>g>>b) {values.push_back(r);values.push_back(g);values.push_back(b);} }
    }
    if(size<2 || values.size()!=static_cast<size_t>(size)*size*size*3) {OGL330_Log("PostProcess LUT unavailable; grading without LUT");return;}
    GLint binding=0, unpack=0, alignment=0, rowLength=0, imageHeight=0, skipRows=0, skipPixels=0, skipImages=0;
    glGetIntegerv(GL_TEXTURE_BINDING_3D,&binding);glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&unpack);
    glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);glPixelStorei(GL_UNPACK_IMAGE_HEIGHT,0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS,0);glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);glPixelStorei(GL_UNPACK_SKIP_IMAGES,0);
    glGenTextures(1,&lut);glBindTexture(GL_TEXTURE_3D,lut);
    glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_WRAP_R,GL_CLAMP_TO_EDGE);
    glTexImage3D(GL_TEXTURE_3D,0,GL_RGB16F,size,size,size,0,GL_RGB,GL_FLOAT,values.data());
    lutSize=size;glBindTexture(GL_TEXTURE_3D,binding);glPopClientAttrib();glBindBuffer(GL_PIXEL_UNPACK_BUFFER,unpack);
    OGL330_Log("PostProcess LUT loaded: look2.cube, %d cubed",size);
}
void Capture(const char* path, GLuint target, GLenum buffer) {
    GLint read=0, readBuffer=0, pack=0;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);glBindFramebuffer(GL_READ_FRAMEBUFFER,target);
    glGetIntegerv(GL_READ_BUFFER,&readBuffer);glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pack);
    glReadBuffer(buffer);glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_SKIP_ROWS,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);
    const DWORD stride=(width*3+3)&~3;
    std::vector<unsigned char> pixels(static_cast<size_t>(stride)*height);
    glPixelStorei(GL_PACK_ALIGNMENT,4);glReadPixels(0,0,width,height,GL_BGR,GL_UNSIGNED_BYTE,pixels.data());
    bool error=Errors("capture");glPopClientAttrib();glBindBuffer(GL_PIXEL_PACK_BUFFER,pack);glReadBuffer(readBuffer);glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
    if(error) return;
    BITMAPFILEHEADER fh={};BITMAPINFOHEADER ih={};fh.bfType=0x4d42;fh.bfOffBits=sizeof(fh)+sizeof(ih);fh.bfSize=fh.bfOffBits+static_cast<DWORD>(pixels.size());
    ih.biSize=sizeof(ih);ih.biWidth=width;ih.biHeight=height;ih.biPlanes=1;ih.biBitCount=24;ih.biSizeImage=static_cast<DWORD>(pixels.size());
    FILE* out=nullptr;if(!fopen_s(&out,path,"wb")) {fwrite(&fh,sizeof(fh),1,out);fwrite(&ih,sizeof(ih),1,out);fwrite(pixels.data(),pixels.size(),1,out);fclose(out);OGL330_Log("PostProcess capture: %s",path);}
}
bool Allocate(int w,int h) {
    if(!program.IsValid()) {
        owner=wglGetCurrentContext();
        if(!program.LoadFromFiles("Data/Shaders/PegasusPost/fullscreen.vs","Data/Shaders/PegasusPost/post.fs")) return false;
        glGenVertexArrays(1,&vao);LoadLut();
    }
    if(w==width && h==height && fbo) return true;

    GLint texture=0, renderbuffer=0, unpack=0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);
    glGetIntegerv(GL_RENDERBUFFER_BINDING,&renderbuffer);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&unpack);

    if(!fbo) {
        glGenFramebuffers(1,&fbo);
        glGenTextures(1,&color);
        glGenTextures(1,&depth);
        glGenRenderbuffers(1,&stencil);
    }

    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);

    glBindTexture(GL_TEXTURE_2D,color);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);

    // Sampleable depth for atmospheric fog + screen-space directional lighting.
    glBindTexture(GL_TEXTURE_2D,depth);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,w,h,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);

    // Preserve stencil as a separate attachment; legacy code can keep using it if needed.
    glBindRenderbuffer(GL_RENDERBUFFER,stencil);
    glRenderbufferStorage(GL_RENDERBUFFER,GL_STENCIL_INDEX8,w,h);

    glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color,0);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depth,0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_RENDERBUFFER,stencil);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glReadBuffer(GL_COLOR_ATTACHMENT0);

    bool ok=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;

    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,oldDraw);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,oldRead);
    glBindTexture(GL_TEXTURE_2D,texture);
    glBindRenderbuffer(GL_RENDERBUFFER,renderbuffer);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,unpack);

    if(Errors("allocate")) ok=false;
    if(ok) {
        width=w;height=h;
        OGL330_Log("PostProcess FBO ready %dx%d RGBA8 + sampleable depth + stencil",w,h);
    }
    return ok;
}

bool AllocateWorldTarget(int w,int h) {
    if(w==worldWidth && h==worldHeight && worldFbo && worldTexture) return true;

    GLint texture=0, savedDraw=0, savedRead=0, savedDrawBuffer=0, savedReadBuffer=0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&savedDraw);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&savedRead);
    glGetIntegerv(GL_DRAW_BUFFER,&savedDrawBuffer);
    glGetIntegerv(GL_READ_BUFFER,&savedReadBuffer);

    if(!worldFbo) glGenFramebuffers(1,&worldFbo);
    if(!worldTexture) glGenTextures(1,&worldTexture);

    glBindTexture(GL_TEXTURE_2D,worldTexture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);

    glBindFramebuffer(GL_FRAMEBUFFER,worldFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,worldTexture,0);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glReadBuffer(GL_COLOR_ATTACHMENT0);

    bool ok=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;

    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,savedDraw);
    glDrawBuffer(savedDrawBuffer);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,savedRead);
    glReadBuffer(savedReadBuffer);
    glBindTexture(GL_TEXTURE_2D,texture);

    if(Errors("world target allocation")) ok=false;
    if(ok) {
        worldWidth=w;worldHeight=h;
        OGL330_Log("WorldLighting target ready %dx%d",w,h);
    }
    return ok;
}
}



void PostProcess_UpdateWorldLighting(int worldId) {
    ReadWorldConfig(worldId);

    // Update TOD/weather sky BEFORE RenderMainScene so the real SkyDome
    // can use the correct colors while it draws behind the world.
    SkySystem_Update(worldId, todCfg.currentTime, worldCfg.fogColor);
}

static bool GetLegacyWorldLighting(bool terrain, float direction[3], float lightColor[3],
                                   float* ambient, float* directional, float* strength) {
    // UI character/photo viewers must use their own neutral legacy lighting.
    // World TOD/weather lighting is correct for map geometry but can turn a
    // UI preview into a dark silhouette at night.
    if(!terrain && uiModelPreview) return false;
    if(!worldCfg.enabled) return false;
    if(terrain ? !worldCfg.legacyTerrainLighting : !worldCfg.legacyModelLighting) return false;

    if(direction) {
        direction[0]=worldCfg.lightDir[0];
        direction[1]=worldCfg.lightDir[1];
        direction[2]=worldCfg.lightDir[2];
    }
    if(lightColor) {
        lightColor[0]=worldCfg.lightColor[0];
        lightColor[1]=worldCfg.lightColor[1];
        lightColor[2]=worldCfg.lightColor[2];
    }
    if(ambient) *ambient=worldCfg.legacyAmbient;
    if(directional) *directional=worldCfg.legacyDirectional;
    if(strength) *strength=worldCfg.legacyStrength;
    return true;
}

void PostProcess_SetUIModelPreview(bool enabled) {
    uiModelPreview=enabled;
}

bool PostProcess_IsUIModelPreview() {
    return uiModelPreview;
}

bool PostProcess_GetLegacyModelLighting(float direction[3], float lightColor[3],
                                        float* ambient, float* directional, float* strength) {
    return GetLegacyWorldLighting(false,direction,lightColor,ambient,directional,strength);
}

bool PostProcess_GetLegacyTerrainLighting(float direction[3], float lightColor[3],
                                          float* ambient, float* directional, float* strength) {
    return GetLegacyWorldLighting(true,direction,lightColor,ambient,directional,strength);
}

void PostProcess_Begin(int w,int h) {
    active=false;ReadConfig();
    if(!cfg.enabled || failed || !OGL330_IsCompatibilityActive() || w<1 || h<1 || w>8192 || h>8192) return;
    Errors("before legacy capture");
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&oldDraw);glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&oldRead);glGetIntegerv(GL_DRAW_BUFFER,&oldBuffer);
    if(!Allocate(w,h)) {failed=true;OGL330_Log("PostProcess bypass: initialization failed");return;}
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);active=true;
}
void PostProcess_WorldLighting(int worldId) {
    if(!active || worldFailed) return;

    ReadWorldConfig(worldId);

    // Sky state was already updated before RenderMainScene and the real
    // geometry SkyDome has already been drawn into the scene FBO.
    SkyVisualState skyState = {};
    const bool skyActive = SkySystem_GetState(&skyState);

    if(!worldCfg.enabled && !skyActive) return;

    Errors("before world lighting");

    if(!worldProgram.IsValid() &&
       !worldProgram.LoadFromFiles("Data/Shaders/PegasusPost/fullscreen.vs","Data/Shaders/PegasusPost/world_lighting.fs")) {
        worldFailed=true;
        OGL330_Log("WorldLighting disabled: shader load failed");
        return;
    }
    if(!AllocateWorldTarget(width,height)) {
        worldFailed=true;
        OGL330_Log("WorldLighting disabled: target allocation failed");
        return;
    }

    GLint draw=0, read=0, buffer=0, savedProgram=0, savedVao=0, savedActive=0;
    GLint sampler0=0, sampler1=0, tex0=0, tex1=0, unpack=0;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);
    glGetIntegerv(GL_DRAW_BUFFER,&buffer);
    glGetIntegerv(GL_CURRENT_PROGRAM,&savedProgram);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&savedVao);
    glGetIntegerv(GL_ACTIVE_TEXTURE,&savedActive);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&unpack);

    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);

    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_SAMPLER_BINDING,&sampler0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&tex0);
    glBindSampler(0,0);
    glBindTexture(GL_TEXTURE_2D,color);

    glActiveTexture(GL_TEXTURE1);
    glGetIntegerv(GL_SAMPLER_BINDING,&sampler1);
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&tex1);
    glBindSampler(1,0);
    glBindTexture(GL_TEXTURE_2D,depth);

    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,worldFbo);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glViewport(0,0,width,height);

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_BLEND);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_FOG);
    glDisable(GL_LIGHTING);
    glDisable(GL_COLOR_LOGIC_OP);
    glDisable(GL_FRAMEBUFFER_SRGB);
    glDisable(GL_RASTERIZER_DISCARD);
    for(int i=0;i<6;++i) glDisable(GL_CLIP_PLANE0+i);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);

    glBindVertexArray(vao);
    worldProgram.Use();
    glUniform1i(worldProgram.GetUniformLocation("scene"),0);
    glUniform1i(worldProgram.GetUniformLocation("depthTex"),1);
    glUniform2f(worldProgram.GetUniformLocation("texel"),1.f/width,1.f/height);
    glUniform1f(worldProgram.GetUniformLocation("nearPlane"),CameraViewNear);
    glUniform1f(worldProgram.GetUniformLocation("farPlane"),ViewDistance_GetProjectionFar());
    glUniform1f(worldProgram.GetUniformLocation("lightingStrength"),worldCfg.enabled?worldCfg.lightingStrength:0.0f);
    glUniform1f(worldProgram.GetUniformLocation("ambientLevel"),worldCfg.ambient);
    glUniform1f(worldProgram.GetUniformLocation("directionalLevel"),worldCfg.enabled?worldCfg.directional:0.0f);
    glUniform1f(worldProgram.GetUniformLocation("normalStrength"),worldCfg.normalStrength);
    glUniform3f(worldProgram.GetUniformLocation("tintColor"),worldCfg.tint[0],worldCfg.tint[1],worldCfg.tint[2]);
    glUniform3f(worldProgram.GetUniformLocation("lightColor"),worldCfg.lightColor[0],worldCfg.lightColor[1],worldCfg.lightColor[2]);
    glUniform3f(worldProgram.GetUniformLocation("lightDir"),worldCfg.lightDir[0],worldCfg.lightDir[1],worldCfg.lightDir[2]);
    glUniform1i(worldProgram.GetUniformLocation("fogEnabled"),worldCfg.fogEnabled?1:0);
    glUniform3f(worldProgram.GetUniformLocation("fogColor"),worldCfg.fogColor[0],worldCfg.fogColor[1],worldCfg.fogColor[2]);
    glUniform1f(worldProgram.GetUniformLocation("fogStart"),worldCfg.fogStart);
    glUniform1f(worldProgram.GetUniformLocation("fogEnd"),worldCfg.fogEnd);
    glUniform1f(worldProgram.GetUniformLocation("fogOpacity"),worldCfg.fogOpacity);
    glUniform1f(worldProgram.GetUniformLocation("worldBrightness"),todWorldBrightness);

    float viewFogReference=ViewDistance_GetProjectionFar();
    float viewBlurStart=3200.f, viewBlurEnd=12000.f;
    float viewBlurStrength=.72f, viewBlurRadius=2.20f, viewHorizonStrength=.88f;
    bool viewBlurEnabled=false;

    if(ViewDistance_GetPostSettings(
        &viewFogReference,&viewBlurEnabled,&viewBlurStart,&viewBlurEnd,
        &viewBlurStrength,&viewBlurRadius,&viewHorizonStrength))
    {
        glUniform1i(worldProgram.GetUniformLocation("viewDistanceEnabled"),1);
    }
    else
    {
        glUniform1i(worldProgram.GetUniformLocation("viewDistanceEnabled"),0);
    }

    glUniform1f(worldProgram.GetUniformLocation("fogReferenceFar"),viewFogReference);
    glUniform1i(worldProgram.GetUniformLocation("distanceBlurEnabled"),viewBlurEnabled?1:0);
    glUniform1f(worldProgram.GetUniformLocation("distanceBlurStart"),viewBlurStart);
    glUniform1f(worldProgram.GetUniformLocation("distanceBlurEnd"),viewBlurEnd);
    glUniform1f(worldProgram.GetUniformLocation("distanceBlurStrength"),viewBlurStrength);
    glUniform1f(worldProgram.GetUniformLocation("distanceBlurRadius"),viewBlurRadius);
    glUniform1f(worldProgram.GetUniformLocation("horizonStrength"),viewHorizonStrength);

    glUniform1i(worldProgram.GetUniformLocation("skyEnabled"),skyActive?1:0);
    glUniform1i(worldProgram.GetUniformLocation("skyStarsEnabled"),(skyActive && skyState.starsEnabled)?1:0);
    glUniform3f(worldProgram.GetUniformLocation("skyTopColor"),
        skyState.topColor[0],skyState.topColor[1],skyState.topColor[2]);
    glUniform3f(worldProgram.GetUniformLocation("skyHorizonColor"),
        skyState.horizonColor[0],skyState.horizonColor[1],skyState.horizonColor[2]);
    glUniform1f(worldProgram.GetUniformLocation("skyIntensity"),skyState.intensity);
    glUniform1f(worldProgram.GetUniformLocation("skyStarIntensity"),skyState.starIntensity);
    glUniform1f(worldProgram.GetUniformLocation("skyStarDensity"),skyState.starDensity);
    glUniform1f(worldProgram.GetUniformLocation("skyHorizonHeight"),skyState.horizonHeight);
    glUniform1f(worldProgram.GetUniformLocation("skyHorizonSoftness"),skyState.horizonSoftness);
    glUniform1f(worldProgram.GetUniformLocation("skyHorizonFogBlend"),skyState.horizonFogBlend);
    glUniform1f(worldProgram.GetUniformLocation("skyYaw"),CameraAngle[2]);
    glUniform1f(worldProgram.GetUniformLocation("skyTimeSeconds"),
        static_cast<float>(GetTickCount64())*0.001f);

    glDrawArrays(GL_TRIANGLES,0,3);

    bool error=Errors("world lighting draw");

    if(!error) {
        // Copy only the processed world color back. Preserve original depth/stencil for legacy UI and selection.
        glBindFramebuffer(GL_READ_FRAMEBUFFER,worldFbo);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        glBlitFramebuffer(0,0,width,height,0,0,width,height,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        error=Errors("world lighting blit");
    }

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D,tex0);
    glBindSampler(0,sampler0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D,tex1);
    glBindSampler(1,sampler1);
    glBindVertexArray(savedVao);
    glUseProgram(savedProgram);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,unpack);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
    glPopAttrib();
    glActiveTexture(savedActive);

    if(error) {
        worldFailed=true;
        OGL330_Log("WorldLighting disabled after GL failure; base postprocess remains active");
    } else if(!worldAnnounced) {
        OGL330_Log("WorldLighting PASS map=%d strength=%.2f ambient=%.2f directional=%.2f fog=%d start=%.2f end=%.2f opacity=%.2f",
            worldId,worldCfg.lightingStrength,worldCfg.ambient,worldCfg.directional,worldCfg.fogEnabled?1:0,
            worldCfg.fogStart,worldCfg.fogEnd,worldCfg.fogOpacity);
        worldAnnounced=true;
    }
}

void PostProcess_Bloom() {
    if(!active || !cfg.bloom || cfg.bloomIntensity<=0.f || bloomFailed) return;
    Errors("before bloom");
    GLint draw=0, read=0, buffer=0, savedProgram=0, savedVao=0, savedActive=0, sampler=0, unpack=0;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);glGetIntegerv(GL_DRAW_BUFFER,&buffer);
    glGetIntegerv(GL_CURRENT_PROGRAM,&savedProgram);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&savedVao);glGetIntegerv(GL_ACTIVE_TEXTURE,&savedActive);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&unpack);
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glActiveTexture(GL_TEXTURE0);glGetIntegerv(GL_SAMPLER_BINDING,&sampler);glBindSampler(0,0);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
    if(!bloomProgram.IsValid() && !bloomProgram.LoadFromFiles("Data/Shaders/PegasusPost/fullscreen.vs","Data/Shaders/PegasusPost/bloom.fs")) bloomFailed=true;
    const int bw=(width+3)/4, bh=(height+3)/4;
    if(!bloomFailed && (bw!=bloomWidth || bh!=bloomHeight)) {
        if(!bloomFbo[0]) {glGenFramebuffers(2,bloomFbo);glGenTextures(2,bloomTexture);}
        for(int i=0;i<2;++i) {
            glBindTexture(GL_TEXTURE_2D,bloomTexture[i]);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,bw,bh,0,GL_RGBA,GL_FLOAT,nullptr);
            glBindFramebuffer(GL_FRAMEBUFFER,bloomFbo[i]);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,bloomTexture[i],0);
            glDrawBuffer(GL_COLOR_ATTACHMENT0);glReadBuffer(GL_COLOR_ATTACHMENT0);
            if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) bloomFailed=true;
        }
        if(Errors("bloom allocation")) bloomFailed=true;
        if(!bloomFailed) {bloomWidth=bw;bloomHeight=bh;OGL330_Log("Bloom ready %dx%d; threshold=%.2f intensity=%.2f radius=%.2f; before UI",bw,bh,cfg.bloomThreshold,cfg.bloomIntensity*todBloomScale,cfg.bloomRadius);}
    }
    if(!bloomFailed) {
        glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);glDisable(GL_STENCIL_TEST);glDisable(GL_SCISSOR_TEST);
        glDisable(GL_CULL_FACE);glDisable(GL_FOG);glDisable(GL_LIGHTING);glDisable(GL_COLOR_LOGIC_OP);glDisable(GL_FRAMEBUFFER_SRGB);glDisable(GL_RASTERIZER_DISCARD);
        for(int i=0;i<6;++i) glDisable(GL_CLIP_PLANE0+i);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);glViewport(0,0,bw,bh);
        glBindVertexArray(vao);bloomProgram.Use();
        glUniform1i(bloomProgram.GetUniformLocation("source"),0);
        glUniform1f(bloomProgram.GetUniformLocation("threshold"),cfg.bloomThreshold);
        glUniform1f(bloomProgram.GetUniformLocation("intensity"),cfg.bloomIntensity*todBloomScale);
        const GLint mode=bloomProgram.GetUniformLocation("mode"), step=bloomProgram.GetUniformLocation("stepUV");
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,bloomFbo[0]);glBindTexture(GL_TEXTURE_2D,color);
        glUniform1i(mode,0);glUniform2f(step,1.f/width,1.f/height);glDrawArrays(GL_TRIANGLES,0,3);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,bloomFbo[1]);glBindTexture(GL_TEXTURE_2D,bloomTexture[0]);
        glUniform1i(mode,1);glUniform2f(step,cfg.bloomRadius/bw,0.f);glDrawArrays(GL_TRIANGLES,0,3);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,bloomFbo[0]);glBindTexture(GL_TEXTURE_2D,bloomTexture[1]);
        glUniform2f(step,0.f,cfg.bloomRadius/bh);glDrawArrays(GL_TRIANGLES,0,3);
        if(Errors("bloom bright/blur")) bloomFailed=true;
        if(!bloomFailed) {
            // Screen blend: scene + bloom * (1-scene), preserving alpha/depth and avoiding clipping.
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);glDrawBuffer(buffer);glViewport(0,0,width,height);
            glBindTexture(GL_TEXTURE_2D,bloomTexture[0]);glUniform1i(mode,2);
            glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);glEnable(GL_BLEND);glBlendEquation(GL_FUNC_ADD);glBlendFunc(GL_ONE_MINUS_DST_COLOR,GL_ONE);
            glDrawArrays(GL_TRIANGLES,0,3);
            if(Errors("bloom combine")) bloomFailed=true;
        }
    }
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
    glBindVertexArray(savedVao);glUseProgram(savedProgram);glBindSampler(0,sampler);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,unpack);
    glPopAttrib();glActiveTexture(savedActive);
    if(Errors("bloom restore")) bloomFailed=true;
    if(bloomFailed) OGL330_Log("Bloom disabled after failure; existing postprocess remains active");
}
void PostProcess_End() {
    if(!active) return;active=false;
    Errors("legacy scene");
    bool capture=GetFileAttributesA("PostProcess_Capture.flag")!=INVALID_FILE_ATTRIBUTES;
    if(capture) Capture("../Validation/PostProcess_BEFORE.bmp",fbo,GL_COLOR_ATTACHMENT0);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,oldDraw);glBindFramebuffer(GL_READ_FRAMEBUFFER,oldRead);
    GLint savedProgram=0,savedVao=0,savedActive=0,sampler0=0,sampler1=0;
    glGetIntegerv(GL_CURRENT_PROGRAM,&savedProgram);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&savedVao);glGetIntegerv(GL_ACTIVE_TEXTURE,&savedActive);
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);glDisable(GL_STENCIL_TEST);glDisable(GL_SCISSOR_TEST);
    glDisable(GL_CULL_FACE);glDisable(GL_FOG);glDisable(GL_LIGHTING);glDisable(GL_COLOR_LOGIC_OP);glDisable(GL_FRAMEBUFFER_SRGB);glDisable(GL_RASTERIZER_DISCARD);
    for(int i=0;i<6;++i) glDisable(GL_CLIP_PLANE0+i);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);glViewport(0,0,width,height);glDrawBuffer(oldBuffer);
    glActiveTexture(GL_TEXTURE0);glGetIntegerv(GL_SAMPLER_BINDING,&sampler0);glBindSampler(0,0);glBindTexture(GL_TEXTURE_2D,color);
    glActiveTexture(GL_TEXTURE1);glGetIntegerv(GL_SAMPLER_BINDING,&sampler1);glBindSampler(1,0);glBindTexture(GL_TEXTURE_3D,lut);
    program.Use();glUniform1i(program.GetUniformLocation("scene"),0);glUniform1i(program.GetUniformLocation("look"),1);
    glUniform2f(program.GetUniformLocation("texel"),1.f/width,1.f/height);
    glUniform1f(program.GetUniformLocation("exposure"),cfg.exposure);glUniform1f(program.GetUniformLocation("contrast"),cfg.contrast);
    glUniform1f(program.GetUniformLocation("saturation"),cfg.saturation);glUniform1f(program.GetUniformLocation("gammaValue"),cfg.gamma);
    glUniform1f(program.GetUniformLocation("sharpen"),cfg.sharpen);glUniform1f(program.GetUniformLocation("lutStrength"),lut?cfg.lut:0.f);glUniform1f(program.GetUniformLocation("lutSize"),static_cast<float>(lutSize));
    glBindVertexArray(vao);glDrawArrays(GL_TRIANGLES,0,3);
    if(Errors("fullscreen draw")) {failed=true;glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo);glBlitFramebuffer(0,0,width,height,0,0,width,height,GL_COLOR_BUFFER_BIT,GL_NEAREST);glBindFramebuffer(GL_READ_FRAMEBUFFER,oldRead);}
    if(capture) {Capture("../Validation/PostProcess_AFTER.bmp",oldDraw,oldBuffer);DeleteFileA("PostProcess_Capture.flag");}
    glBindVertexArray(savedVao);glUseProgram(savedProgram);glBindSampler(0,sampler0);glBindSampler(1,sampler1);glPopAttrib();glActiveTexture(savedActive);
    if(Errors("restore")) failed=true;
    if(!announced && !failed) {OGL330_Log("PostProcess fullscreen PASS; scene + HUD; exposure=%.2f contrast=%.2f saturation=%.2f gamma=%.2f sharpen=%.2f LUT=%.2f",cfg.exposure,cfg.contrast,cfg.saturation,cfg.gamma,cfg.sharpen,cfg.lut);announced=true;}
}
void PostProcess_Shutdown() {
    WeatherSystem_Shutdown();
    ViewDistance_Shutdown();
    SkyBox_Shutdown();
    SkySystem_Shutdown();
    if(owner && wglGetCurrentContext()==owner) {
        glDeleteFramebuffers(2,bloomFbo);glDeleteTextures(2,bloomTexture);bloomProgram.Destroy();
        if(worldFbo)glDeleteFramebuffers(1,&worldFbo);if(worldTexture)glDeleteTextures(1,&worldTexture);worldProgram.Destroy();
        if(fbo)glDeleteFramebuffers(1,&fbo);if(stencil)glDeleteRenderbuffers(1,&stencil);
        if(color)glDeleteTextures(1,&color);if(depth)glDeleteTextures(1,&depth);if(lut)glDeleteTextures(1,&lut);if(vao)glDeleteVertexArrays(1,&vao);program.Destroy();
        OGL330_Log("PostProcess resources released");
    }
    fbo=color=depth=stencil=vao=lut=0;width=height=lutSize=0;owner=nullptr;active=failed=announced=false;nextConfig=0;
    bloomFbo[0]=bloomFbo[1]=bloomTexture[0]=bloomTexture[1]=0;bloomWidth=bloomHeight=0;bloomFailed=false;
    worldFbo=worldTexture=0;worldWidth=worldHeight=0;worldFailed=worldAnnounced=false;nextWorldConfig=0;worldConfigMap=-9999;worldBaseValid=false;
    nextTODConfig=0;todAnchorTick=0;todAnchorTime=18.f;todLastConfiguredTime=-999.f;
    todLastCycleMinutes=-999.f;todLastAutoCycle=false;todConfigInitialized=false;todBloomScale=1.f;todWorldBrightness=1.f;todLastLoggedHour=-1;
}
