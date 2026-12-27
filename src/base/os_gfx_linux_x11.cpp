#include "base.h"

//////////////////////////////
// <X11/keysym.h>
#define XK_BackSpace                     0xff08  /* U+0008 BACKSPACE */
#define XK_Return                        0xff0d  /* U+000D CARRIAGE RETURN */
#define XK_Tab                           0xff09  /* U+0009 CHARACTER TABULATION */
#define XK_Delete                        0xffff  /* U+007F DELETE */
#define XK_Shift_L                       0xffe1  /* Left shift */
#define XK_Shift_R                       0xffe2  /* Right shift */
#define XK_Control_L                     0xffe3  /* Left control */
#define XK_Control_R                     0xffe4  /* Right control */
#define XK_Alt_L                         0xffe9  /* Left alt */
#define XK_Alt_R                         0xffea  /* Right alt */
#define XK_Escape                        0xff1b  /* U+001B ESCAPE */
#define XK_Caps_Lock                     0xffe5  /* Caps lock */
#define XK_Super_L                       0xffeb  /* Left super */
#define XK_Super_R                       0xffec  /* Right super */

#define XK_space                         0x0020  /* U+0020 SPACE */
#define XK_Page_Up                       0xff55  /* deprecated alias for Prior */
#define XK_Page_Down                     0xff56  /* deprecated alias for Next */
#define XK_End                           0xff57  /* EOL */
#define XK_Home                          0xff50
#define XK_Left                          0xff51  /* Move left, left arrow */
#define XK_Up                            0xff52  /* Move up, up arrow */
#define XK_Right                         0xff53  /* Move right, right arrow */
#define XK_Down                          0xff54  /* Move down, down arrow */

#define XK_F1                            0xffbe
#define XK_F2                            0xffbf
#define XK_F3                            0xffc0
#define XK_F4                            0xffc1
#define XK_F5                            0xffc2
#define XK_F6                            0xffc3
#define XK_F7                            0xffc4
#define XK_F8                            0xffc5
#define XK_F9                            0xffc6
#define XK_F10                           0xffc7
#define XK_F11                           0xffc8
#define XK_F12                           0xffc9

#define XK_a                             0x0061  /* U+0061 LATIN SMALL LETTER A */
#define XK_b                             0x0062  /* U+0062 LATIN SMALL LETTER B */
#define XK_c                             0x0063  /* U+0063 LATIN SMALL LETTER C */
#define XK_d                             0x0064  /* U+0064 LATIN SMALL LETTER D */
#define XK_e                             0x0065  /* U+0065 LATIN SMALL LETTER E */
#define XK_f                             0x0066  /* U+0066 LATIN SMALL LETTER F */
#define XK_g                             0x0067  /* U+0067 LATIN SMALL LETTER G */
#define XK_h                             0x0068  /* U+0068 LATIN SMALL LETTER H */
#define XK_i                             0x0069  /* U+0069 LATIN SMALL LETTER I */
#define XK_j                             0x006a  /* U+006A LATIN SMALL LETTER J */
#define XK_k                             0x006b  /* U+006B LATIN SMALL LETTER K */
#define XK_l                             0x006c  /* U+006C LATIN SMALL LETTER L */
#define XK_m                             0x006d  /* U+006D LATIN SMALL LETTER M */
#define XK_n                             0x006e  /* U+006E LATIN SMALL LETTER N */
#define XK_o                             0x006f  /* U+006F LATIN SMALL LETTER O */
#define XK_p                             0x0070  /* U+0070 LATIN SMALL LETTER P */
#define XK_q                             0x0071  /* U+0071 LATIN SMALL LETTER Q */
#define XK_r                             0x0072  /* U+0072 LATIN SMALL LETTER R */
#define XK_s                             0x0073  /* U+0073 LATIN SMALL LETTER S */
#define XK_t                             0x0074  /* U+0074 LATIN SMALL LETTER T */
#define XK_u                             0x0075  /* U+0075 LATIN SMALL LETTER U */
#define XK_v                             0x0076  /* U+0076 LATIN SMALL LETTER V */
#define XK_w                             0x0077  /* U+0077 LATIN SMALL LETTER W */
#define XK_x                             0x0078  /* U+0078 LATIN SMALL LETTER X */
#define XK_y                             0x0079  /* U+0079 LATIN SMALL LETTER Y */
#define XK_z                             0x007a  /* U+007A LATIN SMALL LETTER Z */

