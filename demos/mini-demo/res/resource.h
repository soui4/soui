//stamp:03bb34fb070c2326
/*<------------------------------------------------------------------------------------------------->*/
/*该文件由uiresbuilder生成，请不要手动修改*/
/*<------------------------------------------------------------------------------------------------->*/
#ifndef _UIRES_H_
#define _UIRES_H_
	struct _UIRES{
		struct _UIDEF{
			const TCHAR * xml_init;
			}UIDEF;
		struct _LAYOUT{
			const TCHAR * MAIN;
			}LAYOUT;
		struct _values{
			const TCHAR * font;
			const TCHAR * skin;
			}values;
		struct _svg{
			const TCHAR * logo;
			const TCHAR * skin_check;
			const TCHAR * skin_radio;
			const TCHAR * skin_slider_thumb;
			const TCHAR * tab;
			const TCHAR * card;
			const TCHAR * budget;
			const TCHAR * status;
			const TCHAR * chip;
			const TCHAR * cell;
			const TCHAR * edit;
			const TCHAR * btn_primary;
			const TCHAR * btn_ghost;
			const TCHAR * btn_close;
			const TCHAR * prog_track;
			const TCHAR * prog_fill;
			const TCHAR * slider_rail;
			const TCHAR * slider_fill;
			const TCHAR * budget_track;
			const TCHAR * budget_fill;
			const TCHAR * dot_green;
			const TCHAR * dot_indigo;
			const TCHAR * item_icon;
			}svg;
	};
#endif//_UIRES_H_
#ifdef INIT_R_DATA
struct _UIRES UIRES={
		{
			_T("UIDEF:xml_init"),
		},
		{
			_T("LAYOUT:MAIN"),
		},
		{
			_T("values:font"),
			_T("values:skin"),
		},
		{
			_T("svg:logo"),
			_T("svg:skin_check"),
			_T("svg:skin_radio"),
			_T("svg:skin_slider_thumb"),
			_T("svg:tab"),
			_T("svg:card"),
			_T("svg:budget"),
			_T("svg:status"),
			_T("svg:chip"),
			_T("svg:cell"),
			_T("svg:edit"),
			_T("svg:btn_primary"),
			_T("svg:btn_ghost"),
			_T("svg:btn_close"),
			_T("svg:prog_track"),
			_T("svg:prog_fill"),
			_T("svg:slider_rail"),
			_T("svg:slider_fill"),
			_T("svg:budget_track"),
			_T("svg:budget_fill"),
			_T("svg:dot_green"),
			_T("svg:dot_indigo"),
			_T("svg:item_icon"),
		},
	};
#else
extern struct _UIRES UIRES;
#endif//INIT_R_DATA

#ifndef _R_H_
#define _R_H_
struct _R{
	struct _name{
		 const wchar_t * btn_click;
		 const wchar_t * btn_close;
		 const wchar_t * btn_disabled;
		 const wchar_t * btn_mvc_add;
		 const wchar_t * btn_mvc_shuffle;
		 const wchar_t * btn_reset;
		 const wchar_t * cap_main;
		 const wchar_t * chk_gdi;
		 const wchar_t * chk_off;
		 const wchar_t * chk_png;
		 const wchar_t * edit_demo;
		 const wchar_t * item_icon;
		 const wchar_t * item_initial;
		 const wchar_t * item_kind;
		 const wchar_t * item_name;
		 const wchar_t * item_score;
		 const wchar_t * item_stat;
		 const wchar_t * mvc_lv;
		 const wchar_t * mvc_status;
		 const wchar_t * prog_budget;
		 const wchar_t * prog_demo;
		 const wchar_t * rad_compact;
		 const wchar_t * rad_custom;
		 const wchar_t * rad_standard;
		 const wchar_t * slider_demo;
		 const wchar_t * tab_main;
		 const wchar_t * txt_arch;
		 const wchar_t * txt_size;
		 const wchar_t * txt_slider;
		 const wchar_t * txt_status;
	}name;
	struct _id{
		int btn_click;
		int btn_close;
		int btn_disabled;
		int btn_mvc_add;
		int btn_mvc_shuffle;
		int btn_reset;
		int cap_main;
		int chk_gdi;
		int chk_off;
		int chk_png;
		int edit_demo;
		int item_icon;
		int item_initial;
		int item_kind;
		int item_name;
		int item_score;
		int item_stat;
		int mvc_lv;
		int mvc_status;
		int prog_budget;
		int prog_demo;
		int rad_compact;
		int rad_custom;
		int rad_standard;
		int slider_demo;
		int tab_main;
		int txt_arch;
		int txt_size;
		int txt_slider;
		int txt_status;
	}id;
#ifdef __cplusplus
	struct {
		enum {
			btn_click = 65539,
			btn_close = 1,
			btn_disabled = 65541,
			btn_mvc_add = 65553,
			btn_mvc_shuffle = 65552,
			btn_reset = 65540,
			cap_main = 65536,
			chk_gdi = 65543,
			chk_off = 65544,
			chk_png = 65542,
			edit_demo = 65551,
			item_icon = 65556,
			item_initial = 65557,
			item_kind = 65559,
			item_name = 65558,
			item_score = 65560,
			item_stat = 65561,
			mvc_lv = 65555,
			mvc_status = 65554,
			prog_budget = 65564,
			prog_demo = 65550,
			rad_compact = 65545,
			rad_custom = 65547,
			rad_standard = 65546,
			slider_demo = 65549,
			tab_main = 65537,
			txt_arch = 65562,
			txt_size = 65563,
			txt_slider = 65548,
			txt_status = 65538
		};
	}ID;
#endif//__cplusplus

};
#endif//_R_H_
#ifdef INIT_R_DATA
struct _R R={
	{
		L"btn_click",
		L"btn_close",
		L"btn_disabled",
		L"btn_mvc_add",
		L"btn_mvc_shuffle",
		L"btn_reset",
		L"cap_main",
		L"chk_gdi",
		L"chk_off",
		L"chk_png",
		L"edit_demo",
		L"item_icon",
		L"item_initial",
		L"item_kind",
		L"item_name",
		L"item_score",
		L"item_stat",
		L"mvc_lv",
		L"mvc_status",
		L"prog_budget",
		L"prog_demo",
		L"rad_compact",
		L"rad_custom",
		L"rad_standard",
		L"slider_demo",
		L"tab_main",
		L"txt_arch",
		L"txt_size",
		L"txt_slider",
		L"txt_status"
	}
	,
	{
		65539,
		1,
		65541,
		65553,
		65552,
		65540,
		65536,
		65543,
		65544,
		65542,
		65551,
		65556,
		65557,
		65559,
		65558,
		65560,
		65561,
		65555,
		65554,
		65564,
		65550,
		65545,
		65547,
		65546,
		65549,
		65537,
		65562,
		65563,
		65548,
		65538
	}
	,
};
#else
extern struct _R R;
#endif//INIT_R_DATA
