@ The first switch opens the near electric barrier, the second one both.
.equ FOUND_FIRST_SWITCH, FLAG_TEMP_1
.equ SWITCH1_ID,         VAR_TEMP_1
.equ SWITCH2_ID,         VAR_TEMP_2
.equ TRASH_CAN_ID,       VAR_0x8008

VermilionCity_Gym_MapScripts::
	map_script MAP_SCRIPT_ON_LOAD, VermilionCity_Gym_OnLoad
	map_script MAP_SCRIPT_ON_TRANSITION, VermilionCity_Gym_OnTransition
	.byte 0

VermilionCity_Gym_OnLoad:
	call_if_set FOUND_FIRST_SWITCH, VermilionCity_Gym_EventScript_OpenNearBarrier
	call_if_set FLAG_FOUND_BOTH_VERMILION_GYM_SWITCHES, VermilionCity_Gym_EventScript_OpenBothBarriers
	end

VermilionCity_Gym_OnTransition:
	call_if_unset FLAG_FOUND_BOTH_VERMILION_GYM_SWITCHES, VermilionCity_Gym_EventScript_HideSwitches
	end

VermilionCity_Gym_EventScript_HideSwitches::
	special SetVermilionTrashCans
	copyvar SWITCH1_ID, VAR_0x8004
	copyvar SWITCH2_ID, VAR_0x8005
	return

VermilionCity_Gym_EventScript_OpenBothBarriers::
	setmetatile 4, 6, METATILE_MauvilleGym_GreenBeamH1_Off, FALSE
	setmetatile 5, 6, METATILE_MauvilleGym_GreenBeamH2_Off, FALSE
	setmetatile 4, 7, METATILE_MauvilleGym_GreenBeamH3_Off, FALSE
	setmetatile 5, 7, METATILE_MauvilleGym_GreenBeamH4_Off, FALSE
VermilionCity_Gym_EventScript_OpenNearBarrier::
	setmetatile 4, 8, METATILE_MauvilleGym_RedBeamH1_Off, FALSE
	setmetatile 5, 8, METATILE_MauvilleGym_RedBeamH2_Off, FALSE
	setmetatile 4, 9, METATILE_MauvilleGym_RedBeamH3_Off, FALSE
	setmetatile 5, 9, METATILE_MauvilleGym_RedBeamH4_Off, FALSE
	return

VermilionCity_Gym_EventScript_CloseNearBarrier::
	setmetatile 4, 8, METATILE_MauvilleGym_RedBeamH1_On, TRUE
	setmetatile 5, 8, METATILE_MauvilleGym_RedBeamH2_On, TRUE
	setmetatile 4, 9, METATILE_MauvilleGym_RedBeamH3_On, TRUE
	setmetatile 5, 9, METATILE_MauvilleGym_RedBeamH4_On, TRUE
	return

VermilionCity_Gym_EventScript_TrashCan1::
	lockall
	setvar TRASH_CAN_ID, 1
	goto VermilionCity_Gym_EventScript_TrashCan
	end

VermilionCity_Gym_EventScript_TrashCan2::
	lockall
	setvar TRASH_CAN_ID, 2
	goto VermilionCity_Gym_EventScript_TrashCan
	end

VermilionCity_Gym_EventScript_TrashCan3::
	lockall
	setvar TRASH_CAN_ID, 3
	goto VermilionCity_Gym_EventScript_TrashCan
	end

VermilionCity_Gym_EventScript_TrashCan4::
	lockall
	setvar TRASH_CAN_ID, 4
	goto VermilionCity_Gym_EventScript_TrashCan
	end

VermilionCity_Gym_EventScript_TrashCan5::
	lockall
	setvar TRASH_CAN_ID, 5
	goto VermilionCity_Gym_EventScript_TrashCan
	end

VermilionCity_Gym_EventScript_TrashCan6::
	lockall
	setvar TRASH_CAN_ID, 6
	goto VermilionCity_Gym_EventScript_TrashCan
	end

VermilionCity_Gym_EventScript_TrashCan7::
	lockall
	setvar TRASH_CAN_ID, 7
	goto VermilionCity_Gym_EventScript_TrashCan
	end

