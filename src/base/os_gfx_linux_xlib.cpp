#include "base.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/XKBlib.h>
#include <X11/extensions/XInput2.h>
#include <X11/keysym.h>

#define IMGUI_TMP_BUF_SIZE 512

struct X11State {
	Arena arena;
	Display* display;
	Window window;
	Atom wm_delete_window, clipboard, targets, utf8, paste_property;
	DString str_to_write, str_to_read;
	Cursor blank_cursor;
	i32 xi_opcode;
	u32 win_width, win_height;
	u32 screen_width, screen_height;
	b32 should_close, cursor_is_hidden;

	struct MouseState {f32 x, y; b8 buttons[MouseButton_COUNT];};
	MouseState cur_mouse, prev_mouse;
	V2 wheel, mouse_delta, saved_mouse_pos;
	u64 cur_keys[(Key_COUNT+63)/64];
	u64 prev_keys[(Key_COUNT+63)/64];
	OS_Modifiers modifiers;
	f32 key_repeat_delay_s, key_repeat_interval_s;
	Array<OS_InputEvent, 128> input_events;
	u8 imgui_clipbuf[IMGUI_TMP_BUF_SIZE];
};
X11State gfx_st = {.win_width = 800, .win_height = 600};

Key os_lnx_x11_translate_keycode(u32 keysym) {
	switch(keysym) {
		default: return Key_None;
		
		// Control keys
		case XK_BackSpace:    return Key_Backspace;
		case XK_Return:       return Key_Enter;
		case XK_Tab:          return Key_Tab;
		case XK_Delete:       return Key_Delete;
		case XK_Shift_L:      return Key_LShift;
		case XK_Shift_R:      return Key_RShift;
		case XK_Control_L:    return Key_LCtrl;
		case XK_Control_R:    return Key_RControl;
		case XK_Alt_L:        return Key_LAlt;
		case XK_Alt_R:        return Key_RAlt;
		case XK_Escape:       return Key_Escape;
		case XK_Caps_Lock:    return Key_Capslock;
		case XK_Super_L:      return Key_Super;
		case XK_Super_R:      return Key_Super;

		// Navigation
		case XK_space:        return Key_Space;
		case XK_Page_Up:      return Key_Pageup;
		case XK_Page_Down:    return Key_Pagedown;
		case XK_End:          return Key_End;
		case XK_Home:         return Key_Home;
		case XK_Left:         return Key_Left;
		case XK_Up:           return Key_Up;
		case XK_Right:        return Key_Right;
		case XK_Down:         return Key_Down;

		// Function keys
		case XK_F1:           return Key_F1;
		case XK_F2:           return Key_F2;
		case XK_F3:           return Key_F3;
		case XK_F4:           return Key_F4;
		case XK_F5:           return Key_F5;
		case XK_F6:           return Key_F6;
		case XK_F7:           return Key_F7;
		case XK_F8:           return Key_F8;
		case XK_F9:           return Key_F9;
		case XK_F10:          return Key_F10;
		case XK_F11:          return Key_F11;
		case XK_F12:          return Key_F12;

		// Letters
		case XK_a: case XK_A: return Key_A;
		case XK_b: case XK_B: return Key_B;
		case XK_c: case XK_C: return Key_C;
		case XK_d: case XK_D: return Key_D;
		case XK_e: case XK_E: return Key_E;
		case XK_f: case XK_F: return Key_F;
		case XK_g: case XK_G: return Key_G;
		case XK_h: case XK_H: return Key_H;
		case XK_i: case XK_I: return Key_I;
		case XK_j: case XK_J: return Key_J;
		case XK_k: case XK_K: return Key_K;
		case XK_l: case XK_L: return Key_L;
		case XK_m: case XK_M: return Key_M;
		case XK_n: case XK_N: return Key_N;
		case XK_o: case XK_O: return Key_O;
		case XK_p: case XK_P: return Key_P;
		case XK_q: case XK_Q: return Key_Q;
		case XK_r: case XK_R: return Key_R;
		case XK_s: case XK_S: return Key_S;
		case XK_t: case XK_T: return Key_T;
		case XK_u: case XK_U: return Key_U;
		case XK_v: case XK_V: return Key_V;
		case XK_w: case XK_W: return Key_W;
		case XK_x: case XK_X: return Key_X;
		case XK_y: case XK_Y: return Key_Y;
		case XK_z: case XK_Z: return Key_Z;

		// Numbers
		case XK_0: return Key_0;
		case XK_1: return Key_1;
		case XK_2: return Key_2;
		case XK_3: return Key_3;
		case XK_4: return Key_4;
		case XK_5: return Key_5;
		case XK_6: return Key_6;
		case XK_7: return Key_7;
		case XK_8: return Key_8;
		case XK_9: return Key_9;

		// Symbols
		case XK_semicolon:    return Key_Semicolon;
		case XK_apostrophe:   return Key_Apostrophe;
		case XK_equal:        return Key_Equal;
		case XK_comma:        return Key_Comma;
		case XK_minus:        return Key_Minus;
		case XK_period:       return Key_Dot;
		case XK_slash:        return Key_Slash;
		case XK_grave:        return Key_Grave;
		case XK_bracketleft:  return Key_LBracket;
		case XK_bracketright: return Key_RBracket;
		case XK_backslash:    return Key_Backslash;
	}
}

