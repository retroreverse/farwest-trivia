#ifdef GCWINNT
/* FW_GAME.CPP: the defaults of a game. */
#include "gcomm.h"
#include "majorbbs.h"
#include "FW_GAME.H"
#else
/* FW_GAME.CPP: the empty game: what happens when a game does not override an entry point. */
#include "fw.h"
#endif

#ifdef GCWINNT
FW_Game::FW_Game()
#else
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
#endif
{
#ifndef GCWINNT
    dfsthn();
#endif
}

#ifdef GCWINNT
INT FW_Game::logon()
#else
int FW_Game::injected()
#endif
{
#ifdef GCWINNT
     return(0);
#else
    dftinj();
    return 1;
#endif
}

#ifdef GCWINNT
VOID FW_Game::entry()
{
}
#else
int FW_Game::logoff() { return 0; }
void FW_Game::hangup() { }
void FW_Game::cleanup() { }
void FW_Game::deleteUser(char *) { }
#endif

#ifdef GCWINNT
INT FW_Game::prompt()
{
     return(1);
}

INT FW_Game::input()
{
     return(1);
}

INT FW_Game::resume()
{
     return(1);
}

INT FW_Game::command()
{
     return(0);
}

INT FW_Game::mstate()
{
     return(0);
}

VOID FW_Game::exit()
{
}

VOID FW_Game::idle()
{
}

VOID FW_Game::status()
{
     dfsthn();
}

INT FW_Game::inject()
{
     dftinj();
     return(1);
}

INT FW_Game::signoff()
{
     return(0);
}

VOID FW_Game::hangup()
{
}

VOID FW_Game::midnight()
{
}

VOID FW_Game::drop(const CHAR *userid)
{
}

FW_Game::~FW_Game()
{
}
#else
FW_Game::~FW_Game() { }
#endif
