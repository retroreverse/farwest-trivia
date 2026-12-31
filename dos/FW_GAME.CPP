/* FW_GAME.CPP: the empty game: what happens when a game does not override an entry point. */
#include "fw.h"

FW_Game::FW_Game() { }

int FW_Game::logon() { return 0; }
void FW_Game::enter() { }
int FW_Game::begin() { return 1; }
int FW_Game::chatting() { return 1; }
int FW_Game::noInput() { return 1; }
int FW_Game::play() { return 0; }
int FW_Game::reply() { return 0; }
void FW_Game::leave() { }
void FW_Game::unused() { }

void FW_Game::status()
{
    dfsthn();
}

int FW_Game::injected()
{
    dftinj();
    return 1;
}

int FW_Game::logoff() { return 0; }
void FW_Game::hangup() { }
void FW_Game::cleanup() { }
void FW_Game::deleteUser(char *) { }

FW_Game::~FW_Game() { }
