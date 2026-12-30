MtMoon_B2F_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, MtMoon_B2F_OnTransition
	.byte 0

MtMoon_B2F_OnTransition::
	call_if_unset FLAG_KANTO_GOT_FOSSIL_FROM_MT_MOON, MtMoon_B2F_EventScript_ShowFossils
	end

MtMoon_B2F_EventScript_ShowFossils::
	clearflag FLAG_KANTO_HIDE_DOME_FOSSIL
	clearflag FLAG_KANTO_HIDE_HELIX_FOSSIL
	return

MtMoon_B2F_EventScript_MiguelTrigger::
	lockall
	applymovement LOCALID_MIGUEL, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	call MtMoon_B2F_EventScript_BattleMiguel
	releaseall
	end

MtMoon_B2F_EventScript_Miguel::
	lock
	faceplayer
	goto_if_set FLAG_KANTO_GOT_FOSSIL_FROM_MT_MOON, MtMoon_B2F_EventScript_MiguelFossilPicked
	goto_if_defeated TRAINER_KANTO_SUPER_NERD_MIGUEL, MtMoon_B2F_EventScript_MiguelGoPickFossil
	call MtMoon_B2F_EventScript_BattleMiguel
	release
	end

MtMoon_B2F_EventScript_BattleMiguel::
	message MtMoon_B2F_Text_MiguelIntro
	waitmessage
	playbgm MUS_RG_ENCOUNTER_BOY, 0
	waitbuttonpress
	setvar VAR_LAST_TALKED, LOCALID_MIGUEL
	trainerbattle_no_intro TRAINER_KANTO_SUPER_NERD_MIGUEL, MtMoon_B2F_Text_MiguelDefeat
	setvar VAR_KANTO_MT_MOON_B2F, 1
	msgbox MtMoon_B2F_Text_WellEachTakeAFossil, MSGBOX_DEFAULT
	return

MtMoon_B2F_EventScript_MiguelFossilPicked::
	msgbox MtMoon_B2F_Text_LabOnCinnabarRegeneratesFossils, MSGBOX_DEFAULT
	release
	end

MtMoon_B2F_EventScript_MiguelGoPickFossil::
	msgbox MtMoon_B2F_Text_WellEachTakeAFossil, MSGBOX_DEFAULT
	release
	end

@ Coming from CERULEAN, the player gets to the fossils before meeting Miguel, who guards them
@ from the other side. He then stays below the DOME FOSSIL, and VAR_KANTO_MT_MOON_B2F is 2.
MtMoon_B2F_EventScript_MiguelRunsUp::
	playse SE_PIN
	applymovement LOCALID_MIGUEL, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_MIGUEL, MtMoon_B2F_Movement_MiguelToFossils
	waitmovement 0
	call MtMoon_B2F_EventScript_BattleMiguel
	setvar VAR_KANTO_MT_MOON_B2F, 2
	copyobjectxytoperm LOCALID_MIGUEL
	return

MtMoon_B2F_Movement_MiguelToFossils::
	walk_up
	walk_up
	walk_up
	step_end

MtMoon_B2F_EventScript_DomeFossil::
	lockall
	call_if_eq VAR_KANTO_MT_MOON_B2F, 0, MtMoon_B2F_EventScript_MiguelRunsUp
	msgbox MtMoon_B2F_Text_YouWantDomeFossil, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, MtMoon_B2F_EventScript_DontTakeFossil
	removeobject LOCALID_DOME_FOSSIL
	giveitem ITEM_DOME_FOSSIL
	closemessage
	delay 10
	call_if_eq VAR_KANTO_MT_MOON_B2F, 1, MtMoon_B2F_EventScript_MiguelToHelixFossil
	call_if_eq VAR_KANTO_MT_MOON_B2F, 2, MtMoon_B2F_EventScript_MiguelStepToHelixFossil
	copyobjectxytoperm LOCALID_MIGUEL
	playfanfare MUS_RG_OBTAIN_KEY_ITEM
	message MtMoon_B2F_Text_ThenThisFossilIsMine
	waitmessage
	waitfanfare
	removeobject LOCALID_HELIX_FOSSIL
	setflag FLAG_KANTO_GOT_DOME_FOSSIL
	setflag FLAG_KANTO_GOT_FOSSIL_FROM_MT_MOON
	releaseall
	end

