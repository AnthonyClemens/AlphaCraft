#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <3ds.h>

#include <audio/Music.h>
#include <audio/Sound.h>
#include <misc/Crash.h>
#include <core/Clock.h>
#include <GameStates.h>
#include <entity/Player.h>
#include <entity/PlayerController.h>
#include <gui/DebugUI.h>
#include <gui/Gui.h>
#include <gui/WorldSelect.h>
#include <rendering/PolyGen.h>
#include <rendering/Renderer.h>
#include <rendering/WorldRenderer.h>
#include <world/ChunkWorker.h>
#include <world/World.h>
#include <world/savegame/SaveManager.h>
#include <world/savegame/SuperChunk.h>
#include <world/worldgen/AlphaGen.h>
#include <world/worldgen/SmeaGen.h>
#include <world/worldgen/SuperFlatGen.h>

#include <sino/sino.h>

#include <citro3d.h>

bool showDebugInfo = true;  // should be done better, maybe through an options struct that holds other settings too

static void setGameState(GameState* gamestate, GameState next) {
	static const u32 cpuLimit[] = {
	    [GameState_SelectWorld] = 20,
	    [GameState_Loading] = 80,
	    [GameState_Playing] = 60,
	};
	if (R_FAILED(APT_SetAppCpuTimeLimit(cpuLimit[next]))) Crash("Couldn't set AppCpuTimeLimit");
	*gamestate = next;
}

void releaseWorld(ChunkWorker* chunkWorker, SaveManager* savemgr, World* world) {
	for (int i = 0; i < CHUNKCACHE_SIZE; i++) {
		for (int j = 0; j < CHUNKCACHE_SIZE; j++) {
			World_UnloadChunk(world, world->chunkCache[i][j]);
		}
	}
	ChunkWorker_Finish(chunkWorker);
	PolyGen_DiscardPending();
	World_FreeMeshes(world);
	World_Reset(world);

	SaveManager_Unload(savemgr);
}

// Preload around the player to cause less stuttering upon loading
static bool viewAreaReady(World* world) {
	for (int x = 1; x < CHUNKCACHE_SIZE - 1; x++)
		for (int z = 1; z < CHUNKCACHE_SIZE - 1; z++) {
			Chunk* chunk = world->chunkCache[x][z];
			if (chunk->genProgress != ChunkGen_Finished || chunk->tasksRunning) return false;
		}
	return true;
}

