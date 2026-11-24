#include "base.h"

#if OS_LINUX && GFX_X11

#include <xcb/xcb.h>
#include <X11/keysym.h>
#include <xcb/xcb_keysyms.h> // to handle keys
#include <xcb/xinput.h>      // to handle input
#define explicit xxxxx
#include <xcb/xkb.h>         // to handle autorepeat press event
#undef explicit

enum {
	X11_Button_Left = 1,
	X11_Button_Middle = 2,
	X11_Button_Right = 3,
	X11_Button_WheelUp = 4,
	X11_Button_WheelDown = 5,
	X11_Button_WheelRight = 6,
	X11_Button_WheelLeft = 7,
};

struct Clipboard {
	xcb_atom_t atom;
	xcb_atom_t targets_atom;
	xcb_atom_t property_atom;
	xcb_atom_t utf8_atom;
	DString str_to_write;
	DString str_to_read;
};

struct X11State {
	Arena arena;
	xcb_connection_t* connection;
	xcb_screen_t* screen;
	xcb_window_t window;
	xcb_key_symbols_t* key_symbols;
	xcb_atom_t wm_protocols;
	xcb_atom_t wm_delete_window;
	Clipboard clipboard;
	u32 win_width = 1;
	u32 win_height = 1;
	u32 screen_width;
	u32 screen_height;
	b32 should_close;
	b32 cursor_is_hidden;
	u32 blank_cursor;
	V2 moused_saved_pos;
	struct MouseState {
		f32 x;
		f32 y;
		b8 buttons[MouseButton_COUNT];
	};
	BitArray<256> cur_keys;
	BitArray<256> prev_keys;
	MouseState cur_mouse;
	MouseState prev_mouse;
	f32 wheel;
	f32 wheel_horizontal;
	i32 mouse_x_delta;
	i32 mouse_y_delta;
	f32 key_repeat_delay_s;
	f32 key_repeat_interval_s;
	Array<OS_InputEvent, 128> input_events;
	Array<xcb_generic_event_t*, 128> xcb_events;
	OS_Modifiers modifiers;
	OS_InputEvent last_key_event;
	f32 key_repeat_delay_time;
};

unit_local_var X11State gfx_st;

