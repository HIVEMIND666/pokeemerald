Route6_NorthEntrance_MapScripts::
	.byte 0

Route6_NorthEntrance_EventScript_Guard::
	msgbox Route6_NorthEntrance_Text_SaffronClosed, MSGBOX_NPC
	end

Route6_NorthEntrance_EventScript_GuardTrigger::
	lockall
	applywaitmovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterRight
	msgbox Route6_NorthEntrance_Text_ThirstyOnGuardDuty, MSGBOX_DEFAULT
	msgbox Route6_NorthEntrance_Text_SaffronClosed, MSGBOX_DEFAULT
	closemessage
	applywaitmovement LOCALID_PLAYER, Route6_NorthEntrance_Movement_BlockPlayerEntry
	releaseall
	end

Route6_NorthEntrance_Movement_BlockPlayerEntry:
	walk_down
	step_end

Route6_NorthEntrance_Text_SaffronClosed:
	.string "SAFFRON CITY has shut its gates, and\n"
	.string "nobody will tell us why.\p"
	.string "They say TEAM ROCKET is behind it. You\n"
	.string "had better keep away for now.$"

Route6_NorthEntrance_Text_ThirstyOnGuardDuty:
	.string "I'm on guard duty.\n"
	.string "Gee, I'm thirsty, though!\p"
	.string "Oh, wait there, the road's closed.$"
