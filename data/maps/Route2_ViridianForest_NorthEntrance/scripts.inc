Route2_ViridianForest_NorthEntrance_MapScripts::
	.byte 0

Route2_ViridianForest_NorthEntrance_EventScript_Youngster::
	msgbox Route2_ViridianForest_NorthEntrance_Text_ManyMonsOnlyInForests, MSGBOX_NPC
	end

Route2_ViridianForest_NorthEntrance_EventScript_OldMan::
	msgbox Route2_ViridianForest_NorthEntrance_Text_CanCutSkinnyTrees, MSGBOX_NPC
	end

Route2_ViridianForest_NorthEntrance_EventScript_CooltrainerF::
	msgbox Route2_ViridianForest_NorthEntrance_Text_CanCancelEvolution, MSGBOX_NPC
	end
Route2_ViridianForest_NorthEntrance_Text_ManyMonsOnlyInForests::
    .string "Many POKéMON live only in forests \n"
    .string "and caves.\p"
    .string "You need to be persistent and look\n"
    .string "everywhere to get different kinds.$"

Route2_ViridianForest_NorthEntrance_Text_CanCutSkinnyTrees::
    .string "Have you noticed the skinny trees\n"
    .string "on the roadside?\p"
    .string "They can be cut down by a special\n"
    .string "POKéMON move, I hear.$"

Route2_ViridianForest_NorthEntrance_Text_CanCancelEvolution::
    .string "Do you know the evolution-cancel\n"
    .string "technique?\p"
    .string "When a POKéMON is evolving, you\n"
    .string "can stop the process.\p"
    .string "It's a technique for raising\n"
    .string "POKéMON the way they are.$"

Route2_ViridianForest_NorthEntrance_EventScript_Policeman::
	msgbox Route2_ViridianForest_NorthEntrance_Text_ForestClosed, MSGBOX_NPC
	end

Route2_ViridianForest_NorthEntrance_EventScript_BugCatcher::
	msgbox Route2_ViridianForest_NorthEntrance_Text_WaitingToo, MSGBOX_NPC
	end

Route2_ViridianForest_NorthEntrance_Text_ForestClosed:
	.string "VIRIDIAN FOREST is closed.\p"
	.string "Lost TRAINERS keep turning up in\n"
	.string "there, and the GYM LEADER of VIRIDIAN\l"
	.string "CITY is nowhere to be found.\p"
	.string "Until he's back, nobody goes in.$"

Route2_ViridianForest_NorthEntrance_Text_WaitingToo:
	.string "I want to go in and catch BUG\n"
	.string "POKéMON, but they won't let me!$"
