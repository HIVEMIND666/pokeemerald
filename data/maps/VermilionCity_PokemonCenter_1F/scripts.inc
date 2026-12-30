VermilionCity_PokemonCenter_1F_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, VermilionCity_PokemonCenter_1F_OnTransition
	map_script MAP_SCRIPT_ON_RESUME, CableClub_OnResume
	.byte 0

VermilionCity_PokemonCenter_1F_OnTransition:
	setrespawn HEAL_LOCATION_VERMILION_CITY
	end

VermilionCity_PokemonCenter_1F_EventScript_Nurse::
	setvar VAR_0x800B, LOCALID_VERMILION_NURSE
	call Common_EventScript_PkmnCenterNurse
	waitmessage
	waitbuttonpress
	release
	end

VermilionCity_PokemonCenter_1F_EventScript_Hiker::
	msgbox VermilionCity_PokemonCenter_1F_Text_WeakToSpecificTypes, MSGBOX_NPC
	end

VermilionCity_PokemonCenter_1F_EventScript_Youngster::
	msgbox VermilionCity_PokemonCenter_1F_Text_PoisonedWhileWalking, MSGBOX_NPC
	end

VermilionCity_PokemonCenter_1F_Text_WeakToSpecificTypes:
	.string "It is true that a higher-level\n"
	.string "POKéMON will be more powerful…\p"
	.string "But all POKéMON have weak points\n"
	.string "against specific types.\p"
	.string "LT. SURGE's ELECTRIC POKéMON can't do\n"
	.string "a thing to GROUND types!$"

VermilionCity_PokemonCenter_1F_Text_PoisonedWhileWalking:
	.string "My POKéMON was poisoned! It fainted\n"
	.string "while we were walking!$"
