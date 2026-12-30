// Quick Travel+ for Persona 3 FES. Puts the code of the ee folder into main RAM and unloads itself.
//
// plugins.txt:   p3toml.irx           reads the settings; without it the defaults are used
//                quicktravel.irx
#include <irxme.hpp>
#include <ee.hpp>
using namespace irxme;

// From p3toml.irx (p3toml.h). We look for it ourselves, because a module that imports from a missing one can't be loaded.
struct P3Toml;
struct TomlReader {
	P3Toml *(*open)(const char *path);
	void (*close)(P3Toml *);
	int (*has)(P3Toml *, const char *key);
	int (*count)(P3Toml *, const char *key);
	int (*integer)(P3Toml *, const char *key, int otherwise);
	int (*boolean)(P3Toml *, const char *key, int otherwise);
	void *others[5];
	int (*save_boolean)(const char *path, const char *key, int value);        // since version 1.1
};
constexpr char SETTINGS[] = "host:irxme/p3fes/quicktravel.toml";
static const TomlReader *toml_reader()
{
	for (auto *l = reinterpret_cast<irx_export_table *>(GetLoadcoreInternalData()->let_next); l; l = l->next) {
		bool same = true;
		for (int i = 0; i < 8; i++) same &= l->name[i] == static_cast<u8>("p3toml\0"[i]);
		if (same && l->version >= 0x101 && l->version < 0x200) return reinterpret_cast<const TomlReader *>(l->fptrs + 4);
	}
	return nullptr;
}

static const TomlReader *toml;
static void tutorial_shown(Context &) { toml->save_boolean(SETTINGS, "tutorial.shown", 1); }

IRXME_PLUGIN("quicktravel", 7, 0)
{
	constexpr u32 START_SCRIPT = 0x0035BB40, READ_PADS = 0x00103580, STACK = 16384;
	int hide = 0, shown = 1;                                 // without p3toml.irx nothing can remember that it was shown
	toml = toml_reader();
	if (toml) {
		P3Toml *settings = toml->open(SETTINGS);
		shown = toml->boolean(settings, "tutorial.shown", 0);
		hide = toml->boolean(settings, "menu.hide_unreachable", hide);
		toml->close(settings);
	} else printf("[quicktravel] no p3toml.irx above this one in plugins.txt, using the default settings\n");

	const u32 stack = alloc(STACK);
	int r = stack ? install(ee::payload) : ERR_FULL;
	if (r >= 0) {
		put(ee::stack_end, stack + STACK);
		put(ee::hide_unreachable, hide);
		put(ee::tutorial_due, !shown);
		r = hook_native(START_SCRIPT, ee::my_start_script, ee::start_script_slot);
	}
	if (r >= 0) r = hook_native(READ_PADS, ee::my_read_pads, ee::read_pads_slot);
	if (r >= 0 && !shown) r = hook(ee::tutorial_shown, tutorial_shown);
	if (r < 0) printf("[quicktravel] could not install (%x)\n", r);
	else printf("[quicktravel] ready, places you can't get to are %s\n", hide ? "hidden" : "listed");
#ifdef QT_TEST
	printf("[qt] jump at %x\n", ee::jump);
#endif
	// All of it is in main RAM now. Only the note about the tutorial still needs us, once.
	return r >= 0 && !shown ? MODULE_RESIDENT_END : MODULE_NO_RESIDENT_END;
}
