DiglettsCave_SouthEntrance_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, DiglettsCave_SouthEntrance_OnTransition
	.byte 0

@ Someone who comes out this way has seen that the tunnel is open.
DiglettsCave_SouthEntrance_OnTransition::
	setflag FLAG_KANTO_HIDE_ROUTE11_HIKER
	end

DiglettsCave_SouthEntrance_EventScript_OldMan::
	msgbox DiglettsCave_SouthEntrance_Text_DiglettDugThisTunnel, MSGBOX_NPC
	end
DiglettsCave_SouthEntrance_Text_DiglettDugThisTunnel::
    .string "Well, isn't this a surprise!\n"
    .string "DIGLETT dug this long tunnel!\p"
    .string "It goes right to PEWTER CITY,\n"
    .string "they tell me.$"

