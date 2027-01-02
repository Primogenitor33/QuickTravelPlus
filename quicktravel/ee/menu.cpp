// Quick Travel+ without replaced script files.
//
// How it works: when Square is pressed in a place we know, the game starts the script "field_order_party". A tiny
// script of ours takes its place (texts, below). It calls one function: step(). That runs the menu, waiting where a
// script would wait, and calls the game's own script functions.
//
// Whether you may go somewhere is decided by the game. Every door has a script, the script of the area is in memory
// anyway. For a way with several doors we read each one's script without running it (door_check). A door that would
// just let you through is passed in the background. At the first one that has something to say you get off: we take
// you to that door, and the game runs its script there as if you had walked up to it. If it lets you
// through after a question, the way goes on. The same for a room on the way: if the game has something to say when one
// enters it, you get off there. A real scene ends the trip, a few words or a question don't.
#include <irxme_ee.hpp>
#include "places.hpp"
#include "script_file.hpp"
#include "p3settings.hpp"
using namespace irxme;

IRXME_EE_ADDRESS(0x00A60000)                                 // where quicktravel.irx has always been

IRXME_SHARED(u32, stack_end);                                // from main.cpp: memory for our own stack

// Kept for each playthrough by modsettings.irx, which shows them under Config in the game, except the hidden one.
static int hide_unreachable = 0, tutorial_seen = 0;
enum : int { PLUS, PORTABLE, PORTABLE_PLUS };
static int menu_style = PLUS;
static constexpr const char *const STYLES[] = { "Plus", "Portable", "Portable+" };
P3_SETTINGS("quicktravel", "Quick Travel+", nullptr, nullptr,
	p3s::toggle("hide_unreachable", "Hide Unreachable Places", "Only list places you can get to right now.", hide_unreachable, 0),
	p3s::choice("menu_style", "Menu Style", "As in P3P. Portable+ leaves nothing out.", menu_style, STYLES, 0),
	p3s::hidden("tutorial_seen", tutorial_seen, 0, 0, 1));

// ---- the game --------------------------------------------------------------------------------
constexpr u32 PRESSED      = 0x007E09BE;           // u16, the first controller
constexpr u32 FIELD_SCRIPT = 0x007CE228;           // the file FIELD.BF
constexpr u32 CURRENT      = 0x007CE5A8;           // the script whose function is running
constexpr u32 FUNCTIONS    = 0x007B92B0;           // {function, number of parameters} for each script function
constexpr u32 SCRIPTS      = 0x007CE580;           // the first of all running scripts
constexpr u32 AREA = 0x0095AFC0, ROOM = 0x0095AFC4;        // where we are
constexpr u32 TODAY = 0x0083679C;                  // s16, days after April 5th
constexpr u32 SQUARE = 0x80;
constexpr int STEP = 0x2F;                         // a number the game doesn't use
enum : int { MSG, OPEN_MSG_WIN, CLOSE_MSG_WIN, SEL, SET_MASK = 6, BIT_CHK, BIT_ON, BIT_OFF, RANDOM, WAIT = 0x0C, FADE_BACK, FADE, START_PROCEDURE = 0x17, PROCEDURE_SYNC = 0x19,
	CALL_FIELD = 0x21, FIELD_MAJOR, FIELD_MINOR, MSG_HELP = 0x26, SEL_CHK_PAD = 0x28, CALL_MAP = 0x77, FADE_SYNC = 0x7F, MONTH, DAY, WEEKDAY, TIME_OF_DAY,
	TIME_SPAN, DOOR_MOVES = 0x89, ENTERING = 0xD7, SAVE_PLACE = 0xBC, PLACE_1 = 0xBE, PLACE_2 = 0xBF, PLAYER = 0x137, STAND_ON, SOUND = 0x168 };
struct Script { char name[24]; int at, depth; s8 type[27], result_type; int value[27], result; u32 file, procedures, _b4, labels, code; };
static_assert(FUNCTIONS + 8 * STEP == 0x007B9428);
static_assert(__builtin_offsetof(Script, result) == 0xA8 && __builtin_offsetof(Script, code) == 0xBC);
struct Named { char name[24]; int at, _; };                 // a procedure or a label
#ifdef QT_TEST
IRXME_FUNCTION(int, log, 0x00541760, const char *, ...);
#define print(...) log(__VA_ARGS__)
#else
#define print(...) ((void)0)
#endif
IRXME_ORIGINAL(u32, start_script, int, u32, int);
// What the game uses for doors, people and the town map: it runs a copy of the file. The file itself goes away with the
// room, and a shop's script goes on in another room. Running the file itself crashes there.
IRXME_ORIGINAL(u32, start_copy, int, u32, int, int);        // priority, file, size, procedure
IRXME_ORIGINAL(void, read_pads);

// ---- texts ------------------------------------------------------------------------------------
enum : int { T_WHERE_TO, T_NOT_HERE, T_NO_SHOPS, T_NOBODY, T_TUTORIAL, T_MENU, T_SHOPS, T_ROOMS, T_ZONE, T_PORTABLE, T_PORTABLE_ROOMS,
	T_WANT_TO, T_WILL_YOU, T_TIRED, T_HURRY, T_TITLES };       // T_TITLES: one for each place, in their order