#define XK_A                             0x0041  /* U+0041 LATIN CAPITAL LETTER A */
#define XK_B                             0x0042  /* U+0042 LATIN CAPITAL LETTER B */
#define XK_C                             0x0043  /* U+0043 LATIN CAPITAL LETTER C */
#define XK_D                             0x0044  /* U+0044 LATIN CAPITAL LETTER D */
#define XK_E                             0x0045  /* U+0045 LATIN CAPITAL LETTER E */
#define XK_F                             0x0046  /* U+0046 LATIN CAPITAL LETTER F */
#define XK_G                             0x0047  /* U+0047 LATIN CAPITAL LETTER G */
#define XK_H                             0x0048  /* U+0048 LATIN CAPITAL LETTER H */
#define XK_I                             0x0049  /* U+0049 LATIN CAPITAL LETTER I */
#define XK_J                             0x004a  /* U+004A LATIN CAPITAL LETTER J */
#define XK_K                             0x004b  /* U+004B LATIN CAPITAL LETTER K */
#define XK_L                             0x004c  /* U+004C LATIN CAPITAL LETTER L */
#define XK_M                             0x004d  /* U+004D LATIN CAPITAL LETTER M */
#define XK_N                             0x004e  /* U+004E LATIN CAPITAL LETTER N */
#define XK_O                             0x004f  /* U+004F LATIN CAPITAL LETTER O */
#define XK_P                             0x0050  /* U+0050 LATIN CAPITAL LETTER P */
#define XK_Q                             0x0051  /* U+0051 LATIN CAPITAL LETTER Q */
#define XK_R                             0x0052  /* U+0052 LATIN CAPITAL LETTER R */
#define XK_S                             0x0053  /* U+0053 LATIN CAPITAL LETTER S */
#define XK_T                             0x0054  /* U+0054 LATIN CAPITAL LETTER T */
#define XK_U                             0x0055  /* U+0055 LATIN CAPITAL LETTER U */
#define XK_V                             0x0056  /* U+0056 LATIN CAPITAL LETTER V */
#define XK_W                             0x0057  /* U+0057 LATIN CAPITAL LETTER W */
#define XK_X                             0x0058  /* U+0058 LATIN CAPITAL LETTER X */
#define XK_Y                             0x0059  /* U+0059 LATIN CAPITAL LETTER Y */
#define XK_Z                             0x005a  /* U+005A LATIN CAPITAL LETTER Z */

#define XK_0                             0x0030  /* U+0030 DIGIT ZERO */
#define XK_1                             0x0031  /* U+0031 DIGIT ONE */
#define XK_2                             0x0032  /* U+0032 DIGIT TWO */
#define XK_3                             0x0033  /* U+0033 DIGIT THREE */
#define XK_4                             0x0034  /* U+0034 DIGIT FOUR */
#define XK_5                             0x0035  /* U+0035 DIGIT FIVE */
#define XK_6                             0x0036  /* U+0036 DIGIT SIX */
#define XK_7                             0x0037  /* U+0037 DIGIT SEVEN */
#define XK_8                             0x0038  /* U+0038 DIGIT EIGHT */
#define XK_9                             0x0039  /* U+0039 DIGIT NINE */

#define XK_semicolon                     0x003b  /* U+003B SEMICOLON */
#define XK_apostrophe                    0x0027  /* U+0027 APOSTROPHE */
#define XK_equal                         0x003d  /* U+003D EQUALS SIGN */
#define XK_comma                         0x002c  /* U+002C COMMA */
#define XK_minus                         0x002d  /* U+002D HYPHEN-MINUS */
#define XK_period                        0x002e  /* U+002E FULL STOP */
#define XK_slash                         0x002f  /* U+002F SOLIDUS */
#define XK_grave                         0x0060  /* U+0060 GRAVE ACCENT */
#define XK_bracketleft                   0x005b  /* U+005B LEFT SQUARE BRACKET */
#define XK_bracketright                  0x005d  /* U+005D RIGHT SQUARE BRACKET */
#define XK_backslash                     0x005c  /* U+005C REVERSE SOLIDUS */

//////////////////////////////
// <xbc/xcb.h>
#define XCB_NONE 0L
#define XCB_COPY_FROM_PARENT 0L

typedef struct xcb_connection_t xcb_connection_t;

struct xcb_void_cookie_t {
 u32 sequence;
};
struct xcb_generic_event_t {
	u8 response_type;
	u8 pad0;
	u16 sequence;
	u32 pad[7];
	u32 full_sequence;
};
struct xcb_generic_error_t {
	u8 response_type;
	u8 error_code;
	u16 sequence;
	u32 resource_id;
	u16 minor_code;
	u8 major_code;
	u8 pad0;
	u32 pad[5];
	u32 full_sequence;
};

extern "C" {
i32 xcb_flush(xcb_connection_t* c);
i32 xcb_connection_has_error(xcb_connection_t* c);
const struct xcb_setup_t* xcb_get_setup(xcb_connection_t* c);
xcb_generic_event_t* xcb_poll_for_event(xcb_connection_t* c);
}

//////////////////////////////
// <xcb/xkb.h>
#define XCB_XKB_MAJOR_VERSION 1
#define XCB_XKB_MINOR_VERSION 0
#define XCB_CURRENT_TIME 0L

