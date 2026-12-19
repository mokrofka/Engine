#if !BUILD_HOTRELOAD
#include "game.cpp"
#endif
#include "base/base.cpp"


extern "C" void update(HotReloadData* data);

i32 main(i32 count, char* args[]) {
	tctx_init();
	os_init(Slice(args, count));
	Scratch scratch;
	HotReloadData state = {};
	void (*com)(HotReloadData* data) = {};
	OS_Handle lib = {};
#if BUILD_HOTRELOAD
	state.lib_path = str_cat(scratch, os_cur_directory(), "/libgame.so");
	lib = os_lib_open(state.lib_path);
	Assign(com, os_lib_get_proc(lib, "update"));
#else
	com = update;
#endif
	For {
		com(&state);
		os_lib_close(lib);
		os_sleep_ms(10);
		lib = os_lib_open(state.lib_path);
		Assign(com, os_lib_get_proc(lib, "update"));
	}
}






