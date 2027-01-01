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
// A shop or something else to use. The game's own script for it runs, as if one had pressed X there.
struct Shop {
	int room;
	const char *option;
	const char *script;
	enum Where {
		AT_DOOR,                                // the game's spot where one comes out of the shop, turned around
		AT_SPOT,                                // a spot of the game that looks there already
		AT_PERSON,                              // somebody in the room has the script: in front of them
		AT_COUNTER,                             // the same, but there is a counter in between, and a spot
		AT_PLACE,                               // the game has no spot there, so this is one of ours
		ANYWHERE,                               // the script puts the player where they belong
	} where;
	int spot = 0;
	float x = 0, y = 0, z = 0, angle = 0;       // angle 0 looks along z, 90 along x
	constexpr bool person() const { return where == AT_PERSON || where == AT_COUNTER; }
};
struct Zone {
	int area;
	const char *name;                           // at the top, above the title of the room
	List<Place> places;
	List<Door> doors;
	List<Exit> exits;                           // the first one counts unless there is one in the room; none: no town map
	List<Shop> shops;
	const char *shops_option = nullptr;         // opens the menu of the shops, as Start does; nullptr: they are in the first menu
	const char *map_script = nullptr;           // the town map's script for this place. nullptr: no menu of rooms there
	int straight_in = 0;                        // while this flag is on, the map goes there without asking
	bool one_room = false;                      // only its places have our menu, and everything to use is in front of the same camera
};
#include "routes_dorm.hpp"
#include "routes_school.hpp"
#include "routes_mall.hpp"
#include "routes_iwatodai.hpp"
#include "routes_port_island.hpp"
#include "routes_godaigo.hpp"
#include "routes_yakushima.hpp"
#include "routes_answer_dorm.hpp"
#include "routes_answer_mall.hpp"

inline constexpr const char *WHERE_TO = "> Where would you like to go?";
inline constexpr const char *NOT_HERE = "You can't Quick Travel here.";
inline constexpr const char *NO_SHOPS = "> There are no facilities in this location.";
inline constexpr const char *NOBODY   = "> Nobody is there right now.";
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

inline constexpr Place tartarus_places[] = { { 2, nullptr, "" } };
inline constexpr Place yakushima_places[] = {
	{ 1, "Beach",                      "Beach" },
	{ 2, "Forest",                     "Forest" },
	{ 3, nullptr,                      "Forest" },
};
inline constexpr Place bridge_places[] = { { 1, nullptr, "" } };
// The Answer
inline constexpr Place answer_dorm_places[] = {
	{ 10, "1st Floor, Lounge",    "Lounge" },
	{  3, "2nd Floor, Hallway",   "2nd Floor, Hallway" },
	{  4, "3rd Floor, Hallway",   "3rd Floor, Hallway" },
	{  5, "4th Floor, Hallway",   "4th Floor, Hallway" },
	{  6, "Meeting Room",         "Meeting Room" },
	{  7, nullptr,                "5th Floor, Hallway" },
};
inline constexpr Place answer_mall_places[] = { { 1, nullptr, "" } };

