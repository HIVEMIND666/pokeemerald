VermilionCity_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, VermilionCity_OnTransition
	.byte 0

VermilionCity_OnTransition:
	setflag FLAG_VISITED_VERMILION_CITY
	end

@ The rest of Kanto isn't built yet, so the city's two roads out are closed.
VermilionCity_EventScript_NorthExit::
	lockall
	applymovement LOCALID_VERMILION_NORTH_GUARD, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox VermilionCity_Text_NorthClosed, MSGBOX_DEFAULT
	closemessage
	applywaitmovement LOCALID_PLAYER, VermilionCity_Movement_WalkDown
	releaseall
	end

VermilionCity_EventScript_EastExit::
	lockall
	applymovement LOCALID_VERMILION_EAST_GUARD, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox VermilionCity_Text_EastClosed, MSGBOX_DEFAULT
	closemessage
	applywaitmovement LOCALID_PLAYER, VermilionCity_Movement_WalkLeft
	releaseall
	end

VermilionCity_Movement_WalkDown:
	walk_down
	step_end

VermilionCity_Movement_WalkLeft:
	walk_left
	step_end

VermilionCity_EventScript_NorthGuard::
	msgbox VermilionCity_Text_NorthClosed, MSGBOX_NPC
	end

VermilionCity_EventScript_EastGuard::
	msgbox VermilionCity_Text_EastClosed, MSGBOX_NPC
	end

VermilionCity_EventScript_Woman::
	msgbox VermilionCity_Text_CarefulAboutPollution, MSGBOX_NPC
	end

VermilionCity_EventScript_OldMan1::
	msgbox VermilionCity_Text_SeenSSAnne, MSGBOX_NPC
	end

VermilionCity_EventScript_Landowner::
	msgbox VermilionCity_Text_PuttingUpBuilding, MSGBOX_NPC
	end

VermilionCity_EventScript_Vigoroth::
	lock
	faceplayer
	waitse
	playmoncry SPECIES_VIGOROTH, CRY_MODE_NORMAL
	msgbox VermilionCity_Text_Vigoroth, MSGBOX_DEFAULT
	waitmoncry
	release
	end

VermilionCity_EventScript_Sailor::
	msgbox VermilionCity_Text_SailorTwoRegions, MSGBOX_NPC
	end

VermilionCity_EventScript_PsychicM::
	lock
	faceplayer
	goto_if_set FLAG_KANTO_BADGE_THUNDER, VermilionCity_EventScript_PsychicMBeatSurge
	msgbox VermilionCity_Text_CutTreeByGym, MSGBOX_DEFAULT
	release
	end

VermilionCity_EventScript_PsychicMBeatSurge::
	msgbox VermilionCity_Text_YouBeatSurge, MSGBOX_DEFAULT
	release
	end

VermilionCity_EventScript_CitySign::
	msgbox VermilionCity_Text_CitySign, MSGBOX_SIGN
	end

VermilionCity_EventScript_PokemonFanClubSign::
	msgbox VermilionCity_Text_FanClubSign, MSGBOX_SIGN
	end

VermilionCity_EventScript_GymSign::
	msgbox VermilionCity_Text_GymSign, MSGBOX_SIGN
	end

VermilionCity_EventScript_HarborSign::
	msgbox VermilionCity_Text_HarborSign, MSGBOX_SIGN
	end

VermilionCity_EventScript_Notice::
	msgbox VermilionCity_Text_Notice, MSGBOX_SIGN
	end

VermilionCity_Text_NorthClosed:
	.string "Hold it! The road north is closed.\p"
	.string "SAFFRON CITY has shut its gates. They\n"
	.string "say a gang called TEAM ROCKET is\l"
	.string "behind it.\p"
	.string "It's no safer than your TEAM AQUA and\n"
	.string "TEAM MAGMA back in HOENN. Please stay\l"
	.string "in the city.$"

VermilionCity_Text_EastClosed:
	.string "Whoa, turn back! A huge POKéMON is\n"
	.string "fast asleep in the middle of ROUTE\l"
	.string "12.\p"
	.string "Nobody has been able to wake it, so\n"
	.string "there's no way through to the east.$"

VermilionCity_Text_CarefulAboutPollution:
	.string "We're careful about pollution here.\p"
	.string "A dirty sea would chase away the\n"
	.string "ships, and the POKéMON too.$"

VermilionCity_Text_SeenSSAnne:
	.string "Did you see the S.S. ANNE moored in\n"
	.string "the harbor?\p"
	.string "She used to visit us once a year. Now\n"
	.string "she sails back and forth to a place\l"
	.string "called SLATEPORT.$"

VermilionCity_Text_PuttingUpBuilding:
	.string "I'm putting up a building on this\n"
	.string "plot of land. I own it all.\p"
	.string "I hired a VIGOROTH mover from HOENN\n"
	.string "to help me. It never gets tired!$"

VermilionCity_Text_Vigoroth:
	.string "VIGOROTH: Gorooh! Goroh!$"

VermilionCity_Text_SailorTwoRegions:
	.string "HOENN is a long way off, but it's the\n"
	.string "same sea.\p"
	.string "I hear the land and the sea have been\n"
	.string "restless over there. Is that right?$"

VermilionCity_Text_CutTreeByGym:
	.string "The GYM is just past the small tree\n"
	.string "by the water.\p"
	.string "A POKéMON that knows CUT could clear\n"
	.string "the way.$"

VermilionCity_Text_YouBeatSurge:
	.string "You're the TRAINER from HOENN who\n"
	.string "beat LT. SURGE!\p"
	.string "Word gets around quickly in a port\n"
	.string "town.$"

VermilionCity_Text_CitySign:
	.string "VERMILION CITY\n"
	.string "The Port of Exquisite Sunsets$"

VermilionCity_Text_FanClubSign:
	.string "POKéMON FAN CLUB\n"
	.string "All POKéMON fans welcome!$"

VermilionCity_Text_GymSign:
	.string "VERMILION CITY POKéMON GYM\n"
	.string "LEADER: LT. SURGE\l"
	.string "The Lightning American!$"

VermilionCity_Text_HarborSign:
	.string "VERMILION HARBOR\n"
	.string "S.S. ANNE to HOENN$"

VermilionCity_Text_Notice:
	.string "NOTICE!\p"
	.string "ROUTE 12 is blocked off by a sleeping\n"
	.string "POKéMON.\p"
	.string "VERMILION CITY$"