void os_lnx_x11_set_key(Key key, b32 pressed) {
	var& g = gfx_st;
	if(key == Key_None || bitset_get(g.cur_keys, key) == pressed) return;
	bitset_assign(g.cur_keys, key, pressed);
	OS_Modifiers m = 0;
#define is_down(k) bitset_get(g.cur_keys, k)
	if(is_down(Key_LShift) || is_down(Key_RShift))   m |= OS_Modifier_Shift;
	if(is_down(Key_LAlt)   || is_down(Key_RAlt))     m |= OS_Modifier_Alt;
	if(is_down(Key_LCtrl)  || is_down(Key_RControl)) m |= OS_Modifier_Ctrl;
#undef is_down
	if(m != g.modifiers) {
		g.modifiers = m;
		array_push(g.input_events, {.type = OS_EventType_Modifier, .modifier = m});
	}
	array_push(g.input_events, {.type = OS_EventType_Key, .key = key, .is_pressed = pressed, .modifier = m});
}

void os_lnx_x11_handle_key(XKeyEvent* e, b32 pressed) {
	var& g = gfx_st;
	os_lnx_x11_set_key(os_lnx_x11_translate_keycode(XLookupKeysym(e, 0)), pressed);
	if(!pressed) return;
	char text[8];
	int len = XLookupString(e, text, sizeof(text), nil, nil);
	if(len == 1 && u8(text[0]) >= 32 && u8(text[0]) != 127) {
		array_push(g.input_events, {.type = OS_EventType_Text, .codepoint = u8(text[0])});
	}
}

void os_lnx_x11_handle_button(XButtonEvent* e, b32 pressed) {
	var& g = gfx_st;
	g.cur_mouse.x = e->x;
	g.cur_mouse.y = e->y;
	OS_InputEvent ev = {};
	if(e->button >= 4 && e->button <= 7) {
		if(!pressed) return;
		ev.type = OS_EventType_Wheel;
		if(e->button <= 5) g.wheel.y += ev.y = (e->button == 4) ? 1 : -1;
		else               g.wheel.x += ev.x = (e->button == 6) ? 1 : -1;
	} else {
		switch(e->button) {
			case Button1: ev.mouse_button = MouseButton_Left;   break;
			case Button2: ev.mouse_button = MouseButton_Middle; break;
			case Button3: ev.mouse_button = MouseButton_Right;  break;
			default: return;
		}
		g.cur_mouse.buttons[ev.mouse_button] = pressed;
		ev.type = OS_EventType_MouseButton;
		ev.is_pressed = pressed;
	}
	array_push(g.input_events, ev);
}