inline constexpr Shop school_shops[] = { { 1, "Shop", "npc_company", Shop::AT_COUNTER, 5 } };
inline constexpr Shop mall_shops[] = {
	{ 9, "Velvet Room",         "into_velvet_room", Shop::AT_DOOR, 1 },
	{ 1, "Chagall Cafe",        "coffee_shop",      Shop::AT_DOOR, 4 },
	{ 1, "Be blue V",           "accessory_shop",   Shop::AT_DOOR, 5 },
	{ 1, "Police Station",      "police_box",       Shop::AT_DOOR, 6 },
	{ 1, "Mandragora",          "karaoke_shop",     Shop::AT_DOOR, 8 },
	{ 1, "Shinshoudo Antiques", "antique_shop",     Shop::AT_DOOR, 9 },
	{ 1, "Aohige Pharmacy",     "drugstore",        Shop::AT_DOOR, 10 },
	{ 1, "Crane Game",          "ufo_catcher",      Shop::AT_PLACE, 0, 1216, 3, -48, 108 },
	{ 1, "Game Panic",          "game_center",      Shop::AT_DOOR, 12 },
};
inline constexpr Shop iwatodai_shops[] = {
	{ 1, "Wild-Duck Burger",    "burger_shop",  Shop::AT_DOOR, 5 },
	{ 7, "Wakatsu Restaurant",  "restaurant",   Shop::AT_DOOR, 2 },
	{ 7, "Hagakure",            "ramen_shop",   Shop::AT_DOOR, 3 },
	{ 1, "Octopia",             "SCR_TAKOYAKI", Shop::AT_COUNTER, 6 },
};
inline constexpr Shop port_island_shops[] = {
	{ 1, "Rafflesia",           "SCR_SHOP_NPC000", Shop::AT_PERSON },
	{ 1, "Screen Shot",         "movie_theater",   Shop::AT_DOOR, 2 },
};
inline constexpr Shop shrine_shops[] = {
	{ 1, "Offertory Box",              "money_offering",  Shop::AT_SPOT, 1 },
	{ 1, "Draw Fortune",               "fortune_slip",    Shop::AT_PLACE, 0, 690, 3, 560, 90 },
	{ 1, "Inari Sushi Prayer Shrine",  "god_of_harvests", Shop::AT_PLACE, 0, 700, 3, -640, 130 },
};
inline constexpr Shop tartarus_shops[] = {
	{ 2, "Thebel",      "start_exploration", Shop::AT_PLACE, 0, -6, 3, 400, 180 },
	{ 2, "Velvet Room", "into_velvet_room",  Shop::AT_DOOR, 2 },
	{ 2, "Teleporter",  "warp_point",        Shop::AT_DOOR, 3 },
	{ 2, "Outside",     "get_out_here",      Shop::AT_DOOR, 0 },
};
inline constexpr Shop yakushima_shops[] = { { 1, "Leave the Beach", "dunge_way_goyoutei", Shop::ANYWHERE } };
inline constexpr Shop bridge_shops[] = { { 1, "Battle", "boss_battle_r", Shop::ANYWHERE } };      // the only thing there: no menu, the script asks
inline constexpr Shop answer_dorm_shops[] = {
	{ 10, "Desert of Doors", "entrance_to_dungeon",    Shop::AT_SPOT, 6 },
	{ 10, "Velvet Room",     "entrance_to_velvetroom", Shop::AT_DOOR, 1 },
	{ 10, "Paulownia Mall",  "counter_door",           Shop::AT_DOOR, 2 },
};
inline constexpr Shop answer_mall_shops[] = {
	{ 1, "Iwatodai Dorm",       "return_to_dormitory", Shop::AT_DOOR, 0 },
	{ 1, "Be blue V",           "accessory_shop",      Shop::AT_DOOR, 1 },
	{ 1, "Police Station",      "police_box",          Shop::AT_DOOR, 2 },
	{ 1, "Shinshoudo Antiques", "antique_shop",        Shop::AT_DOOR, 3 },
	{ 1, "Aohige Pharmacy",     "drug_store",          Shop::AT_DOOR, 4 },
};

inline constexpr Zone dorm        = {  7, "Iwatodai Dorm",       dorm_places,        dorm_doors,        dorm_exits, {}, nullptr, "lmap_dormitory" };
inline constexpr Zone school      = {  6, "Gekkoukan High",      school_places,      school_doors,      school_exits, school_shops, "Shop", "lmap_highscool", 2575 };     // 2575: the school at night, for Tartarus
inline constexpr Zone mall        = {  8, "Paulownia Mall",      mall_places,        mall_doors,        mall_exits, mall_shops, "Facilities", "lmap_pornian" };
inline constexpr Zone iwatodai    = {  9, "Iwatodai Station",    iwatodai_places,    iwatodai_doors,    iwatodai_exits, iwatodai_shops, "Shops", "lmap_minato_town" };
inline constexpr Zone port_island = { 10, "Port Island Station", port_island_places, port_island_doors, port_island_exits, port_island_shops, "Shops", "lmap_stationfront" };
inline constexpr Zone shrine      = { 12, "Naganaki Shrine",     shrine_places,      {},                shrine_exits, shrine_shops };
inline constexpr Zone godaigo     = { 14, "Godaigo",             godaigo_places,     godaigo_doors,     {} };
inline constexpr Zone tartarus    = { 32, "Tartarus",            tartarus_places,    {},                {}, tartarus_shops, nullptr, nullptr, 0, true };
inline constexpr Zone yakushima   = { 33, "Yakushima",           yakushima_places,   yakushima_doors,   {}, yakushima_shops };
inline constexpr Zone bridge      = { 37, "Moonlight Bridge",    bridge_places,      {},                {}, bridge_shops, nullptr, nullptr, 0, true };
inline constexpr Zone answer_dorm = {  4, "Iwatodai Dorm",       answer_dorm_places, answer_dorm_doors, {}, answer_dorm_shops };
inline constexpr Zone answer_mall = {  5, "Paulownia Mall",      answer_mall_places, {},                {}, answer_mall_shops };