static consteval int options(const Zone &z) { int n = z.exits.count ? 2 : 1; for (auto &p : z.places) n += p.option != nullptr; return n + (z.shops_option ? 1 : z.shops.count); }
static constexpr bool is_room(const Item &i) { return i.room != TO_MAP && !i.shop && !i.only_portable; }
template <const Zone &Z> struct Texts { script_file::Message list[T_TITLES + Z.places.count]{}; };
template <const Zone &Z> static consteval Texts<Z> all_texts()
{
	Texts<Z> t;
	t.list[T_WHERE_TO] = { "where_to", 0, { { TEXT_BOX, WHERE_TO } } };
	t.list[T_NOT_HERE] = { "not_here", 0, { { TEXT_BOX, NOT_HERE, TEXT_WAIT } } };
	t.list[T_NO_SHOPS] = { "no_shops", 0, { { TEXT_BOX, NO_SHOPS, TEXT_WAIT } } };
	t.list[T_NOBODY] = { "nobody", 0, { { TEXT_BOX, NOBODY, TEXT_WAIT } } };
	t.list[T_TUTORIAL] = { "tutorial", 0, { { TEXT_BOX, TUTORIAL[0], TEXT_WAIT }, { TEXT_BOX, TUTORIAL[1], TEXT_WAIT } }, 2, true };
	t.list[T_WANT_TO] = { "want_to", 0, { { TEXT_BOX, WANT_TO } } };
	t.list[T_WILL_YOU] = { "will_you", 0, { { TEXT_BOX, WILL_YOU } } };
	t.list[T_TIRED] = { "tired", 0, { { TEXT_BOX, TIRED[0], TEXT_WAIT }, { TEXT_BOX, TIRED[1], TEXT_WAIT } }, 2 };
	t.list[T_HURRY] = { "hurry", 0, { { TEXT_BOX, HURRY_PORTRAIT, HURRY, TEXT_WAIT } }, 1, false, HURRY_SPEAKER };
	script_file::Message &menu = t.list[T_MENU];
	menu = { "menu", options(Z), {} };
	int n = 0, title = T_TITLES;
	for (auto &p : Z.places) {
		if (p.option) menu.text[n++] = { TEXT_OPTION, p.option };
		t.list[title++] = { "title", 0, { { TEXT_BOX "  ", p.name ? p.name : Z.name, *p.title ? "\n" : "", p.title, TEXT_TITLE } } };
	}
	script_file::Message &rooms = t.list[T_ROOMS];             // the menu on the town map
	rooms = { "rooms", n + 1, {} };
	for (int i = 0; i < n; i++) rooms.text[i] = menu.text[i];
	rooms.text[n] = { TEXT_BOX, CANCEL };
	t.list[T_ZONE] = { "zone", 0, { { TEXT_BOX "  ", Z.name, "", "", TEXT_TITLE } } };
	script_file::Message &shops = t.list[T_SHOPS];
	shops = { "shops", Z.shops.count + 1, {} };
	for (int i = 0; i < Z.shops.count; i++) shops.text[i] = { TEXT_OPTION, Z.shops[i].option };
	shops.text[Z.shops.count] = { TEXT_BOX, CANCEL };
	script_file::Message &portable = t.list[T_PORTABLE], &portable_rooms = t.list[T_PORTABLE_ROOMS];
	portable = { "portable", 1, {} };
	portable_rooms = { "portable_rooms", 1, {} };
	int all = 0, places = 0;
	if (const Portable *p = portable_of(Z)) for (auto &i : p->items) {
		portable.text[all++] = { TEXT_OPTION, i.option };
		if (is_room(i)) portable_rooms.text[places++] = { TEXT_OPTION, i.option };
	}
	portable.text[all] = portable_rooms.text[places] = { TEXT_BOX, CANCEL };
	portable.options = all + 1; portable_rooms.options = places + 1;
	if (Z.shops_option) menu.text[n++] = { TEXT_OPTION, Z.shops_option };
	else for (auto &p : Z.shops) menu.text[n++] = { TEXT_OPTION, p.option };
	if (Z.exits.count) menu.text[n++] = { TEXT_OPTION, TOWN_MAP };
	menu.text[n++] = { TEXT_BOX, CANCEL };
	return t;
}
template <const Zone &Z> constexpr int SIZE = (script_file::File<8192>(STEP, all_texts<Z>().list).size + 63) & ~63;
template <const Zone &Z> static constinit script_file::File<SIZE<Z>> texts(STEP, all_texts<Z>().list);    // the game writes addresses into it
struct Known { const Zone *zone; unsigned char *texts; };
template <const Zone &... Z> struct AllZones { Known list[sizeof...(Z)] = { { &Z, texts<Z>.data }... }; };
static constexpr AllZones<dorm, school, mall, iwatodai, port_island, shrine, godaigo, tartarus, yakushima, bridge, answer_dorm, answer_mall> known{};
static const Zone *zone = &dorm;                            // the one we are in, or were in last
static u32 area;                                             // the script file of the area we are in
static const char *first_name(u32 file)                      // of a script file's procedures: "f007_001_init" for area 7
{
	const u32 *head = reinterpret_cast<u32 *>(file);
	return file >= 0x100000 && file < 0x2000000 - 64 && !(file & 3) && head[2] == 0x30574C46 && head[11] < 0x10000 ? reinterpret_cast<Named *>(file + head[11])->name : "";
}
static bool same(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
static bool starts(const char *a, const char *b) { while (*b) if (*a++ != *b++) return false; return true; }

// ---- a flow of our own that can wait -----------------------------------------------------------
// switch_to() changes the stack. All registers a function has to keep are saved in full, the game uses 128 bits of them.
extern "C" void switch_to(u32 *save, u32 other);
asm(".text\n .set push\n .set noreorder\n .globl switch_to\n switch_to:\n addiu $sp, $sp, -224\n"
    " sq $s0, 0($sp)\n sq $s1, 16($sp)\n sq $s2, 32($sp)\n sq $s3, 48($sp)\n sq $s4, 64($sp)\n sq $s5, 80($sp)\n sq $s6, 96($sp)\n sq $s7, 112($sp)\n"
    " sq $fp, 128($sp)\n sq $ra, 144($sp)\n sq $gp, 160($sp)\n swc1 $f20, 176($sp)\n swc1 $f21, 180($sp)\n swc1 $f22, 184($sp)\n swc1 $f23, 188($sp)\n"
    " swc1 $f24, 192($sp)\n swc1 $f25, 196($sp)\n swc1 $f26, 200($sp)\n swc1 $f27, 204($sp)\n swc1 $f28, 208($sp)\n swc1 $f29, 212($sp)\n swc1 $f30, 216($sp)\n swc1 $f31, 220($sp)\n"
    " sw $sp, 0($a0)\n move $sp, $a1\n"
    " lq $s0, 0($sp)\n lq $s1, 16($sp)\n lq $s2, 32($sp)\n lq $s3, 48($sp)\n lq $s4, 64($sp)\n lq $s5, 80($sp)\n lq $s6, 96($sp)\n lq $s7, 112($sp)\n"
    " lq $fp, 128($sp)\n lq $ra, 144($sp)\n lq $gp, 160($sp)\n lwc1 $f20, 176($sp)\n lwc1 $f21, 180($sp)\n lwc1 $f22, 184($sp)\n lwc1 $f23, 188($sp)\n"
    " lwc1 $f24, 192($sp)\n lwc1 $f25, 196($sp)\n lwc1 $f26, 200($sp)\n lwc1 $f27, 204($sp)\n lwc1 $f28, 208($sp)\n lwc1 $f29, 212($sp)\n lwc1 $f30, 216($sp)\n lwc1 $f31, 220($sp)\n"
    " jr $ra\n addiu $sp, $sp, 224\n .set pop\n");
static u32 game_side, our_side;
static Script *owner;                                        // the script our flow belongs to
static bool finished;
static void wait() { switch_to(&our_side, game_side); }      // until the next frame

// Calls one of the game's script functions like a script would, and waits as long as it wants.
static int ask(Script *s, int number, const int *values, int count)
{
	const int depth = s->depth;
	for (int i = count - 1; i >= 0; i--) { s->type[s->depth] = 0; s->value[s->depth++] = values[i]; }
	const u32 function = IRXME_VARIABLE(u32, FUNCTIONS + 8 * number);
	for (;;) {
		IRXME_VARIABLE(u32, CURRENT) = reinterpret_cast<u32>(s);
		if (reinterpret_cast<int (*)()>(function)()) break;
		wait();
	}
	s->depth = depth;
	return s->result;
}
template <class... A> static int run(int number, A... a) { const int values[] = { a..., 0 }; return ask(owner, number, values, sizeof...(a)); }

// ---- reading a door's script without running it --------------------------------------------------
enum Answer { BLOCKED, SPEAKS, OPEN };
constexpr int MAP = -1, SHOP = -2;                                     // as the area of a Result: room is the number of the town map then
struct Result { Answer answer; int area, room, entry; };
static struct { short bit, on; } bits[64];                   // changed on the way, not yet in the game
static int n_bits, n_kept;
static int room_now;                                         // the one we imagine to be in
static int numbers[256];
static bool entering;                                        // reading the script that runs when one enters a room
static bool shopping;                                        // reading the script of a shop
// maybe: is there any way through? "answers" are what we say to its questions, one bit each: 0 the first answer,
// 1 the second. What it says doesn't matter then. SPEAKS means that something happens that we can't foresee.
static Result door_check(int procedure, bool maybe = false, int answers = 0)
{
	const u32 *part = reinterpret_cast<u32 *>(area + 32);      // {kind, size, count, offset} each
	const Named *procedures = reinterpret_cast<Named *>(area + part[3]), *labels = reinterpret_cast<Named *>(area + part[7]);
	const u32 *code = reinterpret_cast<u32 *>(area + part[11]);
	static Script s;                                            // so that the game's functions find their parameters
	static short back[16];
	static int own[256];
	int deep = 0, at = procedures[procedure].at, returned = 0;
	s.depth = 0;
	for (int &o : own) o = 0;
	const auto pop = [&] { return s.depth > 0 ? s.value[--s.depth] : 0; };
	const auto push = [&](int v) { if (s.depth < 26) { s.type[s.depth] = 0; s.value[s.depth++] = v; } };
	for (int steps = 0; steps < 20000; steps++) {
		const u32 word = code[at++];
		const int what = word & 0xFFFF, n = (s16)(word >> 16);
		int a, b;
		switch (what) {
		case 0x00: case 0x01: push(code[at++]); break;
		case 0x1D: push(n); break;
		case 0x02: case 0x03: push(n >= 0 && n < 256 ? numbers[n] : 0); break;
		case 0x05: case 0x06: a = pop(); if (n >= 0 && n < 256) numbers[n] = a; break;
		case 0x1E: case 0x1F: push(n >= 0 && n < 256 ? own[n] : 0); break;
		case 0x20: case 0x21: a = pop(); if (n >= 0 && n < 256) own[n] = a; break;
		case 0x04: push(returned); break;
		case 0x07: break;
		case 0x09: if (!deep) return { BLOCKED, 0, 0, 0 }; at = back[--deep]; break;
		case 0x0B: if (deep == 16) return { SPEAKS, 0, 0, 0 }; back[deep++] = at; [[fallthrough]];
		case 0x0A: at = procedures[n].at; break;
		case 0x0D: at = labels[n].at; break;
		case 0x1C: if (!pop()) at = labels[n].at; break;
		case 0x0E: a = pop(); b = pop(); push(a + b); break;
		case 0x0F: a = pop(); b = pop(); push(a - b); break;
		case 0x10: a = pop(); b = pop(); push(a * b); break;
		case 0x11: a = pop(); b = pop(); push(b ? a / b : 0); break;
		case 0x12: push(-pop()); break;
		case 0x13: push(!pop()); break;
		case 0x14: a = pop(); b = pop(); push(a || b); break;
		case 0x15: a = pop(); b = pop(); push(a && b); break;
		case 0x16: a = pop(); b = pop(); push(a == b); break;
		case 0x17: a = pop(); b = pop(); push(a != b); break;
		case 0x18: a = pop(); b = pop(); push(a < b); break;
		case 0x19: a = pop(); b = pop(); push(a > b); break;
		case 0x1A: a = pop(); b = pop(); push(a <= b); break;
		case 0x1B: a = pop(); b = pop(); push(a >= b); break;
		case 0x08:
			switch (n) {
			case BIT_CHK:
				a = s.value[s.depth - 1];
				b = -1;
				for (int i = 0; i < n_bits; i++) if (bits[i].bit == a) b = bits[i].on;
				if (b >= 0) { pop(); returned = b; break; }
				goto really;
			case BIT_ON: case BIT_OFF:
				if (n_bits == 64) return { SPEAKS, 0, 0, 0 };
				bits[n_bits].bit = pop(); bits[n_bits++].on = n == BIT_ON;
				break;
			case FIELD_MAJOR: returned = zone->area; break;      // on the town map we are not there yet
			case FIELD_MINOR: returned = room_now; break;
			case RANDOM: if (!shopping) return { SPEAKS, 0, 0, 0 }; pop(); returned = 0; break;      // only picks what a closed shop says
			case START_PROCEDURE:                                 // of the same file. The shops wait for it at once, so it's like a call
				if (!shopping || deep == 16) return { SPEAKS, 0, 0, 0 };
				a = pop(); pop();
				if (a < 0 || a >= (int)part[2]) return { SPEAKS, 0, 0, 0 };
				back[deep++] = at; at = procedures[a].at; returned = 1;
				break;
			case PLAYER: case FADE_BACK: if (!shopping) return { SPEAKS, 0, 0, 0 }; pop(); returned = 0; break;      // sends the player back
			case STAND_ON: if (!shopping) return { SPEAKS, 0, 0, 0 }; pop(); pop(); break;
			case PROCEDURE_SYNC: if (!shopping) return { SPEAKS, 0, 0, 0 }; pop(); break;
			case ENTERING: if (!entering) return { SPEAKS, 0, 0, 0 }; returned = 2; break;      // 1 loading, 2 there: when it speaks, 3 who stands where
			case FADE: case SEL_CHK_PAD: pop(); [[fallthrough]];
			case WAIT: case SAVE_PLACE: pop(); [[fallthrough]];
			case FADE_SYNC: case PLACE_1: case PLACE_2: break;
			case SOUND: pop(); pop(); break;
			case MSG: case MSG_HELP: case SEL: case OPEN_MSG_WIN: case CLOSE_MSG_WIN:
				if (!maybe) return { SPEAKS, 0, 0, 0 };
				if (n == MSG || n == MSG_HELP || n == SEL) pop();
				if (n == SEL) { returned = answers & 1; answers >>= 1; }
				break;
			case DOOR_MOVES: for (int i = 0; i < 5; i++) pop(); break;
			case CALL_MAP: return { OPEN, MAP, pop(), 0 };
			case CALL_FIELD: { Result r{ OPEN, pop(), pop(), pop() }; pop(); return r; }
			// these only tell something
			case MONTH: case DAY: case WEEKDAY: case TIME_OF_DAY: case TIME_SPAN: case 0x8A: case 0xC1: case 0xC9: case 0xD1: case 0xD4:
			case 0xDA: case 0x114: case 0x11A: case 0x173: case 0x1E3: case 0x1E9:
			really: {
				IRXME_VARIABLE(u32, CURRENT) = reinterpret_cast<u32>(&s);
				if (!reinterpret_cast<int (*)()>(IRXME_VARIABLE(u32, FUNCTIONS + 8 * n))()) return { SPEAKS, 0, 0, 0 };
				s.depth -= IRXME_VARIABLE(int, FUNCTIONS + 8 * n + 4);
				returned = s.result;
				break;
			}
			default: return { SPEAKS, 0, 0, 0 };              // a message, a scene, something we don't know: not ours to skip
			}
			break;
		default: return { SPEAKS, 0, 0, 0 };
		}
	}
	return { SPEAKS, 0, 0, 0 };
}

// ---- the way -----------------------------------------------------------------------------------
static int procedure_of(const char *name, u32 file = area)
{
	const u32 *part = reinterpret_cast<u32 *>(file + 32);
	const Named *p = reinterpret_cast<Named *>(file + part[3]);
	for (u32 i = 0; i < part[2]; i++) if (same(p[i].name, name)) return i;
	return -1;
}
static Result door_check(const Door &d, bool maybe = false, int answers = 0)
{
	if (!d.script) return { OPEN, d.to_area, d.to, d.entry };
	const int p = procedure_of(d.script);
	if (p < 0) { print("[qt] no script %s\n", d.script); return { BLOCKED, 0, 0, 0 }; }
	return door_check(p, maybe, answers);
}
// Does something happen when one enters this room? The game runs "f007_002_init" then.
static bool speaks_on_entering(int room)
{
	const int a = zone->area;
	const char name[] = { 'f', '0', char('0' + a / 10), char('0' + a % 10), '_', '0', char('0' + room / 10), char('0' + room % 10), '_', 'i', 'n', 'i', 't', 0 };
	const int p = procedure_of(name), before = n_bits;
	if (p < 0) return false;
	entering = true;
	const Result r = door_check(p);
	entering = false;
	n_bits = before;
	return r.answer != BLOCKED;
}
static const Exit &exit_from(int room)
{
	for (auto &e : zone->exits) if (e.room == room) return e;
	return zone->exits[0];
}
// The room after "from" on the shortest way to "to", or -1.
constexpr int MOST_DOORS = 40;
static_assert([] { for (auto &k : known.list) { if (k.zone->doors.count > MOST_DOORS) return false; for (auto &d : k.zone->doors) if (d.from > 31 || d.to > 31) return false; } return true; }());
static u8 elsewhere[MOST_DOORS];                            // doors that lead somewhere else at the moment
static int next_room(int from, int to)
{
	static s8 distance[32];
	const auto &doors = zone->doors;
	for (s8 &d : distance) d = 99;
	distance[to] = 0;
	for (bool more = true; more; ) {
		more = false;
		for (auto &d : doors) if (!elsewhere[&d - doors.first] && d.to_area == zone->area && distance[d.to] + 1 < distance[d.from]) { distance[d.from] = distance[d.to] + 1; more = true; }
	}
	int best = -1;
	for (auto &d : doors) if (!elsewhere[&d - doors.first] && d.from == from && d.to_area == zone->area && distance[d.to] < 99 && (best < 0 || distance[d.to] < distance[best])) best = d.to;
	return best;
}
// Could one get there, if one gives the right answers?
static bool reachable(int goal, int from = IRXME_VARIABLE(int, ROOM))
{
	room_now = from;
	n_bits = 0;
	for (u8 &e : elsewhere) e = 0;
	while (room_now != goal) {
		const int next = next_room(room_now, goal);
		if (next < 0) return false;
		bool through = false;
		for (auto &d : zone->doors) if (!through && d.from == room_now && d.to_area == zone->area && d.to == next && !elsewhere[&d - zone->doors.first]) {
			const int before = n_bits;
			for (int answers = 0; answers < 4 && !through; answers++) {
				n_bits = before;
				const Result r = door_check(d, true, answers);
				if (r.answer == SPEAKS) return true;
				through = r.answer == OPEN && r.area == zone->area && r.room == next;
			}
			if (!through) { n_bits = before; elsewhere[&d - zone->doors.first] = 1; }
		}
		if (through) room_now = next;
	}
	return true;
}
// ---- shops ---------------------------------------------------------------------------------------
// What the game knows about the room we are in: its doors and other things to use, and who is there today.
struct Thing { u16 flags[6]; u32 _0c; u16 script, _12[13]; };      // the script only counts while all flags are set. FFFF: none
struct Person { u8 _0[248]; const Person *next; u8 _fc[44]; const float *stands; u8 _12c[200]; int kind; const int *what; };      // kind 1: one can talk to them. what[2] -1: that runs script what[3]
struct Spot { u32 id; u8 _4[244]; Spot *next; u32 _fc; float x, y, z, angle; };             // id: the low 10 bits are the number the scripts use
struct Field { u8 _0[4168]; u32 area; int area_size; u8 _1050[244]; int things; const Thing *thing; u32 script; int script_size; };
static_assert(__builtin_offsetof(Person, stands) == 296 && __builtin_offsetof(Spot, angle) == 268);
static_assert(sizeof(Thing) == 44 && __builtin_offsetof(Person, kind) == 500 && __builtin_offsetof(Field, things) == 4420 && __builtin_offsetof(Field, script) == 4428);
constexpr u32 FIELD = 0x00869F60;
IRXME_FUNCTION(void *, first_of, 0x003B5D50, int);          // 3: people, 14: spots
IRXME_FUNCTION(int, bit_is_on, 0x0016F190, int);
struct Use { u32 file; int procedure; };                    // procedure -1: not there now
static const Person *who_sells;
static Use use_of(const Shop &shop)
{
	const Field &f = *reinterpret_cast<const Field *>(FIELD);
	const u32 file = shop.person() ? f.script : area;
	if (!*first_name(file)) return { 0, -1 };
	const int p = procedure_of(shop.script, file);
	if (p >= 0 && shop.person()) {
		for (const Person *who = static_cast<Person *>(first_of(3)); who; who = who->next) if (who->kind == 1 && who->what[2] == -1 && who->what[3] == p) { who_sells = who; return { file, p }; }
	} else if (p >= 0) {
		for (int i = 0; i < f.things; i++) if (f.thing[i].script == p) {
			bool on = true;
			for (int k = 0; k < 3; k++) { const u16 bit = f.thing[i].flags[2 * k]; if (bit != 0xFFFF && !bit_is_on(bit)) on = false; }
			if (on) return { file, p };
		}
	}
	return { 0, -1 };
}

// Is there something to do at this shop now? Its script tells: when it is closed, it only says so and ends. Everything else
// means open: a question, the shop's screen, another room. What belongs to a person is only known in their room.
static bool open_now(const Shop &shop)
{
	if (!reachable(shop.room)) return false;
	if (shop.room == IRXME_VARIABLE(int, ROOM) && use_of(shop).procedure < 0) return false;
	const int p = shop.person() ? -1 : procedure_of(shop.script);
	if (p < 0) return true;
	room_now = shop.room;
	shopping = true;
	const Result r = door_check(p, true);
	shopping = false;
	print("[qt] %s: %s\n", shop.option, r.answer == BLOCKED ? "closed" : "open");
	return r.answer != BLOCKED;
}

// Puts the player in front of the shop. The game can only do that for its own spots, so we move one for a moment.
static void stand_at(const Shop &shop)
{
	constexpr u32 PLAYER_HERE = 0x008717E8;
	constexpr int DISTANCE = 130;
	if (shop.where == Shop::ANYWHERE) return;
	if (!IRXME_VARIABLE(u32, PLAYER_HERE) || !IRXME_VARIABLE(u32, PLAYER_HERE + 12)) return;
	if (shop.person() && use_of(shop).procedure < 0) return;
	Spot *spot = static_cast<Spot *>(first_of(14));
	while (spot && int(spot->id & 0x3FF) != shop.spot) spot = spot->next;
	if (!spot) return;
	const float x = spot->x, y = spot->y, z = spot->z, angle = spot->angle;
	if (shop.where == Shop::AT_DOOR) spot->angle += 180;
	else if (shop.where == Shop::AT_PLACE) { spot->x = shop.x; spot->y = shop.y; spot->z = shop.z; spot->angle = shop.angle; }
	else if (shop.where == Shop::AT_PERSON) {                 // stands: a matrix. 8 to 10: where they look, 12 to 14: where they are
		const float *m = who_sells->stands, ax = m[8] < 0 ? -m[8] : m[8], az = m[10] < 0 ? -m[10] : m[10];
		spot->x = m[12] + DISTANCE * m[8]; spot->y = m[13]; spot->z = m[14] + DISTANCE * m[10];
		const float part = ax + az > 0 ? 90 * ax / (ax + az) : 0;      // good enough for looking at somebody
		spot->angle = (m[10] < 0 ? 180 - part : part) * (m[8] < 0 ? -1 : 1) + 180;
	}
	static Script s;
	const u32 before = IRXME_VARIABLE(u32, CURRENT);
	const auto call = [&](int n, int count) { IRXME_VARIABLE(u32, CURRENT) = reinterpret_cast<u32>(&s); s.depth = count; reinterpret_cast<int (*)()>(IRXME_VARIABLE(u32, FUNCTIONS + 8 * n))(); };
	for (s8 &t : s.type) t = 0;
	s.value[0] = 0;
	call(PLAYER, 1);
	s.value[0] = shop.spot; s.value[1] = s.result;
	call(STAND_ON, 2);
	IRXME_VARIABLE(u32, CURRENT) = before;
	spot->x = x; spot->y = y; spot->z = z; spot->angle = angle;
}

// ---- going there --------------------------------------------------------------------------------
static struct { int area, goal, room, to; bool map; const Shop *shop; const char *door; enum { NONE, AT_DOOR, ASKED, THROUGH, STAYED, NOBODY } state; int quiet, day; bool scene; } way;

// The script functions that start a scene, or that take everyone to Tartarus (0xD6), tell us so. Whatever was there before still runs.
template <int N> struct Scene {
	static inline int (*before)();
	static int starts() { way.scene = true; return before(); }
	static void watch()
	{
		auto &f = IRXME_VARIABLE(int (*)(), FUNCTIONS + 8 * N);
		if (f != starts) { before = f; f = starts; }
	}
};

static void watch_scenes() { Scene<0x76>::watch(); Scene<0x191>::watch(); Scene<0xD6>::watch(); }

// From room_now as far as the doors let us through, without loading anything. Then room_now is the room to load, way.state says
// what is to do there, and the answer is the entry.
static int walk(int goal, bool map = false, const Shop *shop = nullptr)
{
	int entry = 0;
	n_bits = n_kept = 0;
	way.state = way.NONE;
	way.area = zone->area;
	way.day = IRXME_VARIABLE(s16, TODAY);
	way.scene = false;
	way.shop = shop;
	watch_scenes();
	const auto &doors = zone->doors;
	for (u8 &e : elsewhere) e = 0;
	while (room_now != goal) {
		const int next = next_room(room_now, goal);
		const Door *found = nullptr, *speaks = nullptr;
		Result r{};
		if (next < 0) { print("[qt] no way from %d to %d\n", room_now, goal); break; }
		for (auto &d : doors) if (d.from == room_now && d.to_area == zone->area && d.to == next && !elsewhere[&d - doors.first]) {
			const int before = n_bits;
			r = door_check(d);
			print("[qt] %d to %d: %s says %d, %d %d %d\n", d.from, d.to, d.script ? d.script : "(no script)", r.answer, r.area, r.room, r.entry);
			if (r.answer == OPEN && r.area == zone->area && r.room == next) { found = &d; break; }
			n_bits = before;
			if (r.answer == OPEN || procedure_of(d.script) < 0) elsewhere[&d - doors.first] = 1; else if (!speaks) speaks = &d;
		}
		if (!found) {
			if (!speaks) continue;                         // look for another way
			way.goal = goal; way.map = map; way.room = room_now; way.to = next; way.door = speaks->script; way.quiet = 0;
			way.state = way.AT_DOOR;
			// The place at this door is where one arrives when coming through it from the other side.
			for (auto &d : doors) if (d.from == next && d.to_area == zone->area && d.to == room_now) { entry = d.entry; break; }
			break;
		}
		n_kept = n_bits;
		room_now = next; entry = r.entry;
		if ((next != goal || map || shop) && speaks_on_entering(next)) {
			print("[qt] something happens in %d\n", next);
			way.goal = goal; way.map = map; way.to = next; way.door = nullptr; way.quiet = 0;
			way.state = way.ASKED;                             // get off here, and go on when it's over
			break;
		}
	}
	return entry;
}
// map: from there on to the town map. shop: and use that, there.
static void go(int goal, bool map = false, const Shop *shop = nullptr)
{
	room_now = run(FIELD_MINOR);
	const int start = room_now;
	bool again = false;
	int entry = walk(goal, map, shop);
	if (way.state == way.NONE && room_now != goal) return;
	if (way.state == way.NONE && map) {
		const char *const script = exit_from(goal).script;
		const int p = procedure_of(script);
		if (p < 0) { print("[qt] no script %s\n", script); return; }
		const Result out = door_check(p);
		print("[qt] map: %s says %d, %d %d\n", script, out.answer, out.area, out.room);
		if (out.answer == OPEN && out.area == MAP) {
			for (int i = 0; i < n_bits; i++) run(bits[i].on ? BIT_ON : BIT_OFF, (int)bits[i].bit);
			run(FADE, 1, 0);
			run(FADE_SYNC);
			run(CALL_MAP, out.room);
			return;
		}
		if (out.answer == BLOCKED) return;
		way.goal = goal; way.map = false; way.room = goal; way.to = MAP; way.door = script; way.quiet = 0;
		way.state = way.AT_DOOR;
	}
	if (way.state == way.NONE && shop) {
		way.goal = way.room = goal; way.map = false; way.to = SHOP; way.door = shop->script; way.quiet = 0;
		way.state = way.AT_DOOR;
		entry = shop->spot;
		again = goal == start && !zone->one_room && use_of(*shop).procedure >= 0; // here already: come in again over there, so that the camera is right too
	}
	for (int i = 0; i < n_kept; i++) run(bits[i].on ? BIT_ON : BIT_OFF, (int)bits[i].bit);
	if (room_now == start && shop && zone->one_room && shop->where != Shop::ANYWHERE && use_of(*shop).procedure >= 0) {
		run(FADE, 5, 10);                                      // the same room, without loading it again: nobody should see the jump
		run(FADE_SYNC);
		stand_at(*shop);
		run(WAIT, 5);
		run(FADE_BACK, 0);
		run(FADE_SYNC);
	}
	if (room_now == start && !again) return;                           // the door is in this room: it speaks as soon as we let go
	run(FADE, 2, 0);
	run(FADE_SYNC);
	run(CALL_FIELD, zone->area, room_now, entry, 0);
}

// ---- the title at the top ------------------------------------------------------------------------
// The game's Navi window, with a picture of ours. The game has a slot for each speaker and loads i_jmes_bNN.spr into
// it. In a slot that has a picture already it waits for that one, shows it, and frees it when the window closes.
struct NaviPicture { u32 flags; int speaker; u32 file; };
struct Navi { u32 _0[7]; NaviPicture pictures[11]; };
static_assert(sizeof(Navi) == 160);                        // what the game allocates
IRXME_FUNCTION(u32, load_picture, 0x00112370, const char *);
IRXME_FUNCTION(void, navi_close, 0x003C8FA0);              // the message on the screen
IRXME_FUNCTION(void, navi_clear, 0x003C8F20);              // and those that wait
static void show_title(int text)
{
	Navi *navi = IRXME_VARIABLE(Navi *, 0x007CE67C);
	if (!navi) return;
	for (int i = 10; i > 0; i--) {
		NaviPicture &p = navi->pictures[i];
		if (p.flags || p.file) continue;                       // somebody is using it
		p.file = load_picture("facility/i_jmes_b12.spr");
		run(0x11C, i, text);
		return;
	}
}

// ---- the menu ----------------------------------------------------------------------------------
static void say(int text) { run(OPEN_MSG_WIN); run(MSG, text); run(CLOSE_MSG_WIN); }
// What Persona 3 Portable shows in this room now. Only its own rules count, whatever "Hide Unreachable Places" says.
static unsigned portable_view(const Portable &p, int room)
{
	unsigned shown = 0;
	for (auto &v : p.views) if (v.room == room) shown = v.shown;
	const int day = IRXME_VARIABLE(s16, TODAY);                // after April 5th
	if (p.area == dorm.area) {
		if (room != 9 && (day == 1 || day == 4)) return 0;                    // 4/6 and 4/9
		const bool command_room = bit_is_on(21) && day < 330;  // March begins
		if (room == 2 && !command_room && bit_is_on(3592)) return only(P_4F, P_DORM_MAP);
		shown &= ~only(command_room ? P_4F : P_COMMAND_ROOM);
	}
	if (p.area == school.area) {
		if (room == 2 && bit_is_on(3119)) return only(P_LOBBY, P_SCHOOL_MAP);
		if (day == 2 && room == 1) return only(P_FACULTY);     // 4/7
		if (day == 2 && room == 7) return only(P_LOBBY);
	}
	return shown;
}
// The game's box for options has four rows. It is made of eight pieces, a shadow for each, and the two on each side can be stretched upwards.
extern "C" int msg_rows;
static void select_rows(int rows)
{
	constexpr int ROWS = 4, MOST = 8, HEIGHT = 25, TOP = 225, SIDE = 255, SIDE_HEIGHT = 38;
	rows = rows < ROWS ? ROWS : rows > MOST ? MOST : rows;
	const int more = HEIGHT * (rows - ROWS), upper = SIDE_HEIGHT + more / 2, lower = SIDE_HEIGHT + more - more / 2;
	struct Point { s16 x, y; };
	Point *const pieces = reinterpret_cast<Point *>(0x006A2080);  // corners: left top, bottom, right top, bottom. Sides: left upper, lower, right upper, lower
	pieces[0].y = pieces[2].y = TOP - more;
	pieces[4].y = pieces[6].y = SIDE - more;
	pieces[5].y = pieces[7].y = SIDE - more + upper;
	const u32 pictures = IRXME_VARIABLE(u32, 0x007CE654);
	if (!pictures) return;
	constexpr int SIDES[] = { 12, 13, 14, 15, 24, 25, 26, 27 };
	for (const int n : SIDES)                                  // 128 bytes each. At 118 a height to use instead of its own, 0: none
		*reinterpret_cast<s16 *>(*reinterpret_cast<u32 *>(pictures + 388) + 128 * n + 118) = more ? (n & 1 ? lower : upper) : 0;
	msg_rows = rows;
}
static void portable_menu(const Portable &p)
{
	constexpr int CANCELLED = 99, SELECT = 30;
	const int here = run(FIELD_MINOR), outside = zone->exits.count ? exit_from(here).room : 0;
	unsigned shown = 0;
	if (menu_style == PORTABLE) shown = portable_view(p, here);
	else for (auto &i : p.items) if (!i.only_portable && (i.shop || i.room != here)) shown |= 1u << (&i - p.items.first);
	if (!shown) return say(menu_style == PORTABLE && p.area == dorm.area ? T_TIRED : T_NOT_HERE);
	const bool will_you = p.area == mall.area || p.area == iwatodai.area || (p.area == dorm.area && here == 9);
	for (auto &i : p.items) {
		const int n = &i - p.items.first;
		const bool always = i.shop == &tartarus_shops[P_TELEPORTER];       // not before it works, in P3P too
		if (!(shown >> n & 1) || !(always || (hide_unreachable && menu_style == PORTABLE_PLUS))) continue;
		if (i.shop ? !open_now(*i.shop) : !reachable(i.room == TO_MAP ? outside : i.room)) shown &= ~(1u << n);
	}
	const int hidden = ~shown & ((1u << p.items.count) - 1);
	int title = -1;                                            // P3P has nothing at the top left
	if (menu_style == PORTABLE_PLUS) for (auto &q : zone->places) if (q.room == here) title = T_TITLES + (&q - zone->places.first);
	run(OPEN_MSG_WIN);
	run(MSG, (int)(menu_style == PORTABLE_PLUS ? T_WHERE_TO : will_you ? T_WILL_YOU : T_WANT_TO));
	run(0xB7, 0);
	if (title >= 0) show_title(title);
	run(SEL_CHK_PAD, 6, CANCELLED);
	if (menu_style == PORTABLE_PLUS && zone->exits.count) run(SEL_CHK_PAD, 8, SELECT);
	if (hidden) run(SET_MASK, hidden);
	int options = 1;                                           // Cancel
	for (unsigned bits = shown; bits; bits >>= 1) options += bits & 1;
	if (menu_style == PORTABLE) select_rows(options);          // P3P shows them all at once
	const int taken = run(SEL, (int)T_PORTABLE);
	if (title >= 0) { navi_close(); navi_clear(); }
	run(CLOSE_MSG_WIN);
	select_rows(4);
	print("[qt] portable: %d, hidden %x\n", taken, hidden);
	if (taken == SELECT) return go(outside, true);
	if (taken < 0 || taken >= p.items.count) return;
	const Item &i = p.items[taken];
	if (i.room == TO_MAP) go(outside, true);
	else go(i.room, false, i.shop);
}
static void menu()
{
	constexpr int CANCELLED = 99, SELECT = 30, START = 31;
	// The night in the school before the Dark Hour: no menu, as in P3P. Its short list at the entrance comes before that.
	if (zone->area == school.area && bit_is_on(3680) && !(run(FIELD_MINOR) == 2 && bit_is_on(3119))) return say(T_HURRY);
	if (menu_style != PLUS) if (const Portable *p = portable_of(*zone)) return portable_menu(*p);
	if (zone->one_room && zone->shops.count == 1) return go(zone->shops[0].room, false, &zone->shops[0]);      // nothing to choose
	if (!tutorial_seen) { run(MSG_HELP, (int)T_TUTORIAL); tutorial_seen = 1; }
	const int here = run(FIELD_MINOR);
	int hidden = 0, title = -1, option = 0;
	for (auto &p : zone->places) {
		if (p.room == here) title = T_TITLES + (&p - zone->places.first);
		if (!p.option) continue;
		if (p.room == here || (hide_unreachable && !reachable(p.room))) hidden |= 1 << option;
		option++;
	}
	const int first_shop = option;
	int closed = 0;                                          // one bit for each shop
	if (hide_unreachable) for (auto &s : zone->shops) if (!open_now(s)) closed |= 1 << (&s - zone->shops.first);
	const bool all_closed = zone->shops.count && closed == (1 << zone->shops.count) - 1;
	if (zone->shops_option) hidden |= all_closed << option++;
	else { hidden |= closed << option; option += zone->shops.count; }
	const int town_map = zone->exits.count ? option : -1, outside = zone->exits.count ? exit_from(here).room : 0;
	if (town_map >= 0 && hide_unreachable && !reachable(outside)) hidden |= 1 << town_map;
	run(OPEN_MSG_WIN);
	run(MSG, (int)T_WHERE_TO);
	run(0xB7, 0);
	if (title >= 0) show_title(title);
	run(SEL_CHK_PAD, 6, CANCELLED);                          // Circle closes it
	run(SEL_CHK_PAD, 8, SELECT);
	if (!zone->shops.count || zone->shops_option) run(SEL_CHK_PAD, 11, START);
	if (hidden) run(SET_MASK, hidden);
	int taken = run(SEL, (int)T_MENU);
	const Shop *shop = nullptr;
	if (!zone->shops_option) { if (taken >= first_shop && taken < first_shop + zone->shops.count) shop = &zone->shops[taken - first_shop]; }
	else if ((taken == first_shop || taken == START) && !all_closed) {
		taken = 0;
		if (zone->shops.count > 1) {                           // one is enough to go there at once
			run(SEL_CHK_PAD, 6, CANCELLED);
			if (closed) run(SET_MASK, closed);
			taken = run(SEL, (int)T_SHOPS);
		}
		if (taken < zone->shops.count) shop = &zone->shops[taken];
		taken = CANCELLED;
	}
	if (title >= 0) { navi_close(); navi_clear(); }
	run(CLOSE_MSG_WIN);
	print("[qt] option %d, hidden %x\n", taken, hidden);
	if (shop) return go(shop->room, false, shop);
	if (taken == START) return say(T_NO_SHOPS);
	if (taken == town_map || taken == SELECT) return zone->exits.count ? go(outside, true) : say(T_NOT_HERE);
	option = 0;
	for (auto &p : zone->places) if (p.option && option++ == taken) return go(p.room);
}

// On the town map: which room of the place that was picked? The map's list is gone for good once a place was picked, so
// to cancel is to open the map again, with the player where they were.
constexpr int TOWN_MAP_AREA = 1;
IRXME_FUNCTION(int, is_running, 0x00195460, u32);
static struct { u32 file; int size, procedure, room; } picked;      // room: where the map's script goes
// The area's script isn't in memory on the map, but it is in the file of each room. So we load the one where one arrives, like
// the game does, and ask its doors. The answer is one bit for each option that can't be reached.
IRXME_FUNCTION(u32, load_file, 0x00100D80, const char *, int);
IRXME_FUNCTION(int, is_loaded, 0x001016B0, u32);
IRXME_FUNCTION(int, free_file, 0x00100EC0, u32);
static struct { u32 handle; int frames; } room_file;
static void load_room(int room)
{
	const int a = zone->area;
	const char name[] = { 'f', 'i', 'e', 'l', 'd', '/', 'p', 'a', 'c', 'k', '/', 'f', '0', char('0' + a / 10), char('0' + a % 10), '_', '0', char('0' + room / 10), char('0' + room % 10), '.', 'p', 'a', 'c', 0 };
	room_file.handle = load_file(name, 0);
	room_file.frames = 0;
}
static u32 script_in_file()                                 // waits for the file. 0: no script
{
	const u32 file = room_file.handle;
	const int a = zone->area;
	while (!is_loaded(file)) { if (room_file.frames++ >= 600) return 0; wait(); }
	const u32 data = IRXME_VARIABLE(u32, file + 272), size = IRXME_VARIABLE(u32, file + 280);
	// Each file in it: 252 bytes for the name, its size, and itself, filled up to 64 bytes
	for (u32 at = 0; at + 256 < size && IRXME_VARIABLE(u8, data + at); at += 256 + ((IRXME_VARIABLE(u32, data + at + 252) + 63) & ~63)) {
		const char *first = first_name(data + at + 256);
		if (starts(first, "f0") && first[2] == '0' + a / 10 && first[3] == '0' + a % 10) return data + at + 256;
	}
	return 0;
}
static struct { int list[24], count; } map_rooms;            // of the options there
static int hidden_on_map(int arrival)
{
	const u32 script = script_in_file(), before = area;
	if (!script) return 0;
	area = script;
	int hidden = 0;
	for (int i = 0; i < map_rooms.count; i++) hidden |= !reachable(map_rooms.list[i], arrival) << i;
	area = before;
	n_bits = 0;
	return hidden;
}

// The map's own script does everything as always, but the room it loads in the end is the one we want.
static struct { int area, room, entry; } instead = { 0, -1, 0 };
static int (*call_field)();
static int my_call_field()
{
	Script *s = IRXME_VARIABLE(Script *, CURRENT);
	if (instead.room >= 0 && s->depth >= 3 && s->value[s->depth - 1] == instead.area) {      // the last one is the area, then room and entry
		s->value[s->depth - 2] = instead.room;
		s->value[s->depth - 3] = instead.entry;
	}
	instead.room = -1;
	return call_field();
}
static bool straight_to(int goal, int arrival)
{
	const u32 script = script_in_file(), before = area;
	if (!script) return false;
	area = script;
	room_now = arrival;
	n_bits = n_kept = 0;
	bool found = false;
	int entry = 0;
	if (!speaks_on_entering(arrival)) {                        // else one has to get off there
		entry = walk(goal);
		found = way.state != way.NONE || room_now == goal;
	}
	area = before;
	print("[qt] map: straight to %d, %d, %d\n", found, room_now, entry);
	if (!found) return false;
	for (int i = 0; i < n_kept; i++) run(bits[i].on ? BIT_ON : BIT_OFF, (int)bits[i].bit);
	auto &f = IRXME_VARIABLE(int (*)(), FUNCTIONS + 8 * CALL_FIELD);
	if (f != my_call_field) { call_field = f; f = my_call_field; }
	instead.area = zone->area; instead.room = room_now; instead.entry = entry;
	return true;
}
static void map_menu()
{
	constexpr int CANCELLED = 99;
	const auto map = picked;
	picked.file = 0;
	instead.room = -1;
	const Portable *const portable = menu_style == PLUS ? nullptr : portable_of(*zone);
	map_rooms.count = 0;
	if (portable) { for (auto &i : portable->items) if (is_room(i)) map_rooms.list[map_rooms.count++] = i.room; }
	else for (auto &p : zone->places) if (p.option) map_rooms.list[map_rooms.count++] = p.room;
	load_room(map.room);                                       // goes on while one chooses
	const int hidden = hide_unreachable ? hidden_on_map(map.room) : 0;
	run(OPEN_MSG_WIN);
	run(MSG, (int)T_WHERE_TO);
	run(0xB7, 0);
	show_title(T_ZONE);
	run(SEL_CHK_PAD, 6, CANCELLED);
	if (hidden) run(SET_MASK, hidden);
	const int taken = run(SEL, (int)(portable ? T_PORTABLE_ROOMS : T_ROOMS));
	navi_close();
	navi_clear();
	run(CLOSE_MSG_WIN);
	const int goal = taken >= 0 && taken < map_rooms.count ? map_rooms.list[taken] : -1;
	print("[qt] map: %d, to room %d over %d, hidden %x\n", taken, goal, map.room, hidden);
	way.state = way.NONE;
	const bool straight = goal >= 0 && goal != map.room && straight_to(goal, map.room);
	free_file(room_file.handle);
	if (goal < 0) {
		struct Task { int _[15]; const signed char *data; };
		const int here = IRXME_VARIABLE(const Task *, 0x007CE6A4)->data[60];
		run(FADE, 1, 0);
		run(FADE_SYNC);
		run(CALL_MAP, here);
		run(0xBE);                                             // the map may close
		return;
	}
	if (goal != map.room && !straight) {          // arrive as usual, and go on from there
		watch_scenes();
		way.area = zone->area; way.goal = goal; way.map = false; way.shop = nullptr; way.to = map.room; way.door = nullptr; way.quiet = 0;
		way.day = IRXME_VARIABLE(s16, TODAY);
		way.scene = false;
		way.state = way.ASKED;
	}
	const u32 script = start_copy(10, map.file, map.size, map.procedure);
	while (is_running(script)) wait();
}

#ifdef QT_TEST
IRXME_SHARED(u32, jump);                                   // tests write a place here: area << 8 | room
#endif

// ---- in between ----------------------------------------------------------------------------------
extern "C" void flow_begins()
{
#ifdef QT_TEST
	if (jump) { const u32 to = jump; jump = 0; run(FADE, 2, 0); run(FADE_SYNC); run(CALL_FIELD, (int)(to >> 8), (int)(to & 255), 0, 0); } else
#endif
	if (picked.file) map_menu();
	else if (way.state == way.THROUGH) { way.state = way.NONE; if (way.to != way.goal || way.map || way.shop) go(way.goal, way.map, way.shop); }
	else if (way.state == way.STAYED) way.state = way.NONE;
	else if (way.state == way.NOBODY) { way.state = way.NONE; say(T_NOBODY); }
	else menu();
	finished = true;
	for (;;) wait();
}
static int step()                                            // the function QT_STEP() of our script
{
	Script *s = IRXME_VARIABLE(Script *, CURRENT);
	if (s != owner) {
		owner = s;
		finished = false;
		our_side = stack_end - 256;
		for (int i = 0; i < 56; i++) reinterpret_cast<u32 *>(our_side)[i] = 0;
		reinterpret_cast<u32 *>(our_side)[36] = reinterpret_cast<u32>(flow_begins);
		u32 gp; asm("move %0, $gp" : "=r"(gp));
		reinterpret_cast<u32 *>(our_side)[40] = gp;
	}
	switch_to(&game_side, our_side);
	IRXME_VARIABLE(Script *, CURRENT) = s;
	if (!finished) return 0;
	owner = nullptr;
	return 1;
}
static unsigned char *texts_here()                           // nullptr: not a place we know
{
	const int now = IRXME_VARIABLE(int, AREA);
	for (auto &k : known.list) if (k.zone->area == now) {
		const char *name = first_name(area);                    // its script has to be there: "f007_001_init"
		if (!starts(name, "f0") || name[2] != '0' + now / 10 || name[3] != '0' + now % 10) return nullptr;
		if (k.zone->one_room) {
			bool listed = false;
			for (auto &p : k.zone->places) listed |= p.room == IRXME_VARIABLE(int, ROOM);
			if (!listed) return nullptr;
		}
		zone = k.zone;
		return k.texts;
	}
	return nullptr;
}
IRXME_EXPORT u32 my_start_script(int priority, u32 file, int procedure)
{
	if (file != area && starts(first_name(file), "f0")) { area = file; print("[qt] area script %x: %s\n", file, first_name(file)); }
#ifdef QT_TEST
	if (jump && file == IRXME_VARIABLE(u32, FIELD_SCRIPT)) return start_script(priority, reinterpret_cast<u32>(texts<dorm>.data), 0);
#endif
	unsigned char *const ours = file == IRXME_VARIABLE(u32, FIELD_SCRIPT) && procedure == 2 ? texts_here() : nullptr;
	if (ours) {
		const int room = IRXME_VARIABLE(int, ROOM);
		const Field &field = *reinterpret_cast<const Field *>(FIELD);
		if (way.area != zone->area) way.state = way.NONE;
		if (way.state == way.AT_DOOR && room == way.room && way.to == SHOP) {
			const Use use = use_of(*way.shop);
			print("[qt] shop: %s is %d in %x, area %x %d, people %x %d\n", way.door, use.procedure, use.file, field.area, field.area_size, field.script, field.script_size);
			if (use.procedure >= 0) stand_at(*way.shop);
			way.state = use.procedure < 0 ? way.NOBODY : way.NONE;
			return use.procedure < 0 ? start_script(priority, reinterpret_cast<u32>(ours), 0) : start_copy(priority, use.file, way.shop->person() ? field.script_size : field.area_size, use.procedure);
		}
		if (way.state == way.AT_DOOR && room == way.room) {
			way.state = way.to == MAP ? way.NONE : way.ASKED; way.quiet = 0;             // nothing comes after the map
			print("[qt] at the door: %s\n", way.door);
			return start_copy(priority, area, field.area_size, procedure_of(way.door));
		}
		// The player is in control again after the door had its say. In the next room: go on. Still here: it was a no.
		// After a scene or on another day one doesn't want to go on.
		if (way.state != way.NONE) {
			const bool over = way.scene || way.day != IRXME_VARIABLE(s16, TODAY);
			print("[qt] in control again in %d, scene %d, same day %d\n", room, way.scene, way.day == IRXME_VARIABLE(s16, TODAY));
			way.state = way.state == way.ASKED && room == way.to && !over ? way.THROUGH : way.STAYED;
		}
		return start_script(priority, reinterpret_cast<u32>(ours), 0);
	}
	return start_script(priority, file, procedure);
}
// The town map starts the script of the place one picks.
IRXME_EXPORT u32 my_start_copy(int priority, u32 file, int size, int procedure)
{
	if (procedure > 0 && menu_style != PORTABLE && same(first_name(file), "init_lmap")) {      // P3P goes straight to the entrance
		const char *name = reinterpret_cast<const Named *>(file + reinterpret_cast<u32 *>(file + 32)[3])[procedure].name;
		for (auto &k : known.list) if (k.zone->map_script && same(name, k.zone->map_script) && !(k.zone->straight_in && bit_is_on(k.zone->straight_in))) {
			const u32 before = area;
			area = file;
			zone = k.zone;
			n_bits = 0;
			const Result r = door_check(procedure);
			area = before;
			n_bits = 0;
			print("[qt] map: %s says %d, %d %d %d\n", name, r.answer, r.area, r.room, r.entry);
			if (r.answer != OPEN || r.area != k.zone->area) break;
			picked.file = file; picked.size = size; picked.procedure = procedure; picked.room = r.room;
			return start_script(priority, reinterpret_cast<u32>(k.texts), 0);
		}
	}
	return start_copy(priority, file, size, procedure);
}
// The field only starts its script for Square when the player is in control, and makes everybody stand still then.
// So that is what we wait for: we press it for them.
IRXME_EXPORT void my_read_pads()
{
	read_pads();
	if (way.state != way.AT_DOOR && way.state != way.ASKED) return;
	if (way.state == way.AT_DOOR && way.to == SHOP && !IRXME_VARIABLE(u32, SCRIPTS) && IRXME_VARIABLE(int, AREA) == way.area && IRXME_VARIABLE(int, ROOM) == way.room)
		stand_at(*way.shop);                                   // from the start, so that nobody sees the player jump there
	if (IRXME_VARIABLE(u32, SCRIPTS)) { way.quiet = 0; return; }              // the door is talking, or a scene is running
	const int now = IRXME_VARIABLE(int, AREA);                             // none while the game turns day into night
	if (++way.quiet > 1800 || (now != way.area && now > 0 && now < 255 && now != TOWN_MAP_AREA && way.quiet > 30)) way.state = way.NONE;      // something else happened
	else if (now == way.area && way.quiet > 5 && way.quiet % 4 == 0) IRXME_VARIABLE(u16, PRESSED) |= SQUARE;
}

// The script function we use, one that the game doesn't have.
IRXME_REPLACE(007b9428, int (*)(), step);
IRXME_REPLACE(007b942c, int, 0);
