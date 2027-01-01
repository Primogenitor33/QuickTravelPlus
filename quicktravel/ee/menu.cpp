// Quick Travel+ without replaced script files. First step: the dorm.
//
// How it works: when Square is pressed in a place we know, the game starts the script "field_order_party". A tiny
// script of ours takes its place (texts, below). It calls one function: step(). That runs the menu, waiting where a
// script would wait, and calls the game's own script functions.
//
// Whether you may go somewhere is decided by the game. Every door has a script, the script of the area is in memory
// anyway. For a way with several doors we read each one's script without running it (door_check). A door that would
// just let you through is passed in the background. At the first one that has something to say you get off: we take
// you to that door, and the game runs its script there as if you had walked up to it. If it lets you
// through after a question, the way goes on.
#include <irxme_ee.hpp>
#include "places.hpp"
#include "script_file.hpp"
#include "routes_dorm.hpp"
#include "p3settings.hpp"
using namespace irxme;

IRXME_EE_ADDRESS(0x00A60000)                                 // where quicktravel.irx has always been

IRXME_SHARED(u32, stack_end);                                // from main.cpp: memory for our own stack

// Kept for each playthrough by modsettings.irx, which shows them under Config in the game, except the hidden one.
static int hide_unreachable = 0, tutorial_seen = 0;
P3_SETTINGS("quicktravel", "Quick Travel+", nullptr, nullptr,
	p3s::toggle("hide_unreachable", "Hide Unreachable Places", "Only list places you can get to right now.", hide_unreachable, 0),
	p3s::hidden("tutorial_seen", tutorial_seen, 0, 0, 1));

// ---- the game --------------------------------------------------------------------------------
constexpr u32 PRESSED      = 0x007E09BE;           // u16, the first controller
constexpr u32 FIELD_SCRIPT = 0x007CE228;           // the file FIELD.BF
constexpr u32 CURRENT      = 0x007CE5A8;           // the script whose function is running
constexpr u32 FUNCTIONS    = 0x007B92B0;           // {function, number of parameters} for each script function
constexpr u32 SCRIPTS      = 0x007CE580;           // the first of all running scripts
constexpr u32 SQUARE = 0x80;
constexpr int STEP = 0x2F;                         // a number the game doesn't use
enum : int { MSG, OPEN_MSG_WIN, CLOSE_MSG_WIN, SEL, SET_MASK = 6, BIT_CHK, BIT_ON, BIT_OFF, WAIT = 0x0C, FADE = 0x0E,
	CALL_FIELD = 0x21, FIELD_MAJOR, FIELD_MINOR, MSG_HELP = 0x26, SEL_CHK_PAD = 0x28, CALL_MAP = 0x77, FADE_SYNC = 0x7F, MONTH, DAY, WEEKDAY, TIME_OF_DAY,
	TIME_SPAN, DOOR_MOVES = 0x89, SAVE_PLACE = 0xBC, PLACE_1 = 0xBE, PLACE_2 = 0xBF, SOUND = 0x168 };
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
IRXME_ORIGINAL(void, read_pads);

