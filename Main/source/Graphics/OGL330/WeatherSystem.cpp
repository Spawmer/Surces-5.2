#include "stdafx.h"
#include "WeatherSystem.h"
#include "SurfaceWeather.h"
#include "ZzzCharacter.h"
#include "ZzzInterface.h"
#include "MapManager.h"
#include "OGL330Context.h"
#include <cmath>
#include <cstring>

namespace
{
    enum WeatherType { WEATHER_CLEAR=0, WEATHER_RAIN, WEATHER_STORM, WEATHER_SNOW, WEATHER_BLIZZARD, WEATHER_FOG, WEATHER_COUNT };
    struct WeatherConfig
    {
        bool enabled=true, autoWeather=false, lightning=true, mapAware=true, snowNativeOnly=true;
        int type=WEATHER_RAIN;
        float intensity=.75f, wind=.30f, transitionSeconds=3.f, autoMinutes=3.f, density=1.f;
        float snowDensityMultiplier=2.2f;
    } cfg;
    float weights[WEATHER_COUNT]={};
    ULONGLONG lastUpdate=0,nextConfigRead=0,autoAnchor=0;
    int lastLoggedType=-1,currentWorld=-1;
    float lightningFlash=0.f;

    float Clamp(float v,float lo,float hi){return v<lo?lo:(v>hi?hi:v);}
    float ReadFloat(const char* name,float def,float lo,float hi)
    {
        char fallback[32],text[64]; sprintf_s(fallback,"%.3f",def);
        GetPrivateProfileStringA("Weather",name,fallback,text,sizeof(text),".\\config.ini");
        float v=static_cast<float>(atof(text)); if(!std::isfinite(v)) return def; return Clamp(v,lo,hi);
    }
    int ParseWeatherType(const char* text)
    {
        if(!text||!*text) return WEATHER_CLEAR;
        if(_stricmp(text,"Rain")==0) return WEATHER_RAIN;
        if(_stricmp(text,"Storm")==0) return WEATHER_STORM;
        if(_stricmp(text,"Snow")==0) return WEATHER_SNOW;
        if(_stricmp(text,"Blizzard")==0) return WEATHER_BLIZZARD;
        if(_stricmp(text,"Fog")==0) return WEATHER_FOG;
        return WEATHER_CLEAR;
    }
    const char* WeatherTypeName(int type)
    {
        switch(type){case WEATHER_RAIN:return "Rain";case WEATHER_STORM:return "Storm";case WEATHER_SNOW:return "Snow";case WEATHER_BLIZZARD:return "Blizzard";case WEATHER_FOG:return "Fog";default:return "Clear";}
    }
    unsigned Hash(unsigned x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return x;}
    float Hash01(unsigned x){return (Hash(x)&0x00FFFFFFU)/16777215.f;}

