VermilionCity_House2_MapScripts::
	.byte 0

VermilionCity_House2_EventScript_Lass::
	msgbox VermilionCity_House2_Text_WingullFollowedShip, MSGBOX_NPC
	end

VermilionCity_House2_EventScript_Wingull::
	lock
	faceplayer
	waitse
	playmoncry SPECIES_WINGULL, CRY_MODE_NORMAL
	msgbox VermilionCity_House2_Text_Wingull, MSGBOX_DEFAULT
	waitmoncry
	release
	end

VermilionCity_House2_Text_WingullFollowedShip:
	.string "This WINGULL followed the S.S. ANNE\n"
	.string "all the way from HOENN.\p"
	.string "I've started writing letters to a\n"
	.string "girl in SLATEPORT, and it carries\l"
	.string "them for me!$"

VermilionCity_House2_Text_Wingull:
	.string "WINGULL: Pihyoh!$"