// ---- texts ------------------------------------------------------------------------------------
enum : int { T_WHERE_TO, T_NOT_HERE, T_NO_SHOPS, T_TUTORIAL, T_MENU, T_TITLES };       // T_TITLES: one for each place, in their order
constexpr const Zone &zone = dorm;
struct Texts { script_file::Message list[T_TITLES + zone.count]{}; };
static consteval int options() { int n = 2; for (int i = 0; i < zone.count; i++) n += zone.places[i].option != nullptr; return n; }
static consteval Texts all_texts()
{
	Texts t;
	t.list[T_WHERE_TO] = { "where_to", 0, { { TEXT_BOX, WHERE_TO } } };
	t.list[T_NOT_HERE] = { "not_here", 0, { { TEXT_BOX, NOT_HERE, TEXT_WAIT } } };
	t.list[T_NO_SHOPS] = { "no_shops", 0, { { TEXT_BOX, NO_SHOPS, TEXT_WAIT } } };
	t.list[T_TUTORIAL] = { "tutorial", 0, { { TEXT_BOX, TUTORIAL[0], TEXT_WAIT }, { TEXT_BOX, TUTORIAL[1], TEXT_WAIT } }, 2, true };
	script_file::Message &menu = t.list[T_MENU];
	menu = { "menu", options(), {} };
	int n = 0;
	for (int i = 0; i < zone.count; i++) {
		if (zone.places[i].option) menu.text[n++] = { TEXT_OPTION, zone.places[i].option };
		t.list[T_TITLES + i] = { "title", 0, { { TEXT_BOX "  ", zone.name, "\n", zone.places[i].title, TEXT_TITLE } } };
	}
	menu.text[n++] = { TEXT_OPTION, TOWN_MAP };
	menu.text[n++] = { TEXT_BOX, CANCEL };
	return t;
}
static constinit script_file::File<4096> texts(STEP, all_texts().list);      // the game writes addresses into it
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
constexpr int MAP = -1;                                     // as the area of a Result: room is the number of the town map then
struct Result { Answer answer; int area, room, entry; };
static struct { short bit, on; } bits[64];                   // changed on the way, not yet in the game
static int n_bits, n_kept;
static int room_now;                                         // the one we imagine to be in
static int numbers[256];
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
			case FIELD_MINOR: returned = room_now; break;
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
			case FIELD_MAJOR: case MONTH: case DAY: case WEEKDAY: case TIME_OF_DAY: case TIME_SPAN: case 0x8A: case 0xC1: case 0xC9: case 0xD1: case 0xD4:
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
constexpr int HERE = zone.area;
static int procedure_of(const char *name)
{
	const u32 *part = reinterpret_cast<u32 *>(area + 32);
	const Named *p = reinterpret_cast<Named *>(area + part[3]);
	for (u32 i = 0; i < part[2]; i++) if (same(p[i].name, name)) return i;
	return -1;
}
// The room after "from" on the shortest way to "to", or -1.
static u8 elsewhere[sizeof(doors) / sizeof(*doors)];       // doors that lead somewhere else at the moment
static int next_room(int from, int to)
{
	static s8 distance[32];
	for (s8 &d : distance) d = 99;
	distance[to] = 0;
	for (bool more = true; more; ) {
		more = false;
		for (auto &d : doors) if (!elsewhere[&d - doors] && d.to_area == HERE && d.from < 32 && d.to < 32 && distance[d.to] + 1 < distance[d.from]) { distance[d.from] = distance[d.to] + 1; more = true; }
	}
	int best = -1;
	for (auto &d : doors) if (!elsewhere[&d - doors] && d.from == from && d.to_area == HERE && distance[d.to] < 99 && (best < 0 || distance[d.to] < distance[best])) best = d.to;
	return best;
}
// Could one get there, if one gives the right answers?
static bool reachable(int goal)
{
	const int here = IRXME_VARIABLE(int, 0x0095AFC4);
	room_now = here;
	n_bits = 0;
	for (u8 &e : elsewhere) e = 0;
	while (room_now != goal) {
		const int next = next_room(room_now, goal);
		if (next < 0) return false;
		bool through = false;
		for (auto &d : doors) if (!through && d.from == room_now && d.to_area == HERE && d.to == next && !elsewhere[&d - doors]) {
			const int p = procedure_of(d.script), before = n_bits;
			for (int answers = 0; p >= 0 && answers < 4 && !through; answers++) {
				n_bits = before;
				const Result r = door_check(p, true, answers);
				if (r.answer == SPEAKS) return true;
				through = r.answer == OPEN && r.area == HERE && r.room == next;
			}
			if (!through) { n_bits = before; elsewhere[&d - doors] = 1; }
		}
		if (through) room_now = next;
	}
	return true;
}
static struct { int goal, room, to; bool map; const char *door; enum { NONE, AT_DOOR, ASKED, THROUGH, STAYED } state; int quiet; } way;