void os_lnx_x11_handle_raw_motion(XGenericEventCookie* cookie) {
	var& g = gfx_st;
	if(cookie->extension != g.xi_opcode || !XGetEventData(g.display, cookie)) return;
	if(cookie->evtype == XI_RawMotion) {
		var* raw = (XIRawEvent*)cookie->data;
		const double* value = raw->raw_values;
		if(raw->valuators.mask_len > 0) {
			if(XIMaskIsSet(raw->valuators.mask, 0)) g.mouse_delta.x += f32(*value++);
			if(XIMaskIsSet(raw->valuators.mask, 1)) g.mouse_delta.y += f32(*value++);
		}
	}
	XFreeEventData(g.display, cookie);
}

void os_lnx_x11_handle_selection_request(XSelectionRequestEvent* req) {
	var& g = gfx_st;
	Atom prop = req->property ? req->property : req->target;
	XEvent reply = {};
	reply.xselection = {.type = SelectionNotify, .requestor = req->requestor, .selection = req->selection,
	                    .target = req->target, .property = None, .time = req->time};
	if(req->target == g.targets) {
		Atom supported[] = {g.targets, g.utf8};
		XChangeProperty(g.display, req->requestor, prop, XA_ATOM, 32, PropModeReplace, (u8*)supported, 2);
		reply.xselection.property = prop;
	} else if(req->target == g.utf8) {
		XChangeProperty(g.display, req->requestor, prop, g.utf8, 8, PropModeReplace, (u8*)g.str_to_write.str, g.str_to_write.pos);
		reply.xselection.property = prop;
	}
	XSendEvent(g.display, req->requestor, False, NoEventMask, &reply);
}

void os_clipboard_text_set(String str) {
	var& g = gfx_st;
	dstr_clear(g.str_to_write);
	dstr_push(g.str_to_write, str);
	XSetSelectionOwner(g.display, g.clipboard, g.window, CurrentTime);
	XFlush(g.display);
}

String os_clipboard_text_get() {
	var& g = gfx_st;
	dstr_clear(g.str_to_read);
	if(XGetSelectionOwner(g.display, g.clipboard) == g.window) {
		dstr_push(g.str_to_read, {(u8*)g.str_to_write.str, g.str_to_write.pos});
		return g.str_to_read;
	}
	XConvertSelection(g.display, g.clipboard, g.utf8, g.paste_property, g.window, CurrentTime);
	XEvent e;
	for(int ms = 0; ms < 500; ms++) {
		if(!XCheckTypedWindowEvent(g.display, g.window, SelectionNotify, &e)) { os_sleep_ms(1); continue; }
		if(e.xselection.property == None) break;
		Atom type; int format; unsigned long count, remaining; u8* data = nil;
		XGetWindowProperty(g.display, g.window, g.paste_property, 0, 1 << 20, True, AnyPropertyType,
		                   &type, &format, &count, &remaining, &data);
		if(data && format == 8) dstr_push(g.str_to_read, {data, u32(count)});
		if(data) XFree(data);
		break;
	}
	return g.str_to_read;
}

const char* imgui_platform_get_clipboard_text(struct ImGuiContext*) {
	var& g = gfx_st;
	String res = os_clipboard_text_get();
	u32 size = res.size < IMGUI_TMP_BUF_SIZE ? u32(res.size) : IMGUI_TMP_BUF_SIZE - 1;
	if(size) mem_copy(g.imgui_clipbuf, res.str, size);
	g.imgui_clipbuf[size] = 0;
	return (const char*)g.imgui_clipbuf;
}
void imgui_platform_set_clipboard_text(struct ImGuiContext*, const char* text) { os_clipboard_text_set(text); }

