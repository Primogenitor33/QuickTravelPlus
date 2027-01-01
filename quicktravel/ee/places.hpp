// All texts of the menu. To translate it, change what is between the quotes.
// Only the characters of the game's own font work.
#pragma once

template <class T> struct List {
	const T *first = nullptr;
	int count = 0;
	constexpr List() = default;
	template <int N> constexpr List(const T (&all)[N]) : first(all), count(N) {}
	constexpr const T *begin() const { return first; }
	constexpr const T *end() const { return first + count; }
	constexpr const T &operator[](int i) const { return first[i]; }
};
struct Place {
	int room;                                   // number of the room in its area
	const char *option;                         // in the menu; nullptr: not in the menu
	const char *title;                          // at the top of the screen while you are there
	const char *name = nullptr;                 // above it, if it isn't the name of the zone
};
struct Exit { int room; const char *script; };      // the game's script there that opens the town map
struct Door { short from, to_area, to, entry; const char *script; };     // nullptr: always open
struct Zone {
	int area;
	const char *name;                           // at the top, above the title of the room
	List<Place> places;
	List<Door> doors;
	List<Exit> exits;                           // the first one counts unless there is one in the room; none: no town map
	bool shops = false;                         // it has some, but there is no menu for them yet
};
#include "routes_dorm.hpp"
#include "routes_school.hpp"
#include "routes_mall.hpp"
#include "routes_iwatodai.hpp"
#include "routes_port_island.hpp"
#include "routes_godaigo.hpp"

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
inline constexpr Exit dorm_exits[] = { { 9, "get_out_here" } };

inline constexpr Place school_places[] = {
	{  2, "School Entranceway",        "School Entranceway" },
	{  1, "1st Floor, Main Lobby",     "Main Lobby" },
	{  7, "1st Floor, Faculty Hall",   "Faculty Hall" },
	{ 11, "1st Floor, Laboratory Hall", "Laboratory Hall" },
	{ 16, "1st Floor, Corridor",       "Corridor" },
	{ 20, "Sports Clubs",              "Sports Clubs" },
	{  4, "2nd Floor, Hallway",        "2nd Floor, Hallway" },
	{  3, "Classroom 2-F",             "Classroom 2-F" },
	{  5, "Rooftop",                   "Rooftop" },
};
inline constexpr Exit school_exits[] = { { 2, "get_out_here" } };

inline constexpr Place mall_places[] = {
	{  1, "Paulownia Mall",            "" },
	{  2, "Club Escapade",             "Club Escapade" },
	{  9, "Back Alley",                "Back Alley" },
};
inline constexpr Exit mall_exits[] = { { 1, "get_out_here_c" } };

inline constexpr Place iwatodai_places[] = {
	{  2, "Iwatodai Station",                   "" },
	{  1, "Iwatodai Strip Mall, Ground Floor",  "Ground Floor", "Iwatodai Strip Mall" },
	{  7, "Iwatodai Strip Mall, Upper Floors",  "Upper Floors", "Iwatodai Strip Mall" },
};
inline constexpr Exit iwatodai_exits[] = { { 1, "get_out_here_r" }, { 2, "out_station" } };

inline constexpr Place port_island_places[] = {
	{  1, "Port Island Station",       "" },
	{  2, "Station Outskirts",         "Outskirts" },
};
inline constexpr Exit port_island_exits[] = { { 1, "get_out_here" }, { 2, "get_out_here" } };

inline constexpr Place shrine_places[] = { { 1, nullptr, "" } };
inline constexpr Exit shrine_exits[] = { { 1, "get_out_here" } };

inline constexpr Place godaigo_places[] = {
	{  2, "1st Floor, Lobby",          "1st Floor" },
	{  3, "2nd Floor, Hallway",        "2nd Floor, Hallway" },
	{  4, "3rd Floor, Hallway",        "3rd Floor, Hallway" },
	{  5, nullptr,                     "Big Hot Spring" },
	{  6, nullptr,                     "Men's Room" },
	{  7, nullptr,                     "Men's Room" },
	{  8, nullptr,                     "Men's Room" },
	{  9, nullptr,                     "Men's Room" },
	{ 10, nullptr,                     "Men's Room" },
};

inline constexpr Zone dorm        = {  7, "Iwatodai Dorm",       dorm_places,        dorm_doors,        dorm_exits };
inline constexpr Zone school      = {  6, "Gekkoukan High",      school_places,      school_doors,      school_exits, true };
inline constexpr Zone mall        = {  8, "Paulownia Mall",      mall_places,        mall_doors,        mall_exits, true };
inline constexpr Zone iwatodai    = {  9, "Iwatodai Station",    iwatodai_places,    iwatodai_doors,    iwatodai_exits, true };
inline constexpr Zone port_island = { 10, "Port Island Station", port_island_places, port_island_doors, port_island_exits, true };
inline constexpr Zone shrine      = { 12, "Naganaki Shrine",     shrine_places,      {},                shrine_exits, true };
inline constexpr Zone godaigo     = { 14, "Godaigo",             godaigo_places,     godaigo_doors,     {} };