    int ResolveMapWeather(int requested,int world)
    {
        if(!cfg.mapAware) return requested;
        if(SurfaceWeather_IsSnowNativeMap(world) && cfg.snowNativeOnly)
        {
            if(requested==WEATHER_RAIN) return WEATHER_SNOW;
            if(requested==WEATHER_STORM) return WEATHER_BLIZZARD;
        }
        return requested;
    }
    int GetAutoType(ULONGLONG now,int world)
    {
        static const int normalSeq[]={WEATHER_CLEAR,WEATHER_RAIN,WEATHER_STORM,WEATHER_CLEAR,WEATHER_FOG,WEATHER_RAIN};
        static const int snowSeq[]={WEATHER_CLEAR,WEATHER_SNOW,WEATHER_BLIZZARD,WEATHER_SNOW,WEATHER_FOG,WEATHER_SNOW};
        if(autoAnchor==0) autoAnchor=now;
        const ULONGLONG slotMs=static_cast<ULONGLONG>(cfg.autoMinutes*60000.f);
        if(slotMs==0) return WEATHER_CLEAR;
        const int* seq=SurfaceWeather_IsSnowNativeMap(world)?snowSeq:normalSeq;
        const size_t count=6;
        return seq[(size_t)((now-autoAnchor)/slotMs)%count];
    }
    void ReadConfig(ULONGLONG now)
    {
        if(now<nextConfigRead) return; nextConfigRead=now+500;
        const bool oldAuto=cfg.autoWeather;
        cfg.enabled=GetPrivateProfileIntA("Weather","Enabled",1,".\\config.ini")!=0;
        cfg.autoWeather=GetPrivateProfileIntA("Weather","AutoWeather",0,".\\config.ini")!=0;
        cfg.lightning=GetPrivateProfileIntA("Weather","Lightning",1,".\\config.ini")!=0;
        cfg.mapAware=GetPrivateProfileIntA("Weather","MapAware",1,".\\config.ini")!=0;
        cfg.snowNativeOnly=GetPrivateProfileIntA("Weather","SnowNativeMapsNoRain",1,".\\config.ini")!=0;
        cfg.intensity=ReadFloat("Intensity",.75f,0.f,1.f);
        cfg.wind=ReadFloat("Wind",.30f,-1.f,1.f);
        cfg.transitionSeconds=ReadFloat("TransitionSeconds",3.f,.10f,30.f);
        cfg.autoMinutes=ReadFloat("AutoMinutes",3.f,.10f,120.f);
        cfg.density=ReadFloat("Density",1.f,.25f,2.5f);
        cfg.snowDensityMultiplier=ReadFloat("SnowDensityMultiplier",2.2f,1.f,4.f);
        char typeText[32]={}; GetPrivateProfileStringA("Weather","Type","Rain",typeText,sizeof(typeText),".\\config.ini");
        cfg.type=ParseWeatherType(typeText);
        if(cfg.autoWeather&&!oldAuto) autoAnchor=now;
    }
    void UpdateLightning(ULONGLONG now)
    {
        lightningFlash=0.f;
        if(!cfg.enabled||!cfg.lightning||weights[WEATHER_STORM]<.05f) return;
        const ULONGLONG phase=now%8200ULL; float flash=0.f;
        if(phase<90ULL) flash=1.f-(float)phase/90.f;
        else if(phase>=170ULL&&phase<245ULL) flash=.60f*(1.f-(float)(phase-170ULL)/75.f);
        else if(phase>=320ULL&&phase<370ULL) flash=.30f*(1.f-(float)(phase-320ULL)/50.f);
        lightningFlash=flash*weights[WEATHER_STORM];
    }
    float ExposureFactor()
    {
        if(currentWorld==WD_2DEVIAS && !SurfaceWeather_IsPlayerExposed()) return 0.f;
        return 1.f;
    }
    void RenderRain(float amount,bool storm)
    {
        amount*=ExposureFactor(); if(amount<=.005f||Hero==nullptr) return;
        const float now=(float)GetTickCount64()*.001f,px=Hero->Object.Position[0],py=Hero->Object.Position[1],pz=Hero->Object.Position[2];
        int count=(int)((storm?950:650)*cfg.density*amount); if(count<1)return;if(count>1800)count=1800;
        const float radius=storm?1250.f:1100.f,verticalRange=1250.f,speed=storm?1150.f:900.f,streak=storm?115.f:82.f;
        const float windX=cfg.wind*(storm?240.f:155.f),alpha=Clamp((storm?.52f:.38f)*amount,0.f,.70f);
        glLineWidth(storm?1.45f:1.10f);glBegin(GL_LINES);glColor4f(.66f,.75f,.88f,alpha);
        for(int i=0;i<count;++i){float rx=Hash01(i*3U+17U),ry=Hash01(i*5U+71U),rp=Hash01(i*7U+131U);float travel=fmodf(now*speed+rp*verticalRange,verticalRange);float z=pz-120.f+verticalRange-travel,drift=travel/verticalRange;float x=px+(rx*2.f-1.f)*radius+windX*drift,y=py+(ry*2.f-1.f)*radius+cfg.wind*80.f*drift;glVertex3f(x,y,z);glVertex3f(x-cfg.wind*30.f,y-cfg.wind*8.f,z+streak);}glEnd();
    }
    void RenderSnow(float amount,bool blizzard)
    {
        amount*=ExposureFactor(); if(amount<=.005f||Hero==nullptr) return;
        const float now=(float)GetTickCount64()*.001f,px=Hero->Object.Position[0],py=Hero->Object.Position[1],pz=Hero->Object.Position[2];
        const float multi=SurfaceWeather_IsSnowNativeMap(currentWorld)?cfg.snowDensityMultiplier:1.f;
        int count=(int)((blizzard?1050:650)*cfg.density*multi*amount);if(count<1)return;if(count>4200)count=4200;
        const float radius=blizzard?1350.f:1150.f,verticalRange=1200.f,speed=blizzard?360.f:165.f,alpha=Clamp((blizzard?.78f:.68f)*amount,0.f,.88f);
        if(!blizzard){glPointSize(2.f+3.2f*amount);glEnable(GL_POINT_SMOOTH);glBegin(GL_POINTS);glColor4f(.94f,.97f,1.f,alpha);for(int i=0;i<count;++i){float rx=Hash01(i*11U+13U),ry=Hash01(i*17U+43U),rp=Hash01(i*23U+97U),w=Hash01(i*29U+151U)*6.2831853f;float travel=fmodf(now*speed+rp*verticalRange,verticalRange);float z=pz-80.f+verticalRange-travel;float x=px+(rx*2.f-1.f)*radius+sinf(now*.85f+w)*42.f+cfg.wind*travel*.20f;float y=py+(ry*2.f-1.f)*radius+cosf(now*.65f+w)*28.f;glVertex3f(x,y,z);}glEnd();}
        else{glLineWidth(1.35f);glBegin(GL_LINES);glColor4f(.90f,.95f,1.f,alpha);for(int i=0;i<count;++i){float rx=Hash01(i*11U+13U),ry=Hash01(i*17U+43U),rp=Hash01(i*23U+97U);float travel=fmodf(now*speed+rp*verticalRange,verticalRange);float z=pz-100.f+verticalRange-travel;float x=px+(rx*2.f-1.f)*radius+cfg.wind*travel*.62f;float y=py+(ry*2.f-1.f)*radius+cfg.wind*travel*.16f;glVertex3f(x,y,z);glVertex3f(x-cfg.wind*105.f-20.f,y-cfg.wind*28.f,z+30.f);}glEnd();}
    }
}

