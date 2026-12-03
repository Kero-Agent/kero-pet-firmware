/**
 * Two tunes for testing the speaker: "Twinkle, Twinkle, Little Star" and the
 * chorus of "Jingle Bells". A tune plays in its own task, so the shell stays
 * usable and "spk stop" can end it.
 */
#include <math.h>
#include <string.h>
#include "audio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "song";

#define CHUNK       128
#define REST        0

/* MIDI note numbers */
#define C5  72
#define D5  74
#define E5  76
#define F5  77
#define G5  79
#define A5  81

typedef struct {
    uint8_t note;       /* MIDI number, REST for silence */
    uint8_t eighths;    /* length in eighth notes */
} note_t;

typedef struct {
    const char *name;
    const char *title;
    uint16_t eighth_ms;
    const note_t *notes;
    size_t count;
} song_t;

static const note_t STAR[] = {
    {C5, 2}, {C5, 2}, {G5, 2}, {G5, 2}, {A5, 2}, {A5, 2}, {G5, 4},
    {F5, 2}, {F5, 2}, {E5, 2}, {E5, 2}, {D5, 2}, {D5, 2}, {C5, 4},
    {G5, 2}, {G5, 2}, {F5, 2}, {F5, 2}, {E5, 2}, {E5, 2}, {D5, 4},
    {G5, 2}, {G5, 2}, {F5, 2}, {F5, 2}, {E5, 2}, {E5, 2}, {D5, 4},
    {C5, 2}, {C5, 2}, {G5, 2}, {G5, 2}, {A5, 2}, {A5, 2}, {G5, 4},
    {F5, 2}, {F5, 2}, {E5, 2}, {E5, 2}, {D5, 2}, {D5, 2}, {C5, 4},
};

static const note_t JINGLE[] = {
    {E5, 2}, {E5, 2}, {E5, 4},  {E5, 2}, {E5, 2}, {E5, 4},
    {E5, 2}, {G5, 2}, {C5, 3}, {D5, 1},  {E5, 8},
    {F5, 2}, {F5, 2}, {F5, 3}, {F5, 1},  {F5, 2}, {E5, 2}, {E5, 2}, {E5, 1}, {E5, 1},
    {E5, 2}, {D5, 2}, {D5, 2}, {E5, 2},  {D5, 4}, {G5, 4},
    {E5, 2}, {E5, 2}, {E5, 4},  {E5, 2}, {E5, 2}, {E5, 4},
    {E5, 2}, {G5, 2}, {C5, 3}, {D5, 1},  {E5, 8},
    {F5, 2}, {F5, 2}, {F5, 3}, {F5, 1},  {F5, 2}, {E5, 2}, {E5, 2}, {E5, 1}, {E5, 1},
    {G5, 2}, {G5, 2}, {F5, 2}, {D5, 2},  {C5, 8},
};

static const song_t SONGS[] = {
    { "star",   "Twinkle, Twinkle, Little Star", 230, STAR,   sizeof(STAR) / sizeof(STAR[0]) },
    { "jingle", "Jingle Bells",                  150, JINGLE, sizeof(JINGLE) / sizeof(JINGLE[0]) },
};

#define SONG_COUNT (sizeof(SONGS) / sizeof(SONGS[0]))

static const song_t *volatile s_playing;   /* set by start, cleared by the task when it ends */
static volatile bool s_stop;

/* One note with the sound of a music box: a few harmonics that ring out. */
static esp_err_t play_note(uint8_t note, uint32_t ms)
{
    const uint32_t rate = audio_sample_rate();
    const size_t total = (size_t)((uint64_t)rate * ms / 1000);
    const size_t attack = rate / 250, release = rate / 50;     /* 4 ms in, 20 ms out: no clicks */
    const float freq = 440.0f * powf(2.0f, ((int)note - 69) / 12.0f);
    const float step = 2.0f * (float)M_PI * freq / (float)rate;
    const float decay = expf(-1.0f / (0.45f * (float)rate));   /* rings out with a 0.45 s time constant */
    int16_t buf[CHUNK];
    float phase = 0, level = 1.0f;
    for (size_t done = 0; done < total && !s_stop; ) {
        const size_t n = (total - done) > CHUNK ? CHUNK : (total - done);
        for (size_t i = 0; i < n; i++) {
            const size_t pos = done + i;
            float env = level;
            if (pos < attack) {
                env *= (float)pos / attack;
            }
            if (total - pos < release) {
                env *= (float)(total - pos) / release;
            }
            const float v = sinf(phase) + 0.35f * sinf(2 * phase) + 0.12f * sinf(3 * phase);
            buf[i] = note == REST ? 0 : (int16_t)(v * 20000.0f * env);
            phase += step;
            if (phase > 2.0f * (float)M_PI) {
                phase -= 2.0f * (float)M_PI;
            }
            level *= decay;
        }
        const esp_err_t err = audio_play(buf, n);
        if (err != ESP_OK) {
            return err;
        }
        done += n;
    }
    return ESP_OK;
}

static void song_task(void *arg)
{
    const song_t *song = arg;
    for (size_t i = 0; i < song->count && !s_stop; i++) {
        if (play_note(song->notes[i].note, (uint32_t)song->notes[i].eighths * song->eighth_ms) != ESP_OK) {
            ESP_LOGE(TAG, "playback failed");
            break;
        }
    }
    s_playing = NULL;
    vTaskDelete(NULL);
}

size_t audio_song_count(void)
{
    return SONG_COUNT;
}

const char *audio_song_name(size_t index)
{
    return index < SONG_COUNT ? SONGS[index].name : NULL;
}

const char *audio_song_title(size_t index)
{
    return index < SONG_COUNT ? SONGS[index].title : NULL;
}

uint32_t audio_song_duration_ms(size_t index)
{
    if (index >= SONG_COUNT) {
        return 0;
    }
    uint32_t eighths = 0;
    for (size_t i = 0; i < SONGS[index].count; i++) {
        eighths += SONGS[index].notes[i].eighths;
    }
    return eighths * SONGS[index].eighth_ms;
}

const char *audio_song_playing(void)
{
    const song_t *song = s_playing;
    return song ? song->name : NULL;
}

void audio_song_stop(void)
{
    s_stop = true;
    while (s_playing) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    s_stop = false;
}

esp_err_t audio_song_start(const char *name)
{
    if (!audio_is_ready()) {
        return ESP_ERR_INVALID_STATE;
    }
    for (size_t i = 0; i < SONG_COUNT; i++) {
        if (strcmp(SONGS[i].name, name) == 0) {
            audio_song_stop();
            s_playing = &SONGS[i];
            if (xTaskCreate(song_task, "song", 4096, (void *)&SONGS[i], 3, NULL) != pdPASS) {
                s_playing = NULL;
                return ESP_ERR_NO_MEM;
            }
            return ESP_OK;
        }
    }
    return ESP_ERR_NOT_FOUND;
}
