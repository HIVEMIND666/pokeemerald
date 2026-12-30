CeruleanCity_BikeShop_MapScripts::
	.byte 0

CeruleanCity_BikeShop_EventScript_Clerk::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_BIKE, CeruleanCity_BikeShop_EventScript_ClerkSawBike
	msgbox CeruleanCity_BikeShop_Text_BicyclePrice, MSGBOX_DEFAULT
	release
	end

CeruleanCity_BikeShop_EventScript_ClerkSawBike::
	msgbox CeruleanCity_BikeShop_Text_RydelsBike, MSGBOX_DEFAULT
	release
	end

CeruleanCity_BikeShop_EventScript_Woman::
	msgbox CeruleanCity_BikeShop_Text_CityBikeGoodEnoughForMe, MSGBOX_NPC
	end

CeruleanCity_BikeShop_EventScript_Youngster::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_BIKE, CeruleanCity_BikeShop_EventScript_Youngster2
	msgbox CeruleanCity_BikeShop_Text_BikesCoolButExpensive, MSGBOX_DEFAULT
	release
	end

CeruleanCity_BikeShop_EventScript_Youngster2::
	msgbox CeruleanCity_BikeShop_Text_WowYourBikeIsCool, MSGBOX_DEFAULT
	release
	end

CeruleanCity_BikeShop_EventScript_Bicycle::
	msgbox CeruleanCity_BikeShop_Text_ShinyNewBicycle, MSGBOX_SIGN
	end

CeruleanCity_BikeShop_Text_BicyclePrice:
	.string "Hi! Welcome to our BIKE SHOP.\p"
	.string "Our BICYCLE is a bargain at ¥1,000,000!\p"
	.string "Too much? Then try RYDEL's shop in\n"
	.string "MAUVILLE CITY, over in HOENN. I hear he\l"
	.string "gives them away!$"

CeruleanCity_BikeShop_Text_RydelsBike:
	.string "Hi! Welcome to our BIKE SHOP.\p"
	.string "Oh! Isn't that one of RYDEL's? He's the\n"
	.string "best there is. I couldn't sell you\l"
	.string "anything better than that.$"

CeruleanCity_BikeShop_Text_CityBikeGoodEnoughForMe:
	.string "A plain city bike is good enough\n"
	.string "for me.\p"
	.string "After all, you can't put a shopping\n"
	.string "basket on a mountain bike.$"

CeruleanCity_BikeShop_Text_BikesCoolButExpensive:
	.string "These bikes are cool, but they're\n"
	.string "way expensive!$"

CeruleanCity_BikeShop_Text_WowYourBikeIsCool:
	.string "Wow.\n"
	.string "Your BIKE is really cool!$"

CeruleanCity_BikeShop_Text_ShinyNewBicycle:
	.string "A shiny new BICYCLE!$"
