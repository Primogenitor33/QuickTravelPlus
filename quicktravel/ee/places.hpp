// All texts of the menu. To translate it, change what is between the quotes.
// Only the characters of the game's own font work.
#pragma once

struct Place {
	int room;                                   // number of the room in its area
	const char *option;                         // in the menu; nullptr: not in the menu
	const char *title;                          // at the top of the screen while you are there
};
struct Zone {
	int area;
	const char *name;                           // at the top, above the title of the room
	const Place *places;
	int count;
	int outside;                                // the room where the town map begins
	const char *to_map;                         // the game's script there that opens it; nullptr: this zone has no map
};

inline constexpr const char *WHERE_TO = "> Where would you like to go?";
inline constexpr const char *NOT_HERE = "You can't Quick Travel here.";
inline constexpr const char *NO_SHOPS = "> There are no facilities in this location.";
inline constexpr const char *TUTORIAL[] = {     // shown once, up to three lines each
	"You can press Select to open the Map.\n(Only when the QT menu is open.)",
	"You can press Start to open the Shops Menu.\n(Only when the QT menu is open.)",
};
inline constexpr const char *TOWN_MAP = "Town Map";
inline constexpr const char *CANCEL   = "Cancel";

inline constexpr Place dorm_places[] = {        // in the order of the menu
	{  1, "Your Room",            "Your Room" },
	{  9, "Dorm Entrance",        "Outside" },
	{  2, "1st Floor, Lounge",    "Lounge" },
	{  3, "2nd Floor, Hallway",   "2nd Floor, Hallway" },
	{  4, "3rd Floor, Hallway",   "3rd Floor, Hallway" },
	{  5, "4th Floor, Hallway",   "4th Floor, Hallway" },
	{  6, "Meeting Room",         "Meeting Room" },
	{  7, nullptr,                "5th Floor, Hallway" },
	{ 14, nullptr,                "Shinji's Room" },
	{ 15, nullptr,                "Vacant Room" },
};
inline constexpr Zone dorm = { 7, "Iwatodai Dorm", dorm_places, sizeof(dorm_places) / sizeof(*dorm_places), 9, "get_out_here" };
