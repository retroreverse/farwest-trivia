/* FW_GAME.CPP: the empty game: what happens when a game does not override an entry point. */
#include "fw.h"

/* Construct the base game without additional setup. */
FW_Game::FW_Game() { }

/* Return 0 for the default logon callback. */
int FW_Game::logon() { return 0; }
/* Leave the default enter callback empty. */
void FW_Game::enter() { }
/* Return 1 for the default begin callback. */
int FW_Game::begin() { return 1; }
/* Return 1 for the default chatting callback. */
int FW_Game::chatting() { return 1; }
/* Return 1 for the default no input callback. */
int FW_Game::noInput() { return 1; }
/* Return 0 for the default play callback. */
int FW_Game::play() { return 0; }
/* Return 0 for the default reply callback. */
int FW_Game::reply() { return 0; }
/* Leave the default leave callback empty. */
void FW_Game::leave() { }
/* Leave the default unused callback empty. */
void FW_Game::unused() { }

/* Delegate status processing to the host. */
void FW_Game::status()
{
    dfsthn();
}

/* Use the host handler for injected input. */
int FW_Game::injected()
{
    dftinj();
    return 1;
}

/* Return 0 for the default logoff callback. */
int FW_Game::logoff() { return 0; }
/* Leave the default hangup callback empty. */
void FW_Game::hangup() { }
/* Leave the default cleanup callback empty. */
void FW_Game::cleanup() { }
/* Leave the default delete user callback empty. */
void FW_Game::deleteUser(char *) { }

/* Require no additional cleanup on destruction. */
FW_Game::~FW_Game() { }
