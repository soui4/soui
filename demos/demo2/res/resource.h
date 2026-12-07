//stamp:0d0ea5b6590c1d1c
/*<------------------------------------------------------------------------------------------------->*/
/*该文件由uiresbuilder生成，请不要手动修改*/
/*<------------------------------------------------------------------------------------------------->*/
#ifndef _UIRES_H_
#define _UIRES_H_
	struct _UIRES{
		struct _UIDEF{
			const TCHAR * XML_INIT;
			}UIDEF;
		struct _LAYOUT{
			const TCHAR * XML_MAINWND;
			const TCHAR * DLG_TEST;
			}LAYOUT;
		struct _SMENU{
			const TCHAR * menu_test;
			const TCHAR * menuex_test;
			}SMENU;
		struct _values{
			const TCHAR * string;
			const TCHAR * color;
			const TCHAR * skin;
			}values;
		struct _ImgTrayMenu{
			const TCHAR * circulation;
			const TCHAR * ilike;
			const TCHAR * next;
			const TCHAR * pause;
			const TCHAR * play;
			const TCHAR * pre;
			const TCHAR * volume;
			const TCHAR * menu_ico;
			const TCHAR * png_menu_border;
			}ImgTrayMenu;
		struct _IMG{
			const TCHAR * png_item_bk;
			const TCHAR * png_nc_min;
			const TCHAR * png_nc_max;
			const TCHAR * png_nc_restore;
			const TCHAR * png_nc_close;
			}IMG;
		struct _ICON{
			const TCHAR * ICON_LOGO;
			}ICON;
	};
#endif//_UIRES_H_
#ifdef INIT_R_DATA
struct _UIRES UIRES={
		{
			_T("UIDEF:XML_INIT"),
		},
		{
			_T("LAYOUT:XML_MAINWND"),
			_T("LAYOUT:DLG_TEST"),
		},
		{
			_T("SMENU:menu_test"),
			_T("SMENU:menuex_test"),
		},
		{
			_T("values:string"),
			_T("values:color"),
			_T("values:skin"),
		},
		{
			_T("ImgTrayMenu:circulation"),
			_T("ImgTrayMenu:ilike"),
			_T("ImgTrayMenu:next"),
			_T("ImgTrayMenu:pause"),
			_T("ImgTrayMenu:play"),
			_T("ImgTrayMenu:pre"),
			_T("ImgTrayMenu:volume"),
			_T("ImgTrayMenu:menu_ico"),
			_T("ImgTrayMenu:png_menu_border"),
		},
		{
			_T("IMG:png_item_bk"),
			_T("IMG:png_nc_min"),
			_T("IMG:png_nc_max"),
			_T("IMG:png_nc_restore"),
			_T("IMG:png_nc_close"),
		},
		{
			_T("ICON:ICON_LOGO"),
		},
	};
#else
extern struct _UIRES UIRES;
#endif//INIT_R_DATA

#ifndef _R_H_
#define _R_H_
struct _R{
	struct _name{
		 const wchar_t * btn_add;
		 const wchar_t * btn_cancel;
		 const wchar_t * btn_clean;
		 const wchar_t * btn_close;
		 const wchar_t * btn_dialog;
		 const wchar_t * btn_flash;
		 const wchar_t * btn_menu;
		 const wchar_t * btn_menuex;
		 const wchar_t * btn_ok;
		 const wchar_t * lv_test;
		 const wchar_t * menu_btn_cir;
		 const wchar_t * menu_btn_ilike;
		 const wchar_t * menu_btn_next;
		 const wchar_t * menu_btn_play;
		 const wchar_t * menu_btn_pre;
		 const wchar_t * menu_btn_vol;
		 const wchar_t * menu_slider_vol;
		 const wchar_t * menu_song;
		 const wchar_t * testWnd;
		 const wchar_t * tst_slider;
		 const wchar_t * txt_badge;
		 const wchar_t * txt_count;
		 const wchar_t * txt_pos;
		 const wchar_t * txt_status;
		 const wchar_t * txt_sub;
		 const wchar_t * txt_test;
	}name;
	struct _id{
		int btn_add;
		int btn_cancel;
		int btn_clean;
		int btn_close;
		int btn_dialog;
		int btn_flash;
		int btn_menu;
		int btn_menuex;
		int btn_ok;
		int lv_test;
		int menu_btn_cir;
		int menu_btn_ilike;
		int menu_btn_next;
		int menu_btn_play;
		int menu_btn_pre;
		int menu_btn_vol;
		int menu_slider_vol;
		int menu_song;
		int testWnd;
		int tst_slider;
		int txt_badge;
		int txt_count;
		int txt_pos;
		int txt_status;
		int txt_sub;
		int txt_test;
	}id;
	struct _color{
		int blue;
		int clr_accent_t;
		int clr_card_bg;
		int clr_danger;
		int clr_danger_dark;
		int clr_line;
		int clr_nc_border;
		int clr_nc_hover;
		int clr_nc_push;
		int clr_primary;
		int clr_primary_dark;
		int clr_text;
		int clr_text_sub;
		int clr_title;
		int clr_track;
		int clr_window_bg;
		int gray;
		int green;
		int red;
		int white;
	}color;
	struct _string{
		int dialog;
		int title;
		int ver;
	}string;
#ifdef __cplusplus
	struct {
		enum {
			btn_add = 65549,
			btn_cancel = 65552,
			btn_clean = 65550,
			btn_close = 65551,
			btn_dialog = 65539,
			btn_flash = 65540,
			btn_menu = 65537,
			btn_menuex = 65538,
			btn_ok = 65553,
			lv_test = 65543,
			menu_btn_cir = 65559,
			menu_btn_ilike = 65557,
			menu_btn_next = 65556,
			menu_btn_play = 65555,
			menu_btn_pre = 65554,
			menu_btn_vol = 65560,
			menu_slider_vol = 65561,
			menu_song = 65558,
			testWnd = 65536,
			tst_slider = 65547,
			txt_badge = 65546,
			txt_count = 65542,
			txt_pos = 65548,
			txt_status = 65541,
			txt_sub = 65545,
			txt_test = 65544
		};
	}ID;
#endif//__cplusplus

};
#endif//_R_H_
#ifdef INIT_R_DATA
struct _R R={
	{
		L"btn_add",
		L"btn_cancel",
		L"btn_clean",
		L"btn_close",
		L"btn_dialog",
		L"btn_flash",
		L"btn_menu",
		L"btn_menuex",
		L"btn_ok",
		L"lv_test",
		L"menu_btn_cir",
		L"menu_btn_ilike",
		L"menu_btn_next",
		L"menu_btn_play",
		L"menu_btn_pre",
		L"menu_btn_vol",
		L"menu_slider_vol",
		L"menu_song",
		L"testWnd",
		L"tst_slider",
		L"txt_badge",
		L"txt_count",
		L"txt_pos",
		L"txt_status",
		L"txt_sub",
		L"txt_test"
	}
	,
	{
		65549,
		65552,
		65550,
		65551,
		65539,
		65540,
		65537,
		65538,
		65553,
		65543,
		65559,
		65557,
		65556,
		65555,
		65554,
		65560,
		65561,
		65558,
		65536,
		65547,
		65546,
		65542,
		65548,
		65541,
		65545,
		65544
	}
	,
	{
		0,
		1,
		2,
		3,
		4,
		5,
		6,
		7,
		8,
		9,
		10,
		11,
		12,
		13,
		14,
		15,
		16,
		17,
		18,
		19
	}
	,
	{
		0,
		1,
		2
	}
	
};
#else
extern struct _R R;
#endif//INIT_R_DATA