VermilionCity_Gym_EventScript_TrashCan8::
	lockall
	setvar TRASH_CAN_ID, 8
	goto VermilionCity_Gym_EventScript_TrashCan
	end

VermilionCity_Gym_EventScript_TrashCan9::
	lockall
	setvar TRASH_CAN_ID, 9
	goto VermilionCity_Gym_EventScript_TrashCan
	end

VermilionCity_Gym_EventScript_TrashCan10::
	lockall
	setvar TRASH_CAN_ID, 10
	goto VermilionCity_Gym_EventScript_TrashCan
	end

VermilionCity_Gym_EventScript_TrashCan11::
	lockall
	setvar TRASH_CAN_ID, 11
	goto VermilionCity_Gym_EventScript_TrashCan
	end

VermilionCity_Gym_EventScript_TrashCan12::
	lockall
	setvar TRASH_CAN_ID, 12
	goto VermilionCity_Gym_EventScript_TrashCan
	end

VermilionCity_Gym_EventScript_TrashCan::
	goto_if_set FLAG_FOUND_BOTH_VERMILION_GYM_SWITCHES, VermilionCity_Gym_EventScript_OnlyTrash
	goto_if_set FOUND_FIRST_SWITCH, VermilionCity_Gym_EventScript_TrySecondSwitch
	goto_if_eq SWITCH1_ID, TRASH_CAN_ID, VermilionCity_Gym_EventScript_FoundFirstSwitch
VermilionCity_Gym_EventScript_OnlyTrash::
	msgbox VermilionCity_Gym_Text_OnlyTrashHere, MSGBOX_DEFAULT
	releaseall
	end

VermilionCity_Gym_EventScript_FoundFirstSwitch::
	msgbox VermilionCity_Gym_Text_FirstLockOpened, MSGBOX_DEFAULT
	closemessage
	setflag FOUND_FIRST_SWITCH
	call VermilionCity_Gym_EventScript_OpenNearBarrier
	special DrawWholeMapView
	playse SE_PIN
	waitse
	releaseall
	end

VermilionCity_Gym_EventScript_TrySecondSwitch::
	goto_if_eq SWITCH2_ID, TRASH_CAN_ID, VermilionCity_Gym_EventScript_FoundSecondSwitch
	goto_if_eq SWITCH1_ID, TRASH_CAN_ID, VermilionCity_Gym_EventScript_FirstSwitchAlreadyOn
	msgbox VermilionCity_Gym_Text_LocksWereReset, MSGBOX_DEFAULT
	closemessage
	clearflag FOUND_FIRST_SWITCH
	call VermilionCity_Gym_EventScript_HideSwitches
	call VermilionCity_Gym_EventScript_CloseNearBarrier
	special DrawWholeMapView
	releaseall
	end

VermilionCity_Gym_EventScript_FirstSwitchAlreadyOn::
	msgbox VermilionCity_Gym_Text_FirstSwitchAlreadyOn, MSGBOX_DEFAULT
	releaseall
	end

VermilionCity_Gym_EventScript_FoundSecondSwitch::
	msgbox VermilionCity_Gym_Text_SecondLockOpened, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_FOUND_BOTH_VERMILION_GYM_SWITCHES
	call VermilionCity_Gym_EventScript_OpenBothBarriers
	special DrawWholeMapView
	playse SE_UNLOCK
	waitse
	releaseall
	end

VermilionCity_Gym_EventScript_LtSurge::
	trainerbattle_single TRAINER_KANTO_LT_SURGE, VermilionCity_Gym_Text_LtSurgeIntro, VermilionCity_Gym_Text_LtSurgeDefeat, VermilionCity_Gym_EventScript_LtSurgeDefeated, NO_MUSIC
	goto_if_unset FLAG_RECEIVED_TM_FROM_LT_SURGE, VermilionCity_Gym_EventScript_GiveThunderbolt
	msgbox VermilionCity_Gym_Text_LtSurgePostBattle, MSGBOX_DEFAULT
	release
	end