typedef u16 xcb_xkb_device_spec_t;
typedef struct xcb_connection_t xcb_connection_t;

struct xcb_xkb_get_controls_cookie_t { u32 sequence; };
struct xcb_xkb_use_extension_cookie_t { u32 sequence; };
struct xcb_xkb_per_client_flags_cookie_t { u32 sequence; };

enum xcb_xkb_id_t {
	XCB_XKB_ID_USE_CORE_KBD = 256,
	XCB_XKB_ID_USE_CORE_PTR = 512,
	XCB_XKB_ID_DFLT_XI_CLASS = 768,
	XCB_XKB_ID_DFLT_XI_ID = 1024,
	XCB_XKB_ID_ALL_XI_CLASS = 1280,
	XCB_XKB_ID_ALL_XI_ID = 1536,
	XCB_XKB_ID_XI_NONE = 65280
};
enum xcb_xkb_per_client_flag_t {
	XCB_XKB_PER_CLIENT_FLAG_DETECTABLE_AUTO_REPEAT = 1,
	XCB_XKB_PER_CLIENT_FLAG_GRABS_USE_XKB_STATE = 2,
	XCB_XKB_PER_CLIENT_FLAG_AUTO_RESET_CONTROLS = 4,
	XCB_XKB_PER_CLIENT_FLAG_LOOKUP_STATE_WHEN_GRABBED = 8,
	XCB_XKB_PER_CLIENT_FLAG_SEND_EVENT_USES_XKB_STATE = 16
};

struct xcb_xkb_get_controls_reply_t {
	u8 response_type;
	u8 deviceID;
	u16 sequence;
	u32 length;
	u8 mouseKeysDfltBtn;
	u8 numGroups;
	u8 groupsWrap;
	u8 internalModsMask;
	u8 ignoreLockModsMask;
	u8 internalModsRealMods;
	u8 ignoreLockModsRealMods;
	u8 pad0;
	u16 internalModsVmods;
	u16 ignoreLockModsVmods;
	u16 repeatDelay;
	u16 repeatInterval;
	u16 slowKeysDelay;
	u16 debounceDelay;
	u16 mouseKeysDelay;
	u16 mouseKeysInterval;
	u16 mouseKeysTimeToMax;
	u16 mouseKeysMaxSpeed;
	i16 mouseKeysCurve;
	u16 accessXOption;
	u16 accessXTimeout;
	u16 accessXTimeoutOptionsMask;
	u16 accessXTimeoutOptionsValues;
	u8 pad1[2];
	u32 accessXTimeoutMask;
	u32 accessXTimeoutValues;
	u32 enabledControls;
	u8 perKeyRepeat[32];
};

extern "C" {
xcb_connection_t* xcb_connect(const char* displayname, i32* screenp);
u32 xcb_generate_id(xcb_connection_t* c);
xcb_xkb_use_extension_cookie_t xcb_xkb_use_extension(xcb_connection_t* c, u16 wantedMajor, u16 wantedMinor);
xcb_xkb_per_client_flags_cookie_t xcb_xkb_per_client_flags(xcb_connection_t* c, xcb_xkb_device_spec_t deviceSpec, u32 change, u32 value, u32 ctrlsToChange, u32 autoCtrls, u32 autoCtrlsValues);
xcb_xkb_get_controls_cookie_t xcb_xkb_get_controls(xcb_connection_t* c, xcb_xkb_device_spec_t deviceSpec);
xcb_xkb_get_controls_reply_t* xcb_xkb_get_controls_reply(xcb_connection_t* c, xcb_xkb_get_controls_cookie_t cookie, xcb_generic_error_t** e);
xcb_generic_event_t* xcb_wait_for_event(xcb_connection_t* c);
}

//////////////////////////////
// <xproto.h>
#define XCB_SELECTION_NOTIFY 31
#define XCB_GE_GENERIC 35

#define XCB_KEY_PRESS 2
#define XCB_KEY_RELEASE 3
#define XCB_BUTTON_PRESS 4
#define XCB_BUTTON_RELEASE 5
#define XCB_MOTION_NOTIFY 6
#define XCB_CLIENT_MESSAGE 33
#define XCB_CONFIGURE_NOTIFY 22
#define XCB_SELECTION_REQUEST 30

typedef u32 xcb_keysym_t;
typedef u8 xcb_keycode_t;
typedef u32 xcb_timestamp_t;
typedef u32 xcb_window_t;
typedef u32 xcb_atom_t;
typedef u32 xcb_colormap_t;
typedef u32 xcb_visualid_t;
typedef u8 xcb_button_t;
typedef u32 xcb_pixmap_t;
typedef u32 xcb_drawable_t;
typedef u32 xcb_cursor_t;

struct xcb_grab_pointer_cookie_t { u32 sequence; };
struct xcb_get_property_cookie_t { u32 sequence; };
struct xcb_intern_atom_cookie_t { u32 sequence; };

