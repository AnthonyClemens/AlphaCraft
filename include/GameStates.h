#pragma once

typedef enum { GameState_SelectWorld, GameState_Loading, GameState_Playing } GameState;

// Set by APP_VERSION in the Makefile.
#ifndef APP_VERSION_STR
#define APP_VERSION_STR "0.0.2-dev"
#endif