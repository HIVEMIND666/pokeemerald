VermilionCity_Harbor_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, VermilionCity_Harbor_OnTransition
	.byte 0

VermilionCity_Harbor_OnTransition:
	setescapewarp MAP_VERMILION_CITY, 29, 35
	end

VermilionCity_Harbor_EventScript_FerrySailor::
	lock
	faceplayer
	msgbox VermilionCity_Harbor_Text_SailToSlateport, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, VermilionCity_Harbor_EventScript_StayInKanto
	msgbox VermilionCity_Harbor_Text_AllAboard, MSGBOX_DEFAULT
	closemessage
	applywaitmovement VAR_LAST_TALKED, Common_Movement_WalkInPlaceFasterUp
	delay 30
	hideobjectat VAR_LAST_TALKED, MAP_VERMILION_CITY_HARBOR
	call_if_eq VAR_FACING, DIR_NORTH, VermilionCity_Harbor_EventScript_BoardNorth
	call_if_eq VAR_FACING, DIR_EAST, VermilionCity_Harbor_EventScript_BoardEast
	call_if_eq VAR_FACING, DIR_WEST, VermilionCity_Harbor_EventScript_BoardWest
	delay 30
	hideplayer
	setvar VAR_0x8004, LOCALID_VERMILION_HARBOR_SS_ANNE
	call Common_EventScript_FerryDepart
	setrespawn HEAL_LOCATION_SLATEPORT_CITY
	warp MAP_SLATEPORT_CITY_HARBOR, 8, 11
	waitstate
	release
	end

VermilionCity_Harbor_EventScript_StayInKanto::
	msgbox VermilionCity_Harbor_Text_EnjoyYourStay, MSGBOX_DEFAULT
	release
	end

VermilionCity_Harbor_EventScript_BoardNorth::
	applywaitmovement LOCALID_PLAYER, VermilionCity_Harbor_Movement_BoardNorth
	return

VermilionCity_Harbor_EventScript_BoardEast::
	applywaitmovement LOCALID_PLAYER, VermilionCity_Harbor_Movement_BoardEast
	return

VermilionCity_Harbor_EventScript_BoardWest::
	applywaitmovement LOCALID_PLAYER, VermilionCity_Harbor_Movement_BoardWest
	return

VermilionCity_Harbor_Movement_BoardNorth:
	walk_up
	step_end

VermilionCity_Harbor_Movement_BoardEast:
	walk_right
	walk_in_place_faster_up
	step_end

VermilionCity_Harbor_Movement_BoardWest:
	walk_left
	walk_in_place_faster_up
	step_end

VermilionCity_Harbor_EventScript_Captain::
	lock
	faceplayer
	goto_if_set FLAG_KANTO_BADGE_THUNDER, VermilionCity_Harbor_EventScript_CaptainBeatSurge
	msgbox VermilionCity_Harbor_Text_CaptainWelcome, MSGBOX_DEFAULT
	release
	end

VermilionCity_Harbor_EventScript_CaptainBeatSurge::
	msgbox VermilionCity_Harbor_Text_CaptainBeatSurge, MSGBOX_DEFAULT
	release
	end

VermilionCity_Harbor_EventScript_Beauty::
	msgbox VermilionCity_Harbor_Text_BeautyHoennIsWarm, MSGBOX_NPC
	end

VermilionCity_Harbor_Text_SailToSlateport:
	.string "The S.S. ANNE is ready to sail for\n"
	.string "SLATEPORT CITY in HOENN.\p"
	.string "Would you like to come aboard?$"

VermilionCity_Harbor_Text_AllAboard:
	.string "All aboard! Next stop, HOENN!$"

VermilionCity_Harbor_Text_EnjoyYourStay:
	.string "Then enjoy your stay in VERMILION.\n"
	.string "We'll be right here.$"

VermilionCity_Harbor_Text_CaptainWelcome:
	.string "CAPTAIN: Welcome to KANTO, {PLAYER}!\p"
	.string "An old friend of mine runs the GYM\n"
	.string "here. LT. SURGE has beaten every\l"
	.string "TRAINER in town, and he's bored\l"
	.string "stiff.\p"
	.string "That's why I bring TRAINERS over from\n"
	.string "HOENN. Go and give him a real battle!$"

VermilionCity_Harbor_Text_CaptainBeatSurge:
	.string "CAPTAIN: So you shocked LT. SURGE at\n"
	.string "his own game! Ahaha!\p"
	.string "KANTO has more GYMS than his, you\n"
	.string "know. When the roads open again,\l"
	.string "they'll want to meet you, too.$"

VermilionCity_Harbor_Text_BeautyHoennIsWarm:
	.string "I'm off to HOENN on holiday. I want\n"
	.string "to see the hot springs and the\l"
	.string "beaches.$"
