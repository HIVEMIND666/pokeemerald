.set SPOKE_TO_POKEFAN_F_LAST, FLAG_TEMP_2
.set SPOKE_TO_FAT_MAN_LAST, FLAG_TEMP_3

VermilionCity_PokemonFanClub_MapScripts::
	.byte 0

VermilionCity_PokemonFanClub_EventScript_Chairman::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_VERMILION_FAN_CLUB_GIFT, VermilionCity_PokemonFanClub_EventScript_HeardStory
	msgbox VermilionCity_PokemonFanClub_Text_DidYouComeToHear, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, VermilionCity_PokemonFanClub_EventScript_DeclineStory
	msgbox VermilionCity_PokemonFanClub_Text_ChairmansStory, MSGBOX_DEFAULT
	giveitem ITEM_RARE_CANDY
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_VERMILION_FAN_CLUB_GIFT
	msgbox VermilionCity_PokemonFanClub_Text_GreetSlateport, MSGBOX_DEFAULT
	release
	end

VermilionCity_PokemonFanClub_EventScript_DeclineStory::
	msgbox VermilionCity_PokemonFanClub_Text_ComeBackToHearStory, MSGBOX_DEFAULT
	release
	end

VermilionCity_PokemonFanClub_EventScript_HeardStory::
	msgbox VermilionCity_PokemonFanClub_Text_GreetSlateport, MSGBOX_DEFAULT
	release
	end

VermilionCity_PokemonFanClub_EventScript_Woman4::
	msgbox VermilionCity_PokemonFanClub_Text_ChairmanVeryVocal, MSGBOX_NPC
	end

VermilionCity_PokemonFanClub_EventScript_FatMan::
	lock
	faceplayer
	goto_if_set SPOKE_TO_POKEFAN_F_LAST, VermilionCity_PokemonFanClub_EventScript_FatManBrags
	msgbox VermilionCity_PokemonFanClub_Text_AdmirePikachusTail, MSGBOX_DEFAULT
	setflag SPOKE_TO_FAT_MAN_LAST
	goto VermilionCity_PokemonFanClub_EventScript_TurnBack
	end

VermilionCity_PokemonFanClub_EventScript_FatManBrags::
	msgbox VermilionCity_PokemonFanClub_Text_PikachuTwiceAsCute, MSGBOX_DEFAULT
	clearflag SPOKE_TO_POKEFAN_F_LAST
	goto VermilionCity_PokemonFanClub_EventScript_TurnBack
	end

VermilionCity_PokemonFanClub_EventScript_PokefanF::
	lock
	faceplayer
	goto_if_set SPOKE_TO_FAT_MAN_LAST, VermilionCity_PokemonFanClub_EventScript_PokefanFBrags
	msgbox VermilionCity_PokemonFanClub_Text_AdoreMyAzumarill, MSGBOX_DEFAULT
	setflag SPOKE_TO_POKEFAN_F_LAST
	goto VermilionCity_PokemonFanClub_EventScript_TurnBack
	end

VermilionCity_PokemonFanClub_EventScript_PokefanFBrags::
	msgbox VermilionCity_PokemonFanClub_Text_AzumarillFarMoreAttractive, MSGBOX_DEFAULT
	clearflag SPOKE_TO_FAT_MAN_LAST
	goto VermilionCity_PokemonFanClub_EventScript_TurnBack
	end

VermilionCity_PokemonFanClub_EventScript_TurnBack::
	closemessage
	applywaitmovement VAR_LAST_TALKED, Common_Movement_FaceOriginalDirection
	release
	end

VermilionCity_PokemonFanClub_EventScript_Pikachu::
	lock
	faceplayer
	waitse
	playmoncry SPECIES_PIKACHU, CRY_MODE_NORMAL
	msgbox VermilionCity_PokemonFanClub_Text_Pikachu, MSGBOX_DEFAULT
	waitmoncry
	release
	end

VermilionCity_PokemonFanClub_EventScript_Azumarill::
	lock
	faceplayer
	waitse
	playmoncry SPECIES_AZUMARILL, CRY_MODE_NORMAL
	msgbox VermilionCity_PokemonFanClub_Text_Azumarill, MSGBOX_DEFAULT
	waitmoncry
	release
	end

VermilionCity_PokemonFanClub_Text_DidYouComeToHear:
	.string "I chair the POKéMON FAN CLUB of\n"
	.string "KANTO!\p"
	.string "I raise more than a hundred POKéMON,\n"
	.string "and I'm very fussy about them!\p"
	.string "So… Did you come to hear about my\n"
	.string "POKéMON?$"

VermilionCity_PokemonFanClub_Text_ChairmansStory:
	.string "Good! Then listen up!\p"
	.string "My favorite is so…cute…lovely…\n"
	.string "smart…plus…amazing…you think so?…\p"
	.string "Oh, yes…it's…stunning… Hug it…when…\n"
	.string "sleeping…warm and cuddly…\p"
	.string "…Oops! Look at the time! I kept you\n"
	.string "too long!\p"
	.string "Thanks for hearing me out! I want you\n"
	.string "to have this!$"

VermilionCity_PokemonFanClub_Text_GreetSlateport:
	.string "Our friends in SLATEPORT CITY run a\n"
	.string "FAN CLUB, too.\p"
	.string "If you see their CHAIRMAN, tell him\n"
	.string "my POKéMON are cuter!$"

VermilionCity_PokemonFanClub_Text_ComeBackToHearStory:
	.string "Oh. Come back when you want to hear\n"
	.string "my story!$"

VermilionCity_PokemonFanClub_Text_ChairmanVeryVocal:
	.string "Our CHAIRMAN is very vocal about\n"
	.string "POKéMON.\p"
	.string "I hope you have a free afternoon.$"

VermilionCity_PokemonFanClub_Text_AdmirePikachusTail:
	.string "Won't you admire my PIKACHU's\n"
	.string "adorable tail?$"

VermilionCity_PokemonFanClub_Text_PikachuTwiceAsCute:
	.string "Humph!\p"
	.string "My PIKACHU is twice as cute as that\n"
	.string "one!$"

VermilionCity_PokemonFanClub_Text_AdoreMyAzumarill:
	.string "I just adore my AZUMARILL! It's so\n"
	.string "round and bouncy!$"

VermilionCity_PokemonFanClub_Text_AzumarillFarMoreAttractive:
	.string "Oh, dear!\p"
	.string "My AZUMARILL is far more attractive.\n"
	.string "By double, I would say.$"

VermilionCity_PokemonFanClub_Text_Pikachu:
	.string "PIKACHU: Pikka!$"

VermilionCity_PokemonFanClub_Text_Azumarill:
	.string "AZUMARILL: Marurii!$"
