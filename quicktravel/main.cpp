// Quick Travel+ for Persona 3 FES. Puts the code of the ee folder into main RAM and unloads itself.
//
// plugins.txt:   modsettings.irx      keeps the settings, https://github.com/Primogenitor33/p3-mod-settings-lib
//                quicktravel.irx
#include <irxme.hpp>
#include <ee.hpp>
using namespace irxme;

IRXME_PLUGIN("quicktravel", 7, 0)
{
	constexpr u32 START_SCRIPT = 0x0035BB40, START_COPY = 0x0035BC00, READ_PADS = 0x00103580, STACK = 16384;
	const u32 stack = alloc(STACK);
	int r = stack ? install(ee::payload) : ERR_FULL;
	if (r >= 0) {
		put(ee::stack_end, stack + STACK);
		r = hook_native(START_SCRIPT, ee::my_start_script, ee::start_script_slot);
	}
	if (r >= 0) r = hook_native(START_COPY, ee::my_start_copy, ee::start_copy_slot);
	if (r >= 0) r = hook_native(READ_PADS, ee::my_read_pads, ee::read_pads_slot);
	if (r < 0) printf("[quicktravel] could not install (%x)\n", r);
	else printf("[quicktravel] ready\n");
#ifdef QT_TEST
	printf("[qt] jump at %x\n", ee::jump);
#endif
	return MODULE_NO_RESIDENT_END;                           // all of it is in main RAM now
}