enum xcb_grab_mode_t {
	XCB_GRAB_MODE_SYNC = 0,
	XCB_GRAB_MODE_ASYNC = 1
};
enum xcb_get_property_type_t {
	XCB_GET_PROPERTY_TYPE_ANY = 0
};
enum xcb_window_class_t {
	XCB_WINDOW_CLASS_COPY_FROM_PARENT = 0,
	XCB_WINDOW_CLASS_INPUT_OUTPUT = 1,
	XCB_WINDOW_CLASS_INPUT_ONLY = 2
};
enum xcb_cw_t {
	XCB_CW_BACK_PIXEL = 2,
	XCB_CW_EVENT_MASK = 2048,
	XCB_CW_CURSOR = 16384
};
enum xcb_event_mask_t {
	XCB_EVENT_MASK_NO_EVENT = 0,
	XCB_EVENT_MASK_KEY_PRESS = 1,
	XCB_EVENT_MASK_KEY_RELEASE = 2,
	XCB_EVENT_MASK_BUTTON_PRESS = 4,
	XCB_EVENT_MASK_BUTTON_RELEASE = 8,
	XCB_EVENT_MASK_POINTER_MOTION = 64,
	XCB_EVENT_MASK_POINTER_MOTION_HINT = 128,
	XCB_EVENT_MASK_EXPOSURE = 32768,
	XCB_EVENT_MASK_FOCUS_CHANGE = 2097152,
	XCB_EVENT_MASK_STRUCTURE_NOTIFY = 131072,
};
enum xcb_atom_enum_t {
	XCB_ATOM_NONE = 0,
	XCB_ATOM_ANY = 0,
	XCB_ATOM_PRIMARY = 1,
	XCB_ATOM_SECONDARY = 2,
	XCB_ATOM_ARC = 3,
	XCB_ATOM_ATOM = 4,
	XCB_ATOM_BITMAP = 5,
	XCB_ATOM_CARDINAL = 6,
	XCB_ATOM_COLORMAP = 7,
	XCB_ATOM_CURSOR = 8,
	XCB_ATOM_CUT_BUFFER0 = 9,
	XCB_ATOM_CUT_BUFFER1 = 10,
	XCB_ATOM_CUT_BUFFER2 = 11,
	XCB_ATOM_CUT_BUFFER3 = 12,
	XCB_ATOM_CUT_BUFFER4 = 13,
	XCB_ATOM_CUT_BUFFER5 = 14,
	XCB_ATOM_CUT_BUFFER6 = 15,
	XCB_ATOM_CUT_BUFFER7 = 16,
	XCB_ATOM_DRAWABLE = 17,
	XCB_ATOM_FONT = 18,
	XCB_ATOM_INTEGER = 19,
	XCB_ATOM_PIXMAP = 20,
	XCB_ATOM_POINT = 21,
	XCB_ATOM_RECTANGLE = 22,
	XCB_ATOM_RESOURCE_MANAGER = 23,
	XCB_ATOM_RGB_COLOR_MAP = 24,
	XCB_ATOM_RGB_BEST_MAP = 25,
	XCB_ATOM_RGB_BLUE_MAP = 26,
	XCB_ATOM_RGB_DEFAULT_MAP = 27,
	XCB_ATOM_RGB_GRAY_MAP = 28,
	XCB_ATOM_RGB_GREEN_MAP = 29,
	XCB_ATOM_RGB_RED_MAP = 30,
	XCB_ATOM_STRING = 31,
	XCB_ATOM_VISUALID = 32,
	XCB_ATOM_WINDOW = 33,
	XCB_ATOM_WM_COMMAND = 34,
	XCB_ATOM_WM_HINTS = 35,
	XCB_ATOM_WM_CLIENT_MACHINE = 36,
	XCB_ATOM_WM_ICON_NAME = 37,
	XCB_ATOM_WM_ICON_SIZE = 38,
	XCB_ATOM_WM_NAME = 39,
	XCB_ATOM_WM_NORMAL_HINTS = 40,
	XCB_ATOM_WM_SIZE_HINTS = 41,
	XCB_ATOM_WM_ZOOM_HINTS = 42,
	XCB_ATOM_MIN_SPACE = 43,
	XCB_ATOM_NORM_SPACE = 44,
	XCB_ATOM_MAX_SPACE = 45,
	XCB_ATOM_END_SPACE = 46,
	XCB_ATOM_SUPERSCRIPT_X = 47,
	XCB_ATOM_SUPERSCRIPT_Y = 48,
	XCB_ATOM_SUBSCRIPT_X = 49,
	XCB_ATOM_SUBSCRIPT_Y = 50,
	XCB_ATOM_UNDERLINE_POSITION = 51,
	XCB_ATOM_UNDERLINE_THICKNESS = 52,
	XCB_ATOM_STRIKEOUT_ASCENT = 53,
	XCB_ATOM_STRIKEOUT_DESCENT = 54,
	XCB_ATOM_ITALIC_ANGLE = 55,
	XCB_ATOM_X_HEIGHT = 56,
	XCB_ATOM_QUAD_WIDTH = 57,
	XCB_ATOM_WEIGHT = 58,
	XCB_ATOM_POINT_SIZE = 59,
	XCB_ATOM_RESOLUTION = 60,
	XCB_ATOM_COPYRIGHT = 61,
	XCB_ATOM_NOTICE = 62,
	XCB_ATOM_FONT_NAME = 63,
	XCB_ATOM_FAMILY_NAME = 64,
	XCB_ATOM_FULL_NAME = 65,
	XCB_ATOM_CAP_HEIGHT = 66,
	XCB_ATOM_WM_CLASS = 67,
	XCB_ATOM_WM_TRANSIENT_FOR = 68
};
enum xcb_prop_mode_t {
	XCB_PROP_MODE_REPLACE = 0,
};