VermilionCity_Gym_EventScript_LtSurgeDefeated::
	message VermilionCity_Gym_Text_ReceivedThunderBadge
	waitmessage
	call Common_EventScript_PlayGymBadgeFanfare
	msgbox VermilionCity_Gym_Text_ExplainThunderBadge, MSGBOX_DEFAULT
	setflag FLAG_KANTO_BADGE_THUNDER
	settrainerflag TRAINER_KANTO_DWAYNE
	settrainerflag TRAINER_KANTO_BAILY
	settrainerflag TRAINER_KANTO_TUCKER
	goto VermilionCity_Gym_EventScript_GiveThunderbolt
	end

VermilionCity_Gym_EventScript_GiveThunderbolt::
	giveitem ITEM_TM24
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_TM_FROM_LT_SURGE
	msgbox VermilionCity_Gym_Text_ExplainThunderbolt, MSGBOX_DEFAULT
	release
	end

VermilionCity_Gym_EventScript_Dwayne::
	trainerbattle_single TRAINER_KANTO_DWAYNE, VermilionCity_Gym_Text_DwayneIntro, VermilionCity_Gym_Text_DwayneDefeat
	msgbox VermilionCity_Gym_Text_DwaynePostBattle, MSGBOX_AUTOCLOSE
	end

VermilionCity_Gym_EventScript_Baily::
	trainerbattle_single TRAINER_KANTO_BAILY, VermilionCity_Gym_Text_BailyIntro, VermilionCity_Gym_Text_BailyDefeat
	msgbox VermilionCity_Gym_Text_BailyPostBattle, MSGBOX_AUTOCLOSE
	end

VermilionCity_Gym_EventScript_Tucker::
	trainerbattle_single TRAINER_KANTO_TUCKER, VermilionCity_Gym_Text_TuckerIntro, VermilionCity_Gym_Text_TuckerDefeat
	msgbox VermilionCity_Gym_Text_TuckerPostBattle, MSGBOX_AUTOCLOSE
	end

VermilionCity_Gym_EventScript_GymGuide::
	lock
	faceplayer
	goto_if_set FLAG_KANTO_BADGE_THUNDER, VermilionCity_Gym_EventScript_GymGuidePostVictory
	msgbox VermilionCity_Gym_Text_GymGuideAdvice, MSGBOX_DEFAULT
	release
	end

VermilionCity_Gym_EventScript_GymGuidePostVictory::
	msgbox VermilionCity_Gym_Text_GymGuidePostVictory, MSGBOX_DEFAULT
	release
	end

VermilionCity_Gym_EventScript_GymStatue::
	lockall
	goto_if_set FLAG_KANTO_BADGE_THUNDER, VermilionCity_Gym_EventScript_GymStatueCertified
	msgbox VermilionCity_Gym_Text_GymStatue, MSGBOX_DEFAULT
	releaseall
	end

VermilionCity_Gym_EventScript_GymStatueCertified::
	msgbox VermilionCity_Gym_Text_GymStatueCertified, MSGBOX_DEFAULT
	releaseall
	end

VermilionCity_Gym_Text_LtSurgeIntro:
	.string "LT. SURGE: Hey, kid! So you're the\n"
	.string "one the CAPTAIN brought over from\l"
	.string "HOENN!\p"
	.string "Four GYM BADGES, huh? That won't help\n"
	.string "you in here!\p"
	.string "I tell you, kid, ELECTRIC POKéMON\n"
	.string "saved me during the war!\p"
	.string "They zapped my enemies into\n"
	.string "paralysis! The same as I'll do to\l"
	.string "you!{PLAY_BGM}{MUS_RG_ENCOUNTER_GYM_LEADER}$"

VermilionCity_Gym_Text_LtSurgeDefeat:
	.string "Now that's a shocker!\p"
	.string "You're the real deal, kid! Fine,\n"
	.string "then, take the THUNDERBADGE!$"

VermilionCity_Gym_Text_ReceivedThunderBadge:
	.string "{PLAYER} received the THUNDERBADGE\n"
	.string "from LT. SURGE.$"

