/* See LICENSE file for copyright and license details. */
#include "common.h"


void
clean_text(char *text)
{
	size_t r, w;
	for (r = 0u, w = 0u; text[r]; r++)
		if (' ' <= text[r] && text[r] < 0x7F)
			text[w++] = text[r];
	while (text[w])
		text[w++] = '\0';
}


int
is_text_clean(const char *text)
{
	for (; *text; text++)
		if (' ' > *text || *text >= 0x7F)
			return 0;
	return 1;
}


int
parse_port(uint16_t *port_out, const char *s)
{
	char *end;

	if ('1' > *s || *s > '9')
		return -1;

	errno = 0;
	*port_out = libsimple_strtou16(s, &end, 10);
	if (errno || *end)
		return -1;

	return 0;
}


int
atomic_write(int fd, const void *msg, size_t len, const char *fname)
{
	ssize_t r;
again:
	r = write(fd, msg, len);
	if (r < 0) {
		if (errno == EINTR)
			goto again;
		weprintf("write %s:", fname);
	} else if ((size_t)r != len) {
		weprintf("write %s: write truncated", fname);
	} else {
		return 0;
	}
	return -1;
}


int
atomic_read(int fd, void *msg, size_t len, const char *fname)
{
	ssize_t r;
again:
	r = read(fd, msg, len);
	if (r <= 0) {
		if (!r)
			errno = ENODEV;
		else if (errno == EINTR)
			goto again;
		weprintf("read %s:", fname);
	} else if ((size_t)r != len) {
		weprintf("read %s: read truncated", fname);
	} else {
		return 0;
	}
	return -1;
}


