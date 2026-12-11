#include <audio/Music.h>

#include <3ds.h>
#include <tremor/ivorbisfile.h>

#include <misc/Xorshift.h>

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MUSIC_CHANNEL 0
#define MUSIC_TRACK_LIMIT 64
#define MUSIC_PATH_SIZE 160
#define MUSIC_BUFFER_COUNT 2
#define MUSIC_BUFFER_FRAMES 8192
#define MUSIC_BUFFER_BYTES (MUSIC_BUFFER_FRAMES * 2 * sizeof(int16_t))
#define MUSIC_MIN_DELAY_SECONDS (10 * 60)
#define MUSIC_MAX_DELAY_SECONDS (20 * 60)
static const bool MUSIC_DEBUG_PLAY_IMMEDIATELY = true;

typedef struct {
	ndspWaveBuf wave;
	int16_t* samples;
} MusicBuffer;

static char tracks[MUSIC_TRACK_LIMIT][MUSIC_PATH_SIZE];
static int trackCount;
static MusicBuffer buffers[MUSIC_BUFFER_COUNT];
static OggVorbis_File ogg;
static Xorshift32 randomState;
static float delaySeconds;
static int channels;
static bool decoderOpen;
static bool trackEnded;
static bool ndspReady;
static bool enabledLastFrame;

static uint32_t randomNext(void) { return Xorshift32_Next(&randomState); }

static float randomDelay(void) {
	return (float)(MUSIC_MIN_DELAY_SECONDS + randomNext() % (MUSIC_MAX_DELAY_SECONDS - MUSIC_MIN_DELAY_SECONDS + 1));
}

static void loadTrackList(void) {
	FILE* index = fopen("romfs:/sounds/index.txt", "r");
	if (!index) return;

	char group[128], extension[8];
	int variants;
	while (trackCount < MUSIC_TRACK_LIMIT && fscanf(index, "%127s %d %7s", group, &variants, extension) == 3) {
		if (strncmp(group, "music/", 6) != 0 || strcmp(extension, "ogg") != 0 || variants < 0) continue;

		int first = variants == 0 ? 0 : 1;
		int last = variants == 0 ? 0 : variants;
		for (int i = first; i <= last && trackCount < MUSIC_TRACK_LIMIT; i++) {
			if (variants == 0)
				snprintf(tracks[trackCount], MUSIC_PATH_SIZE, "romfs:/sounds/%s.ogg", group);
			else
				snprintf(tracks[trackCount], MUSIC_PATH_SIZE, "romfs:/sounds/%s%d.ogg", group, i);
			trackCount++;
		}
	}
	fclose(index);
}

static void stopTrack(void) {
	if (ndspReady) ndspChnWaveBufClear(MUSIC_CHANNEL);
	if (decoderOpen) {
		ov_clear(&ogg);
		decoderOpen = false;
	}
	trackEnded = false;
	for (int i = 0; i < MUSIC_BUFFER_COUNT; i++) memset(&buffers[i].wave, 0, sizeof(buffers[i].wave));
}

