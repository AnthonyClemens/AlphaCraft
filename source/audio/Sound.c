#include <audio/Sound.h>

#include <3ds.h>

#include <blocks/Block.h>
#include <misc/Xorshift.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SOUND_FIRST_CHANNEL 1  // channel 0 is music
#define SOUND_VOICES 8
#define SOUND_LIMIT 96
#define SOUND_NAME_SIZE 48
#define SOUND_VARIATIONS 8
#define SOUND_KEEP_MS 60000  // a clip unused this long is freed
#define SOUND_SWEEP_MS 1000

typedef struct {
	int16_t* samples;
	uint32_t frames;
	uint32_t rate;
	uint64_t lastPlayed;  // osGetTime()
	bool failed;
} Clip;

typedef struct {
	char name[SOUND_NAME_SIZE];
	int count;  // 0 = single file "name.wav", n = "name1.wav".."nameN.wav"
	Clip clips[SOUND_VARIATIONS];
} SoundEntry;

typedef struct {
	ndspWaveBuf wave;
	uint64_t startedAt;
} Voice;

static SoundEntry sounds[SOUND_LIMIT];
static int soundCount;
static Voice voices[SOUND_VOICES];
static Xorshift32 randomState;
static bool ready;

static void loadIndex(void) {
	FILE* f = fopen("romfs:/sounds/index.txt", "r");
	if (!f) return;
	char line[128];
	while (soundCount < SOUND_LIMIT && fgets(line, sizeof(line), f)) {
		char name[SOUND_NAME_SIZE], format[8];
		int count;
		if (sscanf(line, "%47s %d %7s", name, &count, format) != 3) continue;
		if (strcmp(format, "wav") != 0) continue;
		SoundEntry* s = &sounds[soundCount++];
		memset(s, 0, sizeof(*s));
		strcpy(s->name, name);
		s->count = count > SOUND_VARIATIONS ? SOUND_VARIATIONS : count;
	}
	fclose(f);
}

static uint32_t readU32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint16_t readU16(const uint8_t* p) { return p[0] | p[1] << 8; }

// 16-bit mono PCM only. Sets clip->failed for a missing or unusable file; out of memory is retried later.
static void loadWav(const char* path, Clip* clip) {
	FILE* f = fopen(path, "rb");
	if (!f) {
		clip->failed = true;
		return;
	}
	fseek(f, 0, SEEK_END);
	long size = ftell(f);
	fseek(f, 0, SEEK_SET);
	uint8_t* data = malloc(size);
	if (!data) {
		fclose(f);
		return;
	}
	bool ok = fread(data, 1, size, f) == (size_t)size;
	fclose(f);
	if (!ok || size < 12 || memcmp(data, "RIFF", 4) || memcmp(data + 8, "WAVE", 4)) {
		free(data);
		clip->failed = true;
		return;
	}

	uint16_t channels = 0, bits = 0;
	bool foundData = false;
	for (long pos = 12; pos + 8 <= size;) {
		uint32_t chunkSize = readU32(data + pos + 4);
		const uint8_t* body = data + pos + 8;
		if (!memcmp(data + pos, "fmt ", 4) && chunkSize >= 16) {
			channels = readU16(body + 2);
			clip->rate = readU32(body + 4);
			bits = readU16(body + 14);
		} else if (!memcmp(data + pos, "data", 4) && channels == 1 && bits == 16) {
			foundData = true;
			if (pos + 8 + chunkSize > (uint32_t)size) chunkSize = size - pos - 8;
			clip->samples = linearAlloc(chunkSize);
			if (clip->samples) {
				memcpy(clip->samples, body, chunkSize);
				DSP_FlushDataCache(clip->samples, chunkSize);
				clip->frames = chunkSize / 2;
			}
			break;
		}
		pos += 8 + chunkSize + (chunkSize & 1);
	}
	free(data);
	if (!foundData) clip->failed = true;
}

static SoundEntry* findSound(const char* name) {
	for (int i = 0; i < soundCount; i++)
		if (!strcmp(sounds[i].name, name)) return &sounds[i];
	return NULL;
}

