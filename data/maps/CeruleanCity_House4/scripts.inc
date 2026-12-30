CeruleanCity_House4_MapScripts::
	.byte 0

CeruleanCity_House4_EventScript_WonderNewsBerryMan::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_CERULEAN_BERRIES, CeruleanCity_House4_EventScript_ReceivedBerries
	msgbox CeruleanCity_House4_Text_TellMeAboutHoenn, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, CeruleanCity_House4_EventScript_NoNews
	msgbox CeruleanCity_House4_Text_IncredibleNews, MSGBOX_DEFAULT
	giveitem ITEM_LUM_BERRY, 3
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_CERULEAN_BERRIES

CeruleanCity_House4_EventScript_ReceivedBerries::
	msgbox CeruleanCity_House4_Text_EnjoyedNews, MSGBOX_DEFAULT
	release
	end

CeruleanCity_House4_EventScript_NoNews::
	msgbox CeruleanCity_House4_Text_NothingEntertaining, MSGBOX_DEFAULT
	release
	end

CeruleanCity_House4_Text_TellMeAboutHoenn:
	.string "I do so love hearing the news.\p"
	.string "You're the TRAINER from HOENN, aren't\n"
	.string "you? Will you tell me what's going on\l"
	.string "over there?$"

CeruleanCity_House4_Text_IncredibleNews:
	.string "A team that wants more land, and one\n"
	.string "that wants more sea? Amazing!\p"
	.string "I haven't heard news like that in too\n"
	.string "long a time! Have some BERRIES!$"

CeruleanCity_House4_Text_EnjoyedNews:
	.string "I quite enjoyed your news. I won't be\n"
	.string "bored for a while!$"

CeruleanCity_House4_Text_NothingEntertaining:
	.string "Sigh…\n"
	.string "Too much time, too little to do…\p"
	.string "Is nothing entertaining happening\n"
	.string "anywhere?$"