#ifdef TRACING_ENABLED
const char *
event_to_string(const struct input_event *ev)
{
# define CASE(E) case E: i += (size_t)sprintf(&buf[i], "%s ", #E); break
# define KEY(E) case E: i += (size_t)sprintf(&buf[i], "%s (%u) ", #E, (unsigned)E); break
# define KEY2(E, ALT) case E: i += (size_t)sprintf(&buf[i], "%s/%s (%u) ", #E, #ALT, (unsigned)E); break

	static char buf[256];
	size_t i = 0u;

	switch (ev->type) {
	case EV_SYN:
		i += (size_t)sprintf(&buf[i], "EV_SYN ");
		switch (ev->code) {
			CASE(SYN_REPORT);
			CASE(SYN_CONFIG);
			CASE(SYN_MT_REPORT);
			CASE(SYN_DROPPED);
		default:
			goto unknown_code;
		}
		goto unknown_value;

	case EV_KEY:
		i += (size_t)sprintf(&buf[i], "EV_KEY ");
		switch (ev->code) {
			/* TODO some of these are named after the US layout */
			KEY(KEY_RESERVED);
			KEY(KEY_ESC);
			KEY(KEY_1);
			KEY(KEY_2);
			KEY(KEY_3);
			KEY(KEY_4);
			KEY(KEY_5);
			KEY(KEY_6);
			KEY(KEY_7);
			KEY(KEY_8);
			KEY(KEY_9);
			KEY(KEY_0);
			KEY(KEY_MINUS);
			KEY(KEY_EQUAL);
			KEY(KEY_BACKSPACE);
			KEY(KEY_TAB);
			KEY(KEY_Q);
			KEY(KEY_W);
			KEY(KEY_E);
			KEY(KEY_R);
			KEY(KEY_T);
			KEY(KEY_Y);
			KEY(KEY_U);
			KEY(KEY_I);
			KEY(KEY_O);
			KEY(KEY_P);
			KEY(KEY_LEFTBRACE);
			KEY(KEY_RIGHTBRACE);
			KEY(KEY_ENTER);
			KEY(KEY_LEFTCTRL);
			KEY(KEY_A);
			KEY(KEY_S);
			KEY(KEY_D);
			KEY(KEY_F);
			KEY(KEY_G);
			KEY(KEY_H);
			KEY(KEY_J);
			KEY(KEY_K);
			KEY(KEY_L);
			KEY(KEY_SEMICOLON);
			KEY(KEY_APOSTROPHE);
			KEY(KEY_GRAVE);
			KEY(KEY_LEFTSHIFT);
			KEY(KEY_BACKSLASH);
			KEY(KEY_Z);
			KEY(KEY_X);
			KEY(KEY_C);
			KEY(KEY_V);
			KEY(KEY_B);
			KEY(KEY_N);
			KEY(KEY_M);
			KEY(KEY_COMMA);
			KEY(KEY_DOT);
			KEY(KEY_SLASH);
			KEY(KEY_RIGHTSHIFT);
			KEY(KEY_KPASTERISK);
			KEY(KEY_LEFTALT);
			KEY(KEY_SPACE);
			KEY(KEY_CAPSLOCK);
			KEY(KEY_F1);
			KEY(KEY_F2);
			KEY(KEY_F3);
			KEY(KEY_F4);
			KEY(KEY_F5);
			KEY(KEY_F6);
			KEY(KEY_F7);
			KEY(KEY_F8);
			KEY(KEY_F9);
			KEY(KEY_F10);
			KEY(KEY_NUMLOCK);
			KEY(KEY_SCROLLLOCK);
			KEY(KEY_KP7);
			KEY(KEY_KP8);
			KEY(KEY_KP9);
			KEY(KEY_KPMINUS);
			KEY(KEY_KP4);
			KEY(KEY_KP5);
			KEY(KEY_KP6);
			KEY(KEY_KPPLUS);
			KEY(KEY_KP1);
			KEY(KEY_KP2);
			KEY(KEY_KP3);
			KEY(KEY_KP0);
			KEY(KEY_KPDOT);
			KEY(KEY_ZENKAKUHANKAKU);
			KEY(KEY_102ND);
			KEY(KEY_F11);
			KEY(KEY_F12);
			KEY(KEY_RO);
			KEY(KEY_KATAKANA);
			KEY(KEY_HIRAGANA);
			KEY(KEY_HENKAN);
			KEY(KEY_KATAKANAHIRAGANA);
			KEY(KEY_MUHENKAN);
			KEY(KEY_KPJPCOMMA);
			KEY(KEY_KPENTER);
			KEY(KEY_RIGHTCTRL);
			KEY(KEY_KPSLASH);
			KEY(KEY_SYSRQ);
			KEY(KEY_RIGHTALT);
			KEY(KEY_LINEFEED);
			KEY(KEY_HOME);
			KEY(KEY_UP);
			KEY(KEY_PAGEUP);
			KEY(KEY_LEFT);
			KEY(KEY_RIGHT);
			KEY(KEY_END);
			KEY(KEY_DOWN);
			KEY(KEY_PAGEDOWN);
			KEY(KEY_INSERT);
			KEY(KEY_DELETE);
			KEY(KEY_MACRO);
			KEY(KEY_MUTE);
			KEY(KEY_VOLUMEDOWN);
			KEY(KEY_VOLUMEUP);
			KEY(KEY_POWER);
			KEY(KEY_KPEQUAL);
			KEY(KEY_KPPLUSMINUS);
			KEY(KEY_PAUSE);
			KEY(KEY_SCALE);
			KEY(KEY_KPCOMMA);
			KEY(KEY_HANGEUL);
			KEY(KEY_HANJA);
			KEY(KEY_YEN);
			KEY(KEY_LEFTMETA);
			KEY(KEY_RIGHTMETA);
			KEY(KEY_COMPOSE);

# ifdef KEY_STOP
			KEY(KEY_STOP);
# endif
# ifdef KEY_AGAIN
			KEY(KEY_AGAIN);
# endif
# ifdef KEY_PROPS
			KEY(KEY_PROPS);
# endif
# ifdef KEY_UNDO
			KEY(KEY_UNDO);
# endif
# ifdef KEY_FRONT
			KEY(KEY_FRONT);
# endif
# ifdef KEY_COPY
			KEY(KEY_COPY);
# endif
# ifdef KEY_OPEN
			KEY(KEY_OPEN);
# endif
# ifdef KEY_PASTE
			KEY(KEY_PASTE);
# endif
# ifdef KEY_FIND
			KEY(KEY_FIND);
# endif
# ifdef KEY_CUT
			KEY(KEY_CUT);
# endif
# ifdef KEY_HELP
			KEY(KEY_HELP);
# endif
# ifdef KEY_MENU
			KEY(KEY_MENU);
# endif
# ifdef KEY_CALC
			KEY(KEY_CALC);
# endif
# ifdef KEY_SETUP
			KEY(KEY_SETUP);
# endif
# ifdef KEY_SLEEP
			KEY(KEY_SLEEP);
# endif
# ifdef KEY_WAKEUP
			KEY(KEY_WAKEUP);
# endif
# ifdef KEY_FILE
			KEY(KEY_FILE);
# endif
# ifdef KEY_SENDFILE
			KEY(KEY_SENDFILE);
# endif
# ifdef KEY_DELETEFILE
			KEY(KEY_DELETEFILE);
# endif
# ifdef KEY_XFER
			KEY(KEY_XFER);
# endif
# ifdef KEY_PROG1
			KEY(KEY_PROG1);
# endif
# ifdef KEY_PROG2
			KEY(KEY_PROG2);
# endif
# ifdef KEY_WWW
			KEY(KEY_WWW);
# endif
# ifdef KEY_MSDOS
			KEY(KEY_MSDOS);
# endif
# ifdef KEY_COFFEE
			KEY(KEY_COFFEE);
# endif
# ifdef KEY_ROTATE_DISPLAY
			KEY(KEY_ROTATE_DISPLAY);
# endif
# ifdef KEY_CYCLEWINDOWS
			KEY(KEY_CYCLEWINDOWS);
# endif
# ifdef KEY_MAIL
			KEY(KEY_MAIL);
# endif
# ifdef KEY_BOOKMARKS
			KEY(KEY_BOOKMARKS);
# endif
# ifdef KEY_COMPUTER
			KEY(KEY_COMPUTER);
# endif
# ifdef KEY_BACK
			KEY(KEY_BACK);
# endif
# ifdef KEY_FORWARD
			KEY(KEY_FORWARD);
# endif
# ifdef KEY_CLOSECD
			KEY(KEY_CLOSECD);
# endif
# ifdef KEY_EJECTCD
			KEY(KEY_EJECTCD);
# endif
# ifdef KEY_EJECTCLOSECD
			KEY(KEY_EJECTCLOSECD);
# endif
# ifdef KEY_NEXTSONG
			KEY(KEY_NEXTSONG);
# endif
# ifdef KEY_PLAYPAUSE
			KEY(KEY_PLAYPAUSE);
# endif
# ifdef KEY_PREVIOUSSONG
			KEY(KEY_PREVIOUSSONG);
# endif
# ifdef KEY_STOPCD
			KEY(KEY_STOPCD);
# endif
# ifdef KEY_RECORD
			KEY(KEY_RECORD);
# endif
# ifdef KEY_REWIND
			KEY(KEY_REWIND);
# endif
# ifdef KEY_PHONE
			KEY(KEY_PHONE);
# endif
# ifdef KEY_ISO
			KEY(KEY_ISO);
# endif
# ifdef KEY_CONFIG
			KEY(KEY_CONFIG);
# endif
# ifdef KEY_HOMEPAGE
			KEY(KEY_HOMEPAGE);
# endif
# ifdef KEY_REFRESH
			KEY(KEY_REFRESH);
# endif
# ifdef KEY_EXIT
			KEY(KEY_EXIT);
# endif
# ifdef KEY_MOVE
			KEY(KEY_MOVE);
# endif
# ifdef KEY_EDIT
			KEY(KEY_EDIT);
# endif
# ifdef KEY_SCROLLUP
			KEY(KEY_SCROLLUP);
# endif
# ifdef KEY_SCROLLDOWN
			KEY(KEY_SCROLLDOWN);
# endif
# ifdef KEY_KPLEFTPAREN
			KEY(KEY_KPLEFTPAREN);
# endif
# ifdef KEY_KPRIGHTPAREN
			KEY(KEY_KPRIGHTPAREN);
# endif
# ifdef KEY_NEW
			KEY(KEY_NEW);
# endif
# ifdef KEY_REDO
			KEY(KEY_REDO);
# endif
# ifdef KEY_F13
			KEY(KEY_F13);
# endif
# ifdef KEY_F14
			KEY(KEY_F14);
# endif
# ifdef KEY_F15
			KEY(KEY_F15);
# endif
# ifdef KEY_F16
			KEY(KEY_F16);
# endif
# ifdef KEY_F17
			KEY(KEY_F17);
# endif
# ifdef KEY_F18
			KEY(KEY_F18);
# endif
# ifdef KEY_F19
			KEY(KEY_F19);
# endif
# ifdef KEY_F20
			KEY(KEY_F20);
# endif
# ifdef KEY_F21
			KEY(KEY_F21);
# endif
# ifdef KEY_F22
			KEY(KEY_F22);
# endif
# ifdef KEY_F23
			KEY(KEY_F23);
# endif
# ifdef KEY_F24
			KEY(KEY_F24);
# endif
# ifdef KEY_PLAYCD
			KEY(KEY_PLAYCD);
# endif
# ifdef KEY_PAUSECD
			KEY(KEY_PAUSECD);
# endif
# ifdef KEY_PROG3
			KEY(KEY_PROG3);
# endif
# ifdef KEY_PROG4
			KEY(KEY_PROG4);
# endif
# ifdef KEY_ALL_APPLICATIONS
			KEY(KEY_ALL_APPLICATIONS);
# endif
# ifdef KEY_SUSPEND
			KEY(KEY_SUSPEND);
# endif
# ifdef KEY_CLOSE
			KEY(KEY_CLOSE);
# endif
# ifdef KEY_PLAY
			KEY(KEY_PLAY);
# endif
# ifdef KEY_FASTFORWARD
			KEY(KEY_FASTFORWARD);
# endif
# ifdef KEY_BASSBOOST
			KEY(KEY_BASSBOOST);
# endif
# ifdef KEY_PRINT
			KEY(KEY_PRINT);
# endif
# ifdef KEY_HP
			KEY(KEY_HP);
# endif
# ifdef KEY_CAMERA
			KEY(KEY_CAMERA);
# endif
# ifdef KEY_SOUND
			KEY(KEY_SOUND);
# endif
# ifdef KEY_QUESTION
			KEY(KEY_QUESTION);
# endif
# ifdef KEY_EMAIL
			KEY(KEY_EMAIL);
# endif
# ifdef KEY_CHAT
			KEY(KEY_CHAT);
# endif
# ifdef KEY_SEARCH
			KEY(KEY_SEARCH);
# endif
# ifdef KEY_CONNECT
			KEY(KEY_CONNECT);
# endif
# ifdef KEY_FINANCE
			KEY(KEY_FINANCE);
# endif
# ifdef KEY_SPORT
			KEY(KEY_SPORT);
# endif
# ifdef KEY_SHOP
			KEY(KEY_SHOP);
# endif
# ifdef KEY_ALTERASE
			KEY(KEY_ALTERASE);
# endif
# ifdef KEY_CANCEL
			KEY(KEY_CANCEL);
# endif
# ifdef KEY_BRIGHTNESSDOWN
			KEY(KEY_BRIGHTNESSDOWN);
# endif
# ifdef KEY_BRIGHTNESSUP
			KEY(KEY_BRIGHTNESSUP);
# endif
# ifdef KEY_MEDIA
			KEY(KEY_MEDIA);
# endif
# ifdef KEY_SWITCHVIDEOMODE
			KEY(KEY_SWITCHVIDEOMODE);
# endif
# ifdef KEY_KBDILLUMTOGGLE
			KEY(KEY_KBDILLUMTOGGLE);
# endif
# ifdef KEY_KBDILLUMDOWN
			KEY(KEY_KBDILLUMDOWN);
# endif
# ifdef KEY_KBDILLUMUP
			KEY(KEY_KBDILLUMUP);
# endif
# ifdef KEY_SEND
			KEY(KEY_SEND);
# endif
# ifdef KEY_REPLY
			KEY(KEY_REPLY);
# endif
# ifdef KEY_FORWARDMAIL
			KEY(KEY_FORWARDMAIL);
# endif
# ifdef KEY_SAVE
			KEY(KEY_SAVE);
# endif
# ifdef KEY_DOCUMENTS
			KEY(KEY_DOCUMENTS);
# endif
# ifdef KEY_BATTERY
			KEY(KEY_BATTERY);
# endif
# ifdef KEY_BLUETOOTH
			KEY(KEY_BLUETOOTH);
# endif
# ifdef KEY_WLAN
			KEY(KEY_WLAN);
# endif
# ifdef KEY_UWB
			KEY(KEY_UWB);
# endif
# ifdef KEY_UNKNOWN
			KEY(KEY_UNKNOWN);
# endif
# ifdef KEY_VIDEO_NEXT
			KEY(KEY_VIDEO_NEXT);
# endif
# ifdef KEY_VIDEO_PREV
			KEY(KEY_VIDEO_PREV);
# endif
# ifdef KEY_BRIGHTNESS_CYCLE
			KEY(KEY_BRIGHTNESS_CYCLE);
# endif
# ifdef KEY_BRIGHTNESS_AUTO
			KEY(KEY_BRIGHTNESS_AUTO);
# endif
# ifdef KEY_DISPLAY_OFF
			KEY(KEY_DISPLAY_OFF);
# endif
# ifdef KEY_WWAN
			KEY(KEY_WWAN);
# endif
# ifdef KEY_RFKILL
			KEY(KEY_RFKILL);
# endif
# ifdef KEY_MICMUTE
			KEY(KEY_MICMUTE);
# endif
# ifdef BTN_0
			KEY(BTN_0);
# endif
# ifdef BTN_1
			KEY(BTN_1);
# endif
# ifdef BTN_2
			KEY(BTN_2);
# endif
# ifdef BTN_3
			KEY(BTN_3);
# endif
# ifdef BTN_4
			KEY(BTN_4);
# endif
# ifdef BTN_5
			KEY(BTN_5);
# endif
# ifdef BTN_6
			KEY(BTN_6);
# endif
# ifdef BTN_7
			KEY(BTN_7);
# endif
# ifdef BTN_8
			KEY(BTN_8);
# endif
# ifdef BTN_9
			KEY(BTN_9);
# endif
# ifdef BTN_LEFT
			KEY(BTN_LEFT);
# endif
# ifdef BTN_RIGHT
			KEY(BTN_RIGHT);
# endif
# ifdef BTN_MIDDLE
			KEY(BTN_MIDDLE);
# endif
# ifdef BTN_SIDE
			KEY(BTN_SIDE);
# endif
# ifdef BTN_EXTRA
			KEY(BTN_EXTRA);
# endif
# ifdef BTN_FORWARD
			KEY(BTN_FORWARD);
# endif
# ifdef BTN_BACK
			KEY(BTN_BACK);
# endif
# ifdef BTN_TASK
			KEY(BTN_TASK);
# endif
# ifdef BTN_TRIGGER
			KEY(BTN_TRIGGER);
# endif
# ifdef BTN_THUMB
			KEY(BTN_THUMB);
# endif
# ifdef BTN_THUMB2
			KEY(BTN_THUMB2);
# endif
# ifdef BTN_TOP
			KEY(BTN_TOP);
# endif
# ifdef BTN_TOP2
			KEY(BTN_TOP2);
# endif
# ifdef BTN_PINKIE
			KEY(BTN_PINKIE);
# endif
# ifdef BTN_BASE
			KEY(BTN_BASE);
# endif
# ifdef BTN_BASE2
			KEY(BTN_BASE2);
# endif
# ifdef BTN_BASE3
			KEY(BTN_BASE3);
# endif
# ifdef BTN_BASE4
			KEY(BTN_BASE4);
# endif
# ifdef BTN_BASE5
			KEY(BTN_BASE5);
# endif
# ifdef BTN_BASE6
			KEY(BTN_BASE6);
# endif
# ifdef BTN_DEAD
			KEY(BTN_DEAD);
# endif
# ifdef BTN_A
			KEY2(BTN_A, BTN_SOUTH);
# endif
# ifdef BTN_B
			KEY2(BTN_B, BTN_EAST);
# endif
# ifdef BTN_C
			KEY(BTN_C);
# endif
# ifdef BTN_X
			KEY2(BTN_X, BTN_NORTH);
# endif
# ifdef BTN_Y
			KEY2(BTN_Y, BTN_WEST);
# endif
# ifdef BTN_Z
			KEY(BTN_Z);
# endif
# ifdef BTN_TL
			KEY(BTN_TL);
# endif
# ifdef BTN_TR
			KEY(BTN_TR);
# endif
# ifdef BTN_TL2
			KEY(BTN_TL2);
# endif
# ifdef BTN_TR2
			KEY(BTN_TR2);
# endif
# ifdef BTN_SELECT
			KEY(BTN_SELECT);
# endif
# ifdef BTN_START
			KEY(BTN_START);
# endif
# ifdef BTN_MODE
			KEY(BTN_MODE);
# endif
# ifdef BTN_THUMBL
			KEY(BTN_THUMBL);
# endif
# ifdef BTN_THUMBR
			KEY(BTN_THUMBR);
# endif
# ifdef BTN_TOOL_PEN
			KEY(BTN_TOOL_PEN);
# endif
# ifdef BTN_TOOL_RUBBER
			KEY(BTN_TOOL_RUBBER);
# endif
# ifdef BTN_TOOL_BRUSH
			KEY(BTN_TOOL_BRUSH);
# endif
# ifdef BTN_TOOL_PENCIL
			KEY(BTN_TOOL_PENCIL);
# endif
# ifdef BTN_TOOL_AIRBRUSH
			KEY(BTN_TOOL_AIRBRUSH);
# endif
# ifdef BTN_TOOL_FINGER
			KEY(BTN_TOOL_FINGER);
# endif
# ifdef BTN_TOOL_MOUSE
			KEY(BTN_TOOL_MOUSE);
# endif
# ifdef BTN_TOOL_LENS
			KEY(BTN_TOOL_LENS);
# endif
# ifdef BTN_TOOL_QUINTTAP
			KEY(BTN_TOOL_QUINTTAP);
# endif
# ifdef BTN_STYLUS3
			KEY(BTN_STYLUS3);
# endif
# ifdef BTN_TOUCH
			KEY(BTN_TOUCH);
# endif
# ifdef BTN_STYLUS
			KEY(BTN_STYLUS);
# endif
# ifdef BTN_STYLUS2
			KEY(BTN_STYLUS2);
# endif
# ifdef BTN_TOOL_DOUBLETAP
			KEY(BTN_TOOL_DOUBLETAP);
# endif
# ifdef BTN_TOOL_TRIPLETAP
			KEY(BTN_TOOL_TRIPLETAP);
# endif
# ifdef BTN_TOOL_QUADTAP
			KEY(BTN_TOOL_QUADTAP);
# endif
# ifdef BTN_GEAR_DOWN
			KEY(BTN_GEAR_DOWN);
# endif
# ifdef BTN_GEAR_UP
			KEY(BTN_GEAR_UP);
# endif
# ifdef KEY_OK
			KEY(KEY_OK);
# endif
# ifdef KEY_SELECT
			KEY(KEY_SELECT);
# endif
# ifdef KEY_GOTO
			KEY(KEY_GOTO);
# endif
# ifdef KEY_CLEAR
			KEY(KEY_CLEAR);
# endif
# ifdef KEY_POWER2
			KEY(KEY_POWER2);
# endif
# ifdef KEY_OPTION
			KEY(KEY_OPTION);
# endif
# ifdef KEY_INFO
			KEY(KEY_INFO);
# endif
# ifdef KEY_TIME
			KEY(KEY_TIME);
# endif
# ifdef KEY_VENDOR
			KEY(KEY_VENDOR);
# endif
# ifdef KEY_ARCHIVE
			KEY(KEY_ARCHIVE);
# endif
# ifdef KEY_PROGRAM
			KEY(KEY_PROGRAM);
# endif
# ifdef KEY_CHANNEL
			KEY(KEY_CHANNEL);
# endif
# ifdef KEY_FAVORITES
			KEY(KEY_FAVORITES);
# endif
# ifdef KEY_EPG
			KEY(KEY_EPG);
# endif
# ifdef KEY_PVR
			KEY(KEY_PVR);
# endif
# ifdef KEY_MHP
			KEY(KEY_MHP);
# endif
# ifdef KEY_LANGUAGE
			KEY(KEY_LANGUAGE);
# endif
# ifdef KEY_TITLE
			KEY(KEY_TITLE);
# endif
# ifdef KEY_SUBTITLE
			KEY(KEY_SUBTITLE);
# endif
# ifdef KEY_ANGLE
			KEY(KEY_ANGLE);
# endif
# ifdef KEY_FULL_SCREEN
			KEY(KEY_FULL_SCREEN);
# endif
# ifdef KEY_MODE
			KEY(KEY_MODE);
# endif
# ifdef KEY_KEYBOARD
			KEY(KEY_KEYBOARD);
# endif
# ifdef KEY_ASPECT_RATIO
			KEY(KEY_ASPECT_RATIO);
# endif
# ifdef KEY_PC
			KEY(KEY_PC);
# endif
# ifdef KEY_TV
			KEY(KEY_TV);
# endif
# ifdef KEY_TV2
			KEY(KEY_TV2);
# endif
# ifdef KEY_VCR
			KEY(KEY_VCR);
# endif
# ifdef KEY_VCR2
			KEY(KEY_VCR2);
# endif
# ifdef KEY_SAT
			KEY(KEY_SAT);
# endif
# ifdef KEY_SAT2
			KEY(KEY_SAT2);
# endif
# ifdef KEY_CD
			KEY(KEY_CD);
# endif
# ifdef KEY_TAPE
			KEY(KEY_TAPE);
# endif
# ifdef KEY_RADIO
			KEY(KEY_RADIO);
# endif
# ifdef KEY_TUNER
			KEY(KEY_TUNER);
# endif
# ifdef KEY_PLAYER
			KEY(KEY_PLAYER);
# endif
# ifdef KEY_TEXT
			KEY(KEY_TEXT);
# endif
# ifdef KEY_DVD
			KEY(KEY_DVD);
# endif
# ifdef KEY_AUX
			KEY(KEY_AUX);
# endif
# ifdef KEY_MP3
			KEY(KEY_MP3);
# endif
# ifdef KEY_AUDIO
			KEY(KEY_AUDIO);
# endif
# ifdef KEY_VIDEO
			KEY(KEY_VIDEO);
# endif
# ifdef KEY_DIRECTORY
			KEY(KEY_DIRECTORY);
# endif
# ifdef KEY_LIST
			KEY(KEY_LIST);
# endif
# ifdef KEY_MEMO
			KEY(KEY_MEMO);
# endif
# ifdef KEY_CALENDAR
			KEY(KEY_CALENDAR);
# endif
# ifdef KEY_RED
			KEY(KEY_RED);
# endif
# ifdef KEY_GREEN
			KEY(KEY_GREEN);
# endif
# ifdef KEY_YELLOW
			KEY(KEY_YELLOW);
# endif
# ifdef KEY_BLUE
			KEY(KEY_BLUE);
# endif
# ifdef KEY_CHANNELUP
			KEY(KEY_CHANNELUP);
# endif
# ifdef KEY_CHANNELDOWN
			KEY(KEY_CHANNELDOWN);
# endif
# ifdef KEY_FIRST
			KEY(KEY_FIRST);
# endif
# ifdef KEY_LAST
			KEY(KEY_LAST);
# endif
# ifdef KEY_AB
			KEY(KEY_AB);
# endif
# ifdef KEY_NEXT
			KEY(KEY_NEXT);
# endif
# ifdef KEY_RESTART
			KEY(KEY_RESTART);
# endif
# ifdef KEY_SLOW
			KEY(KEY_SLOW);
# endif
# ifdef KEY_SHUFFLE
			KEY(KEY_SHUFFLE);
# endif
# ifdef KEY_BREAK
			KEY(KEY_BREAK);
# endif
# ifdef KEY_PREVIOUS
			KEY(KEY_PREVIOUS);
# endif
# ifdef KEY_DIGITS
			KEY(KEY_DIGITS);
# endif
# ifdef KEY_TEEN
			KEY(KEY_TEEN);
# endif
# ifdef KEY_TWEN
			KEY(KEY_TWEN);
# endif
# ifdef KEY_VIDEOPHONE
			KEY(KEY_VIDEOPHONE);
# endif
# ifdef KEY_GAMES
			KEY(KEY_GAMES);
# endif
# ifdef KEY_ZOOMIN
			KEY(KEY_ZOOMIN);
# endif
# ifdef KEY_ZOOMOUT
			KEY(KEY_ZOOMOUT);
# endif
# ifdef KEY_ZOOMRESET
			KEY(KEY_ZOOMRESET);
# endif
# ifdef KEY_WORDPROCESSOR
			KEY(KEY_WORDPROCESSOR);
# endif
# ifdef KEY_EDITOR
			KEY(KEY_EDITOR);
# endif
# ifdef KEY_SPREADSHEET
			KEY(KEY_SPREADSHEET);
# endif
# ifdef KEY_GRAPHICSEDITOR
			KEY(KEY_GRAPHICSEDITOR);
# endif
# ifdef KEY_PRESENTATION
			KEY(KEY_PRESENTATION);
# endif
# ifdef KEY_DATABASE
			KEY(KEY_DATABASE);
# endif
# ifdef KEY_NEWS
			KEY(KEY_NEWS);
# endif
# ifdef KEY_VOICEMAIL
			KEY(KEY_VOICEMAIL);
# endif
# ifdef KEY_ADDRESSBOOK
			KEY(KEY_ADDRESSBOOK);
# endif
# ifdef KEY_MESSENGER
			KEY(KEY_MESSENGER);
# endif
# ifdef KEY_DISPLAYTOGGLE
			KEY(KEY_DISPLAYTOGGLE);
# endif
# ifdef KEY_SPELLCHECK
			KEY(KEY_SPELLCHECK);
# endif
# ifdef KEY_LOGOFF
			KEY(KEY_LOGOFF);
# endif
# ifdef KEY_DOLLAR
			KEY(KEY_DOLLAR);
# endif
# ifdef KEY_EURO
			KEY(KEY_EURO);
# endif
# ifdef KEY_FRAMEBACK
			KEY(KEY_FRAMEBACK);
# endif
# ifdef KEY_FRAMEFORWARD
			KEY(KEY_FRAMEFORWARD);
# endif
# ifdef KEY_CONTEXT_MENU
			KEY(KEY_CONTEXT_MENU);
# endif
# ifdef KEY_MEDIA_REPEAT
			KEY(KEY_MEDIA_REPEAT);
# endif
# ifdef KEY_10CHANNELSUP
			KEY(KEY_10CHANNELSUP);
# endif
# ifdef KEY_10CHANNELSDOWN
			KEY(KEY_10CHANNELSDOWN);
# endif
# ifdef KEY_IMAGES
			KEY(KEY_IMAGES);
# endif
# ifdef KEY_NOTIFICATION_CENTER
			KEY(KEY_NOTIFICATION_CENTER);
# endif
# ifdef KEY_PICKUP_PHONE
			KEY(KEY_PICKUP_PHONE);
# endif
# ifdef KEY_HANGUP_PHONE
			KEY(KEY_HANGUP_PHONE);
# endif
# ifdef KEY_LINK_PHONE
			KEY(KEY_LINK_PHONE);
# endif
# ifdef KEY_DEL_EOL
			KEY(KEY_DEL_EOL);
# endif
# ifdef KEY_DEL_EOS
			KEY(KEY_DEL_EOS);
# endif
# ifdef KEY_INS_LINE
			KEY(KEY_INS_LINE);
# endif
# ifdef KEY_DEL_LINE
			KEY(KEY_DEL_LINE);
# endif
# ifdef KEY_FN
			KEY(KEY_FN);
# endif
# ifdef KEY_FN_ESC
			KEY(KEY_FN_ESC);
# endif
# ifdef KEY_FN_F1
			KEY(KEY_FN_F1);
# endif
# ifdef KEY_FN_F2
			KEY(KEY_FN_F2);
# endif
# ifdef KEY_FN_F3
			KEY(KEY_FN_F3);
# endif
# ifdef KEY_FN_F4
			KEY(KEY_FN_F4);
# endif
# ifdef KEY_FN_F5
			KEY(KEY_FN_F5);
# endif
# ifdef KEY_FN_F6
			KEY(KEY_FN_F6);
# endif
# ifdef KEY_FN_F7
			KEY(KEY_FN_F7);
# endif
# ifdef KEY_FN_F8
			KEY(KEY_FN_F8);
# endif
# ifdef KEY_FN_F9
			KEY(KEY_FN_F9);
# endif
# ifdef KEY_FN_F10
			KEY(KEY_FN_F10);
# endif
# ifdef KEY_FN_F11
			KEY(KEY_FN_F11);
# endif
# ifdef KEY_FN_F12
			KEY(KEY_FN_F12);
# endif
# ifdef KEY_FN_1
			KEY(KEY_FN_1);
# endif
# ifdef KEY_FN_2
			KEY(KEY_FN_2);
# endif
# ifdef KEY_FN_D
			KEY(KEY_FN_D);
# endif
# ifdef KEY_FN_E
			KEY(KEY_FN_E);
# endif
# ifdef KEY_FN_F
			KEY(KEY_FN_F);
# endif
# ifdef KEY_FN_S
			KEY(KEY_FN_S);
# endif
# ifdef KEY_FN_B
			KEY(KEY_FN_B);
# endif
# ifdef KEY_FN_RIGHT_SHIFT
			KEY(KEY_FN_RIGHT_SHIFT);
# endif
# ifdef KEY_BRL_DOT1
			KEY(KEY_BRL_DOT1);
# endif
# ifdef KEY_BRL_DOT2
			KEY(KEY_BRL_DOT2);
# endif
# ifdef KEY_BRL_DOT3
			KEY(KEY_BRL_DOT3);
# endif
# ifdef KEY_BRL_DOT4
			KEY(KEY_BRL_DOT4);
# endif
# ifdef KEY_BRL_DOT5
			KEY(KEY_BRL_DOT5);
# endif
# ifdef KEY_BRL_DOT6
			KEY(KEY_BRL_DOT6);
# endif
# ifdef KEY_BRL_DOT7
			KEY(KEY_BRL_DOT7);
# endif
# ifdef KEY_BRL_DOT8
			KEY(KEY_BRL_DOT8);
# endif
# ifdef KEY_BRL_DOT9
			KEY(KEY_BRL_DOT9);
# endif
# ifdef KEY_BRL_DOT10
			KEY(KEY_BRL_DOT10);
# endif
# ifdef KEY_NUMERIC_0
			KEY(KEY_NUMERIC_0);
# endif
# ifdef KEY_NUMERIC_1
			KEY(KEY_NUMERIC_1);
# endif
# ifdef KEY_NUMERIC_2
			KEY(KEY_NUMERIC_2);
# endif
# ifdef KEY_NUMERIC_3
			KEY(KEY_NUMERIC_3);
# endif
# ifdef KEY_NUMERIC_4
			KEY(KEY_NUMERIC_4);
# endif
# ifdef KEY_NUMERIC_5
			KEY(KEY_NUMERIC_5);
# endif
# ifdef KEY_NUMERIC_6
			KEY(KEY_NUMERIC_6);
# endif
# ifdef KEY_NUMERIC_7
			KEY(KEY_NUMERIC_7);
# endif
# ifdef KEY_NUMERIC_8
			KEY(KEY_NUMERIC_8);
# endif
# ifdef KEY_NUMERIC_9
			KEY(KEY_NUMERIC_9);
# endif
# ifdef KEY_NUMERIC_STAR
			KEY(KEY_NUMERIC_STAR);
# endif
# ifdef KEY_NUMERIC_POUND
			KEY(KEY_NUMERIC_POUND);
# endif
# ifdef KEY_NUMERIC_A
			KEY(KEY_NUMERIC_A);
# endif
# ifdef KEY_NUMERIC_B
			KEY(KEY_NUMERIC_B);
# endif
# ifdef KEY_NUMERIC_C
			KEY(KEY_NUMERIC_C);
# endif
# ifdef KEY_NUMERIC_D
			KEY(KEY_NUMERIC_D);
# endif
# ifdef KEY_CAMERA_FOCUS
			KEY(KEY_CAMERA_FOCUS);
# endif
# ifdef KEY_WPS_BUTTON
			KEY(KEY_WPS_BUTTON);
# endif
# ifdef KEY_TOUCHPAD_TOGGLE
			KEY(KEY_TOUCHPAD_TOGGLE);
# endif
# ifdef KEY_TOUCHPAD_ON
			KEY(KEY_TOUCHPAD_ON);
# endif
# ifdef KEY_TOUCHPAD_OFF
			KEY(KEY_TOUCHPAD_OFF);
# endif
# ifdef KEY_CAMERA_ZOOMIN
			KEY(KEY_CAMERA_ZOOMIN);
# endif
# ifdef KEY_CAMERA_ZOOMOUT
			KEY(KEY_CAMERA_ZOOMOUT);
# endif
# ifdef KEY_CAMERA_UP
			KEY(KEY_CAMERA_UP);
# endif
# ifdef KEY_CAMERA_DOWN
			KEY(KEY_CAMERA_DOWN);
# endif
# ifdef KEY_CAMERA_LEFT
			KEY(KEY_CAMERA_LEFT);
# endif
# ifdef KEY_CAMERA_RIGHT
			KEY(KEY_CAMERA_RIGHT);
# endif
# ifdef KEY_ATTENDANT_ON
			KEY(KEY_ATTENDANT_ON);
# endif
# ifdef KEY_ATTENDANT_OFF
			KEY(KEY_ATTENDANT_OFF);
# endif
# ifdef KEY_ATTENDANT_TOGGLE
			KEY(KEY_ATTENDANT_TOGGLE);
# endif
# ifdef KEY_LIGHTS_TOGGLE
			KEY(KEY_LIGHTS_TOGGLE);
# endif
# ifdef BTN_DPAD_UP
			KEY(BTN_DPAD_UP);
# endif
# ifdef BTN_DPAD_DOWN
			KEY(BTN_DPAD_DOWN);
# endif
# ifdef BTN_DPAD_LEFT
			KEY(BTN_DPAD_LEFT);
# endif
# ifdef BTN_DPAD_RIGHT
			KEY(BTN_DPAD_RIGHT);
# endif
# ifdef BTN_GRIPL
			KEY(BTN_GRIPL);
# endif
# ifdef BTN_GRIPR
			KEY(BTN_GRIPR);
# endif
# ifdef BTN_GRIPL2
			KEY(BTN_GRIPL2);
# endif
# ifdef BTN_GRIPR2
			KEY(BTN_GRIPR2);
# endif
# ifdef KEY_ALS_TOGGLE
			KEY(KEY_ALS_TOGGLE);
# endif
# ifdef KEY_ROTATE_LOCK_TOGGLE
			KEY(KEY_ROTATE_LOCK_TOGGLE);
# endif
# ifdef KEY_REFRESH_RATE_TOGGLE
			KEY(KEY_REFRESH_RATE_TOGGLE);
# endif
# ifdef KEY_BUTTONCONFIG
			KEY(KEY_BUTTONCONFIG);
# endif
# ifdef KEY_TASKMANAGER
			KEY(KEY_TASKMANAGER);
# endif
# ifdef KEY_JOURNAL
			KEY(KEY_JOURNAL);
# endif
# ifdef KEY_CONTROLPANEL
			KEY(KEY_CONTROLPANEL);
# endif
# ifdef KEY_APPSELECT
			KEY(KEY_APPSELECT);
# endif
# ifdef KEY_SCREENSAVER
			KEY(KEY_SCREENSAVER);
# endif
# ifdef KEY_VOICECOMMAND
			KEY(KEY_VOICECOMMAND);
# endif
# ifdef KEY_ASSISTANT
			KEY(KEY_ASSISTANT);
# endif
# ifdef KEY_KBD_LAYOUT_NEXT
			KEY(KEY_KBD_LAYOUT_NEXT);
# endif
# ifdef KEY_EMOJI_PICKER
			KEY(KEY_EMOJI_PICKER);
# endif
# ifdef KEY_DICTATE
			KEY(KEY_DICTATE);
# endif
# ifdef KEY_CAMERA_ACCESS_ENABLE
			KEY(KEY_CAMERA_ACCESS_ENABLE);
# endif
# ifdef KEY_CAMERA_ACCESS_DISABLE
			KEY(KEY_CAMERA_ACCESS_DISABLE);
# endif
# ifdef KEY_CAMERA_ACCESS_TOGGLE
			KEY(KEY_CAMERA_ACCESS_TOGGLE);
# endif
# ifdef KEY_ACCESSIBILITY
			KEY(KEY_ACCESSIBILITY);
# endif
# ifdef KEY_DO_NOT_DISTURB
			KEY(KEY_DO_NOT_DISTURB);
# endif
# ifdef KEY_BRIGHTNESS_MIN
			KEY(KEY_BRIGHTNESS_MIN);
# endif
# ifdef KEY_BRIGHTNESS_MAX
			KEY(KEY_BRIGHTNESS_MAX);
# endif
# ifdef KEY_EPRIVACY_SCREEN_ON
			KEY(KEY_EPRIVACY_SCREEN_ON);
# endif
# ifdef KEY_EPRIVACY_SCREEN_OFF
			KEY(KEY_EPRIVACY_SCREEN_OFF);
# endif
# ifdef KEY_ACTION_ON_SELECTION
			KEY(KEY_ACTION_ON_SELECTION);
# endif
# ifdef KEY_CONTEXTUAL_INSERT
			KEY(KEY_CONTEXTUAL_INSERT);
# endif
# ifdef KEY_CONTEXTUAL_QUERY
			KEY(KEY_CONTEXTUAL_QUERY);
# endif
# ifdef KEY_KBDINPUTASSIST_PREV
			KEY(KEY_KBDINPUTASSIST_PREV);
# endif
# ifdef KEY_KBDINPUTASSIST_NEXT
			KEY(KEY_KBDINPUTASSIST_NEXT);
# endif
# ifdef KEY_KBDINPUTASSIST_PREVGROUP
			KEY(KEY_KBDINPUTASSIST_PREVGROUP);
# endif
# ifdef KEY_KBDINPUTASSIST_NEXTGROUP
			KEY(KEY_KBDINPUTASSIST_NEXTGROUP);
# endif
# ifdef KEY_KBDINPUTASSIST_ACCEPT
			KEY(KEY_KBDINPUTASSIST_ACCEPT);
# endif
# ifdef KEY_KBDINPUTASSIST_CANCEL
			KEY(KEY_KBDINPUTASSIST_CANCEL);
# endif
# ifdef KEY_RIGHT_UP
			KEY(KEY_RIGHT_UP);
# endif
# ifdef KEY_RIGHT_DOWN
			KEY(KEY_RIGHT_DOWN);
# endif
# ifdef KEY_LEFT_UP
			KEY(KEY_LEFT_UP);
# endif
# ifdef KEY_LEFT_DOWN
			KEY(KEY_LEFT_DOWN);
# endif
# ifdef KEY_ROOT_MENU
			KEY(KEY_ROOT_MENU);
# endif
# ifdef KEY_MEDIA_TOP_MENU
			KEY(KEY_MEDIA_TOP_MENU);
# endif
# ifdef KEY_NUMERIC_11
			KEY(KEY_NUMERIC_11);
# endif
# ifdef KEY_NUMERIC_12
			KEY(KEY_NUMERIC_12);
# endif
# ifdef KEY_AUDIO_DESC
			KEY(KEY_AUDIO_DESC);
# endif
# ifdef KEY_3D_MODE
			KEY(KEY_3D_MODE);
# endif
# ifdef KEY_NEXT_FAVORITE
			KEY(KEY_NEXT_FAVORITE);
# endif
# ifdef KEY_STOP_RECORD
			KEY(KEY_STOP_RECORD);
# endif
# ifdef KEY_PAUSE_RECORD
			KEY(KEY_PAUSE_RECORD);
# endif
# ifdef KEY_VOD
			KEY(KEY_VOD);
# endif
# ifdef KEY_UNMUTE
			KEY(KEY_UNMUTE);
# endif
# ifdef KEY_FASTREVERSE
			KEY(KEY_FASTREVERSE);
# endif
# ifdef KEY_SLOWREVERSE
			KEY(KEY_SLOWREVERSE);
# endif
# ifdef KEY_DATA
			KEY(KEY_DATA);
# endif
# ifdef KEY_ONSCREEN_KEYBOARD
			KEY(KEY_ONSCREEN_KEYBOARD);
# endif
# ifdef KEY_PRIVACY_SCREEN_TOGGLE
			KEY(KEY_PRIVACY_SCREEN_TOGGLE);
# endif
# ifdef KEY_SELECTIVE_SCREENSHOT
			KEY(KEY_SELECTIVE_SCREENSHOT);
# endif
# ifdef KEY_NEXT_ELEMENT
			KEY(KEY_NEXT_ELEMENT);
# endif
# ifdef KEY_PREVIOUS_ELEMENT
			KEY(KEY_PREVIOUS_ELEMENT);
# endif
# ifdef KEY_AUTOPILOT_ENGAGE_TOGGLE
			KEY(KEY_AUTOPILOT_ENGAGE_TOGGLE);
# endif
# ifdef KEY_MARK_WAYPOINT
			KEY(KEY_MARK_WAYPOINT);
# endif
# ifdef KEY_SOS
			KEY(KEY_SOS);
# endif
# ifdef KEY_NAV_CHART
			KEY(KEY_NAV_CHART);
# endif
# ifdef KEY_FISHING_CHART
			KEY(KEY_FISHING_CHART);
# endif
# ifdef KEY_SINGLE_RANGE_RADAR
			KEY(KEY_SINGLE_RANGE_RADAR);
# endif
# ifdef KEY_DUAL_RANGE_RADAR
			KEY(KEY_DUAL_RANGE_RADAR);
# endif
# ifdef KEY_RADAR_OVERLAY
			KEY(KEY_RADAR_OVERLAY);
# endif
# ifdef KEY_TRADITIONAL_SONAR
			KEY(KEY_TRADITIONAL_SONAR);
# endif
# ifdef KEY_CLEARVU_SONAR
			KEY(KEY_CLEARVU_SONAR);
# endif
# ifdef KEY_SIDEVU_SONAR
			KEY(KEY_SIDEVU_SONAR);
# endif
# ifdef KEY_NAV_INFO
			KEY(KEY_NAV_INFO);
# endif
# ifdef KEY_BRIGHTNESS_MENU
			KEY(KEY_BRIGHTNESS_MENU);
# endif
# ifdef KEY_MACRO1
			KEY(KEY_MACRO1);
# endif
# ifdef KEY_MACRO2
			KEY(KEY_MACRO2);
# endif
# ifdef KEY_MACRO3
			KEY(KEY_MACRO3);
# endif
# ifdef KEY_MACRO4
			KEY(KEY_MACRO4);
# endif
# ifdef KEY_MACRO5
			KEY(KEY_MACRO5);
# endif
# ifdef KEY_MACRO6
			KEY(KEY_MACRO6);
# endif
# ifdef KEY_MACRO7
			KEY(KEY_MACRO7);
# endif
# ifdef KEY_MACRO8
			KEY(KEY_MACRO8);
# endif
# ifdef KEY_MACRO9
			KEY(KEY_MACRO9);
# endif
# ifdef KEY_MACRO10
			KEY(KEY_MACRO10);
# endif
# ifdef KEY_MACRO11
			KEY(KEY_MACRO11);
# endif
# ifdef KEY_MACRO12
			KEY(KEY_MACRO12);
# endif
# ifdef KEY_MACRO13
			KEY(KEY_MACRO13);
# endif
# ifdef KEY_MACRO14
			KEY(KEY_MACRO14);
# endif
# ifdef KEY_MACRO15
			KEY(KEY_MACRO15);
# endif
# ifdef KEY_MACRO16
			KEY(KEY_MACRO16);
# endif
# ifdef KEY_MACRO17
			KEY(KEY_MACRO17);
# endif
# ifdef KEY_MACRO18
			KEY(KEY_MACRO18);
# endif
# ifdef KEY_MACRO19
			KEY(KEY_MACRO19);
# endif
# ifdef KEY_MACRO20
			KEY(KEY_MACRO20);
# endif
# ifdef KEY_MACRO21
			KEY(KEY_MACRO21);
# endif
# ifdef KEY_MACRO22
			KEY(KEY_MACRO22);
# endif
# ifdef KEY_MACRO23
			KEY(KEY_MACRO23);
# endif
# ifdef KEY_MACRO24
			KEY(KEY_MACRO24);
# endif
# ifdef KEY_MACRO25
			KEY(KEY_MACRO25);
# endif
# ifdef KEY_MACRO26
			KEY(KEY_MACRO26);
# endif
# ifdef KEY_MACRO27
			KEY(KEY_MACRO27);
# endif
# ifdef KEY_MACRO28
			KEY(KEY_MACRO28);
# endif
# ifdef KEY_MACRO29
			KEY(KEY_MACRO29);
# endif
# ifdef KEY_MACRO30
			KEY(KEY_MACRO30);
# endif
# ifdef KEY_MACRO_RECORD_START
			KEY(KEY_MACRO_RECORD_START);
# endif
# ifdef KEY_MACRO_RECORD_STOP
			KEY(KEY_MACRO_RECORD_STOP);
# endif
# ifdef KEY_MACRO_PRESET_CYCLE
			KEY(KEY_MACRO_PRESET_CYCLE);
# endif
# ifdef KEY_MACRO_PRESET1
			KEY(KEY_MACRO_PRESET1);
# endif
# ifdef KEY_MACRO_PRESET2
			KEY(KEY_MACRO_PRESET2);
# endif
# ifdef KEY_MACRO_PRESET3
			KEY(KEY_MACRO_PRESET3);
# endif
# ifdef KEY_KBD_LCD_MENU1
			KEY(KEY_KBD_LCD_MENU1);
# endif
# ifdef KEY_KBD_LCD_MENU2
			KEY(KEY_KBD_LCD_MENU2);
# endif
# ifdef KEY_KBD_LCD_MENU3
			KEY(KEY_KBD_LCD_MENU3);
# endif
# ifdef KEY_KBD_LCD_MENU4
			KEY(KEY_KBD_LCD_MENU4);
# endif
# ifdef KEY_KBD_LCD_MENU5
			KEY(KEY_KBD_LCD_MENU5);
# endif
# ifdef KEY_PERFORMANCE
			KEY(KEY_PERFORMANCE);
# endif
# ifdef BTN_TRIGGER_HAPPY1
			KEY(BTN_TRIGGER_HAPPY1);
# endif
# ifdef BTN_TRIGGER_HAPPY2
			KEY(BTN_TRIGGER_HAPPY2);
# endif
# ifdef BTN_TRIGGER_HAPPY3
			KEY(BTN_TRIGGER_HAPPY3);
# endif
# ifdef BTN_TRIGGER_HAPPY4
			KEY(BTN_TRIGGER_HAPPY4);
# endif
# ifdef BTN_TRIGGER_HAPPY5
			KEY(BTN_TRIGGER_HAPPY5);
# endif
# ifdef BTN_TRIGGER_HAPPY6
			KEY(BTN_TRIGGER_HAPPY6);
# endif
# ifdef BTN_TRIGGER_HAPPY7
			KEY(BTN_TRIGGER_HAPPY7);
# endif
# ifdef BTN_TRIGGER_HAPPY8
			KEY(BTN_TRIGGER_HAPPY8);
# endif
# ifdef BTN_TRIGGER_HAPPY9
			KEY(BTN_TRIGGER_HAPPY9);
# endif
# ifdef BTN_TRIGGER_HAPPY10
			KEY(BTN_TRIGGER_HAPPY10);
# endif
# ifdef BTN_TRIGGER_HAPPY11
			KEY(BTN_TRIGGER_HAPPY11);
# endif
# ifdef BTN_TRIGGER_HAPPY12
			KEY(BTN_TRIGGER_HAPPY12);
# endif
# ifdef BTN_TRIGGER_HAPPY13
			KEY(BTN_TRIGGER_HAPPY13);
# endif
# ifdef BTN_TRIGGER_HAPPY14
			KEY(BTN_TRIGGER_HAPPY14);
# endif
# ifdef BTN_TRIGGER_HAPPY15
			KEY(BTN_TRIGGER_HAPPY15);
# endif
# ifdef BTN_TRIGGER_HAPPY16
			KEY(BTN_TRIGGER_HAPPY16);
# endif
# ifdef BTN_TRIGGER_HAPPY17
			KEY(BTN_TRIGGER_HAPPY17);
# endif
# ifdef BTN_TRIGGER_HAPPY18
			KEY(BTN_TRIGGER_HAPPY18);
# endif
# ifdef BTN_TRIGGER_HAPPY19
			KEY(BTN_TRIGGER_HAPPY19);
# endif
# ifdef BTN_TRIGGER_HAPPY20
			KEY(BTN_TRIGGER_HAPPY20);
# endif
# ifdef BTN_TRIGGER_HAPPY21
			KEY(BTN_TRIGGER_HAPPY21);
# endif
# ifdef BTN_TRIGGER_HAPPY22
			KEY(BTN_TRIGGER_HAPPY22);
# endif
# ifdef BTN_TRIGGER_HAPPY23
			KEY(BTN_TRIGGER_HAPPY23);
# endif
# ifdef BTN_TRIGGER_HAPPY24
			KEY(BTN_TRIGGER_HAPPY24);
# endif
# ifdef BTN_TRIGGER_HAPPY25
			KEY(BTN_TRIGGER_HAPPY25);
# endif
# ifdef BTN_TRIGGER_HAPPY26
			KEY(BTN_TRIGGER_HAPPY26);
# endif
# ifdef BTN_TRIGGER_HAPPY27
			KEY(BTN_TRIGGER_HAPPY27);
# endif
# ifdef BTN_TRIGGER_HAPPY28
			KEY(BTN_TRIGGER_HAPPY28);
# endif
# ifdef BTN_TRIGGER_HAPPY29
			KEY(BTN_TRIGGER_HAPPY29);
# endif
# ifdef BTN_TRIGGER_HAPPY30
			KEY(BTN_TRIGGER_HAPPY30);
# endif
# ifdef BTN_TRIGGER_HAPPY31
			KEY(BTN_TRIGGER_HAPPY31);
# endif
# ifdef BTN_TRIGGER_HAPPY32
			KEY(BTN_TRIGGER_HAPPY32);
# endif
# ifdef BTN_TRIGGER_HAPPY33
			KEY(BTN_TRIGGER_HAPPY33);
# endif
# ifdef BTN_TRIGGER_HAPPY34
			KEY(BTN_TRIGGER_HAPPY34);
# endif
# ifdef BTN_TRIGGER_HAPPY35
			KEY(BTN_TRIGGER_HAPPY35);
# endif
# ifdef BTN_TRIGGER_HAPPY36
			KEY(BTN_TRIGGER_HAPPY36);
# endif
# ifdef BTN_TRIGGER_HAPPY37
			KEY(BTN_TRIGGER_HAPPY37);
# endif
# ifdef BTN_TRIGGER_HAPPY38
			KEY(BTN_TRIGGER_HAPPY38);
# endif
# ifdef BTN_TRIGGER_HAPPY39
			KEY(BTN_TRIGGER_HAPPY39);
# endif
# ifdef BTN_TRIGGER_HAPPY40
			KEY(BTN_TRIGGER_HAPPY40);
# endif
		default:
			i += (size_t)sprintf(&buf[i], "%"PRIu16" ", ev->code);
			break;
		}
		if (ev->value == 0)
			i += (size_t)sprintf(&buf[i], "released");
		else if (ev->value == 1)
			i += (size_t)sprintf(&buf[i], "pressed");
		else
			goto unknown_value;
		break;

	case EV_REL:
		i += (size_t)sprintf(&buf[i], "EV_REL ");
		switch (ev->code) {
# ifdef REL_X
			CASE(REL_X);
# endif
# ifdef REL_Y
			CASE(REL_Y);
# endif
# ifdef REL_Z
			CASE(REL_Z);
# endif
# ifdef REL_RX
			CASE(REL_RX);
# endif
# ifdef REL_RY
			CASE(REL_RY);
# endif
# ifdef REL_RZ
			CASE(REL_RZ);
# endif
# ifdef REL_HWHEEL
			CASE(REL_HWHEEL);
# endif
# ifdef REL_DIAL
			CASE(REL_DIAL);
# endif
# ifdef REL_WHEEL
			CASE(REL_WHEEL);
# endif
# ifdef REL_MISC
			CASE(REL_MISC);
# endif
# ifdef REL_RESERVED
			CASE(REL_RESERVED);
# endif
# ifdef REL_WHEEL_HI_RES
			CASE(REL_WHEEL_HI_RES);
# endif
# ifdef REL_HWHEEL_HI_RES
			CASE(REL_HWHEEL_HI_RES);
# endif
		default:
			i += (size_t)sprintf(&buf[i], "%"PRIu16" ", ev->code);
			break;
		}
		goto unknown_value;

	case EV_ABS:
		i += (size_t)sprintf(&buf[i], "EV_ABS ");
		switch (ev->code) {
# ifdef ABS_X
			CASE(ABS_X);
# endif
# ifdef ABS_Y
			CASE(ABS_Y);
# endif
# ifdef ABS_Z
			CASE(ABS_Z);
# endif
# ifdef ABS_RX
			CASE(ABS_RX);
# endif
# ifdef ABS_RY
			CASE(ABS_RY);
# endif
# ifdef ABS_RZ
			CASE(ABS_RZ);
# endif
# ifdef ABS_THROTTLE
			CASE(ABS_THROTTLE);
# endif
# ifdef ABS_RUDDER
			CASE(ABS_RUDDER);
# endif
# ifdef ABS_WHEEL
			CASE(ABS_WHEEL);
# endif
# ifdef ABS_GAS
			CASE(ABS_GAS);
# endif
# ifdef ABS_BRAKE
			CASE(ABS_BRAKE);
# endif
# ifdef ABS_HAT0X
			CASE(ABS_HAT0X);
# endif
# ifdef ABS_HAT0Y
			CASE(ABS_HAT0Y);
# endif
# ifdef ABS_HAT1X
			CASE(ABS_HAT1X);
# endif
# ifdef ABS_HAT1Y
			CASE(ABS_HAT1Y);
# endif
# ifdef ABS_HAT2X
			CASE(ABS_HAT2X);
# endif
# ifdef ABS_HAT2Y
			CASE(ABS_HAT2Y);
# endif
# ifdef ABS_HAT3X
			CASE(ABS_HAT3X);
# endif
# ifdef ABS_HAT3Y
			CASE(ABS_HAT3Y);
# endif
# ifdef ABS_PRESSURE
			CASE(ABS_PRESSURE);
# endif
# ifdef ABS_DISTANCE
			CASE(ABS_DISTANCE);
# endif
# ifdef ABS_TILT_X
			CASE(ABS_TILT_X);
# endif
# ifdef ABS_TILT_Y
			CASE(ABS_TILT_Y);
# endif
# ifdef ABS_TOOL_WIDTH
			CASE(ABS_TOOL_WIDTH);
# endif
# ifdef ABS_VOLUME
			CASE(ABS_VOLUME);
# endif
# ifdef ABS_PROFILE
			CASE(ABS_PROFILE);
# endif
# ifdef ABS_SND_PROFILE
			CASE(ABS_SND_PROFILE);
# endif
# ifdef ABS_MISC
			CASE(ABS_MISC);
# endif
# ifdef ABS_RESERVED
			CASE(ABS_RESERVED);
# endif
# ifdef ABS_MT_SLOT
			CASE(ABS_MT_SLOT);
# endif
# ifdef ABS_MT_TOUCH_MAJOR
			CASE(ABS_MT_TOUCH_MAJOR);
# endif
# ifdef ABS_MT_TOUCH_MINOR
			CASE(ABS_MT_TOUCH_MINOR);
# endif
# ifdef ABS_MT_WIDTH_MAJOR
			CASE(ABS_MT_WIDTH_MAJOR);
# endif
# ifdef ABS_MT_WIDTH_MINOR
			CASE(ABS_MT_WIDTH_MINOR);
# endif
# ifdef ABS_MT_ORIENTATION
			CASE(ABS_MT_ORIENTATION);
# endif
# ifdef ABS_MT_POSITION_X
			CASE(ABS_MT_POSITION_X);
# endif
# ifdef ABS_MT_POSITION_Y
			CASE(ABS_MT_POSITION_Y);
# endif
# ifdef ABS_MT_TOOL_TYPE
			CASE(ABS_MT_TOOL_TYPE);
# endif
# ifdef ABS_MT_BLOB_ID
			CASE(ABS_MT_BLOB_ID);
# endif
# ifdef ABS_MT_TRACKING_ID
			CASE(ABS_MT_TRACKING_ID);
# endif
# ifdef ABS_MT_PRESSURE
			CASE(ABS_MT_PRESSURE);
# endif
# ifdef ABS_MT_DISTANCE
			CASE(ABS_MT_DISTANCE);
# endif
# ifdef ABS_MT_TOOL_X
			CASE(ABS_MT_TOOL_X);
# endif
# ifdef ABS_MT_TOOL_Y
			CASE(ABS_MT_TOOL_Y);
# endif
		default:
# if defined(ABS_MISC) && defined(ABS_RESERVE)
			if (ABS_MISC < ev->code && ev->code < ABS_RESERVED)
				i += (size_t)sprintf(&buf[i], "ABS_MISC+%u ", ev->code - (unsigned)ABS_MISC);
			else
# endif
				i += (size_t)sprintf(&buf[i], "%"PRIu16" ", ev->code);
			break;
		}
		goto unknown_value;

	case EV_MSC:
		i += (size_t)sprintf(&buf[i], "EV_MSC ");
		switch (ev->code) {
# ifdef MSC_SERIAL
			CASE(MSC_SERIAL);
# endif
# ifdef MSC_PULSELED
			CASE(MSC_PULSELED);
# endif
# ifdef MSC_GESTURE
			CASE(MSC_GESTURE);
# endif
# ifdef MSC_RAW
			CASE(MSC_RAW);
# endif
# ifdef MSC_SCAN
			CASE(MSC_SCAN);
# endif
# ifdef MSC_TIMESTAMP
			CASE(MSC_TIMESTAMP);
# endif
		default:
			i += (size_t)sprintf(&buf[i], "%"PRIu16" ", ev->code);
			break;
		}
		goto unknown_value;

	case EV_SW:
		i += (size_t)sprintf(&buf[i], "EV_SW ");
		switch (ev->code) {
# ifdef SW_LID
			CASE(SW_LID);
# endif
# ifdef SW_TABLET_MODE
			CASE(SW_TABLET_MODE);
# endif
# ifdef SW_HEADPHONE_INSERT
			CASE(SW_HEADPHONE_INSERT);
# endif
# ifdef SW_RFKILL_ALL
			CASE(SW_RFKILL_ALL);
# endif
# ifdef SW_MICROPHONE_INSERT
			CASE(SW_MICROPHONE_INSERT);
# endif
# ifdef SW_DOCK
			CASE(SW_DOCK);
# endif
# ifdef SW_LINEOUT_INSERT
			CASE(SW_LINEOUT_INSERT);
# endif
# ifdef SW_JACK_PHYSICAL_INSERT
			CASE(SW_JACK_PHYSICAL_INSERT);
# endif
# ifdef SW_VIDEOOUT_INSERT
			CASE(SW_VIDEOOUT_INSERT);
# endif
# ifdef SW_CAMERA_LENS_COVER
			CASE(SW_CAMERA_LENS_COVER);
# endif
# ifdef SW_KEYPAD_SLIDE
			CASE(SW_KEYPAD_SLIDE);
# endif
# ifdef SW_FRONT_PROXIMITY
			CASE(SW_FRONT_PROXIMITY);
# endif
# ifdef SW_ROTATE_LOCK
			CASE(SW_ROTATE_LOCK);
# endif
# ifdef SW_LINEIN_INSERT
			CASE(SW_LINEIN_INSERT);
# endif
# ifdef SW_MUTE_DEVICE
			CASE(SW_MUTE_DEVICE);
# endif
# ifdef SW_PEN_INSERTED
			CASE(SW_PEN_INSERTED);
# endif
# ifdef SW_MACHINE_COVER
			CASE(SW_MACHINE_COVER);
# endif
# ifdef SW_USB_INSERT
			CASE(SW_USB_INSERT);
# endif
		default:
			i += (size_t)sprintf(&buf[i], "%"PRIu16" ", ev->code);
			break;
		}
		goto unknown_value;

	case EV_LED:
		i += (size_t)sprintf(&buf[i], "EV_LED ");
		switch (ev->code) {
# ifdef LED_NUML
			CASE(LED_NUML);
# endif
# ifdef LED_CAPSL
			CASE(LED_CAPSL);
# endif
# ifdef LED_SCROLLL
			CASE(LED_SCROLLL);
# endif
# ifdef LED_COMPOSE
			CASE(LED_COMPOSE);
# endif
# ifdef LED_KANA
			CASE(LED_KANA);
# endif
# ifdef LED_SLEEP
			CASE(LED_SLEEP);
# endif
# ifdef LED_SUSPEND
			CASE(LED_SUSPEND);
# endif
# ifdef LED_MUTE
			CASE(LED_MUTE);
# endif
# ifdef LED_MISC
			CASE(LED_MISC);
# endif
# ifdef LED_MAIL
			CASE(LED_MAIL);
# endif
# ifdef LED_CHARGING
			CASE(LED_CHARGING);
# endif
		default:
			i += (size_t)sprintf(&buf[i], "%"PRIu16" ", ev->code);
			break;
		}
		if (ev->value == 0)
			i += (size_t)sprintf(&buf[i], "off");
		else if (ev->value == 1)
			i += (size_t)sprintf(&buf[i], "on");
		else
			goto unknown_value;
		break;

	case EV_SND:
		i += (size_t)sprintf(&buf[i], "EV_SND ");
		switch (ev->code) {
# ifdef SND_CLICK
			CASE(SND_CLICK);
# endif
# ifdef SND_BELL
			CASE(SND_BELL);
# endif
# ifdef SND_TONE
			CASE(SND_TONE);
# endif
		default:
			i += (size_t)sprintf(&buf[i], "%"PRIu16" ", ev->code);
			break;
		}
		goto unknown_value;
	case EV_REP:
		i += (size_t)sprintf(&buf[i], "EV_REP ");
		switch (ev->code) {
# ifdef REP_DELAY
			CASE(REP_DELAY);
# endif
# ifdef REP_PERIOD
			CASE(REP_PERIOD);
# endif
		default:
			i += (size_t)sprintf(&buf[i], "%"PRIu16" ", ev->code);
			break;
		}
		goto unknown_value;

	case EV_FF:
		i += (size_t)sprintf(&buf[i], "EV_FF ");
		goto unknown_code;

	case EV_PWR:
		i += (size_t)sprintf(&buf[i], "EV_PWR ");
		goto unknown_code;

	case EV_FF_STATUS:
		i += (size_t)sprintf(&buf[i], "EV_FF_STATUS ");
		goto unknown_code;

	default:
		i += (size_t)sprintf(&buf[i], "%"PRIu16" ", ev->type);
	unknown_code:
		i += (size_t)sprintf(&buf[i], "%"PRIu16" ", ev->code);
	unknown_value:
		i += (size_t)sprintf(&buf[i], "%"PRIi32, ev->value);
		break;
	}

	buf[i] = '\0';
	return buf;

# undef CASE
# undef KEY
# undef KEY2
}
#endif
