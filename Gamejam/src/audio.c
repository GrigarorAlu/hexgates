#include "audio.h"

#include <raylib.h>             // Required for: sounds, random

#include <assert.h>             // Required for: assert

#define GAME_LOOP_COUNT 5

static Sound menuIntro;
static Sound menuLoop;
static Sound gameLoops[GAME_LOOP_COUNT];
static AudioTheme currentTheme;

static int lastLoop = -1;
static int currentLoop = -1;
static int themeEndFrame;
extern int frameCounter;

void LoadAudio()
{
    InitAudioDevice();
    assert(IsAudioDeviceReady());
    
    menuIntro = LoadSound("res/menu0.ogg");
    assert(IsSoundValid(menuIntro));
    menuLoop = LoadSound("res/menuloop.ogg");
    assert(IsSoundValid(menuLoop));
    SetSoundVolume(menuIntro, 0.5f);
    SetSoundVolume(menuLoop, 0.5f);
    
    char path[] = "res/game0.ogg";
    for (int i = 0; i < GAME_LOOP_COUNT; i++)
    {
        path[8] = '1' + i;
        gameLoops[i] = LoadSound(path);
        assert(IsSoundValid(gameLoops[i]));
    }

    SetAudioTheme(THEME_NULL);
}

void UnloadAudio()
{
    UnloadSound(menuIntro);
    UnloadSound(menuLoop);
    for (int i = 0; i < GAME_LOOP_COUNT; i++) UnloadSound(gameLoops[i]);

    CloseAudioDevice();
}

void ProcessAudio()
{
    float volume = GetMasterVolume();
    if (currentTheme == THEME_MENU)
    {
        if (!IsSoundPlaying(menuIntro) && !IsSoundPlaying(menuLoop)) PlaySound(menuLoop);
    }
    else if (currentTheme == THEME_GAME)
    {
        if (frameCounter > themeEndFrame)
        {
            if (currentLoop >= 0)
            {
                if (volume <= .001f)
                {
                    StopSound(gameLoops[currentLoop]);
                    lastLoop = currentLoop;
                    currentLoop = -1;
                    themeEndFrame = frameCounter + GetRandomValue(30 * 60, 60 * 60);
                }
                else
                {
                    if (!IsSoundPlaying(gameLoops[currentLoop])) PlaySound(gameLoops[currentLoop]);
                    SetMasterVolume(volume - .0001f);
                }
            }
            else
            {
                do currentLoop = GetRandomValue(0, GAME_LOOP_COUNT - 1); while (currentLoop == lastLoop);
                themeEndFrame = frameCounter + GetRandomValue(45 * 60, 90 * 60);
            }
        }
        else if (currentLoop >= 0)
        {
            if (!IsSoundPlaying(gameLoops[currentLoop])) PlaySound(gameLoops[currentLoop]);
            if (volume < 0.2f) SetMasterVolume(volume + .0001f);
        }
    }
}

void SetAudioTheme(AudioTheme theme)
{
    switch (theme)
    {
    case THEME_NULL:
        StopSound(menuLoop);
        if (currentLoop >= 0) StopSound(gameLoops[currentLoop]);
        SetMasterVolume(1.f);
        PlaySound(menuIntro);
        theme = THEME_MENU;
        break;
    case THEME_MENU:
        SetMasterVolume(1.f);
        if (currentLoop >= 0) StopSound(gameLoops[currentLoop]);
        if (!IsSoundPlaying(menuIntro)) PlaySound(menuLoop);
        break;
    case THEME_GAME:
        StopSound(menuIntro);
        StopSound(menuLoop);
        themeEndFrame = frameCounter + GetRandomValue(10 * 60, 30 * 60);
        SetMasterVolume(0.f);
        currentLoop = -1;
        break;
    }

    currentTheme = theme;
}