// ---- the menus of Persona 3 Portable -------------------------------------------------------------
// Its names, its order, and what it shows in which room. Portable keeps to that, Portable+ always lists everything.
struct Item {
	const char *option;
	int room;                                   // where it is
	const Shop *shop = nullptr;                 // and what to use there
	bool only_portable = false;                 // another name for a place that is in the list already
};
inline constexpr int TO_MAP = -1;               // as the room of an item
struct View { int room; unsigned shown; };      // one bit for each item
struct Portable { int area; List<Item> items; List<View> views; };
template <class... N> constexpr unsigned only(N... n) { return ((1u << n) | ...); }

// Its questions, and what one reads where it allows no travel. Only in Portable, but HURRY in every style.
inline constexpr const char *WANT_TO  = "Where do you want to go?";
inline constexpr const char *WILL_YOU = "Where will you go?";     // mall, Iwatodai and outside the dorm
inline constexpr const char *TIRED[] = { "> You are tired today...", "> You should go to bed early..." };
inline constexpr const char *HURRY = "C'mon, hurry! Before the Dark Hour\ncomes!";
inline constexpr const char *HURRY_SPEAKER = "Yukari", *HURRY_PORTRAIT = "\xF5\x1F\x03\x01\x0D\x01\x02\x01\x02\x01";