MtMoon_B2F_EventScript_MiguelToHelixFossil::
	applymovement LOCALID_MIGUEL, MtMoon_B2F_Movement_MiguelToHelixFossil
	waitmovement 0
	return

MtMoon_B2F_EventScript_MiguelStepToHelixFossil::
	applymovement LOCALID_MIGUEL, MtMoon_B2F_Movement_MiguelStepToHelixFossil
	waitmovement 0
	return

MtMoon_B2F_EventScript_MiguelToDomeFossil::
	applymovement LOCALID_MIGUEL, MtMoon_B2F_Movement_MiguelToDomeFossil
	waitmovement 0
	return

MtMoon_B2F_Movement_MiguelStepToHelixFossil::
	walk_right
	walk_in_place_faster_up
	step_end

MtMoon_B2F_Movement_MiguelToHelixFossil::
	walk_right
	walk_up
	walk_up
	walk_up
	step_end

MtMoon_B2F_EventScript_HelixFossil::
	lockall
	call_if_eq VAR_KANTO_MT_MOON_B2F, 0, MtMoon_B2F_EventScript_MiguelRunsUp
	msgbox MtMoon_B2F_Text_YouWantHelixFossil, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, MtMoon_B2F_EventScript_DontTakeFossil
	removeobject LOCALID_HELIX_FOSSIL
	giveitem ITEM_HELIX_FOSSIL
	closemessage
	delay 10
	call_if_eq VAR_KANTO_MT_MOON_B2F, 1, MtMoon_B2F_EventScript_MiguelToDomeFossil
	copyobjectxytoperm LOCALID_MIGUEL
	playfanfare MUS_RG_OBTAIN_KEY_ITEM
	message MtMoon_B2F_Text_ThenThisFossilIsMine
	waitmessage
	waitfanfare
	removeobject LOCALID_DOME_FOSSIL
	setflag FLAG_KANTO_GOT_HELIX_FOSSIL
	setflag FLAG_KANTO_GOT_FOSSIL_FROM_MT_MOON
	releaseall
	end

MtMoon_B2F_EventScript_DontTakeFossil::
	releaseall
	end

MtMoon_B2F_Movement_MiguelToDomeFossil::
	walk_up
	walk_up
	walk_up
	step_end

MtMoon_B2F_EventScript_Grunt1::
	trainerbattle_single TRAINER_KANTO_TEAM_ROCKET_GRUNT, MtMoon_B2F_Text_Grunt1Intro, MtMoon_B2F_Text_Grunt1Defeat
	msgbox MtMoon_B2F_Text_Grunt1PostBattle, MSGBOX_AUTOCLOSE
	end

MtMoon_B2F_EventScript_Grunt2::
	trainerbattle_single TRAINER_KANTO_TEAM_ROCKET_GRUNT_2, MtMoon_B2F_Text_Grunt2Intro, MtMoon_B2F_Text_Grunt2Defeat
	msgbox MtMoon_B2F_Text_Grunt2PostBattle, MSGBOX_AUTOCLOSE
	end

MtMoon_B2F_EventScript_Grunt3::
	trainerbattle_single TRAINER_KANTO_TEAM_ROCKET_GRUNT_3, MtMoon_B2F_Text_Grunt3Intro, MtMoon_B2F_Text_Grunt3Defeat
	msgbox MtMoon_B2F_Text_Grunt3PostBattle, MSGBOX_AUTOCLOSE
	end

