VermilionCity_House1_MapScripts::
	.byte 0

VermilionCity_House1_EventScript_FishingGuru::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_VERMILION_NET_BALLS, VermilionCity_House1_EventScript_ReceivedNetBalls
	msgbox VermilionCity_House1_Text_DoYouLikeToFish, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, VermilionCity_House1_EventScript_DontLikeToFish
	msgbox VermilionCity_House1_Text_TakeTheseAndFish, MSGBOX_DEFAULT
	giveitem ITEM_NET_BALL, 5
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_VERMILION_NET_BALLS
	msgbox VermilionCity_House1_Text_FishingIsAWayOfLife, MSGBOX_DEFAULT
	release
	end

VermilionCity_House1_EventScript_DontLikeToFish::
	msgbox VermilionCity_House1_Text_SoDisappointing, MSGBOX_DEFAULT
	release
	end

VermilionCity_House1_EventScript_ReceivedNetBalls::
	msgbox VermilionCity_House1_Text_HowAreTheFishBiting, MSGBOX_DEFAULT
	release
	end

VermilionCity_House1_Text_DoYouLikeToFish:
	.string "I'm the FISHING GURU!\p"
	.string "My brothers live all over the world.\n"
	.string "One of them fishes in DEWFORD, in\l"
	.string "your HOENN.\p"
	.string "Tell me, do you like to fish?$"

VermilionCity_House1_Text_TakeTheseAndFish:
	.string "Grand! I like your style. I think we\n"
	.string "can be friends.\p"
	.string "Take these and fish, young friend!$"

VermilionCity_House1_Text_FishingIsAWayOfLife:
	.string "NET BALLS work well on WATER- and\n"
	.string "BUG-type POKéMON.\p"
	.string "Fishing is a way of life! From the\n"
	.string "seas to rivers, go out and land the\l"
	.string "big one, my friend.$"

VermilionCity_House1_Text_SoDisappointing:
	.string "Oh… That's so disappointing…$"

VermilionCity_House1_Text_HowAreTheFishBiting:
	.string "Hello there, {PLAYER}!\p"
	.string "How are the fish biting?$"