// map: from there on to the town map.
static void go(int goal, bool map = false)
{
	room_now = run(FIELD_MINOR);
	const int start = room_now;
	int entry = 0;
	n_bits = n_kept = 0;
	way.state = way.NONE;
	for (u8 &e : elsewhere) e = 0;
	while (room_now != goal) {
		const int next = next_room(room_now, goal);
		const Door *found = nullptr, *speaks = nullptr;
		Result r{};
		if (next < 0) { print("[qt] no way from %d to %d\n", room_now, goal); break; }
		for (auto &d : doors) if (d.from == room_now && d.to_area == HERE && d.to == next && !elsewhere[&d - doors]) {
			const int p = procedure_of(d.script);
			if (p < 0) { print("[qt] no script %s\n", d.script); elsewhere[&d - doors] = 1; continue; }
			const int before = n_bits;
			r = door_check(p);
			print("[qt] %d to %d: %s says %d, %d %d %d\n", d.from, d.to, d.script, r.answer, r.area, r.room, r.entry);
			if (r.answer == OPEN && r.area == HERE && r.room == next) { found = &d; break; }
			n_bits = before;
			if (r.answer == OPEN) elsewhere[&d - doors] = 1; else if (!speaks) speaks = &d;
		}
		if (!found) {
			if (!speaks) continue;                         // look for another way
			way.goal = goal; way.map = map; way.room = room_now; way.to = next; way.door = speaks->script; way.quiet = 0;
			way.state = way.AT_DOOR;
			// The place at this door is where one arrives when coming through it from the other side.
			for (auto &d : doors) if (d.from == next && d.to_area == HERE && d.to == room_now) { entry = d.entry; break; }
			break;
		}
		n_kept = n_bits;
		room_now = next; entry = r.entry;
	}
	if (way.state != way.AT_DOOR && room_now != goal) return;
	if (way.state != way.AT_DOOR && map) {
		const int p = procedure_of(zone.to_map);
		if (p < 0) { print("[qt] no script %s\n", zone.to_map); return; }
		const Result out = door_check(p);
		print("[qt] map: %s says %d, %d %d\n", zone.to_map, out.answer, out.area, out.room);
		if (out.answer == OPEN && out.area == MAP) {
			for (int i = 0; i < n_bits; i++) run(bits[i].on ? BIT_ON : BIT_OFF, (int)bits[i].bit);
			run(FADE, 1, 0);
			run(FADE_SYNC);
			run(CALL_MAP, out.room);
			return;
		}
		if (out.answer == BLOCKED) return;
		way.goal = goal; way.map = false; way.room = goal; way.to = MAP; way.door = zone.to_map; way.quiet = 0;
		way.state = way.AT_DOOR;
	}
	for (int i = 0; i < n_kept; i++) run(bits[i].on ? BIT_ON : BIT_OFF, (int)bits[i].bit);
	if (room_now == start) return;                           // the door is in this room: it speaks as soon as we let go
	run(FADE, 2, 0);
	run(FADE_SYNC);
	run(CALL_FIELD, HERE, room_now, entry, 0);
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
static void menu()
{
	constexpr int CANCELLED = 99, SELECT = 30, START = 31;
	if (!tutorial_seen) { run(MSG_HELP, (int)T_TUTORIAL); tutorial_seen = 1; }
	const int here = run(FIELD_MINOR);
	int hidden = 0, title = -1, option = 0;
	for (int i = 0; i < zone.count; i++) {
		const Place &p = zone.places[i];
		if (p.room == here) title = T_TITLES + i;
		if (!p.option) continue;
		if (p.room == here || (hide_unreachable && !reachable(p.room))) hidden |= 1 << option;
		option++;
	}
	const int town_map = option;
	if (hide_unreachable && !(zone.to_map && reachable(zone.outside))) hidden |= 1 << town_map;
	run(OPEN_MSG_WIN);
	run(MSG, (int)T_WHERE_TO);
	run(0xB7, 0);
	if (title >= 0) show_title(title);
	run(SEL_CHK_PAD, 6, CANCELLED);                          // Circle closes it
	run(SEL_CHK_PAD, 8, SELECT);
	run(SEL_CHK_PAD, 11, START);
	if (hidden) run(SET_MASK, hidden);
	const int taken = run(SEL, (int)T_MENU);
	if (title >= 0) { navi_close(); navi_clear(); }
	run(CLOSE_MSG_WIN);
	print("[qt] option %d, hidden %x\n", taken, hidden);
	if (taken == START) return say(T_NO_SHOPS);
	if (taken == town_map || taken == SELECT) return zone.to_map ? go(zone.outside, true) : say(T_NOT_HERE);
	option = 0;
	for (int i = 0; i < zone.count; i++) if (zone.places[i].option && option++ == taken) return go(zone.places[i].room);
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
	if (way.state == way.THROUGH) { way.state = way.NONE; if (way.to != way.goal || way.map) go(way.goal, way.map); }
	else if (way.state == way.STAYED) way.state = way.NONE;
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
IRXME_EXPORT u32 my_start_script(int priority, u32 file, int procedure)
{
	if (file != area && starts(first_name(file), "f0")) { area = file; print("[qt] area script %x: %s\n", file, first_name(file)); }
#ifdef QT_TEST
	if (jump && file == IRXME_VARIABLE(u32, FIELD_SCRIPT)) return start_script(priority, reinterpret_cast<u32>(texts.data), 0);
#endif
	if (file == IRXME_VARIABLE(u32, FIELD_SCRIPT) && procedure == 2 && IRXME_VARIABLE(int, 0x0095AFC0) == HERE && starts(first_name(area), "f007")) {
		const int room = IRXME_VARIABLE(int, 0x0095AFC4);
		if (way.state == way.AT_DOOR && room == way.room) {
			way.state = way.to == MAP ? way.NONE : way.ASKED; way.quiet = 0;             // nothing comes after the map
			print("[qt] at the door: %s\n", way.door);
			return start_script(priority, area, procedure_of(way.door));
		}
		// The player is in control again after the door had its say. In the next room: go on. Still here: it was a no.
		if (way.state != way.NONE) way.state = way.state == way.ASKED && room == way.to ? way.THROUGH : way.STAYED;
		return start_script(priority, reinterpret_cast<u32>(texts.data), 0);
	}
	return start_script(priority, file, procedure);
}
// The field only starts its script for Square when the player is in control, and makes everybody stand still then.
// So that is what we wait for: we press it for them.
IRXME_EXPORT void my_read_pads()
{
	read_pads();
	if (way.state != way.AT_DOOR && way.state != way.ASKED) return;
	if (IRXME_VARIABLE(u32, SCRIPTS)) { way.quiet = 0; return; }              // the door is talking, or a scene is running
	if (++way.quiet > 1800) way.state = way.NONE;                            // something else happened
	else if (way.quiet > 5 && way.quiet % 4 == 0) IRXME_VARIABLE(u16, PRESSED) |= SQUARE;
}

// The script function we use, one that the game doesn't have.
IRXME_REPLACE(007b9428, int (*)(), step);
IRXME_REPLACE(007b942c, int, 0);
