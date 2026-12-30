// Compares script_file.hpp with a file that AtlusScriptCompiler made: script_file REFERENCE.bf
#include "../ee/script_file.hpp"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
using namespace script_file;
#define D "  Iwatodai Dorm\n"
static constexpr Message messages[] = {
	{ "Choose", 0, { { TEXT_BOX, "> Where would you like to go?" } } },
	{ "No_QT", 0, { { TEXT_BOX, "You can't Quick Travel here.", TEXT_WAIT } } },
	{ "Same", 0, { { TEXT_BOX, "> You are already there.", TEXT_WAIT } } },
	{ "No_Facilities", 0, { { TEXT_BOX, "> There are no facilities in this location.", TEXT_WAIT } } },
	{ "QT_TUTORIAL", 0, { { TEXT_BOX, "You can press Select to open the Map.\n(Only when the QT menu is open.)", TEXT_WAIT },
	                      { TEXT_BOX, "You can press Start to open the Shops Menu.\n(Only when the QT menu is open.)", TEXT_WAIT } }, 2, true },
	{ "Dorm", 9, { { TEXT_OPTION, "Your Room" }, { TEXT_OPTION, "Dorm Entrance" }, { TEXT_OPTION, "1st Floor, Lounge" }, { TEXT_OPTION, "2nd Floor, Hallway" },
	               { TEXT_OPTION, "3rd Floor, Hallway" }, { TEXT_OPTION, "4th Floor, Hallway" }, { TEXT_OPTION, "Meeting Room" }, { TEXT_OPTION, "Town Map" }, { TEXT_BOX, "Cancel" } } },
	{ "SELDormEntrance", 3, { { TEXT_OPTION, "1st Floor, Lounge" }, { TEXT_OPTION, "Town Map" }, { TEXT_BOX, "Cancel" } } },
	{ "DormRoom", 0, { { TEXT_BOX, D, "Your Room", TEXT_TITLE } } },
	{ "DormEntrance", 0, { { TEXT_BOX, D, "Outside", TEXT_TITLE } } },
	{ "DormLobby", 0, { { TEXT_BOX, D, "Lounge", TEXT_TITLE } } },
};
int main(int count, char **args)
{
	static constexpr File<4096> made(0x2F, messages);
	std::ifstream in(count > 1 ? args[1] : "", std::ios::binary);
	const std::string wanted{ std::istreambuf_iterator<char>(in), {} };
	const std::string ours(reinterpret_cast<const char *>(made.data), made.size);
	std::printf("%zu bytes wanted, %zu made\n", wanted.size(), ours.size());
	int wrong = wanted.size() != ours.size();
	for (std::size_t i = 0; i < wanted.size() && i < ours.size() && wrong < 10; i++)
		if (wanted[i] != ours[i]) { std::printf("%zx: %02x instead of %02x\n", i, ours[i] & 255, wanted[i] & 255); wrong++; }
	std::puts(wrong ? "different" : "identical");
	return wrong != 0;
}