VermilionCity_Gym_Text_ExplainThunderBadge:
	.string "LT. SURGE: That's a real KANTO BADGE!\n"
	.string "Not many TRAINERS from HOENN can show\l"
	.string "one of those.\p"
	.string "You're special, kid! Take this, too!$"

VermilionCity_Gym_Text_ExplainThunderbolt:
	.string "TM24 contains THUNDERBOLT!\p"
	.string "Teach it to an ELECTRIC POKéMON and\n"
	.string "light up those GYMS back home!$"

VermilionCity_Gym_Text_LtSurgePostBattle:
	.string "LT. SURGE: A little word of advice,\n"
	.string "kid!\p"
	.string "Electricity is sure powerful! But\n"
	.string "it's useless against GROUND-type\l"
	.string "POKéMON!\p"
	.string "Now go finish what you started in\n"
	.string "HOENN. KANTO will be waiting for you!$"

VermilionCity_Gym_Text_DwayneIntro:
	.string "This is no place for kids! Not even\n"
	.string "if you're good!$"

VermilionCity_Gym_Text_DwayneDefeat:
	.string "Wow! Surprised me!$"

VermilionCity_Gym_Text_DwaynePostBattle:
	.string "LT. SURGE set up double locks. Let me\n"
	.string "give you a hint.\p"
	.string "When you open the first lock, the\n"
	.string "second switch is in the trash can\l"
	.string "right next to it.$"

VermilionCity_Gym_Text_BailyIntro:
	.string "I'm a lightweight, but I'm good with\n"
	.string "electricity! That's why I joined this\l"
	.string "GYM.$"

VermilionCity_Gym_Text_BailyDefeat:
	.string "Fried!$"

VermilionCity_Gym_Text_BailyPostBattle:
	.string "Okay, I'll talk!\p"
	.string "LT. SURGE said he hid the switches\n"
	.string "inside something.$"

VermilionCity_Gym_Text_TuckerIntro:
	.string "When I was in the Army, LT. SURGE was\n"
	.string "my strict CO. He was a hard\l"
	.string "taskmaster.$"

VermilionCity_Gym_Text_TuckerDefeat:
	.string "Stop! You're very good!$"

VermilionCity_Gym_Text_TuckerPostBattle:
	.string "It's not easy opening those barriers.\p"
	.string "LT. SURGE was always famous for his\n"
	.string "cautious nature in the Army.$"

VermilionCity_Gym_Text_GymGuideAdvice:
	.string "Hey, how's it going, HOENN-bound\n"
	.string "CHAMPION {PLAYER}?\p"
	.string "You've come a long way! LT. SURGE is\n"
	.string "known as the Lightning American!\p"
	.string "He's an expert on ELECTRIC POKéMON.\n"
	.string "WATER and FLYING types do poorly\l"
	.string "against him, and beware of paralysis.\p"
	.string "He's locked himself in behind two\n"
	.string "electric barriers, too. Search around\l"
	.string "for the switches!$"

VermilionCity_Gym_Text_GymGuidePostVictory:
	.string "Whew! That match was electric!$"

VermilionCity_Gym_Text_GymStatue:
	.string "VERMILION CITY POKéMON GYM$"

VermilionCity_Gym_Text_GymStatueCertified:
	.string "VERMILION CITY POKéMON GYM\p"
	.string "LT. SURGE'S CERTIFIED TRAINERS:\n"
	.string "{PLAYER}$"

VermilionCity_Gym_Text_OnlyTrashHere:
	.string "Nope! There's only trash here.$"

VermilionCity_Gym_Text_FirstLockOpened:
	.string "Hey! There's a switch under the\n"
	.string "trash! Turn it on!\p"
	.string "The first electric lock opened!$"

VermilionCity_Gym_Text_FirstSwitchAlreadyOn:
	.string "The switch under the trash is on.$"

VermilionCity_Gym_Text_SecondLockOpened:
	.string "There's another switch under the\n"
	.string "trash! Turn it on!\p"
	.string "The second electric lock opened!$"

VermilionCity_Gym_Text_LocksWereReset:
	.string "Nope! There's only trash here.\p"
	.string "Hey! The electric locks were reset!$"
