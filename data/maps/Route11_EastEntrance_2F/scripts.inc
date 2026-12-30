Route11_EastEntrance_2F_MapScripts::
	.byte 0

Route11_EastEntrance_2F_EventScript_LeftBinoculars::
	msgbox Route11_EastEntrance_2F_Text_BigMonAsleepOnRoad, MSGBOX_SIGN
	end

Route11_EastEntrance_2F_EventScript_RightBinoculars::
	msgbox Route11_EastEntrance_2F_Text_RockTunnelGoodRouteToLavender, MSGBOX_SIGN
	end

Route11_EastEntrance_2F_EventScript_Turner::
	lock
	faceplayer
	setvar VAR_0x8008, INGAME_TRADE_NIDORINA
	call Kanto_EventScript_GetInGameTradeSpeciesInfo
	goto_if_set FLAG_KANTO_TRADED_NIDORINA, Route11_EastEntrance_2F_EventScript_AlreadyTraded
	msgbox Trade_Text_LookingForMonWannaTradeForMon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route11_EastEntrance_2F_EventScript_DeclineTrade
	call Kanto_EventScript_ChooseMonForInGameTrade
	goto_if_ge VAR_0x8004, PARTY_SIZE, Route11_EastEntrance_2F_EventScript_DeclineTrade
	call Kanto_EventScript_GetInGameTradeSpecies
	goto_if_ne VAR_RESULT, VAR_0x8009, Route11_EastEntrance_2F_EventScript_NotRequestedMon
	call Kanto_EventScript_DoInGameTrade
	msgbox Trade_Text_HeyThanks, MSGBOX_DEFAULT
	setflag FLAG_KANTO_TRADED_NIDORINA
	release
	end

Route11_EastEntrance_2F_EventScript_DeclineTrade::
	msgbox Trade_Text_AwwOhWell, MSGBOX_DEFAULT
	release
	end

Route11_EastEntrance_2F_EventScript_NotRequestedMon::
	bufferspeciesname STR_VAR_1, VAR_0x8009
	msgbox Trade_Text_WhatThatsNoMon, MSGBOX_DEFAULT
	release
	end

Route11_EastEntrance_2F_EventScript_AlreadyTraded::
	msgbox Trade_Text_IsntMyOldMonGreat, MSGBOX_DEFAULT
	release
	end

@ Counts Kanto's and Hoenn's Pokémon together

Route11_EastEntrance_2F_EventScript_Aide::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_ROUTE_11_SCOPE_LENS, Route11_EastEntrance_2F_EventScript_AideReceivedScopeLens
	msgbox Route11_EastEntrance_2F_Text_AideCaughtThirtyKinds, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route11_EastEntrance_2F_EventScript_AideNotEnough
	setvar VAR_0x8004, 1
	specialvar VAR_RESULT, ScriptGetPokedexInfo
	buffernumberstring STR_VAR_1, VAR_0x8006
	goto_if_lt VAR_0x8006, 30, Route11_EastEntrance_2F_EventScript_AideNotEnough
	msgbox Route11_EastEntrance_2F_Text_AideGreat, MSGBOX_DEFAULT
	giveitem ITEM_SCOPE_LENS
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_ROUTE_11_SCOPE_LENS

Route11_EastEntrance_2F_EventScript_AideReceivedScopeLens::
	msgbox Route11_EastEntrance_2F_Text_AideExplainScopeLens, MSGBOX_DEFAULT
	release
	end

Route11_EastEntrance_2F_EventScript_AideNotEnough::
	msgbox Route11_EastEntrance_2F_Text_AideNotEnough, MSGBOX_DEFAULT
	release
	end

Route11_EastEntrance_2F_Text_BigMonAsleepOnRoad:
	.string "Let's see what the binoculars have\n"
	.string "to show…\p"
	.string "A big POKéMON is asleep on a road!$"

Route11_EastEntrance_2F_Text_RockTunnelGoodRouteToLavender:
	.string "Let's see what the binoculars have\n"
	.string "to show…\p"
	.string "To get to LAVENDER TOWN from\n"
	.string "CERULEAN CITY…\p"
	.string "ROCK TUNNEL appears to be a good\n"
	.string "route to take.$"

Route11_EastEntrance_2F_Text_AideCaughtThirtyKinds:
	.string "Hi! I'm one of PROF. OAK's AIDES.\p"
	.string "He's curious about TRAINERS who raise\n"
	.string "POKéMON from KANTO and HOENN side by\l"
	.string "side.\p"
	.string "Have you caught at least 30 kinds of\n"
	.string "POKéMON?$"

Route11_EastEntrance_2F_Text_AideGreat:
	.string "{STR_VAR_1} kinds! That's great! Please take\n"
	.string "this from PROF. OAK.$"

Route11_EastEntrance_2F_Text_AideExplainScopeLens:
	.string "A POKéMON that holds a SCOPE LENS\n"
	.string "lands critical hits more often.$"

Route11_EastEntrance_2F_Text_AideNotEnough:
	.string "Come and see me when you have caught\n"
	.string "30 kinds. You'll find plenty of new ones\l"
	.string "in the grass around here!$"
