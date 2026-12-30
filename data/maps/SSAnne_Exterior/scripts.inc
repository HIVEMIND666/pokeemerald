SSAnne_Exterior_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, SSAnne_Exterior_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, SSAnne_Exterior_OnFrame
	.byte 0

SSAnne_Exterior_OnTransition:
	setflag FLAG_KANTO_HAS_FIRERED_MAPS
	setescapewarp MAP_VERMILION_CITY, 23, 32
	end

SSAnne_Exterior_OnFrame:
	map_script_2 VAR_KANTO_ARRIVAL_STATE, 0, SSAnne_Exterior_EventScript_CaptainWelcome
	.2byte 0

@ Kanto's Pokémon aren't in the Hoenn Pokédex, so the National Pokédex comes with the first visit.

SSAnne_Exterior_EventScript_CaptainWelcome::
	lockall
	setvar VAR_KANTO_ARRIVAL_STATE, 1
	delay 30
	applymovement LOCALID_VERMILION_HARBOR_CAPTAIN, Common_Movement_ExclamationMark
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	msgbox SSAnne_Exterior_Text_CaptainWelcome, MSGBOX_DEFAULT
	goto_if_set FLAG_SYS_NATIONAL_DEX, SSAnne_Exterior_EventScript_CaptainGoodLuck
	msgbox SSAnne_Exterior_Text_CaptainPokedex, MSGBOX_DEFAULT
	playse SE_PC_ON
	waitse
	delay 20
	playfanfare MUS_OBTAIN_ITEM
	message SSAnne_Exterior_Text_PokedexUpgraded
	waitmessage
	waitfanfare
	setflag FLAG_SYS_NATIONAL_DEX
	special EnableNationalPokedex

SSAnne_Exterior_EventScript_CaptainGoodLuck::
	msgbox SSAnne_Exterior_Text_CaptainGoodLuck, MSGBOX_DEFAULT
	releaseall
	end

SSAnne_Exterior_EventScript_FerrySailor::
	lock
	faceplayer
	msgbox SSAnne_Exterior_Text_SailToSlateport, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, SSAnne_Exterior_EventScript_StayInKanto
	msgbox SSAnne_Exterior_Text_AllAboard, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_VERMILION_HARBOR_SAILOR, SSAnne_Exterior_Movement_SailorBoards
	delay 24
	applywaitmovement LOCALID_PLAYER, SSAnne_Exterior_Movement_PlayerBoards
	hideobjectat LOCALID_VERMILION_HARBOR_SAILOR, MAP_SSANNE_EXTERIOR
	hideplayer
	delay 30
	playse SE_SHIP
	setvar VAR_0x8004, LOCALID_VERMILION_HARBOR_SS_ANNE
	call Common_EventScript_FerryDepart
	setrespawn HEAL_LOCATION_SLATEPORT_CITY
	warp MAP_SLATEPORT_CITY_HARBOR, 8, 11
	waitstate
	release
	end

SSAnne_Exterior_EventScript_StayInKanto::
	msgbox SSAnne_Exterior_Text_EnjoyYourStay, MSGBOX_DEFAULT
	release
	end

SSAnne_Exterior_Movement_SailorBoards:
	walk_down
	walk_down
	walk_down
	walk_down
	set_invisible
	step_end

SSAnne_Exterior_Movement_PlayerBoards:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

SSAnne_Exterior_EventScript_Captain::
	lock
	faceplayer
	goto_if_set FLAG_KANTO_BADGE_BOULDER, SSAnne_Exterior_EventScript_CaptainBeatBrock
	goto_if_set FLAG_KANTO_BADGE_CASCADE, SSAnne_Exterior_EventScript_CaptainBeatMisty
	goto_if_set FLAG_KANTO_BADGE_THUNDER, SSAnne_Exterior_EventScript_CaptainBeatSurge
	msgbox SSAnne_Exterior_Text_CaptainGoodLuck, MSGBOX_DEFAULT
	release
	end

SSAnne_Exterior_EventScript_CaptainBeatSurge::
	msgbox SSAnne_Exterior_Text_CaptainBeatSurge, MSGBOX_DEFAULT
	release
	end

SSAnne_Exterior_EventScript_CaptainBeatBrock::
	msgbox SSAnne_Exterior_Text_CaptainBeatBrock, MSGBOX_DEFAULT
	release
	end

SSAnne_Exterior_EventScript_CaptainBeatMisty::
	msgbox SSAnne_Exterior_Text_CaptainBeatMisty, MSGBOX_DEFAULT
	release
	end

SSAnne_Exterior_EventScript_Beauty::
	msgbox SSAnne_Exterior_Text_BeautyHoennIsWarm, MSGBOX_NPC
	end

SSAnne_Exterior_Text_CaptainWelcome:
	.string "CAPTAIN: Welcome to KANTO, {PLAYER}!\p"
	.string "My old friend LT. SURGE runs the GYM\n"
	.string "here. He has beaten every TRAINER in\l"
	.string "town, and he's bored stiff.\p"
	.string "That's why I bring TRAINERS over from\n"
	.string "HOENN.$"

SSAnne_Exterior_Text_CaptainPokedex:
	.string "KANTO has many POKéMON that you won't\n"
	.string "find in HOENN.\p"
	.string "PROF. OAK gave me something for\n"
	.string "TRAINERS like you. Let me see your\l"
	.string "POKéDEX a moment…$"

SSAnne_Exterior_Text_PokedexUpgraded:
	.string "{PLAYER}'s POKéDEX was upgraded\n"
	.string "with the NATIONAL MODE!$"

SSAnne_Exterior_Text_CaptainGoodLuck:
	.string "CAPTAIN: The GYM is in the city, up\n"
	.string "the stairs. Go and give LT. SURGE a\l"
	.string "real battle!$"

SSAnne_Exterior_Text_SailToSlateport:
	.string "The S.S. ANNE is ready to sail for\n"
	.string "SLATEPORT CITY in HOENN.\p"
	.string "Would you like to come aboard?$"

SSAnne_Exterior_Text_AllAboard:
	.string "All aboard! Next stop, HOENN!$"

SSAnne_Exterior_Text_EnjoyYourStay:
	.string "Then enjoy your stay in KANTO.\n"
	.string "We'll be right here.$"

SSAnne_Exterior_Text_CaptainBeatSurge:
	.string "CAPTAIN: So you shocked LT. SURGE at\n"
	.string "his own game! Ahaha!\p"
	.string "They're letting TRAINERS through to\n"
	.string "CERULEAN CITY now, if they have his\l"
	.string "BADGE. MISTY will want to meet you!$"

SSAnne_Exterior_Text_CaptainBeatMisty:
	.string "CAPTAIN: MISTY, too? KANTO is talking\n"
	.string "about you, {PLAYER}!\p"
	.string "The next GYM is BROCK's, in PEWTER\n"
	.string "CITY. It's west of CERULEAN, on the\l"
	.string "other side of MT. MOON.$"

SSAnne_Exterior_Text_CaptainBeatBrock:
	.string "CAPTAIN: BROCK as well? Three KANTO\n"
	.string "BADGES! You make an old sailor proud.\p"
	.string "The guards at SAFFRON still won't let\n"
	.string "anyone through, though.\p"
	.string "Why not sail home and win some more\n"
	.string "BADGES in HOENN until they do?$"

SSAnne_Exterior_Text_BeautyHoennIsWarm:
	.string "I'm off to HOENN on holiday. I want\n"
	.string "to see the hot springs and the\l"
	.string "beaches.$"
