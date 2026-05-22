#include "CampusHorrorGameMode.h"

#include "CampusHorrorHUD.h"
#include "CampusHorrorPlayerCharacter.h"

ACampusHorrorGameMode::ACampusHorrorGameMode()
{
	DefaultPawnClass = ACampusHorrorPlayerCharacter::StaticClass();
	HUDClass = ACampusHorrorHUD::StaticClass();
}