union xcb_client_message_data_t {
	u8 data8[20];
	u16 data16[10];
	u32 data32[5];
};

struct xcb_client_message_event_t {
	u8 response_type;
	u8 format;
	u16 sequence;
	xcb_window_t window;
	xcb_atom_t type;
	xcb_client_message_data_t data;
};
struct xcb_ge_generic_event_t {
	u8 response_type;
	u8 extension;
	u16 sequence;
	u32 length;
	u16 event_type;
	u8 pad0[22];
	u32 full_sequence;
};
struct xcb_key_press_event_t {
	u8 response_type;
	xcb_keycode_t detail;
	u16 sequence;
	xcb_timestamp_t time;
	xcb_window_t root;
	xcb_window_t event;
	xcb_window_t child;
	i16 root_x;
	i16 root_y;
	i16 event_x;
	i16 event_y;
	u16 state;
	u8 same_screen;
	u8 pad0;
};
struct xcb_motion_notify_event_t {
	u8 response_type;
	u8 detail;
	u16 sequence;
	xcb_timestamp_t time;
	xcb_window_t root;
	xcb_window_t event;
	xcb_window_t child;
	i16 root_x;
	i16 root_y;
	i16 event_x;
	i16 event_y;
	u16 state;
	u8 same_screen;
	u8 pad0;
};
struct xcb_configure_notify_event_t {
	u8 response_type;
	u8 pad0;
	u16 sequence;
	xcb_window_t event;
	xcb_window_t window;
	xcb_window_t above_sibling;
	i16 x;
	i16 y;
	u16 width;
	u16 height;
	u16 border_width;
	u8 override_redirect;
	u8 pad1;
};
typedef struct xcb_selection_request_event_t {
	u8 response_type;
	u8 pad0;
	u16 sequence;
	xcb_timestamp_t time;
	xcb_window_t owner;
	xcb_window_t requestor;
	xcb_atom_t selection;
	xcb_atom_t target;
	xcb_atom_t property;
} xcb_selection_request_event_t;
typedef struct xcb_selection_notify_event_t {
	u8 response_type;
	u8 pad0;
	u16 sequence;
	xcb_timestamp_t time;
	xcb_window_t requestor;
	xcb_atom_t selection;
	xcb_atom_t target;
	xcb_atom_t property;
} xcb_selection_notify_event_t;
typedef struct xcb_button_press_event_t {
	u8 response_type;
	xcb_button_t detail;
	u16 sequence;
	xcb_timestamp_t time;
	xcb_window_t root;
	xcb_window_t event;
	xcb_window_t child;
	i32 root_x;
	i32 root_y;
	i32 event_x;
	i32 event_y;
	u16 state;
	u8 same_screen;
	u8 pad0;
} xcb_button_press_event_t;

struct xcb_screen_t {
	xcb_window_t root;
	xcb_colormap_t default_colormap;
	u32 white_pixel;
	u32 black_pixel;
	u32 current_input_masks;
	u16 width_in_pixels;
	u16 height_in_pixels;
	u16 width_in_millimeters;
	u16 height_in_millimeters;
	u16 min_installed_maps;
	u16 max_installed_maps;
	xcb_visualid_t root_visual;
	u8 backing_stores;
	u8 save_unders;
	u8 root_depth;
	u8 allowed_depths_len;
};

struct xcb_intern_atom_reply_t {
	u8 response_type;
	u8 pad0;
	u16 sequence;
	u32 length;
	xcb_atom_t atom;
};

struct xcb_screen_iterator_t {
	xcb_screen_t* data;
	i32 rem;
	i32 index;
};

struct xcb_get_property_reply_t {
	u8 response_type;
	u8 format;
	u16 sequence;
	u32 length;
	xcb_atom_t type;
	u32 bytes_after;
	u32 value_len;
	u8 pad0[12];
};

