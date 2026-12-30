UndergroundPath_SouthEntrance_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, UndergroundPath_SouthEntrance_OnTransition
	.byte 0

UndergroundPath_SouthEntrance_OnTransition:
	call_if_set FLAG_KANTO_BADGE_THUNDER, UndergroundPath_SouthEntrance_EventScript_OpenStairs
	end

UndergroundPath_SouthEntrance_EventScript_OpenStairs::
	setvar VAR_TEMP_1, 1
	return

@ Misty's Gym comes after Lt. Surge's.

UndergroundPath_SouthEntrance_EventScript_StairsTrigger::
	lockall
	applymovement LOCALID_UNDERGROUND_PATH_POLICEMAN, Common_Movement_ExclamationMark
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	msgbox UndergroundPath_SouthEntrance_Text_NeedThunderBadge, MSGBOX_DEFAULT
	closemessage
	applywaitmovement LOCALID_PLAYER, UndergroundPath_SouthEntrance_Movement_WalkDown
	releaseall
	end

UndergroundPath_SouthEntrance_Movement_WalkDown:
	walk_down
	step_end

UndergroundPath_SouthEntrance_EventScript_Policeman::
	lock
	faceplayer
	goto_if_set FLAG_KANTO_BADGE_THUNDER, UndergroundPath_SouthEntrance_EventScript_Policeman2
	msgbox UndergroundPath_SouthEntrance_Text_NeedThunderBadge, MSGBOX_DEFAULT
	release
	end

UndergroundPath_SouthEntrance_EventScript_Policeman2::
	msgbox UndergroundPath_SouthEntrance_Text_GoOnThrough, MSGBOX_DEFAULT
	release
	end

UndergroundPath_SouthEntrance_EventScript_Woman::
	msgbox UndergroundPath_SouthEntrance_Text_PeopleLoseThingsInTheDarkness, MSGBOX_NPC
	end

UndergroundPath_SouthEntrance_Text_NeedThunderBadge:
	.string "Hold it! TEAM ROCKET broke into a house\n"
	.string "in CERULEAN CITY, and the thieves may\l"
	.string "still be about.\p"
	.string "I can only let strong TRAINERS through.\p"
	.string "Show me LT. SURGE's THUNDERBADGE, and\n"
	.string "you can use the UNDERGROUND PATH.$"

UndergroundPath_SouthEntrance_Text_GoOnThrough:
	.string "The THUNDERBADGE! LT. SURGE told me\n"
	.string "about you.\p"
	.string "The stairs lead under SAFFRON CITY and\n"
	.string "up to ROUTE 5. Go on through!$"

UndergroundPath_SouthEntrance_Text_PeopleLoseThingsInTheDarkness:
	.string "People often lose things in the\n"
	.string "darkness of the UNDERGROUND PATH.$"