int main() {
	GameState gamestate;
	setGameState(&gamestate, GameState_SelectWorld);
	bool loadingNewWorld = false;

	gfxInitDefault();

	gfxSet3D(true);

	romfsInit();
	Music_Init();
	Sound_Init();

	SuperFlatGen flatGen;
	SmeaGen smeaGen;
	AlphaGen alphaGen;

	SuperChunk_InitPools();

	SaveManager_InitFileSystem();

	ChunkWorker chunkWorker;
	ChunkWorker_Init(&chunkWorker);
	ChunkWorker_AddHandler(&chunkWorker, WorkerItemType_PolyGen, (WorkerFuncObj){&PolyGen_GeneratePolygons, NULL, true});
	ChunkWorker_AddHandler(&chunkWorker, WorkerItemType_BaseGen, (WorkerFuncObj){&SuperFlatGen_Generate, &flatGen, true});
	ChunkWorker_AddHandler(&chunkWorker, WorkerItemType_BaseGen, (WorkerFuncObj){&SmeaGen_Generate, &smeaGen, true});
	ChunkWorker_AddHandler(&chunkWorker, WorkerItemType_BaseGen, (WorkerFuncObj){&Alpha_Generate, &alphaGen, true});
	ChunkWorker_AddHandler(&chunkWorker, WorkerItemType_Decorate, (WorkerFuncObj){&Alpha_Decorate, &alphaGen, true});
	Player player;
	
	sino_init();

	World* world = (World*)malloc(sizeof(World));
	
	PlayerController playerCtrl;
	Player_Init(&player, world);
	PlayerController_Init(&playerCtrl, &player);

	SuperFlatGen_Init(&flatGen, world);
	SmeaGen_Init(&smeaGen, world);
	Alpha_Init(&alphaGen, world);

	Renderer_Init(world, &player, &chunkWorker.queue, &gamestate);

	DebugUI_Init();

	WorldSelect_Init();

	World_Init(world, &chunkWorker.queue);

	SaveManager savemgr;
	SaveManager_Init(&savemgr, &player);
	ChunkWorker_AddHandler(&chunkWorker, WorkerItemType_Load, (WorkerFuncObj){&SaveManager_LoadChunk, &savemgr, true});
	ChunkWorker_AddHandler(&chunkWorker, WorkerItemType_Save, (WorkerFuncObj){&SaveManager_SaveChunk, &savemgr, true});
	
	// Tick setup
	uint64_t lastTime = svcGetSystemTick();
	float dt = 0.f, fpsClock = 0.f;
	int frameCounter = 0, fps = 0;
	Clock gameClock;
	Clock_Init(&gameClock, 50, 10);

	while (aptMainLoop()) {
		DebugUI_Text("%d FPS  Usage: CPU: %5.2f%% GPU: %5.2f%% Buf: %5.2f%% Lin: %d", fps, C3D_GetProcessingTime() * 6.f,
			     C3D_GetDrawingTime() * 6.f, C3D_GetCmdBufUsage() * 100.f, linearSpaceFree());
		DebugUI_Text("Player: %f, %f, %f P: %f Y: %f", f3_unpack(player.position), player.pitch, player.yaw);

		Renderer_Render();

		uint64_t currentTime = svcGetSystemTick();
		dt = (float)(currentTime - lastTime) / (float)CPU_TICKS_PER_MSEC / 1000.f;
		lastTime = currentTime;

		frameCounter++;
		fpsClock += dt;
		if (fpsClock >= 1.f) {
			fps = frameCounter;
			frameCounter = 0;
			fpsClock = 0.f;
		}

		hidScanInput();
		u32 keysheld = hidKeysHeld(), keysdown = hidKeysDown();
		if (keysdown & KEY_START) {
			if (gamestate == GameState_SelectWorld)
				break;
			else if (gamestate == GameState_Playing) {
				releaseWorld(&chunkWorker, &savemgr, world);

				setGameState(&gamestate, GameState_SelectWorld);

				WorldSelect_ScanWorlds();

				lastTime = svcGetSystemTick();
			}
		}

		circlePosition circlePos;
		hidCircleRead(&circlePos);

		circlePosition cstickPos;
		hidCstickRead(&cstickPos);

		touchPosition touchPos;
		hidTouchRead(&touchPos);

		InputData inputData = (InputData){keysheld,    keysdown,    hidKeysUp(),  circlePos.dx, circlePos.dy,
						  touchPos.px, touchPos.py, cstickPos.dx, cstickPos.dy};

		if (gamestate == GameState_Playing) {
			// Don't replay time spent in the command keyboard as ticks.
			bool closedCmd = playerCtrl.openedCmd;

			PlayerController_Update(&playerCtrl, inputData, dt);

			if (closedCmd) Clock_Reset(&gameClock);
			int ticks = Clock_Advance(&gameClock, closedCmd ? 0.0 : dt * 1000.0);
			for (int i = 0; i < ticks; i++) {
				World_Tick(world);
				Player_Tick(&player);
			}
			player.partialTick = (float)Clock_Alpha(&gameClock);			Player_Update(&player);

			World_UpdateChunkCache(world, WorldToChunkCoord(FastFloor(player.position.x)),
					       WorldToChunkCoord(FastFloor(player.position.z)));
		} else if (gamestate == GameState_Loading) {
			World_Tick(world);
			bool meshesReady = WorldRenderer_UpdateMeshes();
			bool workerIdle = !chunkWorker.working && chunkWorker.queue.queue.length == 0;
			if (viewAreaReady(world) && meshesReady && workerIdle) {
				if (loadingNewWorld) {
					int highestBlock = 0;
					for (int x = -1; x < 1; x++) {
						for (int z = -1; z < 1; z++) {
							int height = World_GetHeight(world, x, z);
							if (height > highestBlock) highestBlock = height;
						}
					}
					player.position.y = (float)highestBlock + 0.2f;
				}

				setGameState(&gamestate, GameState_Playing);
				lastTime = svcGetSystemTick();  // fix timing
				Clock_Reset(&gameClock);
				player.prevPosition = player.position;
				player.partialTick = 0.f;
			}
		} else if (gamestate == GameState_SelectWorld) {
			char path[256];
			char name[WORLD_NAME_SIZE] = {'\0'};
			WorldGenType worldType;
			int64_t seed = 0;
			bool newWorld = false;
			if (WorldSelect_Update(path, name, &worldType, &seed, &newWorld)) {
				strcpy(world->name, name);
				world->genSettings.type = worldType;
				if (newWorld) world->genSettings.seed = seed;

				SaveManager_Load(&savemgr, path);

				ChunkWorker_SetHandlerActive(&chunkWorker, WorkerItemType_BaseGen, &flatGen,
							     world->genSettings.type == WorldGen_SuperFlat);
				ChunkWorker_SetHandlerActive(&chunkWorker, WorkerItemType_BaseGen, &smeaGen,
							     world->genSettings.type == WorldGen_Smea);
				ChunkWorker_SetHandlerActive(&chunkWorker, WorkerItemType_BaseGen, &alphaGen,
							     world->genSettings.type == WorldGen_Alpha);
				ChunkWorker_SetHandlerActive(&chunkWorker, WorkerItemType_Decorate, &alphaGen,
								world->genSettings.type == WorldGen_Alpha);

				world->cacheTranslationX = WorldToChunkCoord(FastFloor(player.position.x));
				world->cacheTranslationZ = WorldToChunkCoord(FastFloor(player.position.z));
				for (int i = 0; i < CHUNKCACHE_SIZE; i++) {
					for (int j = 0; j < CHUNKCACHE_SIZE; j++) {
						world->chunkCache[i][j] =
						    World_LoadChunk(world, i - CHUNKCACHE_SIZE / 2 + world->cacheTranslationX,
								    j - CHUNKCACHE_SIZE / 2 + world->cacheTranslationZ);
					}
				}

				while (chunkWorker.working || chunkWorker.queue.queue.length > 0) {
					svcSleepThread(50000000);  // wait for saved chunk data to load
				}
				loadingNewWorld = newWorld;
				setGameState(&gamestate, GameState_Loading);
			}
		}
		Gui_InputData(inputData);
		Music_Update(dt, gamestate == GameState_Playing);
		Sound_Update();
	}

	if (gamestate != GameState_SelectWorld) releaseWorld(&chunkWorker, &savemgr, world);


	SaveManager_Deinit(&savemgr);

	SuperChunk_DeinitPools();

	free(world);

	sino_exit();

	WorldSelect_Deinit();

	DebugUI_Deinit();

	ChunkWorker_Deinit(&chunkWorker);

	Renderer_Deinit();
	Sound_Deinit();
	Music_Deinit();

	romfsExit();

	gfxExit();
	return 0;
}
