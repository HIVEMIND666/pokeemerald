.set SPOKE_TO_WOMAN_LAST,   FLAG_TEMP_2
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

VermilionCity_PokemonFanClub_EventScript_WorkerF::
	lock
	faceplayer
	goto_if_set FLAG_SYS_GAME_CLEAR, VermilionCity_PokemonFanClub_EventScript_WorkerFGameClear
	msgbox VermilionCity_PokemonFanClub_Text_ChairmanVeryVocalAboutPokemon, MSGBOX_DEFAULT
	release
	end

VermilionCity_PokemonFanClub_EventScript_WorkerFGameClear::
	msgbox VermilionCity_PokemonFanClub_Text_ChairmanReallyAdoresHisMons, MSGBOX_DEFAULT
	release
	end

VermilionCity_PokemonFanClub_EventScript_Woman::
	lock
	faceplayer
	goto_if_set SPOKE_TO_FAT_MAN_LAST, VermilionCity_PokemonFanClub_EventScript_WomanSpokeToFatMan
	msgbox VermilionCity_PokemonFanClub_Text_AdoreMySeel, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_POKEMON_FAN_CLUB_WOMAN, Common_Movement_FaceOriginalDirection
	waitmovement 0
	setflag SPOKE_TO_WOMAN_LAST
	release
	end

VermilionCity_PokemonFanClub_EventScript_WomanSpokeToFatMan::
	msgbox VermilionCity_PokemonFanClub_Text_SeelFarMoreAttractive, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_POKEMON_FAN_CLUB_WOMAN, Common_Movement_FaceOriginalDirection
	waitmovement 0
	clearflag SPOKE_TO_FAT_MAN_LAST
	release
	end

VermilionCity_PokemonFanClub_EventScript_FatMan::
	lock
	faceplayer
	goto_if_set SPOKE_TO_WOMAN_LAST, VermilionCity_PokemonFanClub_EventScript_FatManSpokeToWoman
	msgbox VermilionCity_PokemonFanClub_Text_AdmirePikachusTail, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_POKEMON_FAN_CLUB_FAT_MAN, Common_Movement_FaceOriginalDirection
	waitmovement 0
	setflag SPOKE_TO_FAT_MAN_LAST
	release
	end

VermilionCity_PokemonFanClub_EventScript_FatManSpokeToWoman::
	msgbox VermilionCity_PokemonFanClub_Text_PikachuTwiceAsCute, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_POKEMON_FAN_CLUB_FAT_MAN, Common_Movement_FaceOriginalDirection
	waitmovement 0
	clearflag SPOKE_TO_WOMAN_LAST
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

VermilionCity_PokemonFanClub_EventScript_Seel::
	lock
	faceplayer
	waitse
	playmoncry SPECIES_SEEL, CRY_MODE_NORMAL
	msgbox VermilionCity_PokemonFanClub_Text_Seel, MSGBOX_DEFAULT
	waitmoncry
	release
	end

VermilionCity_PokemonFanClub_EventScript_RulesSign1::
	msgbox VermilionCity_PokemonFanClub_Text_ListenPolitelyToOtherTrainers, MSGBOX_SIGN
	end

VermilionCity_PokemonFanClub_EventScript_RulesSign2::
	msgbox VermilionCity_PokemonFanClub_Text_SomeoneBragsBragBack, MSGBOX_SIGN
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

VermilionCity_PokemonFanClub_Text_ChairmanVeryVocalAboutPokemon:
	.string "Our CHAIRMAN is very vocal about\n"
	.string "POKéMON.$"

VermilionCity_PokemonFanClub_Text_ChairmanReallyAdoresHisMons:
	.string "Our CHAIRMAN really does adore his\n"
	.string "POKéMON.\p"
	.string "But the person who is most liked by\n"
	.string "POKéMON is DAISY, I think.$"

VermilionCity_PokemonFanClub_Text_AdoreMySeel:
	.string "I just adore my SEEL!\n"
	.string "It's so lovable!\p"
	.string "It squeals, “Kyuuuh,” when I\n"
	.string "hug it!$"

VermilionCity_PokemonFanClub_Text_SeelFarMoreAttractive:
	.string "Oh, dear!\p"
	.string "My SEEL is far more attractive.\n"
	.string "By double, I would say.$"

VermilionCity_PokemonFanClub_Text_AdmirePikachusTail:
	.string "Won't you admire my PIKACHU's\n"
	.string "adorable tail?$"

VermilionCity_PokemonFanClub_Text_PikachuTwiceAsCute:
	.string "Humph!\p"
	.string "My PIKACHU is twice as cute as\n"
	.string "that one!$"

VermilionCity_PokemonFanClub_Text_Pikachu:
	.string "PIKACHU: Chu! Pikachu!$"

VermilionCity_PokemonFanClub_Text_Seel:
	.string "SEEL: Kyuoo!$"

VermilionCity_PokemonFanClub_Text_ListenPolitelyToOtherTrainers:
	.string "Let's all listen politely to other\n"
	.string "TRAINERS!$"

VermilionCity_PokemonFanClub_Text_SomeoneBragsBragBack:
	.string "If someone brags, brag right back!$"
