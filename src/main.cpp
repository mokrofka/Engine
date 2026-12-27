#if !BUILD_HOTRELOAD
#include "game.cpp"
#endif
#include "base/base.cpp"

extern "C" void update(void** ctx, String path);

i32 main(i32 count, char** args, char** env) {
	tctx_init();
	os_init(Slice{args, u64(count)}, env);
	Scratch scratch;
	// void (*com)(void*, String);
	typeof(update)* com;
	String path = {};
	OS_Lib lib = {};
#if BUILD_HOTRELOAD
	path = str_cat(scratch, os_cur_directory(), "/libgame.so");
	lib = os_lib_open(path);
	Assign(com, os_lib_get_proc(lib, "update"));
#else
	com = update;
#endif
	void* ctx = nil;
	For {
		com(&ctx, path);
		os_lib_close(lib);
		os_sleep_ms(10);
		lib = os_lib_open(path);
		Assign(com, os_lib_get_proc(lib, "update"));
	}
}






