.equ REQUIRED_CAUGHT_MONS, 60

Route2_EastBuilding_MapScripts::
	.byte 0

Route2_EastBuilding_EventScript_Aide::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_GIFT_FROM_ROUTE2_AIDE, Route2_EastBuilding_EventScript_AlreadyGotGift
	buffernumberstring STR_VAR_1, REQUIRED_CAUGHT_MONS
	msgbox Route2_EastBuilding_Text_GiftIfCaughtEnough, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route2_EastBuilding_EventScript_ComeBack
	setvar VAR_0x8004, 1
	special ScriptGetPokedexInfo
	buffernumberstring STR_VAR_1, REQUIRED_CAUGHT_MONS
	buffernumberstring STR_VAR_3, VAR_0x8006
	goto_if_lt VAR_0x8006, REQUIRED_CAUGHT_MONS, Route2_EastBuilding_EventScript_NotEnough
	msgbox Route2_EastBuilding_Text_GreatHereYouGo, MSGBOX_DEFAULT
	giveitem ITEM_LUCKY_EGG
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_GIFT_FROM_ROUTE2_AIDE
	goto Route2_EastBuilding_EventScript_AlreadyGotGift
	end

Route2_EastBuilding_EventScript_AlreadyGotGift::
	msgbox Route2_EastBuilding_Text_ExplainLuckyEgg, MSGBOX_DEFAULT
	release
	end

Route2_EastBuilding_EventScript_ComeBack::
	msgbox Route2_EastBuilding_Text_ComeBack, MSGBOX_DEFAULT
	release
	end

Route2_EastBuilding_EventScript_NotEnough::
	msgbox Route2_EastBuilding_Text_NotEnough, MSGBOX_DEFAULT
	release
	end

Route2_EastBuilding_EventScript_Rocker::
	msgbox Route2_EastBuilding_Text_RoadSouthClosed, MSGBOX_NPC
	end

Route2_EastBuilding_Text_GiftIfCaughtEnough:
	.string "Hi! I'm one of PROF. OAK's AIDES.\p"
	.string "The PROFESSOR would love to see a\n"
	.string "POKéDEX with POKéMON from KANTO and\l"
	.string "HOENN side by side.\p"
	.string "If you've caught {STR_VAR_1} kinds, I'm to\n"
	.string "give you a reward. Have you?$"

Route2_EastBuilding_Text_ComeBack:
	.string "Oh, I see.\p"
	.string "Come and see me when you've caught\n"
	.string "{STR_VAR_1} kinds.$"

Route2_EastBuilding_Text_NotEnough:
	.string "Let's see… You've caught {STR_VAR_3} kinds of\n"
	.string "POKéMON. I need to see {STR_VAR_1}.\p"
	.string "Come back when you have that many!$"

Route2_EastBuilding_Text_GreatHereYouGo:
	.string "Great! You've caught {STR_VAR_3} kinds of\n"
	.string "POKéMON!\p"
	.string "Congratulations! Here you go!$"

Route2_EastBuilding_Text_ExplainLuckyEgg:
	.string "A POKéMON that holds a LUCKY EGG earns\n"
	.string "more EXP. in battle.\p"
	.string "PROF. OAK and PROF. BIRCH both can't\n"
	.string "wait to see how far your POKéDEX goes!$"

Route2_EastBuilding_Text_RoadSouthClosed:
	.string "You can't get to VIRIDIAN CITY this\n"
	.string "way right now.\p"
	.string "Its GYM LEADER had the road closed and\n"
	.string "left town. Nobody knows why.$"