void os_gfx_init() {
	ProfFunc;
	var& g = gfx_st;
	g.arena = arena_make(.name = "os gfx arena");
	g.str_to_write = dstr_make(g.arena);
	g.str_to_read  = dstr_make(g.arena);

	g.display = XOpenDisplay(nil);
	i32 screen = DefaultScreen(g.display);
	g.screen_width  = DisplayWidth(g.display, screen);
	g.screen_height = DisplayHeight(g.display, screen);

	g.window = XCreateSimpleWindow(g.display, RootWindow(g.display, screen), 100, 100, g.win_width, g.win_height, 0, 0, 0);
	XSelectInput(g.display, g.window, KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask |
		PointerMotionMask | FocusChangeMask | StructureNotifyMask);
	XStoreName(g.display, g.window, "X11 Window Example");

	#define atom(name) XInternAtom(g.display, name, False)
	g.wm_delete_window = atom("WM_DELETE_WINDOW");
	g.clipboard        = atom("CLIPBOARD");
	g.targets          = atom("TARGETS");
	g.utf8             = atom("UTF8_STRING");
	g.paste_property   = atom("XSEL_DATA");
	#undef atom
	XSetWMProtocols(g.display, g.window, &g.wm_delete_window, 1);
	XMapWindow(g.display, g.window);

	XkbSetDetectableAutoRepeat(g.display, true, nil);
	u32 delay_ms = 0, interval_ms = 0;
	XkbGetAutoRepeatRate(g.display, XkbUseCoreKbd, &delay_ms, &interval_ms);
	g.key_repeat_delay_s    = delay_ms / 1000.f;
	g.key_repeat_interval_s = interval_ms / 1000.f;

	i32 event, error, major = 2, minor = 1;
	if(XQueryExtension(g.display, "XInputExtension", &g.xi_opcode, &event, &error)) {
		XIQueryVersion(g.display, &major, &minor);
		u8 bits[XIMaskLen(XI_RawMotion)] = {};
		XISetMask(bits, XI_RawMotion);
		XIEventMask mask = {XIAllMasterDevices, sizeof(bits), bits};
		XISelectEvents(g.display, DefaultRootWindow(g.display), &mask, 1);
	}
	XFlush(g.display);
}

void os_pump_messages() {
	var& g = gfx_st;
	mem_copy_struct(&g.prev_keys, &g.cur_keys);
	mem_copy_struct(&g.prev_mouse, &g.cur_mouse);
	array_clear(g.input_events);
	g.wheel = {};
	g.mouse_delta = {};

	while(XPending(g.display)) {
		XEvent e;
		XNextEvent(g.display, &e);
		switch(e.type) {
			case KeyPress:         os_lnx_x11_handle_key(&e.xkey, true);  break;
			case KeyRelease:       os_lnx_x11_handle_key(&e.xkey, false); break;
			case ButtonPress:      os_lnx_x11_handle_button(&e.xbutton, true);  break;
			case ButtonRelease:    os_lnx_x11_handle_button(&e.xbutton, false); break;
			case GenericEvent:     os_lnx_x11_handle_raw_motion(&e.xcookie); break;
			case SelectionRequest: os_lnx_x11_handle_selection_request(&e.xselectionrequest); break;
			case MappingNotify:    XRefreshKeyboardMapping(&e.xmapping); break;
			case MotionNotify: {
				g.cur_mouse.x = e.xmotion.x;
				g.cur_mouse.y = e.xmotion.y;
				OS_InputEvent ev = {.type = OS_EventType_MouseMove};
				ev.x = g.cur_mouse.x;
				ev.y = g.cur_mouse.y;
				array_push(g.input_events, ev);
			} break;
			case ConfigureNotify: {
				g.win_width  = e.xconfigure.width;
				g.win_height = e.xconfigure.height;
			} break;
			case ClientMessage: {
				if(Atom(e.xclient.data.l[0]) == g.wm_delete_window) g.should_close = true;
			} break;
			case FocusOut: { // release everything, so Alt-Tab doesn't leave keys stuck
				if(e.xfocus.mode == NotifyGrab || e.xfocus.mode == NotifyUngrab) break;
				for(int k = 0; k < Key_COUNT; k++) os_lnx_x11_set_key(Key(k), false);
				for(var& button : g.cur_mouse.buttons) button = false;
			} break;
		}
	}
}

b32 os_window_should_close() { return gfx_st.should_close; }
void os_window_close()       { gfx_st.should_close = true; }
V2u os_win_size()            { return {gfx_st.win_width, gfx_st.win_height}; }
u32 os_win_width()           { return gfx_st.win_width; }
u32 os_win_height()          { return gfx_st.win_height; }
V2u os_screen_size()         { return {gfx_st.screen_width, gfx_st.screen_height}; }
u32 os_screen_width()        { return gfx_st.screen_width; }
u32 os_screen_height()       { return gfx_st.screen_height; }

