Route2_House_MapScripts::
	.byte 0

Route2_House_EventScript_Scientist::
	msgbox Route2_House_Text_FaintedMonsCanUseFieldMoves, MSGBOX_NPC
	end

Route2_House_EventScript_Reyley::
	lock
	faceplayer
	setvar VAR_0x8008, INGAME_TRADE_MR_MIME
	call Kanto_EventScript_GetInGameTradeSpeciesInfo
	goto_if_set FLAG_KANTO_TRADED_MR_MIME, Route2_House_EventScript_AlreadyTraded
	msgbox Trade_Text_LookingForMonWannaTradeForMon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route2_House_EventScript_DeclineTrade
	call Kanto_EventScript_ChooseMonForInGameTrade
	goto_if_ge VAR_0x8004, PARTY_SIZE, Route2_House_EventScript_DeclineTrade
	call Kanto_EventScript_GetInGameTradeSpecies
	goto_if_ne VAR_RESULT, VAR_0x8009, Route2_House_EventScript_NotRequestedMon
	call Kanto_EventScript_DoInGameTrade
	msgbox Trade_Text_HeyThanks, MSGBOX_DEFAULT
	setflag FLAG_KANTO_TRADED_MR_MIME
	release
	end

Route2_House_EventScript_DeclineTrade::
	msgbox Trade_Text_AwwOhWell, MSGBOX_DEFAULT
	release
	end

Route2_House_EventScript_NotRequestedMon::
	bufferspeciesname STR_VAR_1, VAR_0x8009
	msgbox Trade_Text_WhatThatsNoMon, MSGBOX_DEFAULT
	release
	end

Route2_House_EventScript_AlreadyTraded::
	msgbox Trade_Text_IsntMyOldMonGreat, MSGBOX_DEFAULT
	release
	end
Route2_House_Text_FaintedMonsCanUseFieldMoves::
    .string "A fainted POKéMON just has no\n"
    .string "energy left to battle.\p"
    .string "It can still use moves like CUT\n"
    .string "outside of battle.$"