extern "C" {
xcb_intern_atom_cookie_t xcb_intern_atom(xcb_connection_t* c, u8 only_if_exists, u16 name_len, const char* name);
xcb_intern_atom_reply_t* xcb_intern_atom_reply(xcb_connection_t* c, xcb_intern_atom_cookie_t cookie /**< */, xcb_generic_error_t** e);
xcb_void_cookie_t xcb_change_property(xcb_connection_t* c, u8 mode, xcb_window_t window, xcb_atom_t property, xcb_atom_t type, u8 format, u32 data_len, const void* data);
xcb_void_cookie_t xcb_send_event(xcb_connection_t* c, u8 propagate, xcb_window_t destination, u32 event_mask, const char* event);
xcb_screen_iterator_t xcb_setup_roots_iterator(const xcb_setup_t* R);
xcb_void_cookie_t xcb_create_window(xcb_connection_t* c,
	u8 depth,
	xcb_window_t wid,
	xcb_window_t parent,
	i16 x,
	i16 y,
	u16 width,
	u16 height,
	u16 border_width,
	u16 _class,
	xcb_visualid_t visual,
	u32 value_mask,
	const void* value_list);
xcb_void_cookie_t xcb_create_cursor(
	xcb_connection_t* c,
	xcb_cursor_t cid,
	xcb_pixmap_t source,
	xcb_pixmap_t mask,
	u16 fore_red,
	u16 fore_green,
	u16 fore_blue,
	u16 back_red,
	u16 back_green,
	u16 back_blue,
	u16 x,
	u16 y);
xcb_grab_pointer_cookie_t xcb_grab_pointer(
	xcb_connection_t* c,
	u8 owner_events,
	xcb_window_t grab_window,
	u16 event_mask,
	u8 pointer_mode,
	u8 keyboard_mode,
	xcb_window_t confine_to,
	xcb_cursor_t cursor,
	xcb_timestamp_t time);
xcb_void_cookie_t xcb_warp_pointer(
	xcb_connection_t* c,
	xcb_window_t src_window,
	xcb_window_t dst_window,
	i16 src_x,
	i16 src_y,
	u16 src_width,
	u16 src_height,
	i16 dst_x,
	i16 dst_y);

xcb_void_cookie_t xcb_map_window(xcb_connection_t* c, xcb_window_t window);
xcb_void_cookie_t xcb_set_selection_owner(xcb_connection_t* c, xcb_window_t owner, xcb_atom_t selection, xcb_timestamp_t time);
xcb_void_cookie_t xcb_convert_selection(xcb_connection_t* c, xcb_window_t requestor, xcb_atom_t selection, xcb_atom_t target, xcb_atom_t property, xcb_timestamp_t time);
xcb_get_property_cookie_t xcb_get_property(xcb_connection_t* c, u8 _delete, xcb_window_t window, xcb_atom_t property, xcb_atom_t type, u32 long_offset, u32 long_length);
xcb_get_property_reply_t* xcb_get_property_reply(xcb_connection_t* c, xcb_get_property_cookie_t cookie, xcb_generic_error_t** e);
void* xcb_get_property_value(const xcb_get_property_reply_t* R);
i32 xcb_get_property_value_length(const xcb_get_property_reply_t* R);
xcb_void_cookie_t xcb_change_window_attributes(xcb_connection_t* c, xcb_window_t window, u32 value_mask, const void* value_list);
xcb_void_cookie_t xcb_create_pixmap(xcb_connection_t* c, u8 depth, xcb_pixmap_t pid, xcb_drawable_t drawable, u16 width, u16 height);
xcb_void_cookie_t xcb_ungrab_pointer(xcb_connection_t* c, xcb_timestamp_t time);
}

//////////////////////////////
// <xcb/xcb_keysyms.h>
typedef struct _XCBKeySymbols xcb_key_symbols_t;
extern "C" {
	xcb_keysym_t xcb_key_symbols_get_keysym(xcb_key_symbols_t* syms, xcb_keycode_t keycode, i32 col);
	xcb_key_symbols_t* xcb_key_symbols_alloc(xcb_connection_t* c);
}

//////////////////////////////
// <xcb/xinput.h>
#define XCB_INPUT_RAW_MOTION 17

typedef u16 xcb_input_device_id_t;

enum {
	XCB_INPUT_XI_EVENT_MASK_RAW_MOTION = 131072,
};

enum xcb_input_device_t {
	XCB_INPUT_DEVICE_ALL = 0,
	XCB_INPUT_DEVICE_ALL_MASTER = 1
};

struct xcb_input_raw_button_press_event_t {
	u8 response_type;
	u8 extension;
	u16 sequence;
	u32 length;
	u16 event_type;
	xcb_input_device_id_t deviceid;
	xcb_timestamp_t time;
	u32 detail;
	xcb_input_device_id_t sourceid;
	u16 valuators_len;
	u32 flags;
	u8 pad0[4];
	u32 full_sequence;
};
typedef xcb_input_raw_button_press_event_t xcb_input_raw_motion_event_t;

