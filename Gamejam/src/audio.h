#ifndef AUDIO_H
#define AUDIO_H

typedef enum AudioTheme {
    THEME_NULL,
    THEME_MENU,
    THEME_GAME
} AudioTheme;

void LoadAudio();
void UnloadAudio();
void ProcessAudio();
void SetAudioTheme(AudioTheme theme);

#endif
