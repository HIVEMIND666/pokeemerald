Route5_SouthEntrance_MapScripts::
	.byte 0

Route5_SouthEntrance_EventScript_Guard::
	msgbox Route5_SouthEntrance_Text_SaffronClosed, MSGBOX_NPC
	end

Route5_SouthEntrance_EventScript_GuardTrigger::
	lockall
	applywaitmovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterLeft
	msgbox Route5_SouthEntrance_Text_ThirstyOnGuardDuty, MSGBOX_DEFAULT
	msgbox Route5_SouthEntrance_Text_SaffronClosed, MSGBOX_DEFAULT
	closemessage
	applywaitmovement LOCALID_PLAYER, Route5_SouthEntrance_Movement_BlockPlayerEntry
	releaseall
	end

Route5_SouthEntrance_Movement_BlockPlayerEntry:
	walk_up
	step_end

Route5_SouthEntrance_Text_SaffronClosed:
	.string "SAFFRON CITY has shut its gates, and\n"
	.string "nobody will tell us why.\p"
	.string "They say TEAM ROCKET is behind it. You\n"
	.string "had better keep away for now.$"

Route5_SouthEntrance_Text_ThirstyOnGuardDuty:
	.string "I'm on guard duty.\n"
	.string "Gee, I'm thirsty, though!\p"
	.string "Oh, wait there, the road's closed.$"