void WeatherSystem_Update(int worldId)
{
    const ULONGLONG now=GetTickCount64(); ReadConfig(now);
    if(lastUpdate==0)lastUpdate=now; float dt=(float)(now-lastUpdate)*.001f;lastUpdate=now;if(dt<0)dt=0;if(dt>.25f)dt=.25f;
    if(worldId!=currentWorld){currentWorld=worldId;lastLoggedType=-1;autoAnchor=now;}
    int requested=cfg.autoWeather?GetAutoType(now,worldId):cfg.type;
    int targetType=ResolveMapWeather(requested,worldId); if(!cfg.enabled)targetType=WEATHER_CLEAR;
    const float targetIntensity=cfg.enabled?cfg.intensity:0.f,step=Clamp(dt/cfg.transitionSeconds,0.f,1.f);
    for(int i=0;i<WEATHER_COUNT;++i){float target=(i==targetType&&i!=WEATHER_CLEAR)?targetIntensity:0.f;weights[i]+=(target-weights[i])*step;if(fabsf(weights[i])<.0005f)weights[i]=0.f;}
    UpdateLightning(now);
    SurfaceWeather_Update(worldId,weights[WEATHER_RAIN],weights[WEATHER_STORM],weights[WEATHER_SNOW],weights[WEATHER_BLIZZARD],dt);
    if(targetType!=lastLoggedType){lastLoggedType=targetType;OGL330_Log("WeatherSystem NCEm parity map=%d requested=%s resolved=%s intensity=%.2f snowNative=%d auto=%d",worldId,WeatherTypeName(requested),WeatherTypeName(targetType),targetIntensity,SurfaceWeather_IsSnowNativeMap(worldId)?1:0,cfg.autoWeather?1:0);}
}

void WeatherSystem_Render()
{
    if(!cfg.enabled||Hero==nullptr)return;
    float rain=weights[WEATHER_RAIN],storm=weights[WEATHER_STORM],snow=weights[WEATHER_SNOW],blizzard=weights[WEATHER_BLIZZARD];
    if(rain<=.005f&&storm<=.005f&&snow<=.005f&&blizzard<=.005f)return;
    glPushAttrib(GL_ALL_ATTRIB_BITS);glDisable(GL_TEXTURE_2D);glDisable(GL_LIGHTING);glDisable(GL_ALPHA_TEST);glDisable(GL_CULL_FACE);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glEnable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);
    RenderRain(rain,false);RenderRain(storm,true);RenderSnow(snow,false);RenderSnow(blizzard,true);
    glDepthMask(GL_TRUE);glPopAttrib();
}

void WeatherSystem_RenderSurface(){SurfaceWeather_Render();}

bool WeatherSystem_GetVisualState(WeatherVisualState* state)
{
    if(!state)return false; SurfaceWeatherState surface={};SurfaceWeather_GetState(&surface);
    state->enabled=cfg.enabled;state->rain=weights[WEATHER_RAIN];state->storm=weights[WEATHER_STORM];state->snow=weights[WEATHER_SNOW];state->blizzard=weights[WEATHER_BLIZZARD];state->fog=weights[WEATHER_FOG];state->wind=cfg.wind;state->lightning=lightningFlash;state->snowCover=surface.snowCover;state->wetness=surface.wetness;state->playerExposed=surface.playerExposed;return cfg.enabled;
}

void WeatherSystem_Shutdown()
{
    for(int i=0;i<WEATHER_COUNT;++i)weights[i]=0.f;lastUpdate=0;nextConfigRead=0;autoAnchor=0;lastLoggedType=-1;currentWorld=-1;lightningFlash=0.f;SurfaceWeather_Shutdown();
}