struct xcb_input_event_mask_t {
	xcb_input_device_id_t deviceid;
	u16              mask_len;
};

extern "C" {
	xcb_void_cookie_t xcb_input_xi_select_events(xcb_connection_t* c, xcb_window_t window, u16 num_mask, const xcb_input_event_mask_t* masks);
}

enum {
	X11_Button_Left = 1,
	X11_Button_Middle = 2,
	X11_Button_Right = 3,
	X11_Button_WheelUp = 4,
	X11_Button_WheelDown = 5,
	X11_Button_WheelLeft = 6,
	X11_Button_WheelRight = 7,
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
	u64 cur_keys[(Key_COUNT+63)/64];
	u64 prev_keys[(Key_COUNT+63)/64];
	MouseState cur_mouse;
	MouseState prev_mouse;
	V2 wheel;
	i32 mouse_x_delta;
	i32 mouse_y_delta;
	f32 key_repeat_delay_s;
	f32 key_repeat_interval_s;
	Array<OS_InputEvent, 128> input_events;
	Array<xcb_generic_event_t*, 128> xcb_events;
	OS_Modifiers modifiers;
	OS_InputEvent last_key_event;
	f32 key_repeat_delay_time;
#define IMGUI_TMP_BUF_SIZE 512
	u8 imgui_tmp_clipbuf[IMGUI_TMP_BUF_SIZE];
};

unit_local_var X11State gfx_st;

