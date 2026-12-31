/* Farwest Trivia DOS and NT game interface routines. */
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
/* Construct the base game without additional setup. */
FW_Game::FW_Game()
#else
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
#endif
{
#ifndef GCWINNT
    dfsthn();
#endif
}

#ifdef GCWINNT
/* Return 0 for the default logon callback. */
INT FW_Game::logon()
#else
/* Use the host handler for injected input. */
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
/* Leave the default entry callback empty. */
VOID FW_Game::entry()
{
}
#else
/* Return 0 for the default logoff callback. */
int FW_Game::logoff() { return 0; }
/* Leave the default hangup callback empty. */
void FW_Game::hangup() { }
/* Leave the default cleanup callback empty. */
void FW_Game::cleanup() { }
/* Leave the default delete user callback empty. */
void FW_Game::deleteUser(char *) { }
#endif

#ifdef GCWINNT
/* Return 1 for the default prompt callback. */
INT FW_Game::prompt()
{
     return(1);
}

/* Return 1 for the default input callback. */
INT FW_Game::input()
{
     return(1);
}

/* Return 1 for the default resume callback. */
INT FW_Game::resume()
{
     return(1);
}

/* Return 0 for the default command callback. */
INT FW_Game::command()
{
     return(0);
}

/* Return 0 for the default mstate callback. */
INT FW_Game::mstate()
{
     return(0);
}

/* Leave the default exit callback empty. */
VOID FW_Game::exit()
{
}

/* Leave the default idle callback empty. */
VOID FW_Game::idle()
{
}

/* Delegate status processing to the host. */
VOID FW_Game::status()
{
     dfsthn();
}

/* Use the host handler for injected input. */
INT FW_Game::inject()
{
     dftinj();
     return(1);
}

/* Return 0 for the default signoff callback. */
INT FW_Game::signoff()
{
     return(0);
}

/* Leave the default hangup callback empty. */
VOID FW_Game::hangup()
{
}

/* Leave the default midnight callback empty. */
VOID FW_Game::midnight()
{
}

/* Leave the default drop callback empty. */
VOID FW_Game::drop(const CHAR *userid)
{
}

/* Require no additional cleanup on destruction. */
FW_Game::~FW_Game()
{
}
#else
/* Require no additional cleanup on destruction. */
FW_Game::~FW_Game() { }
#endif
