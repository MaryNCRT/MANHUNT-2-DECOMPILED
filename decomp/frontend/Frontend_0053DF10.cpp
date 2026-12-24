// Looks up every texture the game itself draws with: cursor, effects, map, fonts, decals, status
// display, inventory pictures and controller buttons.
#include "mh2/types.h"
#include "mh2/classes/TextureManager_t.h"
#include "mh2/classes/Texture_t.h"

enum : int32_t { kCheat_ComicalWeapons = 0x20 };  // (?)

extern "C" {
extern TextureManager_t g_TextureManager_0075BDB8;
extern int32_t g_ActiveCheats_0076BE40;

// @abi 0x00421A41 void(ecx,s0,s1,s2,s3)
void TextureManager_t_LoadTexture_00421A41(TextureManager_t* self, Texture_t** texture, const char* folder,
                                           const char* name, const char* maskName);
}

// Fills the texture manager's slots from the dictionaries that are loaded now; a texture that is in
// none of them leaves its slot null. Called again whenever another dictionary has been loaded.
// The original jumps from here to the body, a member function at 00567A40.
// @fn 0x0053DF10 void()
extern "C" void FindFrontendTextures_0053DF10()
{
    TextureManager_t* self = &g_TextureManager_0075BDB8;
    auto find = [self](uint32_t slot, const char* folder, const char* name, const char* maskName) {
        TextureManager_t_LoadTexture_00421A41(self, &AT(Texture_t*, self, slot), folder, name, maskName);
    };

    // Cursor and general effects.
    find(0x154, "pictures/global/", "mhntcrsr", "mhntcrsr_x");
    find(0x158, "pictures/misc/", "lightcon", "lightconm");
    find(0x15C, "pictures/misc/", "scope", "scopem");
    find(0x164, "pictures/misc/", "corona", "coronam");
    find(0x168, "pictures/misc/", "corona2", nullptr);
    find(0x2B0, "pictures/misc/", "searchlightflare", nullptr);
    find(0x16C, "pictures/misc/", "halo", nullptr);
    find(0x170, "pictures/misc/", "fuzz", nullptr);
    find(0x174, "pictures/misc/", "noise", "noisem");
    find(0x178, "pictures/misc/", "lockon", "lockonm");
    find(0x17C, "pictures/misc/", "lockonex", "lockonexm");
    find(0x180, "pictures/misc/", "gen_point", "gen_pointm");
    find(0x184, "pictures/ingame/", "mh2_hud_wepswap_d", "mh2_hud_wepswap_dm");
    find(0x188, "pictures/misc/", "damagedir", nullptr);

    // Map and radar.
    find(0x18C, "pictures/misc/", "mapplayer", "mapplayerm");
    find(0x190, "pictures/misc/", "mapgoal", "mapgoalm");
    find(0x194, "pictures/misc/", "mappos", "mapposm");
    find(0x198, "pictures/misc/", "mapsquare", "mapsquarem");
    find(0x19C, "pictures/misc/", "mapdir", "mapdirm");
    find(0x1A0, "pictures/misc/", "mapenv", "mapenvm");
    find(0x1A4, "pictures/misc/", "maptri", "maptrim");
    find(0x1A8, "pictures/misc/", "mapnoise", "mapnoisem");
    find(0x1AC, "pictures/misc/", "mapnoiseent", nullptr);
    find(0x1B0, "pictures/misc/", "mapcopter", "mapcopter");

    // Overlays, newspapers and weather.
    find(0x1B4, "pictures/misc/", "videoline", nullptr);
    find(0x1B8, "pictures/misc/", "clear", "clearm");
    find(0x1BC, "pictures/misc/", "filled", nullptr);
    find(0x1C0, "pictures/misc/", "foggta", nullptr);
    find(0x1C4, "pictures/misc/", "newspaper01", nullptr);
    find(0x1C8, "pictures/misc/", "newspaper02", nullptr);
    find(0x1CC, "pictures/misc/", "newspaper03", "newspaper03_A");
    find(0x1D0, "pictures/misc/", "newspaper04", "newspaper04_A");
    find(0x1D4, "pictures/misc/", "cloud", "cloudm");
    find(0x1D8, "pictures/misc/", "moon", nullptr);
    find(0x1DC, "pictures/misc/", "star", nullptr);
    find(0x1E0, "pictures/misc/", "rain", "rainm");
    find(0x1E4, "pictures/misc/", "fogptch", "fogptchm");
    find(0x1E8, "pictures/misc/", "color_noise", nullptr);
    find(0x2E8, "pictures/misc/", "rimlight", nullptr);

    // Damage pictures of the player and the hunters.
    find(0x1EC, "pictures/misc/damagePC", "player00", "player00m");
    find(0x1F0, "pictures/misc/damagePC", "player01", "player01m");
    find(0x1F4, "pictures/misc/damagePC", "player02", "player02m");
    find(0x1F8, "pictures/misc/damagePC", "player03", "player03m");
    find(0x1FC, "pictures/misc/damagePC", "player04", "player04m");
    find(0x200, "pictures/misc/damagePC", "player05", "player05m");
    find(0x204, "pictures/misc/damagePC", "player06", "player06m");
    find(0x208, "pictures/misc/damagePC", "player07", "player07m");
    find(0x20C, "pictures/misc/damagePC", "player08", "player08m");
    find(0x210, "pictures/misc/damagePC", "hunter00", "hunter00m");
    find(0x214, "pictures/misc/damagePC", "hunter01", "hunter01m");
    find(0x218, "pictures/misc/damagePC", "hunter02", "hunter02m");
    find(0x21C, "pictures/misc/damagePC", "hunter03", "hunter03m");
    find(0x220, "pictures/misc/damagePC", "hunter04", "hunter04m");
    find(0x224, "pictures/misc/damagePC", "hunter05", "hunter05m");
    find(0x228, "pictures/misc/damagePC", "hunter06", "hunter06m");
    find(0x22C, "pictures/misc/damagePC", "hunter07", "hunter07m");
    find(0x230, "pictures/misc/damagePC", "hunter08", "hunter08m");

    // Fonts.
    find(0x234, "pictures/fonts/", "t16plus", "t16plusm");
    find(0x238, "pictures/fonts/", "font2", "font2m");
    find(0x23C, "pictures/fonts/", "font1", "font1m");

    // Decals.
    find(0x244, "pictures/decals/", "test", "testm");
    find(0x248, "pictures/decals/", "blood", "bloodm");
    find(0x24C, "pictures/decals/", "blood2", "blood2m");
    find(0x250, "pictures/decals/", "blood3", "blood3m");
    find(0x254, "pictures/decals/", "blood_dead", "blood_deadm");
    find(0x258, "pictures/decals/", "melee", "meleem");
    find(0x25C, "pictures/decals/", "explos", "explosm");
    find(0x260, "pictures/decals/", "fluid", "fluidm");
    find(0x264, "pictures/decals/", "gas", "gasm");

    // Blood splashes, with other pictures when the cheat is on.
    if (g_ActiveCheats_0076BE40 == kCheat_ComicalWeapons) {
        find(0x268, "pictures/decals/", "hgun1_x", "hgun1_xm");
        find(0x26C, "pictures/decals/", "hgun2_x", "hgun2_xm");
        find(0x270, "pictures/decals/", "hgun3_x", "hgun3_xm");
        find(0x274, "pictures/decals/", "hgun4_x", "hgun4_xm");
        find(0x278, "pictures/decals/", "sgun1_x", "sgun1_xm");
        find(0x27C, "pictures/decals/", "sgun2_x", "sgun2_xm");
        find(0x280, "pictures/decals/", "melee1_x", "melee1_xm");
        find(0x284, "pictures/decals/", "melee2_x", "melee2_xm");
        find(0x288, "pictures/decals/", "melee3_x", "melee3_xm");
        find(0x28C, "pictures/decals/", "melee4_x", "melee4_xm");
        find(0x290, "pictures/decals/", "bld_pool1_x", "bld_pool1_xa");
        find(0x294, "pictures/decals/", "bld_pool2_x", "bld_pool2_xa");
    } else {
        find(0x268, "pictures/decals/", "hgun1", "hgun1m");
        find(0x26C, "pictures/decals/", "hgun2", "hgun2m");
        find(0x270, "pictures/decals/", "hgun3", "hgun3m");
        find(0x274, "pictures/decals/", "hgun4", "hgun4m");
        find(0x278, "pictures/decals/", "sgun1", "sgun1m");
        find(0x27C, "pictures/decals/", "sgun2", "sgun2m");
        find(0x280, "pictures/decals/", "melee1", "melee1m");
        find(0x284, "pictures/decals/", "melee2", "melee2m");
        find(0x288, "pictures/decals/", "melee3", "melee3m");
        find(0x28C, "pictures/decals/", "melee4", "melee4m");
        find(0x290, "pictures/decals/", "bld_pool1", "bld_pool1a");
        find(0x294, "pictures/decals/", "bld_pool2", "bld_pool2a");
    }

    // Bullet holes.
    find(0x298, "pictures/decals/", "bh_wood", "bh_woodm");
    find(0x29C, "pictures/decals/", "bh_glass", "bh_glassm");
    find(0x2A0, "pictures/decals/", "bh_metal", "bh_metalm");
    find(0x2A4, "pictures/decals/", "bh_stone", "bh_stonem");
    find(0x2A8, "pictures/decals/", "bh_fabric", "bh_fabricm");
    find(0x2AC, "pictures/decals/", "conespot", nullptr);

    // Status display and controller buttons.
    find(0x2B4, "pictures/hud/", "invstrap", "invstrapm");
    find(0x2B8, "pictures/hud/", "hs_bar", "hs_barm");
    find(0x2BC, "pictures/hud/", "hs_barfill", nullptr);
    find(0x2C0, "pictures/hud/", "mantri", "mantrim");
    find(0x2C8, "pictures/hud/", "mansqr", "mansqrm");
    find(0x2C4, "pictures/hud/", "mancrcl", "mancrclm");
    find(0x2CC, "pictures/hud/", "manx", "manxm");
    find(0x2D8, "pictures/frontend", "wii_button_pad_u", "wii_button_pad_um");
    find(0x2DC, "pictures/frontend", "wii_button_pad_d", "wii_button_pad_dm");
    find(0x2D0, "pictures/hud/", "mandleft", "mandleftm");
    find(0x2D4, "pictures/hud/", "mandright", "mandrightm");
    find(0x2E0, "pictures/hud/", "manshldrl", "manshldrlm");
    find(0x2E4, "pictures/hud/", "manshldrr", "manshldrrm");
    find(0x3C8, "pictures/hud/", "radar", "radarm");

    // Inventory pictures; the ones from +0x3D0 are the weapon icons.
    find(0x3CC, "pictures/qinv/", "_empty", nullptr);
    find(0x3D0, "pictures/qinv/", "na", nullptr);
    find(0x3D4, "pictures/qinv/", "torch", nullptr);
    find(0x3D8, "pictures/qinv/", "fists", nullptr);
    find(0x3E0, "pictures/qinv/", "shard", nullptr);
    find(0x3E4, "pictures/qinv/", "bottle", nullptr);
    find(0x3F0, "pictures/qinv/", "crowbar", nullptr);
    find(0x3F4, "pictures/qinv/", "sickle", nullptr);
    find(0x3F8, "pictures/qinv/", "nightstick", nullptr);
    find(0x408, "pictures/qinv/", "machete", nullptr);
    find(0x40C, "pictures/qinv/", "smallbat", nullptr);
    find(0x410, "pictures/qinv/", "pliers", nullptr);
    find(0x414, "pictures/qinv/", "hammer", nullptr);
    find(0x418, "pictures/qinv/", "baseball", nullptr);
    find(0x41C, "pictures/qinv/", "shovel", nullptr);
    find(0x420, "pictures/qinv/", "batblades", nullptr);
    find(0x424, "pictures/qinv/", "fireaxe", nullptr);
    find(0x428, "pictures/qinv/", "batblades", nullptr);
    find(0x42C, "pictures/qinv/", "revolver", nullptr);
    find(0x430, "pictures/qinv/", "glock", nullptr);
    find(0x434, "pictures/qinv/", "uzi", nullptr);
    find(0x438, "pictures/qinv/", "uzitorch", nullptr);
    find(0x43C, "pictures/qinv/", "shotgun", nullptr);
    find(0x440, "pictures/qinv/", "shotgunlamp", nullptr);
    find(0x444, "pictures/qinv/", "desert", nullptr);
    find(0x448, "pictures/qinv/", "coltcom", nullptr);
    find(0x44C, "pictures/qinv/", "sniper", nullptr);
    find(0x450, "pictures/qinv/", "tranqrifle", nullptr);
    find(0x454, "pictures/qinv/", "sawnoff", nullptr);
    find(0x458, "pictures/qinv/", "brick", nullptr);
    find(0x45C, "pictures/qinv/", "bag", nullptr);
    find(0x460, "pictures/qinv/", "head", nullptr);
    find(0x46C, "pictures/qinv/", "wire", nullptr);
    find(0x470, "pictures/qinv/", "can", nullptr);
    find(0x484, "pictures/qinv/", "syringe", nullptr);
    find(0x488, "pictures/qinv/", "sledgehammer", nullptr);
    find(0x48C, "pictures/qinv/", "stunprod", nullptr);
    find(0x490, "pictures/qinv/", "pen", nullptr);
    find(0x494, "pictures/qinv/", "acidbottle", nullptr);
    find(0x498, "pictures/qinv/", "cutthroatrazor", nullptr);
    find(0x49C, "pictures/qinv/", "blowtorch", nullptr);
    find(0x4A0, "pictures/qinv/", "mace", nullptr);
    find(0x4A4, "pictures/qinv/", "hedgetrimmer", nullptr);
    find(0x4A8, "pictures/qinv/", "metalhook", nullptr);
    find(0x4AC, "pictures/qinv/", "circularsaw", nullptr);
    find(0x4B0, "pictures/qinv/", "cashbundle", nullptr);
    find(0x4B4, "pictures/qinv/", "MatchBook01", nullptr);
    find(0x4C4, "pictures/qinv/", "flaregun", nullptr);
    find(0x4C8, "pictures/qinv/", "crossbow", nullptr);
    find(0x4CC, "pictures/qinv/", "newspaper", nullptr);
    find(0x4D0, "pictures/qinv/", "milk", nullptr);
    find(0x4D4, "pictures/qinv/", "dildo", nullptr);
    find(0x4D8, "pictures/qinv/", "katana", nullptr);
    find(0x4DC, "pictures/qinv/", "hacksaw", nullptr);
    find(0x4E0, "pictures/qinv/", "golfball", nullptr);

    // Camera scope and mouse prompts.
    find(0x160, "pictures/misc/", "cameraScope", "cameraScopem");
    find(0x2F0, "pictures/global/", "pc_mouse_up", "pc_mouse_upm");
    find(0x2EC, "pictures/global/", "pc_mouse_Down", "pc_mouse_Downm");
    find(0x2F8, "pictures/global/", "pc_mouse_Left", "pc_mouse_Leftm");
    find(0x2F4, "pictures/global/", "pc_mouse_Right", "pc_mouse_Rightm");
    find(0x2FC, "pictures/global/", "pc_mouse_Shake1", "pc_mouse_Shake1m");
    find(0x300, "pictures/global/", "pc_mouse_Shake2", "pc_mouse_Shake2m");
    find(0x304, "pictures/global/", "pc_mouse_Grab", "pc_mouse_Grabm");
    find(0x308, "pictures/global/", "pc_mouse_Grab_b", "pc_mouse_Grab_bm");
    find(0x30C, "pictures/global/", "pc_mouse_Button", "pc_mouse_Buttonm");
    find(0x310, "pictures/global/", "pc_mouse_Button_b", "pc_mouse_Button_bm");
    find(0x314, "pictures/global/", "pc_mouse_Circle_1", "pc_mouse_Circle_1m");
    find(0x318, "pictures/global/", "pc_mouse_Circle_2", "pc_mouse_Circle_2m");
    find(0x31C, "pictures/global/", "pc_mouse_Circle_3", "pc_mouse_Circle_3m");
    find(0x320, "pictures/global/", "pc_mouse_Circle_4", "pc_mouse_Circle_4m");
    find(0x324, "pictures/global/", "pc_mouse_Circle_5", "pc_mouse_Circle_5m");
    find(0x328, "pictures/global/", "pc_mouse_Saw_1", "pc_mouse_Saw_1m");
    find(0x32C, "pictures/global/", "pc_mouse_Saw_2", "pc_mouse_Saw_2m");

    // Television noise and hand.
    find(0x330, "pictures/hud/", "wii_moves", "wii_moves_m");
    find(0x370, "pictures/hud/", "wii_tv_noise1", "wii_tv_noise1m");
    find(0x374, "pictures/hud/", "wii_tv_noise2", "wii_tv_noise2m");
    find(0x378, "pictures/hud/", "wii_tv_noise3", "wii_tv_noise3m");
    find(0x37C, "pictures/hud/", "wii_wide_tv_noise1", "wii_wide_tv_noise1m");
    find(0x380, "pictures/hud/", "wii_wide_tv_noise2", "wii_wide_tv_noise2m");
    find(0x384, "pictures/hud/", "wii_wide_tv_noise3", "wii_wide_tv_noise3m");
    find(0x3BC, "pictures/InGame", "mh2_hud_hand_d", "mh2_hud_hand_dm");

    // Crosshairs.
    find(0x334, "pictures/hud/", "target_person", "target_person_m");
    find(0x338, "pictures/hud/", "target_head", "target_head_m");
    find(0x33C, "pictures/hud/", "target_none", "target_none_m");
    find(0x340, "pictures/hud/", "target_enviro", "target_enviro_m");
    find(0x344, "pictures/hud/", "target_no_cursor", "target_no_cursor_m");
    find(0x348, "pictures/hud/", "target_camera", "target_camera_m");

    // Wii buttons.
    find(0x35C, "pictures/frontend", "wii_button_1", "wii_button1m");
    find(0x360, "pictures/frontend", "wii_button_2", "wii_button2m");
    find(0x34C, "pictures/frontend", "wii_button_a", "wii_buttonam");
    find(0x350, "pictures/frontend", "wii_button_b", "wii_buttonbm");
    find(0x354, "pictures/frontend", "wii_button_c", "wii_buttoncm");
    find(0x358, "pictures/frontend", "wii_button_z", "wii_button_zm");
    find(0x368, "pictures/frontend", "wii_button_minus", "wii_button_minusm");
    find(0x364, "pictures/frontend", "wii_button_plus", "wii_button_plusm");
    find(0x36C, "pictures/frontend", "wii_button_pad", "wii_button_padm");
}
