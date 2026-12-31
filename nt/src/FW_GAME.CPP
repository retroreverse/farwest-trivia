/* FW_GAME.CPP: the defaults of a game. */
#include "gcomm.h"
#include "majorbbs.h"
#include "FW_GAME.H"

/* Construct the base game without additional setup. */
FW_Game::FW_Game()
{
}

/* Return 0 for the default logon callback. */
INT FW_Game::logon()
{
     return(0);
}

/* Leave the default entry callback empty. */
VOID FW_Game::entry()
{
}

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