static void loadClip(SoundEntry* s, int index) {
	Clip* clip = &s->clips[index];
	if (clip->samples || clip->failed) return;
	char path[128];
	if (s->count > 0)
		snprintf(path, sizeof(path), "romfs:/sounds/%s%d.wav", s->name, index + 1);
	else
		snprintf(path, sizeof(path), "romfs:/sounds/%s.wav", s->name);
	loadWav(path, clip);
}

static Clip* pickClip(SoundEntry* s) {
	int variations = s->count > 0 ? s->count : 1;
	int pick = Xorshift32_Next(&randomState) % variations;
	loadClip(s, pick);
	Clip* clip = &s->clips[pick];
	return clip->samples ? clip : NULL;
}

// A free voice, or the one that started longest ago.
static int pickVoice(void) {
	int oldest = 0;
	for (int i = 0; i < SOUND_VOICES; i++) {
		if (!ndspChnIsPlaying(SOUND_FIRST_CHANNEL + i)) return i;
		if (voices[i].startedAt < voices[oldest].startedAt) oldest = i;
	}
	return oldest;
}

void Sound_Init(void) {
	loadIndex();
	uint64_t seed = osGetTime() ^ svcGetSystemTick();
	randomState = (Xorshift32)(seed ^ (seed >> 32));
	if (!randomState) randomState = Xorshift32_New();
	if (soundCount == 0 || R_FAILED(ndspInit())) return;  // ndspInit is reference counted, music has its own
	ready = true;
}

void Sound_Play(const char* name, float volume, float pitch) {
	if (!ready) return;
	SoundEntry* s = findSound(name);
	if (!s) return;
	Clip* clip = pickClip(s);
	if (!clip) return;

	int v = pickVoice();
	int channel = SOUND_FIRST_CHANNEL + v;
	ndspChnWaveBufClear(channel);
	ndspChnReset(channel);
	ndspChnSetInterp(channel, NDSP_INTERP_LINEAR);
	ndspChnSetFormat(channel, NDSP_FORMAT_MONO_PCM16);
	ndspChnSetRate(channel, clip->rate * pitch);
	float mix[12] = {volume, volume};
	ndspChnSetMix(channel, mix);

	clip->lastPlayed = osGetTime();
	Voice* voice = &voices[v];
	memset(&voice->wave, 0, sizeof(voice->wave));
	voice->wave.data_vaddr = clip->samples;
	voice->wave.nsamples = clip->frames;
	voice->startedAt = svcGetSystemTick();
	ndspChnWaveBufAdd(channel, &voice->wave);
}

void Sound_PlayBlock(const char* kind, Block block, float volume, float pitch) {
	char name[SOUND_NAME_SIZE];
	snprintf(name, sizeof(name), "%s/%s", kind, Block_SoundMaterial(block));
	Sound_Play(name, volume, pitch);
}

static bool isPlaying(const Clip* clip) {
	for (int i = 0; i < SOUND_VOICES; i++)
		if (voices[i].wave.data_vaddr == clip->samples && ndspChnIsPlaying(SOUND_FIRST_CHANNEL + i)) return true;
	return false;
}

void Sound_Update(void) {
	static uint64_t lastSweep;
	uint64_t now = osGetTime();
	if (!ready || now - lastSweep < SOUND_SWEEP_MS) return;
	lastSweep = now;

	for (int i = 0; i < soundCount; i++)
		for (int j = 0; j < SOUND_VARIATIONS; j++) {
			Clip* clip = &sounds[i].clips[j];
			if (!clip->samples || now - clip->lastPlayed < SOUND_KEEP_MS || isPlaying(clip)) continue;
			linearFree(clip->samples);
			clip->samples = NULL;
		}
}

void Sound_Deinit(void) {
	if (ready) {
		for (int i = 0; i < SOUND_VOICES; i++) ndspChnWaveBufClear(SOUND_FIRST_CHANNEL + i);
		ndspExit();
		ready = false;
	}
	for (int i = 0; i < soundCount; i++)
		for (int j = 0; j < SOUND_VARIATIONS; j++)
			if (sounds[i].clips[j].samples) linearFree(sounds[i].clips[j].samples);
	soundCount = 0;
}
