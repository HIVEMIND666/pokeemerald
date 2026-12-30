VermilionCity_Mart_MapScripts::
	.byte 0

VermilionCity_Mart_EventScript_CooltrainerF::
	msgbox VermilionCity_Mart_Text_MonsGoodOrBadDependingOnTrainer, MSGBOX_NPC
	end

VermilionCity_Mart_EventScript_BaldingMan::
	msgbox VermilionCity_Mart_Text_TeamRocketAreWickedPeople, MSGBOX_NPC
	end

VermilionCity_Mart_EventScript_Clerk::
	lock
	faceplayer
	message gText_HowMayIServeYou
	waitmessage
	pokemart VermilionCity_Mart_Pokemart
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2

VermilionCity_Mart_Pokemart::
	.2byte ITEM_GREAT_BALL
	.2byte ITEM_SUPER_POTION
	.2byte ITEM_HYPER_POTION
	.2byte ITEM_REVIVE
	.2byte ITEM_ANTIDOTE
	.2byte ITEM_PARALYZE_HEAL
	.2byte ITEM_AWAKENING
	.2byte ITEM_ICE_HEAL
	.2byte ITEM_SUPER_REPEL
	.2byte ITEM_HARBOR_MAIL
	pokemartlistend

VermilionCity_Mart_Text_MonsGoodOrBadDependingOnTrainer:
	.string "I think POKéMON can be good or\n"
	.string "bad. It depends on the TRAINER.$"

VermilionCity_Mart_Text_TeamRocketAreWickedPeople:
	.string "There are wicked people who use\n"
	.string "POKéMON for criminal acts.\p"
	.string "In KANTO it's TEAM ROCKET. They steal\n"
	.string "rare POKéMON and sell them.\p"
	.string "Do you have people like that where\n"
	.string "you come from?$"
