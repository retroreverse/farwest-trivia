/* FW_GAME.CPP: the defaults of a game. */
#include "gcomm.h"
#include "majorbbs.h"
#include "FW_GAME.H"

FW_Game::FW_Game()
{
}

INT FW_Game::logon()
{
     return(0);
}

VOID FW_Game::entry()
{
}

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