static bool openRandomTrack(void) {
	if (trackCount == 0) return false;
	int start = (int)(randomNext() % (uint32_t)trackCount);
	for (int attempt = 0; attempt < trackCount; attempt++) {
		int selected = (start + attempt) % trackCount;
		FILE* file = fopen(tracks[selected], "rb");
		if (!file) continue;
		if (ov_open(file, &ogg, NULL, 0) != 0) {
			fclose(file);
			continue;
		}

		vorbis_info* info = ov_info(&ogg, -1);
		if (!info || (info->channels != 1 && info->channels != 2) || info->rate <= 0) {
			ov_clear(&ogg);
			continue;
		}

		decoderOpen = true;
		channels = info->channels;
		trackEnded = false;
		ndspChnWaveBufClear(MUSIC_CHANNEL);
		ndspChnSetFormat(MUSIC_CHANNEL, channels == 1 ? NDSP_FORMAT_MONO_PCM16 : NDSP_FORMAT_STEREO_PCM16);
		ndspChnSetRate(MUSIC_CHANNEL, (float)info->rate);
		ndspChnSetInterp(MUSIC_CHANNEL, NDSP_INTERP_LINEAR);
		float mix[12] = {0.8f, 0.8f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
		ndspChnSetMix(MUSIC_CHANNEL, mix);
		return true;
	}
	return false;
}

static bool fillBuffer(int index) {
	MusicBuffer* buffer = &buffers[index];
	if (!decoderOpen || trackEnded) return false;

	int bytesPerFrame = channels * (int)sizeof(int16_t);
	int bytesFilled = 0;
	int bitstream = 0;
	while (bytesFilled < MUSIC_BUFFER_BYTES) {
		long bytes = ov_read(&ogg, (char*)buffer->samples + bytesFilled, MUSIC_BUFFER_BYTES - bytesFilled, &bitstream);
		if (bytes > 0) {
			bytesFilled += (int)bytes;
		} else {
			trackEnded = true;
			break;
		}
	}

	bytesFilled -= bytesFilled % bytesPerFrame;
	if (bytesFilled == 0) return false;

	memset(&buffer->wave, 0, sizeof(buffer->wave));
	buffer->wave.data_pcm16 = buffer->samples;
	buffer->wave.nsamples = (u32)(bytesFilled / bytesPerFrame);
	buffer->wave.looping = false;
	DSP_FlushDataCache(buffer->samples, bytesFilled);
	ndspChnWaveBufAdd(MUSIC_CHANNEL, &buffer->wave);
	return true;
}

static void startTrack(void) {
	if (!openRandomTrack()) {
		delaySeconds = 60.f;
		return;
	}
	for (int i = 0; i < MUSIC_BUFFER_COUNT; i++) {
		if (!fillBuffer(i)) break;
	}
	if (trackEnded && !ndspChnIsPlaying(MUSIC_CHANNEL)) {
		stopTrack();
		delaySeconds = 60.f;
	}
}

void Music_Init(void) {
	loadTrackList();
	uint64_t seed = osGetTime() ^ svcGetSystemTick();
	randomState = (Xorshift32)(seed ^ (seed >> 32));
	if (!randomState) randomState = Xorshift32_New();
	delaySeconds = MUSIC_DEBUG_PLAY_IMMEDIATELY ? 0.f : randomDelay();
	if (trackCount == 0 || R_FAILED(ndspInit())) return;
	ndspReady = true;
	ndspSetOutputMode(NDSP_OUTPUT_STEREO);
	for (int i = 0; i < MUSIC_BUFFER_COUNT; i++) {
		buffers[i].samples = (int16_t*)linearAlloc(MUSIC_BUFFER_BYTES);
		if (!buffers[i].samples) {
			Music_Deinit();
			return;
		}
	}
}

void Music_Update(float dt, bool inWorld) {
	if (!ndspReady) return;
	if (!inWorld) {
		if (enabledLastFrame) {
			stopTrack();
			delaySeconds = randomDelay();
		}
		enabledLastFrame = false;
		return;
	}
	enabledLastFrame = true;

	if (!decoderOpen) {
		delaySeconds -= dt;
		if (delaySeconds <= 0.f) startTrack();
		return;
	}

	for (int i = 0; i < MUSIC_BUFFER_COUNT; i++) {
		if ((buffers[i].wave.status == NDSP_WBUF_FREE || buffers[i].wave.status == NDSP_WBUF_DONE) && !trackEnded)
			fillBuffer(i);
	}

	bool buffersPending = false;
	for (int i = 0; i < MUSIC_BUFFER_COUNT; i++)
		if (buffers[i].wave.status == NDSP_WBUF_QUEUED || buffers[i].wave.status == NDSP_WBUF_PLAYING) buffersPending = true;
	if (trackEnded && !buffersPending && !ndspChnIsPlaying(MUSIC_CHANNEL)) {
		stopTrack();
		delaySeconds = randomDelay();
	}
}

void Music_Deinit(void) {
	stopTrack();
	for (int i = 0; i < MUSIC_BUFFER_COUNT; i++) {
		if (buffers[i].samples) linearFree(buffers[i].samples);
		buffers[i].samples = NULL;
	}
	if (ndspReady) ndspExit();
	ndspReady = false;
}
