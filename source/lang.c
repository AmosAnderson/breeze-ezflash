/* Modified by Breeze contributors from EZ-FLASH Air 1.06 (ceab997). */
#include "lang.h"

char* gl_init_error;
char* gl_power_off;
char* gl_init_ok;
char* gl_Loading;
char* gl_file_overflow;

char* gl_menu_btn;
char* gl_lastest_game;

char* gl_writing;

char* gl_time;
char* gl_Mon;
char* gl_Tues;
char* gl_Wed;
char* gl_Thur;
char* gl_Fri;
char* gl_Sat;
char* gl_Sun;

char* gl_addon;
char* gl_reset;

char* gl_cheat;


char* gl_set_btn;
char* gl_ok_btn;

char* gl_formatnor_info;

char* gl_check_sav;
char* gl_make_sav;


char* gl_loading_game;



char* gl_LRSTART_help;
char* gl_LRSELECT_help;
char* gl_SELECT_help;
char* gl_L_A_help;
char* gl_LSTART_help;
char* gl_online_manual;


char* gl_error_0;
char* gl_error_1;
char* gl_error_2;
char* gl_error_3;
char* gl_error_4;
char* gl_error_5;
char* gl_error_6;

char* gl_save_sav;
char* gl_save_ing;

char* gl_save;
char* gl_auto_save;

char* gl_modeB_INITstr;
char* gl_modeB_RUMBLE;

char* gl_modeB_LINK;



char* gl_NOR_full;
char* gl_save_loaded;
char* gl_save_saved;
char* gl_file_exist;
char* gl_file_noexist;

char* gl_NOR_FAT_use;
char* gl_NOR_FAT_use2;

char* gl_free;
//--
char**  gl_rom_menu;
char**  gl_nor_op;


const char en_init_error[]="Micro SD card initial error";
const char en_power_off[]="Power off";
const char en_init_ok[]="Micro SD card initial OK";
const char en_Loading[]="Loading...";
const char en_file_overflow[]="Install in NOR";

const char en_menu_btn[]="B Back     A OK";
const char en_writing[]="Writing...";
const char en_lastest_game[]="Select last game";

const char en_time[]="     TIME";
const char en_Mon[]="MON";
const char en_Tues[]="TUE";
const char en_Wed[]="WED";
const char en_Thur[]="THU";
const char en_Fri[]="FRI";
const char en_Sat[]="SAT";
const char en_Sun[]="SUN";

const char en_addon[]="    ADDON";
const char en_reset[]="RESET";

const char en_cheat[]="CHEAT";


const char en_set_btn[]="SET";
const char en_ok_btn[]=" OK";

const char en_formatnor_info[]="Hold SELECT + START";

const char en_check_sav[]="Checking save";
const char en_make_sav[] ="Creating save";


const char en_loading_game[]="Loading game";

const char en_LRSTART_help[]="Reset hotkey";
const char en_LRSELECT_help[]="Cheat toggle";
	
const char en_SELECT_help[]="Thumbnail toggle";
const char en_L_A_help[]="Multiboot";
const char en_LSTART_help[]="Delete file";
const char en_online_manual[]="Online manual";


const char en_error_0[]="Folder error";
const char en_error_1[]="File error";
const char en_error_2[]="Save folder";
const char en_error_3[]="Save error";
const char en_error_4[]="Load failed";
const char en_error_5[]="Save failed";



const char en_save_sav[]="Back up save?";
const char en_save_ing[]="Saving...";
const char en_save[]="     SAVE";
const char en_auto_save[]="AUTO SAVE";

const char en_modeB_INITstr[]="   MODE B";
const char en_modeB_RUMBLE[]="RUMBLE";

const char en_modeB_LINK[]="LINK";



const char en_NOR_full[]="Not enough NOR space";
const char en_save_loaded[]="Save loaded";
const char en_save_saved[]="Save backed up";
const char en_file_exist[]="Overwrite file?";
const char en_file_noexist[]="Save not found";

const char en_NOR_FAT_use[]="NOR space use";
const char en_NOR_FAT_use2[]="PRESS[START] to check space use";

const char en_free[]="FREE:";

const char *en_rom_menu[] = {
	"Install clean",
	"Install + add-ons",
	"Save",
	"CHEAT",
};
const char *en_nor_op[]={
	"Play game",
	"Check reads",
	"Remove game",
	"Format NOR",
	"Load save to FRAM",
	"Back up FRAM",
};	

//---------------------------------------------------------------------------------
void LoadEnglish(void)
{
	gl_init_error = (char*)en_init_error;
	gl_power_off = (char*)en_power_off;
	gl_init_ok = (char*)en_init_ok;
	gl_Loading = (char*)en_Loading;
	gl_file_overflow = (char*)en_file_overflow;

	gl_menu_btn = (char*)en_menu_btn;
	gl_writing = (char*)en_writing;
	gl_lastest_game = (char*)en_lastest_game;
	
	gl_time = (char*)en_time;	
	gl_Mon = (char*)en_Mon;
	gl_Tues = (char*)en_Tues;
	gl_Wed = (char*)en_Wed;
	gl_Thur = (char*)en_Thur;
	gl_Fri = (char*)en_Fri;
	gl_Sat = (char*)en_Sat;
	gl_Sun = (char*)en_Sun;
	gl_addon = (char*)en_addon;
	gl_reset = (char*)en_reset;

	gl_cheat = (char*)en_cheat;	
	
	
	gl_set_btn = (char*)en_set_btn;
	gl_ok_btn = (char*)en_ok_btn;
	gl_formatnor_info = (char*)en_formatnor_info;

	gl_check_sav = (char*)en_check_sav;
	gl_make_sav = (char*)en_make_sav;
		
	
	gl_loading_game = (char*)en_loading_game;
	
	
	gl_LRSTART_help = (char*)en_LRSTART_help;
	gl_LRSELECT_help = (char*)en_LRSELECT_help;
	gl_SELECT_help = (char*)en_SELECT_help;
	gl_L_A_help = (char*)en_L_A_help;
	gl_LSTART_help = (char*)en_LSTART_help;
	gl_online_manual = (char*)en_online_manual;
	

	
	gl_error_0 = (char*)en_error_0;
	gl_error_1 = (char*)en_error_1;
	gl_error_2 = (char*)en_error_2;
	gl_error_3 = (char*)en_error_3;
	gl_error_4 = (char*)en_error_4;
	gl_error_5 = (char*)en_error_5;
	
	gl_save_sav = (char*)en_save_sav;
	gl_save_ing = (char*)en_save_ing;
	gl_save = (char*)en_save;
	gl_auto_save = (char*)en_auto_save;

	gl_modeB_INITstr = (char*)en_modeB_INITstr;
	gl_modeB_RUMBLE = (char*)en_modeB_RUMBLE;
	gl_modeB_LINK= (char*)en_modeB_LINK;
	
	
	gl_NOR_full = (char*)en_NOR_full;
	gl_save_loaded = (char*)en_save_loaded;
	gl_save_saved = (char*)en_save_saved;
	gl_file_exist = (char*)en_file_exist;
	gl_file_noexist = (char*)en_file_noexist;

	gl_NOR_FAT_use = (char*)en_NOR_FAT_use;
	gl_NOR_FAT_use2 = (char*)en_NOR_FAT_use2;
	
	gl_free = (char*)en_free;	
	//
	gl_rom_menu = (char**)en_rom_menu;
	gl_nor_op = (char**)en_nor_op;
}
