VermilionCity_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, VermilionCity_OnTransition
	.byte 0

VermilionCity_OnTransition:
	setflag FLAG_VISITED_VERMILION_CITY
	end

VermilionCity_EventScript_Woman::
	msgbox VermilionCity_Text_GrimerMultipliesInSludge, MSGBOX_NPC
	end

VermilionCity_EventScript_OldMan1::
	msgbox VermilionCity_Text_SeenSSAnne, MSGBOX_NPC
	end

VermilionCity_EventScript_FerrySailor::
	msgbox VermilionCity_Text_ShipToHoenn, MSGBOX_NPC
	end

VermilionCity_EventScript_Sailor::
	msgbox VermilionCity_Text_SailorTwoRegions, MSGBOX_NPC
	end

VermilionCity_EventScript_OldMan2::
	msgbox VermilionCity_Text_BuildingOnThisLand, MSGBOX_NPC
	end

VermilionCity_EventScript_CooltrainerM::
	lock
	faceplayer
	goto_if_set FLAG_KANTO_BADGE_THUNDER, VermilionCity_EventScript_CooltrainerM2
	msgbox VermilionCity_Text_CutTreeByGym, MSGBOX_DEFAULT
	release
	end

VermilionCity_EventScript_CooltrainerM2::
	msgbox VermilionCity_Text_YouBeatSurge, MSGBOX_DEFAULT
	release
	end

VermilionCity_EventScript_Machop::
	lock
	faceplayer
	waitse
	playmoncry SPECIES_MACHOP, CRY_MODE_NORMAL
	msgbox VermilionCity_Text_Machop, MSGBOX_DEFAULT
	waitmoncry
	msgbox VermilionCity_Text_MachopStompingLandFlat, MSGBOX_DEFAULT
	release
	end

VermilionCity_EventScript_CitySign::
	msgbox VermilionCity_Text_CitySign, MSGBOX_SIGN
	end

VermilionCity_EventScript_SnorlaxNotice::
	msgbox VermilionCity_Text_SnorlaxBlockingRoute12, MSGBOX_SIGN
	end

VermilionCity_EventScript_PokemonFanClubSign::
	msgbox VermilionCity_Text_PokemonFanClubSign, MSGBOX_SIGN
	end

VermilionCity_EventScript_GymSign::
	msgbox VermilionCity_Text_GymSign, MSGBOX_SIGN
	end

VermilionCity_EventScript_HarborSign::
	msgbox VermilionCity_Text_HarborSign, MSGBOX_SIGN
	end

VermilionCity_Text_GrimerMultipliesInSludge:
	.string "We're careful about pollution here.\p"
	.string "We've heard GRIMER multiplies in\n"
	.string "toxic sludge.$"

VermilionCity_Text_SeenSSAnne:
	.string "Did you see the S.S. ANNE moored in\n"
	.string "the harbor?\p"
	.string "She used to visit us once a year. Now\n"
	.string "she sails back and forth to a place\l"
	.string "called SLATEPORT.$"

VermilionCity_Text_ShipToHoenn:
	.string "VERMILION HARBOR is this way.\p"
	.string "The S.S. ANNE takes TRAINERS to and\n"
	.string "from HOENN. Talk to the sailor by the\l"
	.string "gangway when you want to go back.$"

VermilionCity_Text_SailorTwoRegions:
	.string "HOENN is a long way off, but it's the\n"
	.string "same sea.\p"
	.string "I hear the land and the sea have been\n"
	.string "restless over there. Is that right?$"

VermilionCity_Text_BuildingOnThisLand:
	.string "I'm putting up a building on this\n"
	.string "plot of land. I own it all.\p"
	.string "My POKéMON is tamping the land\n"
	.string "to lay the foundation.$"

VermilionCity_Text_CutTreeByGym:
	.string "The GYM is just past the small tree\n"
	.string "over there. A POKéMON that knows CUT\l"
	.string "could clear the way.\p"
	.string "You're from HOENN? Then go and see the\n"
	.string "CUTTER in RUSTBORO CITY. He gave me\l"
	.string "the HM when I was on vacation!$"

VermilionCity_Text_YouBeatSurge:
	.string "You're the TRAINER from HOENN who\n"
	.string "beat LT. SURGE!\p"
	.string "Are you going to try the other GYMS?\n"
	.string "MISTY's is in CERULEAN CITY, to the\l"
	.string "north, through the UNDERGROUND PATH.$"

VermilionCity_Text_Machop:
	.string "MACHOP: Guoh! Gogogoh!$"

VermilionCity_Text_MachopStompingLandFlat:
	.string "A MACHOP is stomping the land flat.$"

VermilionCity_Text_CitySign:
	.string "VERMILION CITY\n"
	.string "The Port of Exquisite Sunsets$"

VermilionCity_Text_SnorlaxBlockingRoute12:
	.string "NOTICE!\p"
	.string "ROUTE 12 may be blocked off by a\n"
	.string "sleeping POKéMON.\p"
	.string "Detour through ROCK TUNNEL to\n"
	.string "LAVENDER TOWN.\p"
	.string "VERMILION POLICE$"

VermilionCity_Text_PokemonFanClubSign:
	.string "POKéMON FAN CLUB\n"
	.string "All POKéMON fans welcome!$"

VermilionCity_Text_GymSign:
	.string "VERMILION CITY POKéMON GYM\n"
	.string "LEADER: LT. SURGE\l"
	.string "The Lightning American!$"

VermilionCity_Text_HarborSign:
	.string "VERMILION HARBOR\n"
	.string "S.S. ANNE to HOENN$"