Key lnx_x11_keycode_translate(u32 keysym) {
	switch(keysym) {
		default: return Key_Null;
		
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

u8 os_key_to_character(Key key, OS_Modifiers modifiers) {
	b32 shift = flag_has(modifiers, OS_Modifier_Shift);
	#define LETTER(K, c)           case Key_##K: return shift ? (c - 'a' + 'A') : c;
	#define PAIR(K, normal, shift_) case Key_##K: return shift ? shift_ : normal;
	switch(key) {
		default: return 0;
		PAIR(Space, ' ', ' ')
		PAIR(0, '0', ')') PAIR(1, '1', '!') PAIR(2, '2', '@') PAIR(3, '3', '#') PAIR(4, '4', '$')
		PAIR(5, '5', '%') PAIR(6, '6', '^') PAIR(7, '7', '&') PAIR(8, '8', '*') PAIR(9, '9', '(')
		LETTER(A, 'a') LETTER(B, 'b') LETTER(C, 'c') LETTER(D, 'd') LETTER(E, 'e') LETTER(F, 'f')
		LETTER(G, 'g') LETTER(H, 'h') LETTER(I, 'i') LETTER(J, 'j') LETTER(K, 'k') LETTER(L, 'l')
		LETTER(M, 'm') LETTER(N, 'n') LETTER(O, 'o') LETTER(P, 'p') LETTER(Q, 'q') LETTER(R, 'r')
		LETTER(S, 's') LETTER(T, 't') LETTER(U, 'u') LETTER(V, 'v') LETTER(W, 'w') LETTER(X, 'x')
		LETTER(Y, 'y') LETTER(Z, 'z')
		PAIR(Semicolon,  ';',  ':')
		PAIR(Apostrophe, '\'', '"')
		PAIR(Comma,      ',',  '<')
		PAIR(Dot,        '.',  '>')
		PAIR(Equal,      '=',  '+')
		PAIR(Minus,      '-',  '_')
		PAIR(Grave,      '`',  '~')
		PAIR(LBracket,   '[',  '{')
		PAIR(RBracket,   ']',  '}')
		PAIR(Slash,      '/',  '?')
		PAIR(Backslash,  '\\', '|')
	}
	#undef LETTER
	#undef PAIR
}

unit_local xcb_atom_t lnx_x11_intern_atom(String name) {
	xcb_intern_atom_cookie_t cookie = xcb_intern_atom(gfx_st.connection, false, name.size, (const char*)name.str);
	xcb_intern_atom_reply_t* reply = xcb_intern_atom_reply(gfx_st.connection, cookie, null);
	return reply->atom;
}

unit_local void lnx_x11_handle_selection_request(xcb_selection_request_event_t* req) {
	var& g = gfx_st;
	xcb_selection_notify_event_t notify = {
		.response_type = XCB_SELECTION_NOTIFY,
		.time          = req->time,
		.requestor     = req->requestor,
		.selection     = req->selection,
		.target        = req->target,
		.property      = XCB_NONE, // NONE == "request refused"
	};
	// Obsolete clients may pass property == NONE, meaning "use target"
	xcb_atom_t prop = req->property != XCB_NONE ? req->property : req->target;
	if(req->selection == g.clipboard.atom) {
		if(req->target == g.clipboard.targets_atom) {
			xcb_atom_t supported[] = { g.clipboard.utf8_atom, g.clipboard.targets_atom };
			xcb_change_property(g.connection, XCB_PROP_MODE_REPLACE, req->requestor, prop, XCB_ATOM_ATOM, 32, ArrayCount(supported), supported);
			notify.property = prop;
		} else if(req->target == g.clipboard.utf8_atom) {
			xcb_change_property(g.connection, XCB_PROP_MODE_REPLACE, req->requestor, prop, req->target, 8, g.clipboard.str_to_write.size, g.clipboard.str_to_write.str);
			notify.property = prop;
		}
	}
	xcb_send_event(g.connection, 0, req->requestor, XCB_EVENT_MASK_NO_EVENT, (const char*)&notify);
	xcb_flush(g.connection);
}

unit_local b32 lnx_x11_update_modifiers() {
	var& g = gfx_st;
	var& k = g.cur_keys;
	OS_Modifiers m = 0;
	if(bit_array_get(k, Key_LShift)|| bit_array_get(k, Key_RShift))   m |= OS_Modifier_Shift;
	if(bit_array_get(k, Key_LAlt)  || bit_array_get(k, Key_RAlt))     m |= OS_Modifier_Alt;
	if(bit_array_get(k, Key_LCtrl) || bit_array_get(k, Key_RControl)) m |= OS_Modifier_Ctrl;
	b32 changed = m != g.modifiers;
	g.modifiers = m;
	return changed;
}

unit_local void lnx_x11_handle_key(xcb_keycode_t keycode, b32 pressed) {
	var& g = gfx_st;
	xcb_keysym_t sym = xcb_key_symbols_get_keysym(g.key_symbols, keycode, 0);
	Key key = lnx_x11_keycode_translate(sym);
	if(key == Key_Null) return;
	if(g.last_key_event.is_pressed) {
		if(time_now - g.key_repeat_delay_time > g.key_repeat_delay_s) {
			if(time_on_interval(time_now, time_dt, g.key_repeat_interval_s, 0)) {
				array_push(g.input_events, {
					.type = OS_EventType_Text,
					.codepoint = os_key_to_character(key, g.modifiers),
				});
			}
		}
	}
	if(pressed && bit_array_get(g.cur_keys, key)) return;
	bit_array_set(g.cur_keys, key, pressed);
	if(lnx_x11_update_modifiers()) {
		array_push(g.input_events, {
			.type = OS_EventType_Modifier,
			.modifier = g.modifiers,
		});
	}
	if(pressed) {
		array_push(g.input_events, {
			.type = OS_EventType_Text,
			.codepoint = os_key_to_character(key, g.modifiers),
		});
	}
	g.key_repeat_delay_time = time_now;
	OS_InputEvent ev = {
		.type = OS_EventType_Key,
		.key = key,
		.is_pressed = pressed,
		.modifier = g.modifiers,
	};
	g.last_key_event = ev;
	array_push(g.input_events, ev);
}

unit_local void lnx_x11_handle_button(xcb_button_press_event_t* e, b32 pressed) {
	var& g = gfx_st;
	g.cur_mouse.x = e->event_x;
	g.cur_mouse.y = e->event_y;
	OS_InputEvent ev = {};
	switch(e->detail) {
		default: return; // extra buttons (back/forward, ...) are ignored
		case X11_Button_Left:   ev.mouse_button = MouseButton_Left;   break;
		case X11_Button_Middle: ev.mouse_button = MouseButton_Middle; break;
		case X11_Button_Right:  ev.mouse_button = MouseButton_Right;  break;
		case X11_Button_WheelUp:
		case X11_Button_WheelDown: {
			if(!pressed) return;
			ev.type = OS_EventType_Scroll;
			ev.scroll = e->detail == X11_Button_WheelUp ? 1 : -1;
			g.wheel += ev.scroll;
			array_push(g.input_events, ev);
		} return;
		case X11_Button_WheelRight:
		case X11_Button_WheelLeft: {
			if(pressed) g.wheel_horizontal += e->detail == X11_Button_WheelRight ? 1 : -1;
		} return;
	}
	g.cur_mouse.buttons[ev.mouse_button] = pressed;
	ev.type = OS_EventType_MouseButton;
	ev.is_pressed = pressed;
	array_push(g.input_events, ev);
}

void os_gfx_init() {
	ProfFunc;
	var& g = gfx_st;
	g.arena = arena_make(.name = "os gfx arena");

	i32 screen_number;
	g.connection = xcb_connect(null, &screen_number);
	xcb_connection_has_error(g.connection);
	const xcb_setup_t* setup = xcb_get_setup(g.connection);
	xcb_screen_iterator_t iter = xcb_setup_roots_iterator(setup);
	g.screen = iter.data;
	g.screen_width = iter.data->width_in_pixels;
	g.screen_height = iter.data->height_in_pixels;

	///////////////////////////////////
	// Window creation
	g.window = xcb_generate_id(g.connection);
	u32 mask = XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK;
	u32 values[] = {
		g.screen->black_pixel,
		XCB_EVENT_MASK_EXPOSURE |
		XCB_EVENT_MASK_KEY_PRESS |
		XCB_EVENT_MASK_KEY_RELEASE |
		XCB_EVENT_MASK_BUTTON_PRESS |
		XCB_EVENT_MASK_BUTTON_RELEASE |
		XCB_EVENT_MASK_POINTER_MOTION |
		XCB_EVENT_MASK_FOCUS_CHANGE |
		XCB_EVENT_MASK_STRUCTURE_NOTIFY
	};
	xcb_create_window(g.connection, XCB_COPY_FROM_PARENT, g.window, g.screen->root,
		100, 100, 800, 600,
		1, XCB_WINDOW_CLASS_INPUT_OUTPUT, g.screen->root_visual, mask, values);
	const char* title = "XCB Window Example";
	xcb_change_property(g.connection, XCB_PROP_MODE_REPLACE, g.window, XCB_ATOM_WM_NAME, XCB_ATOM_STRING, 8, cstr_len(title), title);

	g.wm_protocols = lnx_x11_intern_atom("WM_PROTOCOLS");
	g.wm_delete_window = lnx_x11_intern_atom("WM_DELETE_WINDOW");
	xcb_change_property(g.connection, XCB_PROP_MODE_REPLACE, g.window, g.wm_protocols, XCB_ATOM_ATOM, 32, 1, &g.wm_delete_window);
	xcb_map_window(g.connection, g.window);

	///////////////////////////////////
	// Clipboard
	g.clipboard.atom = lnx_x11_intern_atom("CLIPBOARD");
	g.clipboard.targets_atom = lnx_x11_intern_atom("TARGETS");
	g.clipboard.utf8_atom = lnx_x11_intern_atom("UTF8_STRING");
	g.clipboard.property_atom = lnx_x11_intern_atom("XSEL_DATA");
	g.clipboard.str_to_write = dstr_make(g.arena);
	g.clipboard.str_to_read = dstr_make(g.arena);

	// Keysym extension
	g.key_symbols = xcb_key_symbols_alloc(g.connection);

	///////////////////////////////////
	// detect autorepeat extension
	xcb_xkb_use_extension(g.connection, XCB_XKB_MAJOR_VERSION, XCB_XKB_MINOR_VERSION);
	xcb_xkb_per_client_flags(g.connection,
		XCB_XKB_ID_USE_CORE_KBD,
		XCB_XKB_PER_CLIENT_FLAG_DETECTABLE_AUTO_REPEAT,
		XCB_XKB_PER_CLIENT_FLAG_DETECTABLE_AUTO_REPEAT,
		0, 0, 0);

	///////////////////////////////////
	// Raw mouse input
	struct {
		xcb_input_event_mask_t head;
		u32 mask;
	} evmask = {
		.head = {
			.deviceid = XCB_INPUT_DEVICE_ALL_MASTER,
			.mask_len = 1,
		},
		.mask = XCB_INPUT_XI_EVENT_MASK_RAW_MOTION,
	};
	xcb_input_xi_select_events(g.connection, g.screen->root, 1, &evmask.head);

	// Query key repeat frequency
	xcb_xkb_get_controls_cookie_t cookie = xcb_xkb_get_controls(g.connection, XCB_XKB_ID_USE_CORE_KBD);
	xcb_xkb_get_controls_reply_t* reply = xcb_xkb_get_controls_reply(g.connection, cookie, null);
	g.key_repeat_delay_s = f32(reply->repeatDelay) / 1000;
	g.key_repeat_interval_s = f32(reply->repeatInterval) / 1000;

	xcb_flush(g.connection);
}

void os_pump_messages() {
	var& g = gfx_st;
	MemCopyStruct(&gfx_st.prev_keys, &gfx_st.cur_keys);
	MemCopyStruct(&gfx_st.prev_mouse, &gfx_st.cur_mouse);
	array_clear(g.input_events);
	g.wheel = 0;
	g.wheel_horizontal = 0;
	g.mouse_x_delta = 0;
	g.mouse_y_delta = 0;
	u32 i = 0;
	For {
		xcb_generic_event_t* event = xcb_poll_for_event(g.connection);
		if(event) {
		} else if(i < g.xcb_events.count) {
			event = g.xcb_events[i++];
		} else break;
		if((event->response_type & 0x7f) == XCB_GE_GENERIC) {
			xcb_ge_generic_event_t* ge = (xcb_ge_generic_event_t*)event;
			if(ge->event_type == XCB_INPUT_RAW_MOTION) {
				xcb_input_raw_motion_event_t* motion = (xcb_input_raw_motion_event_t*)ge;
				u32* mask = (u32*)((u8*)motion + sizeof(*motion));
				i32* values = (i32*)(mask + motion->valuators_len);
				i32 dx = values[0];
				i32 dy = values[2];
				g.mouse_x_delta = dx;
				g.mouse_y_delta = dy;
				// Info("%i %i", dx, dy);
			}
		}
		switch(event->response_type & ~0x80) {
			case XCB_KEY_PRESS: lnx_x11_handle_key(((xcb_key_press_event_t*)event)->detail, true); break;
			case XCB_KEY_RELEASE: lnx_x11_handle_key(((xcb_key_press_event_t*)event)->detail, false); break;
			case XCB_BUTTON_PRESS: lnx_x11_handle_button((xcb_button_press_event_t*)event, true); break;
			case XCB_BUTTON_RELEASE: lnx_x11_handle_button((xcb_button_press_event_t*)event, false); break;
			case XCB_MOTION_NOTIFY: {
				xcb_motion_notify_event_t* motion = (xcb_motion_notify_event_t*)event;
				g.cur_mouse.x = motion->event_x;
				g.cur_mouse.y = motion->event_y;
				OS_InputEvent event = {.type = OS_EventType_MouseMove};
				event.x = g.cur_mouse.x;
				event.y = g.cur_mouse.y;
				array_push(g.input_events, event);
			}break;
			case XCB_CLIENT_MESSAGE: {
				xcb_client_message_event_t* cm = (xcb_client_message_event_t*)event;
				if(cm->data.data32[0] == g.wm_delete_window) {
					g.should_close = true;
				}
			}break;
			case XCB_CONFIGURE_NOTIFY: {
				xcb_configure_notify_event_t* cfg = (xcb_configure_notify_event_t*)event;
				if(!cfg->width || !cfg->height) {
					return;
				}
				g.win_width = cfg->width;
				g.win_height = cfg->height;
			}break;
			case XCB_SELECTION_REQUEST: lnx_x11_handle_selection_request((xcb_selection_request_event_t*)event); break;
		}
	}
	array_clear(g.xcb_events);
}

b32 os_window_should_close() { return gfx_st.should_close; }
void os_window_close()       { gfx_st.should_close = true; }
V2u os_win_size()            { return {gfx_st.win_width, gfx_st.win_height}; }
V2  os_win_sizef()											{ return v2(os_win_size()); }
u32 os_win_width()           { return gfx_st.win_width; }
u32 os_win_height()          { return gfx_st.win_height; }
V2u os_screen_size()         { return {gfx_st.screen_width, gfx_st.screen_height}; }
u32 os_screen_width()        { return gfx_st.screen_width; }
u32 os_screen_height()       { return gfx_st.screen_height; }
void os_get_gfx_handlers(void* out) {
	struct Surface {
		xcb_connection_t* connection;
		xcb_window_t window;
	};
	*(Surface*)out = { gfx_st.connection, gfx_st.window };
}

void os_clipboard_text_set(String str) {
	var& g = gfx_st;
	dstr_clear(g.clipboard.str_to_write);
	dstr_push(g.clipboard.str_to_write, str);
	xcb_set_selection_owner(g.connection, g.window, g.clipboard.atom, XCB_CURRENT_TIME);
	xcb_flush(g.connection);
}

String os_clipboard_text_get() {
	var& g = gfx_st;
	dstr_clear(g.clipboard.str_to_read);
	xcb_convert_selection(g.connection, g.window, g.clipboard.atom, g.clipboard.utf8_atom, g.clipboard.property_atom, XCB_CURRENT_TIME);
	xcb_flush(g.connection);
	xcb_generic_event_t* event;
	while(true) {
		event = xcb_wait_for_event(g.connection);
		u8 type = event->response_type & ~0x80;
		if(type == XCB_SELECTION_NOTIFY) {
			xcb_selection_notify_event_t* notify = (xcb_selection_notify_event_t*)event;
			if(notify->property == XCB_NONE) {
				break;
			}
			xcb_get_property_cookie_t cookie = xcb_get_property(g.connection, 0, g.window, notify->property, XCB_GET_PROPERTY_TYPE_ANY, 0, 4096);
			xcb_get_property_reply_t* reply = xcb_get_property_reply(g.connection, cookie, null);
			if(reply) {
				u8* data = (u8*)xcb_get_property_value(reply);
				u32 len = xcb_get_property_value_length(reply);
				dstr_push(g.clipboard.str_to_read, String(data, len));
			}
			break;
		}
		else if(type == XCB_SELECTION_REQUEST) {
			lnx_x11_handle_selection_request((xcb_selection_request_event_t*)event);
		}
		else {
			array_push(g.xcb_events, event);
		}
	}
	return g.clipboard.str_to_read;
}

////////////////////////////////////////////////////////////////////////
// Cursor
void os_cursor_show() {
	var& g = gfx_st;
	uint32_t values[] = {XCB_NONE};
	xcb_change_window_attributes(g.connection, g.window, XCB_CW_CURSOR, values);
	xcb_flush(g.connection);
	g.cursor_is_hidden = false;
}
void os_cursor_hide() {
	var& g = gfx_st;
	if(!g.blank_cursor) {
		xcb_pixmap_t pixmap = xcb_generate_id(g.connection);
		xcb_create_pixmap( g.connection, 1, pixmap, g.window, 1, 1);
		g.blank_cursor = xcb_generate_id(g.connection);
		xcb_create_cursor(g.connection, g.blank_cursor, pixmap, pixmap, 0, 0, 0, 0, 0, 0, 0, 0);
	}
	uint32_t values[] = {g.blank_cursor};
	xcb_change_window_attributes(g.connection, g.window, XCB_CW_CURSOR, values);
	xcb_flush(g.connection);
	g.cursor_is_hidden = true;
}
b32 os_cursor_is_hiden() { return gfx_st.cursor_is_hidden; }
void os_cursor_confine_window() {
	var& g = gfx_st;
	xcb_grab_pointer(
		g.connection,
		1,
		g.window,
		XCB_EVENT_MASK_POINTER_MOTION |
		XCB_EVENT_MASK_BUTTON_PRESS |
		XCB_EVENT_MASK_BUTTON_RELEASE,
		XCB_GRAB_MODE_ASYNC,
		XCB_GRAB_MODE_ASYNC,
		g.window,
		XCB_NONE,
		XCB_CURRENT_TIME
	);
}
void os_cursor_release_window() {
	var& g = gfx_st;
	xcb_ungrab_pointer(g.connection, XCB_CURRENT_TIME);
	xcb_flush(g.connection);
}
void os_cursor_lock() {
	var& g = gfx_st;
	g.moused_saved_pos = {g.cur_mouse.x, g.cur_mouse.y};
	os_cursor_hide();
	os_mouse_set_pos({i32(g.win_width/2), i32(g.win_height/2)});
	os_cursor_confine_window();
}
void os_cursor_unlock() {
	var& g = gfx_st;
	os_mouse_set_pos(v2i(g.moused_saved_pos));
	os_cursor_show();
	os_cursor_release_window();
}
void os_mouse_set_pos(V2i pos) {
	var& g = gfx_st;
	xcb_warp_pointer(g.connection, XCB_NONE, g.window, 0, 0, 0, 0, pos.x, pos.y);
	xcb_flush(g.connection);
}

////////////////////////////////////////////////////////////////////////
// Input
Slice<OS_InputEvent> os_get_input_events() { return slice(gfx_st.input_events); }
u64* os_get_keys() { return gfx_st.cur_keys.words; }
OS_Modifiers os_key_modifiers() { return gfx_st.modifiers; }
f32 os_key_repeat_delay() { return gfx_st.key_repeat_delay_s; }
f32 os_key_repeat_interval() { return gfx_st.key_repeat_interval_s; }

b32 os_key_down(Key key)                         { return bit_array_get(gfx_st.cur_keys, key) == true; }
b32 os_key_up(Key key)                           { return bit_array_get(gfx_st.cur_keys, key) == false; }
b32 os_key_was_down(Key key)                     { return bit_array_get(gfx_st.prev_keys, key) == true; }
b32 os_key_was_up(Key key)                       { return bit_array_get(gfx_st.prev_keys, key) == false; }
b32 os_key_pressed(Key key)                      { return os_key_down(key) && os_key_was_up(key); }
b32 os_key_released(Key key)                     { return os_key_up(key) && os_key_was_down(key); }

b32 os_mouse_is_button_down(MouseButton button)     { return gfx_st.cur_mouse.buttons[button] == true; }
b32 os_mouse_is_button_up(MouseButton button)       { return gfx_st.cur_mouse.buttons[button] == false; }
b32 os_mouse_was_button_down(MouseButton button)    { return gfx_st.prev_mouse.buttons[button] == true; }
b32 os_mouse_was_button_up(MouseButton button)      { return gfx_st.prev_mouse.buttons[button] == false; }
b32 os_mouse_is_button_pressed(MouseButton button)  { return os_mouse_is_button_down(button) && os_mouse_was_button_up(button); }
b32 os_mouse_is_button_released(MouseButton button) { return os_mouse_is_button_up(button) && os_mouse_was_button_down(button); }
V2  os_mouse_pos()                              				{ return {gfx_st.cur_mouse.x, gfx_st.cur_mouse.y}; }
f32 os_mouse_wheel()                            				{ return gfx_st.wheel; }
f32 os_mouse_wheel_horizontal()                 				{ return gfx_st.wheel_horizontal; }
V2  os_mouse_dt()                            							{ return {f32(gfx_st.mouse_x_delta), f32(gfx_st.mouse_y_delta)}; }

const char* imgui_platform_get_clipboard_text(struct ImGuiContext* ctx) {
	Scratch scratch;
	String str = str_copy(scratch, os_clipboard_text_get());
	return (const char*)str.str;
}

void imgui_platform_set_clipboard_text(struct ImGuiContext* ctx, const char* text) {
	os_clipboard_text_set(text);
}

#endif
