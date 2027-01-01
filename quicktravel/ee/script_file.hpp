// Makes a script file of the game (.bf) while the plugin is compiled: one procedure that calls one function, and texts.
// The game loads it like one of its own, so it draws the messages and menus.
//
// The layout is what AtlusScriptCompiler writes for the same script. All numbers are little endian.
#pragma once

namespace script_file {
// What the game understands within a text. F1 to FF: a function, the low digit is the number of words that follow.
// Each byte of an argument is one higher than its value, because 0 would end the text.
#define TEXT_BOX    "\xF2\x08\xFF\xFF\xF1\x3F"      // the usual start of a message: colour, no portrait
#define TEXT_OPTION "\xF2\x05\xFF\xFF\xF1\x3F"      // the usual start of a menu's options, except the last
#define TEXT_WAIT   "\n\xF1\x04"                    // waits for a button
#define TEXT_TITLE  "\n\xF2\x15\x10\x28"            // the small window at the top: stays

struct Text { const char *before = "", *one = "", *middle = "", *two = "", *after = ""; };
constexpr int MOST = 24;                            // options of a menu
struct Message {
	const char *name;
	int options;                                // of a menu. 0: a message
	Text text[MOST];                            // the options, or the pages of the message
	int pages = 1;
	bool help = false;                          // in the big box that the game uses for explanations
	const char *speaker = nullptr;              // who says it. Only one name in a file
};

void the_file_is_larger_than_SIZE();                // no constant expression, so the compiler complains

template <int SIZE> struct File {
	alignas(64) unsigned char data[SIZE];
	int size = 0;

	constexpr void byte(int v) { if (size == SIZE) the_file_is_larger_than_SIZE(); data[size++] = static_cast<unsigned char>(v); }
	constexpr void half(int v) { byte(v); byte(v >> 8); }
	constexpr void word(unsigned v) { half(v & 0xFFFF); half(v >> 16); }
	constexpr void put(int at, unsigned v) { for (int i = 0; i < 4; i++) data[at + i] = static_cast<unsigned char>(v >> 8 * i); }
	constexpr void align() { while (size % 4) byte(0); }
	constexpr int string(const char *s) { int n = 0; for (; *s; n++) byte(*s++); return n; }
	constexpr void name(const char *s) { for (int n = string(s); n < 24; n++) byte(0); }
	constexpr void text(const Text &t, bool help)
	{
		string(t.before);
		constexpr int BOX[] = { 0xF3, 0x42, 0, 0, 0, 0, 0xF3, 0x43, 0, 0, 1, 1 };
		if (help) for (int b : BOX) byte(b);
		string(t.one); string(t.middle); string(t.two); string(t.after);
	}

	template <int N> constexpr File(int function, const Message (&messages)[N]) : data{}
	{
		// Header, then five sections: {kind, size of an item, count, offset}
		word(0); word(0); string("FLW0"); word(0); word(5); word(0); word(0); word(0);
		constexpr int MESSAGES = 0x9C, STRINGS = 240;
		word(0); word(32); word(1); word(0x70);          // procedures
		word(1); word(32); word(0); word(0x90);          // labels
		word(2); word(4);  word(3); word(0x90);          // instructions
		word(3); word(1);  word(0); word(MESSAGES);
		word(4); word(1);  word(STRINGS); word(0);
		name("quick_travel"); word(0); word(0);
		word(0x07); word(function << 16 | 0x08); word(0x09);     // PROC, COMM function, END

		// Messages: a header, a table of all messages, each message. Offsets count from the table.
		constexpr int TABLE = MESSAGES + 32;
		int pointers[N * (MOST + 1) + 2]{}, count = 0;    // where offsets are: the game turns them into addresses
		word(7); word(0); string("MSG1"); word(0); word(0); word(0); word(N); word(0x20000);
		for (auto &m : messages) { word(m.options ? 1 : 0); pointers[count++] = size - TABLE; word(0); }
		pointers[count++] = size - TABLE; word(0); word(0); word(0); word(0);      // names of speakers
		for (int i = 0; i < N; i++) {
			const Message &m = messages[i];
			const int texts = m.options ? m.options : m.pages;
			put(TABLE + 8 * i + 4, size - TABLE);
			name(m.name);
			if (m.options) { half(0); half(m.options); word(0); } else { half(m.pages); half(m.speaker ? 0 : 0xFFFF); }
			const int offsets = size;
			for (int t = 0; t < texts; t++) { pointers[count++] = size - TABLE; word(0); }
			const int bytes = size;
			word(0);
			for (int t = 0; t < texts; t++) { 
				put(offsets + 4 * t, size - TABLE);
				text(m.text[t], m.help);
				if (m.options) byte(0);
			}
			byte(0);
			put(bytes, size - bytes - 4);
			align();
		}
		put(TABLE + 8 * N, size - TABLE);
		for (auto &m : messages) if (m.speaker) {
			put(TABLE + 8 * N + 4, 1);
			pointers[count++] = size - TABLE;
			word(size + 4 - TABLE);
			string(m.speaker); byte(0);
			align();
			break;
		}

		// The list of those offsets as distances: one byte, or two for a long one, or a row of neighbours
		const int list = size;
		for (int i = 0, last = 0; i < count; ) {
			int row = 0;
			while (i + row < count && pointers[i + row] - (row ? pointers[i + row - 1] : last) == 4) row++;
			if (i && row > 1) {
				if (row > 33) row = 33;
				byte((row - 2) << 3 | 7);
				i += row;
				last = pointers[i - 1];
				continue;
			}
			const int step = (pointers[i] - last) / 2;
			if (step < 0x100) byte(step); else { byte((step & 0xFF) | 1); byte(step >> 8); }
			last = pointers[i++];
		}
		put(MESSAGES + 4, size - MESSAGES);
		put(MESSAGES + 16, list - MESSAGES);
		put(MESSAGES + 20, size - list);
		put(0x20 + 3 * 16 + 8, size - MESSAGES);
		put(0x20 + 4 * 16 + 12, size);
		put(4, size);
		for (int i = 0; i < STRINGS; i++) byte(0);
	}
};
}