void os_get_gfx_handlers(void* out) {
	struct Surface {Display* display; Window window;};
	*(Surface*)out = { gfx_st.display, gfx_st.window};
}

// Cursor ---------------------------
void os_cursor_show() {
	var& g = gfx_st;
	XUndefineCursor(g.display, g.window);
	XFlush(g.display);
	g.cursor_is_hidden = false;
}
void os_cursor_hide() {
	var& g = gfx_st;
	if(!g.blank_cursor) {
		char zero = 0;
		Pixmap pixmap = XCreateBitmapFromData(g.display, g.window, &zero, 1, 1);
		XColor black = {};
		g.blank_cursor = XCreatePixmapCursor(g.display, pixmap, pixmap, &black, &black, 0, 0);
		XFreePixmap(g.display, pixmap);
	}
	XDefineCursor(g.display, g.window, g.blank_cursor);
	XFlush(g.display);
	g.cursor_is_hidden = true;
}
b32 os_cursor_is_hiden() { return gfx_st.cursor_is_hidden; }
void os_cursor_confine_window() {
	var& g = gfx_st;
	XGrabPointer(g.display, g.window, True, PointerMotionMask | ButtonPressMask | ButtonReleaseMask,
		GrabModeAsync, GrabModeAsync, g.window, None, CurrentTime);
}
void os_cursor_release_window() {
	XUngrabPointer(gfx_st.display, CurrentTime);
	XFlush(gfx_st.display);
}
void os_mouse_set_pos(V2i pos) {
	var& g = gfx_st;
	XWarpPointer(g.display, None, g.window, 0, 0, 0, 0, pos.x, pos.y);
	XFlush(g.display);
}
void os_cursor_lock() {
	var& g = gfx_st;
	g.saved_mouse_pos = {g.cur_mouse.x, g.cur_mouse.y};
	os_cursor_hide();
	os_mouse_set_pos({i32(g.win_width/2), i32(g.win_height/2)});
	os_cursor_confine_window();
}
void os_cursor_unlock() {
	os_mouse_set_pos(v2i(gfx_st.saved_mouse_pos));
	os_cursor_show();
	os_cursor_release_window();
}

// Queries ---------------------------
Slice<OS_InputEvent> os_get_input_events() { return slice(gfx_st.input_events); }
u64* os_get_keys()            { return gfx_st.cur_keys; }
OS_Modifiers os_key_modifiers() { return gfx_st.modifiers; }
f32 os_key_repeat_delay()     { return gfx_st.key_repeat_delay_s; }
f32 os_key_repeat_interval()  { return gfx_st.key_repeat_interval_s; }

b32 os_key_down(Key key)      { return bitset_get(gfx_st.cur_keys, key) != 0; }
b32 os_key_up(Key key)        { return !os_key_down(key); }
b32 os_key_was_down(Key key)  { return bitset_get(gfx_st.prev_keys, key) != 0; }
b32 os_key_was_up(Key key)    { return !os_key_was_down(key); }
b32 os_key_pressed(Key key)   { return os_key_down(key) && os_key_was_up(key); }
b32 os_key_released(Key key)  { return os_key_up(key) && os_key_was_down(key); }

b32 os_mouse_is_button_down(MouseButton b)     { return gfx_st.cur_mouse.buttons[b]; }
b32 os_mouse_is_button_up(MouseButton b)       { return !os_mouse_is_button_down(b); }
b32 os_mouse_was_button_down(MouseButton b)    { return gfx_st.prev_mouse.buttons[b]; }
b32 os_mouse_was_button_up(MouseButton b)      { return !os_mouse_was_button_down(b); }
b32 os_mouse_is_button_pressed(MouseButton b)  { return os_mouse_is_button_down(b) && os_mouse_was_button_up(b); }
b32 os_mouse_is_button_released(MouseButton b) { return os_mouse_is_button_up(b) && os_mouse_was_button_down(b); }
V2  os_mouse_pos()   { return {gfx_st.cur_mouse.x, gfx_st.cur_mouse.y}; }
V2  os_mouse_wheel() { return gfx_st.wheel; }
V2  os_mouse_dt()    { return gfx_st.mouse_delta; }