MtMoon_B2F_EventScript_Grunt4::
	trainerbattle_single TRAINER_KANTO_TEAM_ROCKET_GRUNT_4, MtMoon_B2F_Text_Grunt4Intro, MtMoon_B2F_Text_Grunt4Defeat
	msgbox MtMoon_B2F_Text_Grunt4PostBattle, MSGBOX_AUTOCLOSE
	end
MtMoon_B2F_Text_MiguelIntro::
    .string "Hey, stop!\p"
    .string "I found these fossils!\n"
    .string "They're both mine!$"

MtMoon_B2F_Text_MiguelDefeat::
    .string "Okay!\n"
    .string "I'll share!$"

MtMoon_B2F_Text_WellEachTakeAFossil::
    .string "We'll each take a fossil!\n"
    .string "No being greedy!$"

MtMoon_B2F_Text_ThenThisFossilIsMine::
    .string "All right.\n"
    .string "Then this fossil is mine!$"

MtMoon_B2F_Text_LabOnCinnabarRegeneratesFossils::
    .string "Are you from HOENN? Then I'm jealous.\p"
    .string "A company called DEVON has built a\n"
    .string "machine there, in RUSTBORO CITY.\p"
    .string "They say it can bring a fossil back\n"
    .string "to life!$"

MtMoon_B2F_Text_Grunt1Intro::
    .string "TEAM ROCKET shall find the fossils!\p"
    .string "Do you know what DEVON in HOENN would\n"
    .string "pay for POKéMON from the past?$"

MtMoon_B2F_Text_Grunt1Defeat::
    .string "Urgh!\n"
    .string "Now I'm mad!$"

MtMoon_B2F_Text_Grunt1PostBattle::
    .string "You made me mad!\n"
    .string "TEAM ROCKET will blacklist you!$"

MtMoon_B2F_Text_Grunt2Intro::
    .string "We, TEAM ROCKET, are POKéMON\n"
    .string "gangsters!\l"
    .string "We strike fear with our strength!$"

MtMoon_B2F_Text_Grunt2Defeat::
    .string "I blew it!$"

MtMoon_B2F_Text_Grunt2PostBattle::
    .string "Darn it all!\n"
    .string "My associates won't stand for this!$"

MtMoon_B2F_Text_Grunt3Intro::
    .string "We're pulling a big job here!\n"
    .string "Get lost, kid!$"

MtMoon_B2F_Text_Grunt3Defeat::
    .string "So, you are good…$"

MtMoon_B2F_Text_Grunt3PostBattle::
    .string "If you find a fossil, give it to me\n"
    .string "and scram!$"

MtMoon_B2F_Text_Grunt4Intro::
    .string "Little kids shouldn't be messing\n"
    .string "around with grown-ups!\p"
    .string "It could be bad news!$"

MtMoon_B2F_Text_Grunt4Defeat::
    .string "I'm steamed!$"

MtMoon_B2F_Text_Grunt4PostBattle::
    .string "POKéMON lived here long before\n"
    .string "people came.$"

MtMoon_B2F_Text_YouWantDomeFossil::
    .string "Do you want the DOME FOSSIL?$"

MtMoon_B2F_Text_YouWantHelixFossil::
    .string "Do you want the HELIX FOSSIL?$"

MtMoon_B2F_Text_ObtainedHelixFossil::
    .string "Obtained the HELIX FOSSIL!$"

MtMoon_B2F_Text_ObtainedDomeFossil::
    .string "Obtained the DOME FOSSIL!$"


MtMoon_B2F_EventScript_ItemAntidote::
	finditem ITEM_ANTIDOTE
	end

MtMoon_B2F_EventScript_ItemRevive::
	finditem ITEM_REVIVE
	end

MtMoon_B2F_EventScript_ItemStarPiece::
	finditem ITEM_STAR_PIECE
	end

MtMoon_B2F_EventScript_ItemTM46::
	finditem ITEM_TM46
	end
