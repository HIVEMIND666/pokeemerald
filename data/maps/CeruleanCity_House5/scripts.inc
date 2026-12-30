CeruleanCity_House5_MapScripts::
	.byte 0

CeruleanCity_House5_EventScript_BerryPowderMan::
	msgbox CeruleanCity_House5_Text_BerryMedicine, MSGBOX_NPC
	end

CeruleanCity_House5_EventScript_BerryCrushRankings::
	msgbox CeruleanCity_House5_Text_MedicineNotes, MSGBOX_SIGN
	end

CeruleanCity_House5_Text_BerryMedicine:
	.string "I concoct a variety of medicine from\n"
	.string "BERRIES.\p"
	.string "I hear that everyone in HOENN grows\n"
	.string "their own. What a wonderful place it\l"
	.string "must be!$"

CeruleanCity_House5_Text_MedicineNotes:
	.string "There are notes about BERRY medicine.\n"
	.string "The handwriting is hard to read.$"