enum : int { P_DORM, P_LOUNGE, P_2F, P_3F, P_4F, P_COMMAND_ROOM, P_YOUR_ROOM, P_BED, P_DORM_MAP };
inline constexpr Shop bed = { 1, "Bed", "bed_in", Shop::ANYWHERE };
inline constexpr Item portable_dorm_items[] = {
	{ "Iwatodai Dorm", 2, nullptr, true }, { "1F, Lounge", 2 }, { "2F, Hallway", 3 }, { "3F, Hallway", 4 }, { "4F, Hallway", 5 },
	{ "Command Room", 6 }, { "Your Room", 1 }, { "Bed", 1, &bed }, { TOWN_MAP, TO_MAP },
};
inline constexpr View portable_dorm_views[] = {   // of 4F and the Command Room only one is shown, see portable_view()
	{ 1, only(P_LOUNGE, P_3F, P_4F, P_COMMAND_ROOM, P_BED, P_DORM_MAP) },
	{ 2, only(P_2F, P_3F, P_4F, P_COMMAND_ROOM, P_YOUR_ROOM, P_DORM_MAP) },
	{ 3, only(P_LOUNGE, P_3F, P_4F, P_COMMAND_ROOM, P_YOUR_ROOM, P_DORM_MAP) },
	{ 4, only(P_LOUNGE, P_2F, P_4F, P_COMMAND_ROOM, P_YOUR_ROOM, P_DORM_MAP) },
	{ 5, only(P_LOUNGE, P_2F, P_3F, P_YOUR_ROOM, P_DORM_MAP) },
	{ 6, only(P_LOUNGE, P_2F, P_3F, P_YOUR_ROOM, P_DORM_MAP) },
	{ 9, only(P_DORM, P_DORM_MAP) },
};
enum : int { P_LOBBY, P_FACULTY, P_LABORATORY, P_CORRIDOR, P_GYM, P_SCHOOL_2F, P_CLASSROOM, P_ROOFTOP, P_ENTRANCEWAY, P_SCHOOL_MAP };
inline constexpr Item portable_school_items[] = {
	{ "1F, Main Lobby", 1 }, { "1F, Faculty Office Hallway", 7 }, { "1F, Laboratory Hallway", 11 }, { "1F, Corridor", 16 }, { "1F, Gym Hallway", 20 },
	{ "2F, Classroom Hallway", 4 }, { "Classroom", 3 }, { "Rooftop", 5 }, { "Entranceway", 2 }, { TOWN_MAP, TO_MAP },
};
inline constexpr unsigned P_SCHOOL = only(P_FACULTY, P_LABORATORY, P_SCHOOL_2F, P_CLASSROOM, P_SCHOOL_MAP);
inline constexpr View portable_school_views[] = {
	{ 1, P_SCHOOL }, { 2, P_SCHOOL }, { 5, P_SCHOOL }, { 16, P_SCHOOL }, { 20, P_SCHOOL },
	{ 3, P_SCHOOL & ~only(P_CLASSROOM) }, { 4, P_SCHOOL & ~only(P_SCHOOL_2F) }, { 7, P_SCHOOL & ~only(P_FACULTY) }, { 11, P_SCHOOL & ~only(P_LABORATORY) },
};
inline constexpr Item portable_mall_items[] = {
	{ "Paulownia Mall", 1 }, { "Tatsumi East Police Station", 1, &mall_shops[3] }, { "Blue Beard Pharmacy", 1, &mall_shops[6] }, { "Antique Shop", 1, &mall_shops[5] },
	{ "Back Alley", 9 }, { TOWN_MAP, TO_MAP },
};
inline constexpr View portable_mall_views[] = { { 1, only(4, 5) }, { 2, only(0) }, { 9, only(0, 5) } };
inline constexpr Item portable_iwatodai_items[] = {
	{ "Iwatodai Strip Mall", 1, nullptr, true }, { "Iwatodai Station", 2 }, { "Strip Mall, 1F", 1 }, { "Strip Mall, 2F", 7 }, { TOWN_MAP, TO_MAP },
};
inline constexpr View portable_iwatodai_views[] = { { 1, only(1, 3, 4) }, { 2, only(0, 4) }, { 7, only(1, 2, 4) } };
inline constexpr Item portable_port_island_items[] = { { "Station Outskirts", 2 }, { "Tatsumi Port Island Station", 1 }, { TOWN_MAP, TO_MAP } };
inline constexpr View portable_port_island_views[] = { { 1, only(0, 2) }, { 2, only(1, 2) } };
inline constexpr Item portable_shrine_items[] = { { TOWN_MAP, TO_MAP } };
inline constexpr View portable_shrine_views[] = { { 1, only(0) } };
inline constexpr Item portable_godaigo_items[] = { { "1F Lobby", 2 }, { "2F Hallway", 3 }, { "3F Hallway", 4 } };
inline constexpr View portable_godaigo_views[] = {
	{ 2, only(1, 2) }, { 3, only(0, 2) }, { 4, only(0, 1) }, { 5, only(0, 1, 2) }, { 6, only(0, 1, 2) }, { 7, only(0, 1, 2) }, { 8, only(0, 1, 2) }, { 9, only(0, 1, 2) }, { 10, only(0, 1, 2) },
};
inline constexpr int P_TELEPORTER = 2;
inline constexpr Item portable_tartarus_items[] = {
	{ "Tartarus", 2, &tartarus_shops[0] }, { "Velvet Room", 2, &tartarus_shops[1] }, { "Teleporter", 2, &tartarus_shops[2] }, { "Outside", 2, &tartarus_shops[3] },
};
inline constexpr View portable_tartarus_views[] = { { 2, only(0, 1, 2, 3) } };
inline constexpr Portable portables[] = {         // the other areas keep the menu of Plus
	{  6, portable_school_items,      portable_school_views },
	{  7, portable_dorm_items,        portable_dorm_views },
	{  8, portable_mall_items,        portable_mall_views },
	{  9, portable_iwatodai_items,    portable_iwatodai_views },
	{ 10, portable_port_island_items, portable_port_island_views },
	{ 12, portable_shrine_items,      portable_shrine_views },
	{ 14, portable_godaigo_items,     portable_godaigo_views },
	{ 32, portable_tartarus_items,    portable_tartarus_views },
};
constexpr const Portable *portable_of(const Zone &z) { for (auto &p : portables) if (p.area == z.area) return &p; return nullptr; }