Key lnx_x11_keycode_translate(u32 keysym) {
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

u8 os_key_to_character(Key key, OS_Modifiers modifiers) {
	b32 shift = modifiers & OS_Modifier_Shift;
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
	xcb_intern_atom_reply_t* reply = xcb_intern_atom_reply(gfx_st.connection, cookie, nil);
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
			xcb_change_property(g.connection, XCB_PROP_MODE_REPLACE, req->requestor, prop, req->target, 8, g.clipboard.str_to_write.pos, g.clipboard.str_to_write.str);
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
	if(bitset_get(k, Key_LShift)|| bitset_get(k, Key_RShift))   m |= OS_Modifier_Shift;
	if(bitset_get(k, Key_LAlt)  || bitset_get(k, Key_RAlt))     m |= OS_Modifier_Alt;
	if(bitset_get(k, Key_LCtrl) || bitset_get(k, Key_RControl)) m |= OS_Modifier_Ctrl;
	b32 changed = m != g.modifiers;
	g.modifiers = m;
	return changed;
}

unit_local void lnx_x11_handle_key(xcb_keycode_t keycode, b32 pressed) {
	var& g = gfx_st;
	xcb_keysym_t sym = xcb_key_symbols_get_keysym(g.key_symbols, keycode, 0);
	Key key = lnx_x11_keycode_translate(sym);
	if(key == Key_None) return;
	if(g.last_key_event.is_pressed) {
		if(time_now - g.key_repeat_delay_time > g.key_repeat_delay_s) {
			if(time_now_tick(g.key_repeat_interval_s)) {
				array_push(g.input_events, {
					.type = OS_EventType_Text,
					.codepoint = os_key_to_character(key, g.modifiers),
				});
			}
		}
	}
	if(pressed && bitset_get(g.cur_keys, key)) return;
	bitset_assign(g.cur_keys, key, pressed);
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
		default: return;
		case X11_Button_Left:   ev.mouse_button = MouseButton_Left;   break;
		case X11_Button_Middle: ev.mouse_button = MouseButton_Middle; break;
		case X11_Button_Right:  ev.mouse_button = MouseButton_Right;  break;
		case X11_Button_WheelUp: 		 g.wheel.y = ev.y = 1;  goto push;
		case X11_Button_WheelDown:  g.wheel.y = ev.y = -1; goto push;
		case X11_Button_WheelLeft:  g.wheel.x = ev.x = 1;  goto push;
		case X11_Button_WheelRight: g.wheel.x = ev.x = -1; goto push;
		push:
		ev.type = OS_EventType_Wheel;
		ev.x = 
		array_push(g.input_events, ev);
		return;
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
	g.connection = xcb_connect(nil, &screen_number);
	xcb_connection_has_error(g.connection);
	const xcb_setup_t* setup = xcb_get_setup(g.connection);
	xcb_screen_iterator_t iter = xcb_setup_roots_iterator(setup);
	g.screen = iter.data;
	g.screen_width = iter.data->width_in_pixels;
	g.screen_height = iter.data->height_in_pixels;

	// Window creation ---------------------------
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

	// Clipboard ---------------------------
	g.clipboard.atom = lnx_x11_intern_atom("CLIPBOARD");
	g.clipboard.targets_atom = lnx_x11_intern_atom("TARGETS");
	g.clipboard.utf8_atom = lnx_x11_intern_atom("UTF8_STRING");
	g.clipboard.property_atom = lnx_x11_intern_atom("XSEL_DATA");
	g.clipboard.str_to_write = dstr_make(g.arena);
	g.clipboard.str_to_read = dstr_make(g.arena);

	// Keysym extension
	g.key_symbols = xcb_key_symbols_alloc(g.connection);

	// detect autorepeat extension ---------------------------
	xcb_xkb_use_extension(g.connection, XCB_XKB_MAJOR_VERSION, XCB_XKB_MINOR_VERSION);
	xcb_xkb_per_client_flags(g.connection,
		XCB_XKB_ID_USE_CORE_KBD,
		XCB_XKB_PER_CLIENT_FLAG_DETECTABLE_AUTO_REPEAT,
		XCB_XKB_PER_CLIENT_FLAG_DETECTABLE_AUTO_REPEAT,
		0, 0, 0);

	// Raw mouse input ---------------------------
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
	xcb_xkb_get_controls_reply_t* reply = xcb_xkb_get_controls_reply(g.connection, cookie, nil);
	g.key_repeat_delay_s = f32(reply->repeatDelay) / 1000;
	g.key_repeat_interval_s = f32(reply->repeatInterval) / 1000;

	xcb_flush(g.connection);
}

void os_pump_messages() {
	var& g = gfx_st;
	mem_copy_struct(&gfx_st.prev_keys, &gfx_st.cur_keys);
	mem_copy_struct(&gfx_st.prev_mouse, &gfx_st.cur_mouse);
	array_clear(g.input_events);
	g.wheel = {};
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
				// log_info("%i %i", dx, dy);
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
			xcb_get_property_reply_t* reply = xcb_get_property_reply(g.connection, cookie, nil);
			if(reply) {
				u8* data = (u8*)xcb_get_property_value(reply);
				u32 len = xcb_get_property_value_length(reply);
				dstr_push(g.clipboard.str_to_read, {data, len});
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

// Cursor ---------------------------
void os_cursor_show() {
	var& g = gfx_st;
	u32 values[] = {XCB_NONE};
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
	u32 values[] = {g.blank_cursor};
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

// Input ---------------------------
Slice<OS_InputEvent> os_get_input_events() { return slice(gfx_st.input_events); }
u64* os_get_keys() { return gfx_st.cur_keys; }
OS_Modifiers os_key_modifiers() { return gfx_st.modifiers; }
f32 os_key_repeat_delay() { return gfx_st.key_repeat_delay_s; }
f32 os_key_repeat_interval() { return gfx_st.key_repeat_interval_s; }

b32 os_key_down(Key key)                         { return bitset_get(gfx_st.cur_keys, key) == true; }
b32 os_key_up(Key key)                           { return bitset_get(gfx_st.cur_keys, key) == false; }
b32 os_key_was_down(Key key)                     { return bitset_get(gfx_st.prev_keys, key) == true; }
b32 os_key_was_up(Key key)                       { return bitset_get(gfx_st.prev_keys, key) == false; }
b32 os_key_pressed(Key key)                      { return os_key_down(key) && os_key_was_up(key); }
b32 os_key_released(Key key)                     { return os_key_up(key) && os_key_was_down(key); }

b32 os_mouse_is_button_down(MouseButton button)     { return gfx_st.cur_mouse.buttons[button] == true; }
b32 os_mouse_is_button_up(MouseButton button)       { return gfx_st.cur_mouse.buttons[button] == false; }
b32 os_mouse_was_button_down(MouseButton button)    { return gfx_st.prev_mouse.buttons[button] == true; }
b32 os_mouse_was_button_up(MouseButton button)      { return gfx_st.prev_mouse.buttons[button] == false; }
b32 os_mouse_is_button_pressed(MouseButton button)  { return os_mouse_is_button_down(button) && os_mouse_was_button_up(button); }
b32 os_mouse_is_button_released(MouseButton button) { return os_mouse_is_button_up(button) && os_mouse_was_button_down(button); }
V2  os_mouse_pos()                              				{ return {gfx_st.cur_mouse.x, gfx_st.cur_mouse.y}; }
V2  os_mouse_wheel()                            				{ return gfx_st.wheel; }
V2  os_mouse_dt()                            							{ return {f32(gfx_st.mouse_x_delta), f32(gfx_st.mouse_y_delta)}; }

const char* imgui_platform_get_clipboard_text(struct ImGuiContext* ctx) {
	var& g = gfx_st;
	String res = os_clipboard_text_get();
	Assert(res.size-1 < IMGUI_TMP_BUF_SIZE);
	mem_copy(g.imgui_tmp_clipbuf, res.str, res.size);
	g.imgui_tmp_clipbuf[res.size] = 0;
	return (const char*)g.imgui_tmp_clipbuf;
}

void imgui_platform_set_clipboard_text(struct ImGuiContext* ctx, const char* text) { os_clipboard_text_set(text); }

