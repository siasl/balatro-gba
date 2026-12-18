#include "game.h"

#include "affine_background.h"
#include "affine_background_gfx.h"
#include "audio_utils.h"
#include "background_blind_select_gfx.h"
#include "background_gfx.h"
#include "background_main_menu_gfx.h"
#include "background_open_pack.h"
#include "background_shop_gfx.h"
#include "bitset.h"
#include "blind.h"
#include "button.h"
#include "card.h"
#include "deck_view.h"
#include "game/common_ui.h"
#include "graphic_utils.h"
#include "hand_analysis.h"
#include "hand_levels.h"
#include "joker.h"
#include "list.h"
#include "pack.h"
#include "voucher.h"
#include "selection_grid.h"
#include "soundbank.h"
#include "splash_screen.h"
#include "sprite.h"
#include "tag.h"
#include "tags.h"
#include "tonc_memdef.h"
#include "util.h"

#include <maxmod.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define STRAIGHT_AND_FLUSH_SIZE_FOUR_FINGERS 4
#define STRAIGHT_AND_FLUSH_SIZE_DEFAULT      5

// Pixel sizes
#define ITEM_SHOP_Y               63
#define SHOP_JOKER_X              120
#define SHOP_PACK_X               136
#define SHOP_PACK_SPACING         30
#define PACK_SHOP_Y               110
#define PACK_PRICE_GAP_PX         6
#define PACK_RIGHT_PRICE_X_OFFSET 4
#define ROUND_END_REWARD_AMOUNT_X 168
#define ROUND_END_REWARD_TEXT_X   88
#define SCORED_CARD_TEXT_Y        48
#define HELD_CARD_TEXT_Y          108

// SE sizes
#define ROUND_END_BLACK_PANEL_INIT_BOTTOM_SE 12

#define MAIN_MENU_BUTTONS                  3
#define MAIN_MENU_IMPLEMENTED_BUTTONS      3 // Remove this once all buttons are implemented
#define MAIN_MENU_PLAY_BTN_IDX             0
#define MAIN_MENU_TEST_ENHANCED_HAND_IDX   1
#define MAIN_MENU_TEST_SHOP_BTN_IDX        2
#define MAIN_MENU_TEST_OPTION_SPACING_PX   40

// TODO: Properly define and use
#define MENU_POP_OUT_ANIM_FRAMES 20
#define GAME_OVER_ANIM_FRAMES    15

#define SHOP_LIGHTS_1_CLR 0xFFFF
#define SHOP_LIGHTS_2_CLR 0x32BE
#define SHOP_LIGHTS_3_CLR 0x4B5F
#define SHOP_LIGHTS_4_CLR 0x5F9F

#define PITCH_STEP_DISCARD_SFX   (-64)
#define PITCH_STEP_DRAW_SFX      24
#define PITCH_STEP_UNDISCARD_SFX 2 * PITCH_STEP_DRAW_SFX

#define STARTING_ROUND 0
#define STARTING_ANTE  1
#define STARTING_MONEY 4
#define STARTING_SCORE 0

#define CARD_FOCUSED_UNSEL_Y 10
#define CARD_UNFOCUSED_SEL_Y 15
#define CARD_FOCUSED_SEL_Y   20

#define JOKER_INFO_BG_TILE_ID 255
#define JOKER_INFO_BG_PAL_IDX (PAL_ROW_LEN * TTE_BLACK_PB)

// Timer defs
#define TM_ZERO                         0
#define TM_RESET_STATIC_VARS            30
#define TM_END_POP_MENU_ANIM            13
#define TM_START_ROUND_END_REWARDS_ANIM 1
#define TM_END_DISPLAY_FIN_BLIND        30
#define TM_END_DISPLAY_SCORE_MIN        4
#define TM_REWARDS_ELLIPSIS_PRINT_START 2
#define TM_REWARDS_ELLIPSIS_PRINT_END   16
#define TM_REWARD_DISPLAY_INTERVAL      15
#define TM_DISPLAY_REWARDS_CONT_WAIT    (TM_REWARDS_ELLIPSIS_PRINT_END + TM_REWARD_DISPLAY_INTERVAL)
#define TM_HAND_REWARD_INCR_WAIT        (TM_DISPLAY_REWARDS_CONT_WAIT + TM_REWARD_DISPLAY_INTERVAL)
#define TM_REWARD_INCREMENT_INTERVAL    20
#define TM_DISMISS_ROUND_END_TM         20
#define TM_CREATE_SHOP_ITEMS_WAIT       1
#define TM_SHIFT_SHOP_ICON_WAIT         7
#define TM_END_GAME_SHOP_INTRO          12
#define TM_SHOP_PRC_INPUT_START         1
#define TM_DISP_BLIND_PANEL_FINISH      7
#define TM_DISP_BLIND_PANEL_START       1
#define TM_BLIND_SELECT_START           1
#define TM_END_ANIM_SEQ                 12

// TODO: Rename "PID" to "PAL_IDX"
// Palette IDs
#define BOSS_BLIND_PRIMARY_PID               1
#define MAIN_MENU_PLAY_BUTTON_OUTLINE_PID    2
#define REROLL_BTN_PID                       3
#define BLIND_SKIP_BTN_PID                   5
#define MAIN_MENU_PLAY_BUTTON_MAIN_COLOR_PID 5
#define NEXT_ROUND_BTN_SELECTED_BORDER_PID   5
#define BLIND_BG_SHADOW_PID                  5
#define SHOP_PANEL_SHADOW_PID                6
#define BOSS_BLIND_SHADOW_PID                7
#define REROLL_BTN_SELECTED_BORDER_PID       7
#define SHOP_LIGHTS_1_PID                    8
#define BLIND_SKIP_BTN_SELECTED_BORDER_PID   10
#define SHOP_LIGHTS_2_PID                    14
#define BLIND_SELECT_BTN_PID                 15
#define NEXT_ROUND_BTN_PID                   16
#define SHOP_LIGHTS_3_PID                    17
#define BLIND_SELECT_BTN_SELECTED_BORDER_PID 18
#define BLIND_BG_SECONDARY_PID               18
#define BLIND_BG_PRIMARY_PID                 19
#define REWARD_PANEL_BORDER_PID              19
#define SHOP_LIGHTS_4_PID                    22
#define SHOP_BOTTOM_PANEL_BORDER_PID         26
#define PACK_OPEN_SKIP_BTN_HIGHLIGHT_PID     13

#define PLAY_HAND_BTN_PID           6
#define PLAY_HAND_BTN_BORDER_PID    7
#define DISCARD_BTN_PID             13
#define DISCARD_BTN_BORDER_PID      8
#define SORT_BTNS_PID               9
#define SORT_BY_RANK_BTN_BORDER_PID 22
#define SORT_BY_SUIT_BTN_BORDER_PID 23

// Naming the stage where cards return from the discard pile to the deck "undiscard"

/* This needs to stay a power of 2 and small enough
 * for the lerping to be done before the next hand is drawn.
 */
#define NUM_SCORE_LERP_STEPS   16
#define TM_SCORE_LERP_INTERVAL 2

// Shop
#define REROLL_BASE_COST          5 // Base cost for rerolling the shop items
#define TEST_SHOP_STARTING_MONEY  50
#define UNDISCARD_START_WAIT      2
#define UNDISCARD_UPDATES_PER_FRAME 3

#define NEXT_ROUND_BTN_SEL_X 0

#define GAME_PLAYING_HAND_SEL_Y      1
#define GAME_PLAYING_BUTTONS_SEL_Y   2
#define GAME_PLAYING_DECK_SEL_Y      3
#define GAME_PLAYING_NUM_BOTTOM_BTNS 2

#define DECK_VIEW_COLS         6
#define DECK_VIEW_VISIBLE_ROWS 11

#define REROLL_BTN_FRAME_PAL_IDX 7
#define REROLL_BTN_PAL_IDX       3

#define EXPIRE_ANIMATION_FRAME_COUNT 3

#define CARD_FOCUSED_UNSEL_Y 10
#define CARD_UNFOCUSED_SEL_Y 15
#define CARD_FOCUSED_SEL_Y   20

enum GameShopStates
{
    GAME_SHOP_INTRO,
    GAME_SHOP_ACTIVE,
    GAME_SHOP_EXIT,
    GAME_SHOP_MAX
};

enum GameRoundEndStates
{
    ROUND_END_START,
    START_EXPAND_POPUP,
    DISPLAY_FINISHED_BLIND,
    DISPLAY_SCORE_MIN,
    UPDATE_BLIND_REWARD,
    BLIND_PANEL_EXIT,
    DISPLAY_REWARDS,
    DISPLAY_CASHOUT,
    DISMISS_ROUND_END_PANEL,
    ROUND_END_EXIT
};

enum BlindSelectStates
{
    START_ANIM_SEQ,
    BLIND_SELECT,
    BLIND_SELECTED_ANIM_SEQ,
    DISPLAY_BLIND_PANEL,
    BLIND_SELECT_MAX
};

// The sprites that display the blinds when in "GAME_BLIND_SELECT" state
// There are only 3 blinds per Ante, so we don't need more sprites than that
enum BlindTokens
{
    SMALL_BLIND,
    BIG_BLIND,
    BOSS_BLIND,
    NUM_BLINDS_PER_ANTE
};

// Used as a No Operation for game states that have no init and/or exit function.
// ricfehr3 did the work of determining whether a noop or a NULL check was more
// efficient. Well, this is the answer.
// Thanks!
// https://github.com/cellos51/balatro-gba/issues/137#issuecomment-3322485129
static void noop(GameVariables* vars)
{
}

static void s_reroll_blind_tags(void);
static void s_tag_previews_show_all(void);
static void s_tag_sprite_destroy_all(void);
static int s_current_blind_tag_slot(void);
static int s_tag_preview_x_for_slot(int slot);
static int s_tag_preview_y_for_slot(int slot);
static int s_current_blind_token(void);
static int s_focused_blind_tag_slot(void);
static bool s_blind_select_focused_blind_is_current(void);
static bool s_blind_select_focused_blind_can_skip(void);
static inline void s_blind_tag_banner_refresh(void);
static inline void s_blind_tag_banner_erase(void);
static void s_blind_tag_banner_update_for_selection(void);
static inline void s_boss_blind_info_erase(void);
static void s_boss_blind_info_update_for_selection(void);
static void s_blind_select_info_update_for_selection(void);
static void s_blind_select_banner_print_wrapped(const char* text);
static void s_blind_select_info_background_draw(void);
static void s_blind_select_info_clear(void);
static inline void s_blind_focus_cursor_erase(void);
static void s_blind_focus_cursor_refresh(void);

// These functions need to be forward declared
// so they're visible to the state_info array,
// and the sub-state function tables.
// This could be done, and maybe should be done,
// with an X macro, but I'll leave that to the
// reviewer(s).
static void game_main_menu_on_init(GameVariables* vars);
static void game_main_menu_on_update(GameVariables* vars);
static void game_round_on_init(GameVariables* vars);
static void game_playing_on_update(GameVariables* vars);
static void game_deck_view_on_init(GameVariables* vars);
static void game_deck_view_on_update(GameVariables* vars);
static void game_deck_view_on_exit(GameVariables* vars);
static void game_pause_menu_on_init(GameVariables* vars);
static void game_pause_menu_on_update(GameVariables* vars);
static void game_pause_menu_on_exit(GameVariables* vars);
static void game_round_end_on_update(GameVariables* vars);
static void game_round_end_on_exit(GameVariables* vars);
static void game_shop_on_update(GameVariables* vars);
static void game_shop_on_exit(GameVariables* vars);
static void game_pack_open_on_init(GameVariables* vars);
static void game_pack_open_on_update(GameVariables* vars);
static void game_pack_open_on_exit(GameVariables* vars);
static void game_shop_open_pack(int shop_pack_idx);
static void game_blind_select_on_init(GameVariables* vars);
static void game_blind_select_on_update(GameVariables* vars);
static void game_blind_select_on_exit(GameVariables* vars);
static void game_lose_on_init(GameVariables* vars);
static void game_lose_on_update(GameVariables* vars);
static void game_over_on_exit(GameVariables* vars);
static void game_win_on_init(GameVariables* vars);
static void game_win_on_update(GameVariables* vars);
static inline void game_start(enum GameState first_state, bool deal_enhanced_opening_hand);
static void game_shop_intro(void);
static void game_shop_process_user_input(void);
static void game_shop_outro(void);
static void game_blind_select_start_anim_seq(void);
static void game_blind_select_handle_input(void);
static void game_blind_select_selected_anim_seq(void);
static void game_blind_select_display_blind_panel(void);
static Rect game_blind_select_get_req_score_rect(enum BlindTokens blind);
static void game_blind_select_print_blinds_reqs_and_rewards(void);
static void game_round_end_start(void);
static void game_round_end_start_expand_popup(void);
static void game_round_end_display_finished_blind(void);
static void game_round_end_display_score_min(void);
static void game_round_end_update_blind_reward(void);
static void game_round_end_panel_exit(void);
static void game_round_end_display_rewards(void);
static void game_round_end_display_cashout(void);
static void game_round_end_dismiss_round_end_panel(void);

static void sort_cards(void);
static void display_temp_score(u32 value);
static void display_score(u32 value);
static void check_flaming_score(void);
static void display_deck_size(bool highlighted);
static void display_round(void);
static void display_hands(int value);
static void display_discards(int value);
static void set_hand(void);
static u32 apply_card_scored_modifier_effects(CardObject* card_object);
static bool card_object_is_blind_debuffed(const CardObject* card_object);
static void sync_card_debuff_visual(CardObject* card_object);
static u32 apply_fixed_xmult(u32 base_value, FIXED xmult);
static bool game_debug_apply_planet_to_selected_hand(void);
static void game_debug_cycle_suit_debuff_blind(void);
static void game_debug_enhance_opening_hand(void);
static int deck_get_size(void);
static int deck_get_max_size(void);
static void increment_blind(enum BlindState increment_reason);
static void game_over_init(void);
static bool check_and_score_joker_for_event(
    ListItr* starting_joker_itr,
    CardObject* card_object,
    enum JokerEvent joker_event
);
static void score_all_jokers_for_event(enum JokerEvent joker_event);
static int calculate_interest_reward(void);
static void game_over_anim_frame(void);

static void game_playing_discard_on_pressed(void);
static void game_playing_execute_discard(void);
static void game_playing_play_hand_on_pressed(void);
static void game_playing_execute_play_hand(void);
static void game_playing_sort_by_rank_on_pressed(void);
static void game_playing_sort_by_suit_on_pressed(void);
static bool game_deck_view_can_open(void);
static void game_deck_view_open(void);
static void game_deck_view_close(void);
static void game_deck_view_render(void);
static void game_deck_view_restore_playing_screen(void);

static bool game_pause_menu_can_open(void);
static void game_pause_menu_open(void);
static void game_pause_menu_close(void);
static void game_pause_menu_render(void);
static void game_pause_menu_process_input(void);
static void game_pause_menu_restart_run(void);

static int game_playing_button_row_get_size(void);
static bool game_playing_button_row_on_selection_changed(
    SelectionGrid* selection_grid,
    int row_idx,
    const Selection* prev_selection,
    const Selection* new_selection
);
static void game_playing_button_row_on_key_hit(SelectionGrid* selection_grid, Selection* selection);

static int game_playing_deck_row_get_size(void);
static bool game_playing_deck_row_on_selection_changed(
    SelectionGrid* selection_grid,
    int row_idx,
    const Selection* prev_selection,
    const Selection* new_selection
);
static void game_playing_deck_row_on_key_transit(
    SelectionGrid* selection_grid,
    Selection* selection
);

static void game_playing_hand_row_on_key_transit(
    SelectionGrid* selection_grid,
    Selection* selection
);

static bool game_playing_hand_row_on_selection_changed(
    SelectionGrid* selection_grid,
    int row_idx,
    const Selection* prev_selection,
    const Selection* new_selection
);

static int game_playing_hand_row_get_size(void);

static void shop_reroll_row_on_key_transit(SelectionGrid* selection_grid, Selection* selection);
static bool shop_reroll_row_on_selection_changed(
    SelectionGrid* selection_grid,
    int row_idx,
    const Selection* prev_selection,
    const Selection* new_selection
);
static int shop_reroll_row_get_size(void);
static bool shop_top_row_on_selection_changed(
    SelectionGrid* selection_grid,
    int row_idx,
    const Selection* prev_selection,
    const Selection* new_selection
);
static void shop_top_row_on_key_transit(SelectionGrid* selection_grid, Selection* selection);
static int shop_top_row_get_size(void);
static void game_shop_restore_after_pack_return(void);
static void shop_pack_row_on_key_transit(SelectionGrid* selection_grid, Selection* selection);
static bool shop_pack_row_on_selection_changed(
    SelectionGrid* selection_grid,
    int row_idx,
    const Selection* prev_selection,
    const Selection* new_selection
);
static int shop_pack_row_get_size(void);
static bool shop_process_horizontal_reroll_input(void);
static bool shop_process_vertical_item_grid_input(void);
static void jokers_sel_row_on_key_transit(SelectionGrid* selection_grid, Selection* selection);
static bool jokers_sel_row_on_selection_changed(
    SelectionGrid* selection_grid,
    int row_idx,
    const Selection* prev_selection,
    const Selection* new_selection
);
static int jokers_sel_row_get_size(void);
static void game_shop_create_items(void);
static void game_main_menu_draw_test_options(void);

static void erase_price_under_sprite_object(SpriteObject* sprite_object);
static void print_price_under_sprite_object(SpriteObject* sprite_object, int price);
static void erase_pack_price_under_sprite_object(SpriteObject* sprite_object);
static void print_pack_price_under_sprite_object(SpriteObject* sprite_object, int price);
static void draw_joker_info_background(void);
static void clear_joker_info(void);
static void show_joker_info(JokerObject* joker_object);
static void show_card_info(CardObject* card_object);
static void show_voucher_info(VoucherType voucher_type, int price);
static void show_pack_info(PackType pack_type, PackSize pack_size, int price);
static void game_round_end_extend_black_panel_down(int black_panel_bottom);
static void shop_items_clear(bool return_to_pool);

static void remove_owned_joker(int owned_joker_idx);

static int hand_sel_idx_to_card_idx(int selection_index);
static void hand_select_card(int index);
static void hand_toggle_sort(void);
static void hand_change_sort(bool to_sort_by_suit);
static void hand_deselect_all_cards(void);
static bool can_play_hand(void);
static bool can_discard_hand(void);

// Consts

// clang-format off
// disable clang-format here to preserve the organization here
// Rects                                       left     top     right   bottom
// Screenblock rects
static const Rect ROUND_END_MENU_RECT       = {9,       7,      24,     20 }; 

static const Rect POP_MENU_ANIM_RECT        = {9,       7,      24,     31 };
static const Rect SHOP_POP_MENU_ANIM_RECT   = {9,       7,      25,     31 };
// The rect for popping menu animations (round end, shop, blinds) 
// - extends beyond the visible screen to the end of the screenblock
// It includes both the target and source position rects. 
// This is because when popping, the target position is blank so we just animate 
// the whole rect so we don't have to track its position

static const Rect SINGLE_BLIND_SELECT_RECT  = {9,       7,      13,     31 };
static const Rect BLIND_SKIP_BTN_GRAY_RECT  = {0,       24,     4,      27 };
static const Rect BLIND_SKIP_BTN_PREANIM_DEST_RECT = {9,29,     19,     31 };
// preanim - pre-animation rects for before the pop-up animation

static const Rect HAND_BG_RECT_SELECTING    = {9,       11,     24,     17 };
// TODO: Currently unused, remove?
//static const Rect HAND_BG_RECT_PLAYING      = {9,       14,     24,     18 };

static const Rect TOP_LEFT_ITEM_SRC_RECT    = {0,       20,     8,      25 };
static const BG_POINT TOP_LEFT_PANEL_POINT  = {0,       0, };
static const Rect TOP_LEFT_PANEL_ANIM_RECT  = {0,       0,      8,      4  };
/* Contains the shop icon/current blind etc. 
 * The difference between TOP_LEFT_PANEL_ANIM_RECT and TOP_LEFT_PANEL_RECT 
 * is due to an overlap between the bottom of the top left panel
 * and the top of the score panel in the tiles connecting them.
 * TOP_LEFT_PANEL_ANIM_RECT should be used for animations, 
 * TOP_LEFT_PANEL_RECT for copies etc. but mind the overlap
 */
static const Rect TOP_LEFT_PANEL_BOTTOM_ROW_RESET_RECT = {0, 28, 8,     28 };
static const BG_POINT TOP_LEFT_BLIND_TITLE_POINT = {0,  21, };
static const Rect BIG_BLIND_TITLE_SRC_RECT  = {0,       26,     8,      26 };
static const Rect BOSS_BLIND_TITLE_SRC_RECT = {0,       27,     8,      27 };
static const Rect CASHOUT_DEST_RECT =         {10,      8,      23,     10 };
static const BG_POINT CASHOUT_SRC_3X3_RECT_POS =   {5,  29};
static const BG_POINT GAME_OVER_SRC_RECT_3X3_POS = {25, 29};
static const Rect GAME_OVER_DIALOG_DEST_RECT= {11,      21,      23,     28};
static const Rect GAME_OVER_ANIM_RECT       = {11,      8,       23,     28};
static const BG_POINT NEW_RUN_BTN_DEST_POS  = {15,      26};
static const Rect NEW_RUN_BTN_SRC_RECT      = {0,       30,      4,      31};
static const BG_POINT ROUND_END_REWARDS_ELLIPSIS_POS = {10, 13};
static const BG_POINT TOP_LEFT_PANEL_EMPTY_3W_ROW_POS = {29, 31};

// Flaming score animation frames
#define SCORE_FLAMES_ANIM_FREQ  5 // animation will run at 12FPS
#define NUM_SCORE_FLAMES_FRAMES 8 // Chips and Mult flame frames are next to one another
#define SCORE_FLAME_FRAME_WIDTH 3 // so we only need to offset to get the next ones
static const Rect SCORE_FLAME_RESET         = {26,      20,      28,     20};
static const Rect SCORE_FLAME_FRAMES_START  = {26,      21,      28,     21};
static const BG_POINT SCORE_FLAME_CHIPS_POS = {1,       9};
static const BG_POINT SCORE_FLAME_MULT_POS  = {5,       9};

// Rects for TTE (in pixels)
static const Rect HAND_SIZE_RECT            = {128,     128,    152,    160 }; // Seems to include both SELECT and PLAYING
static const Rect HAND_SIZE_RECT_SELECT     = {128,     128,    152,    136 };
static const Rect HAND_SIZE_RECT_PLAYING    = {128,     152,    152,    160 };
static const Rect HAND_TYPE_RECT            = {8,       64,     64,     72  };
static const Rect HAND_LEVEL_RECT           = {64,      64,     96,     72  };
// Score displayed in the same place as the hand type
static const Rect TEMP_SCORE_RECT           = {8,       64,     64,     72  }; 
static const Rect SCORE_RECT                = {24,      48,     64,     56  };

static const Rect PLAYED_CARDS_SCORES_RECT  = {72,      48,     240,    56  };
static const Rect HELD_CARDS_SCORES_RECT    = {72,      108,    240,    116 };
static const Rect BLIND_TOKEN_TEXT_RECT     = {80,      72,     200,    160 };
static const Rect MONEY_TEXT_RECT           = {8,       120,    64,     128 };
static const Rect CHIPS_TEXT_RECT           = {8,       80,     32,     88  };
static const Rect MULT_TEXT_RECT            = {40,      80,     64,     88  };
static const Rect BLIND_REWARD_RECT         = {40,      32,     64,     40  };
static const Rect BLIND_REQ_TEXT_RECT       = {32,      24,     64,     32  };
static const Rect SHOP_PRICES_TEXT_RECT     = {72,      56,     192,    160 };
static const Rect JOKER_INFO_TEXT_RECT      = {0,       128,    240,    152 };
static const Rect JOKER_INFO_BG_RECT        = {0,       16,     29,     18  };
static const Rect BLIND_SELECT_INFO_TEXT_RECT = {8,     8,      64,     72  };
static const Rect BLIND_SELECT_INFO_BG_RECT = {0,       1,      8,      9   };

static const Rect SINGLE_BLIND_SEL_REQ_SCORE_RECT = {80, 120,    104,     128  };

static const Rect BLIND_FOCUS_CURSOR_RECT    = {72,      40,     200,    56  };

// Rects with UNDEFINED are only used in tte_printf, they need to be fully defined
// to be used with tte_erase_rect_wrapper()
static const Rect HANDS_TEXT_RECT           = {16,      104,    UNDEFINED, UNDEFINED };
static const Rect DISCARDS_TEXT_RECT        = {48,      104,    UNDEFINED, UNDEFINED };
static const Rect DECK_SIZE_RECT            = {200,     152,    240,       160       };
static const Rect ROUND_TEXT_RECT           = {48,      144,    UNDEFINED, UNDEFINED };
static const Rect ANTE_TEXT_RECT            = {8,       144,    UNDEFINED, UNDEFINED };
static const Rect ROUND_END_BLIND_REQ_RECT  = {104,     96,     136,       UNDEFINED };
static const Rect ROUND_END_BLIND_REWARD_RECT = { 168,  96,     UNDEFINED, UNDEFINED };
static const Rect CASHOUT_TEXT_RECT         = {88,      72,     UNDEFINED, UNDEFINED };
static const Rect SHOP_REROLL_RECT          = {88,      96,     UNDEFINED, UNDEFINED };
static const Rect GAME_LOSE_MSG_TEXT_RECT   = {104,     72,     UNDEFINED, UNDEFINED};
// 1 character to the right of GAME_LOSE
static const Rect GAME_WIN_MSG_TEXT_RECT    = {112,      72,     UNDEFINED, UNDEFINED};
static const Rect MAIN_MENU_TEST_OPTIONS_RECT = {64,    136,    176,       144      };
static const Rect PACK_OPEN_TITLE_TEXT_RECT = {72,      8,      240,       16       };
static const Rect PACK_OPEN_EFFECT_TEXT_RECT = {88,     24,     224,       32       };
static const Rect PACK_OPEN_DETAIL_TEXT_RECT = {88,     48,     224,       56       };
static const Rect PACK_OPEN_TEXT_CLEAR_RECT = {72,      0,      240,       64       };
static const Rect PACK_OPEN_OPTION_TEXT_RECT = {72,     56,     240,       128      };
static const Rect PACK_OPEN_SKIP_BTN_SRC_RECT = {16,    29,     18,        30       };
static const BG_POINT PACK_OPEN_SKIP_BTN_POS = {16,     17};
static const Rect PACK_OPEN_SKIP_CURSOR_RECT = {112,    128,    144,       152      };
static const Rect DECK_VIEW_TEXT_RECT      = {0,       0,      240,       160      };
static const Rect DECK_VIEW_BG_RECT        = {0,       0,      29,        19       };

static const BG_POINT HELD_JOKERS_POS       = {108,     10};
static const BG_POINT JOKER_DISCARD_TARGET  = {240,     30};
static const BG_POINT CARD_DRAW_POS         = {208,     110};
static const BG_POINT CUR_BLIND_TOKEN_POS   = {8,       18};
static const BG_POINT CARD_DISCARD_PNT      = {240,     70};
static const BG_POINT HAND_START_POS        = {120,     90};
static const BG_POINT HAND_PLAY_POS         = {120,     70};
static const BG_POINT MAIN_MENU_ACE_T       = {88,      26};
// clang-format on

static uint rng_seed = 0;

typedef void (*SubStateActionFn)(void);

static int timer = 0; // This might already exist in libtonc but idk so i'm just making my own
// BY DEFAULT IS SET TO 1, but if changed to 2 or more, should speed up all (or most) of the game
// aspects that should be sped up by speed, as in the original game.
static int game_speed = 1;
static enum BackgroundId background = BG_NONE;
static bool joker_info_visible = false;
static SE joker_info_bg_restore[3][30] = {0};
// IMPORTANT: BLIND_SELECT_INFO_BG_RECT is {0,1,8,9}. rect_height/rect_width
// inclusive of both endpoints, so the rect is 9 tiles x 9 tiles. The save/
// restore loops below MUST clamp to these dimensions (use the *_BUF_ROWS /
// *_BUF_COLS constants) -- exceeding either OOB-writes into hand_run_state in
// hand_levels.c, manifesting as random hand levels (e.g. High Card jumping
// to "Lv.22") whenever the boss/tag banner repaints during blind select.
#define BLIND_SELECT_INFO_BUF_ROWS 9
#define BLIND_SELECT_INFO_BUF_COLS 9
static SE blind_select_info_bg_restore[BLIND_SELECT_INFO_BUF_ROWS][BLIND_SELECT_INFO_BUF_COLS] = {0};
static bool blind_select_info_visible = false;

static StateInfo state_info[] = {
#define DEF_STATE_INFO(stateEnum, init_fn, update_fn, exit_fn) \
    {.on_init = init_fn, .on_update = update_fn, .on_exit = exit_fn, .substate = 0},
#include "../include/def_state_info_table.h"
#undef DEF_STATE_INFO
};

// clang-format off
SelectionGridRow game_playing_selection_rows[] = {
    {
        0,
        jokers_sel_row_get_size,
        jokers_sel_row_on_selection_changed,
        jokers_sel_row_on_key_transit,
        {.wrap = false}
    },
    {
        1,
        game_playing_hand_row_get_size,
        game_playing_hand_row_on_selection_changed,
        game_playing_hand_row_on_key_transit,
        {.wrap = true}
    },
    {
        2,
        game_playing_button_row_get_size,
        game_playing_button_row_on_selection_changed,
        game_playing_button_row_on_key_hit,
        {.wrap = false}
    },
    {
        3,
        game_playing_deck_row_get_size,
        game_playing_deck_row_on_selection_changed,
        game_playing_deck_row_on_key_transit,
        {.wrap = false}
    }
};
// clang-format on

static const Selection GAME_PLAYING_INIT_SEL = {0, 1};

SelectionGrid game_playing_selection_grid = {
    game_playing_selection_rows,
    NUM_ELEM_IN_ARR(game_playing_selection_rows),
    GAME_PLAYING_INIT_SEL
};

// Array of buttons by horizontal selection index (x)
Button game_playing_buttons[] = {
    {PLAY_HAND_BTN_BORDER_PID,    PLAY_HAND_BTN_PID, game_playing_play_hand_on_pressed,    can_play_hand   },
    {SORT_BY_RANK_BTN_BORDER_PID, SORT_BTNS_PID,     game_playing_sort_by_rank_on_pressed, NULL            },
    {SORT_BY_SUIT_BTN_BORDER_PID, SORT_BTNS_PID,     game_playing_sort_by_suit_on_pressed, NULL            },
    {DISCARD_BTN_BORDER_PID,      DISCARD_BTN_PID,   game_playing_discard_on_pressed,      can_discard_hand},
};

SelectionGridRow shop_selection_rows[] = {
    {0, jokers_sel_row_get_size,  jokers_sel_row_on_selection_changed,  jokers_sel_row_on_key_transit,  {.wrap = false, .has_h_exit_idx = false, .h_exit_idx = 0}},
    {1, shop_top_row_get_size,    shop_top_row_on_selection_changed,    shop_top_row_on_key_transit,    {.wrap = false, .has_h_exit_idx = false, .h_exit_idx = 0}},
    {2, shop_pack_row_get_size,   shop_pack_row_on_selection_changed,   shop_pack_row_on_key_transit,   {.wrap = false, .has_h_exit_idx = false, .h_exit_idx = 0}},
    {3, shop_reroll_row_get_size, shop_reroll_row_on_selection_changed, shop_reroll_row_on_key_transit, {.wrap = false, .has_h_exit_idx = true, .h_exit_idx = 1} },
};

static const Selection SHOP_INIT_SEL = {-1, 1};

SelectionGrid shop_selection_grid = {
    shop_selection_rows,
    NUM_ELEM_IN_ARR(shop_selection_rows),
    SHOP_INIT_SEL
};

// This is a stupid way to do this but I don't care
static const int HAND_SPACING_LUT[MAX_HAND_SIZE] =
    {28, 28, 28, 28, 27, 21, 18, 15, 13, 12, 10, 9, 9, 8, 8, 7};

static const SubStateActionFn shop_state_actions[] = {
    game_shop_intro,
    game_shop_process_user_input,
    game_shop_outro
};

static const SubStateActionFn blind_select_state_actions[] = {
    game_blind_select_start_anim_seq,
    game_blind_select_handle_input,
    game_blind_select_selected_anim_seq,
    game_blind_select_display_blind_panel
};

static const SubStateActionFn round_end_state_actions[] = {
    game_round_end_start,
    game_round_end_start_expand_popup,
    game_round_end_display_finished_blind,
    game_round_end_display_score_min,
    game_round_end_update_blind_reward,
    game_round_end_panel_exit,
    game_round_end_display_rewards,
    game_round_end_display_cashout,
    game_round_end_dismiss_round_end_panel
};

static int reroll_cost = REROLL_BASE_COST;

// The current game state, this is used to determine what the game is doing at any given time
static enum GameState game_state = GAME_STATE_UNDEFINED;
static enum HandState hand_state = HAND_DRAW;
static enum PlayState play_state = PLAY_STARTING;
static enum GameState deck_view_previous_state = GAME_STATE_UNDEFINED;
static int deck_view_previous_substate = 0;
static int deck_view_previous_timer = 0;
static int deck_view_scroll_row = 0;
static EWRAM_DATA DeckViewEntry deck_view_entries[MAX_DECK_SIZE] = {0};
static DeckViewCounts deck_view_counts = {0};
static int deck_view_entry_count = 0;

static int pause_menu_selection = 0;
static bool pause_menu_suppress_a_release = false;
#define PAUSE_MENU_NUM_OPTIONS 3

static enum GameState pause_menu_previous_state = GAME_STATE_UNDEFINED;
static int pause_menu_previous_substate = 0;
static int pause_menu_previous_timer = 0;
static enum BackgroundId pause_menu_previous_background = BG_NONE;
static u16 pause_menu_previous_dispcnt = 0;
static EWRAM_DATA u16 pause_menu_text_save[SE_ROW_LEN * SE_COL_LEN] = {0};

static enum HandType hand_type = NONE;
static ContainedHandTypes _contained_hands = {0};

// Per-round tracking for hand-restriction boss blinds (Eye/Mouth). Reset on blind selection
// and round end. The bitset uses one bit per enum HandType value, so it relies on HandType
// staying small enough to fit in a u16 (currently 14 entries including NONE).
static u16 hand_types_played_this_round = 0;
static enum HandType first_hand_type_this_round = NONE;

static CardObject* main_menu_ace = NULL;

// The sprite that displays the blind when in "GAME_PLAYING/GAME_ROUND_END" state
static Sprite* playing_blind_token = NULL;

// The sprite that displays the blind when in "GAME_ROUND_END" state
static Sprite* round_end_blind_token = NULL;

static Sprite* blind_select_tokens[NUM_BLINDS_PER_ANTE] = {NULL};

static bool boss_rolled_this_ante = false;
// Will be rolled later, just giving it a valid value
static enum BlindType next_boss_blind = BLIND_TYPE_HOOK;
static enum BlindType current_blind = BLIND_TYPE_SMALL;

// The current state of the blinds, this is used to determine what the game is doing at any given
// time
static enum BlindState blinds_states[NUM_BLINDS_PER_ANTE] = {
    BLIND_STATE_CURRENT,
    BLIND_STATE_UPCOMING,
    BLIND_STATE_UPCOMING
};

static int blind_reward = 0;
static int hand_reward = 0;
static int interest_reward = 0;
static int interest_to_count = 0;
static int gold_card_reward = 0;
static int interest_start_time = UNDEFINED;

// Red deck default (can later be moved to a deck.h file or something)
static int max_hands = 4;
static int max_discards = 4;
// Set in game_init and game_round_init
static int hands = 0;
static int discards = 0;

static int round = 0;
static int ante = 0;
static int money = 0;
static u32 score = 0;
static u32 temp_score = 0; // This is the score that shows in the same spot as the hand type.
static bool score_flames_active = false;
static FIXED lerped_score = 0;
static FIXED lerped_temp_score = 0;

static u32 chips = 0;
static u32 mult = 0;
static bool retrigger = false;

static int hand_size = 8; // Default hand size is 8
static int cards_drawn = 0;
static int hand_selections = 0;

// Keeping track of cards scored
static int scored_card_index = 0;

// discarded cards specific
static bool sound_played = false;
static bool discarded_card = false;

// Keeping track of what Jokers are scored at each step
static ListItr _joker_scored_itr;
static ListItr _joker_card_scored_end_itr;
static ListItr _joker_round_end_itr;

static int selection_x = 0;
static int selection_y = 0;

static bool sort_by_suit = false;
static bool debug_deal_enhanced_opening_hand = false;

static List _owned_jokers_list;
static List _discarded_jokers_list;
static List _expired_jokers_list;

BITSET_DEFINE(_avail_jokers_bitset, MAX_DEFINABLE_JOKERS)
static List _shop_items_list;

// Tags awarded by skipping Small/Big blinds. Money tags are realized at skip
// time; shop-time tags (Coupon) are queued here and drained when the next
// shop creates its items. See include/tag.h.
static PendingTags _pending_tags;
// Pre-rolled tag for each skippable blind in the current ante. Index 0 is
// Small, 1 is Big. TAG_MAX means "not rolled yet". Re-rolled on ante advance.
#define TAG_SLOT_SMALL 0
#define TAG_SLOT_BIG   1
#define TAG_SLOT_COUNT 2
static TagType _blind_tags[TAG_SLOT_COUNT] = {TAG_MAX, TAG_MAX};

// Sprites that preview the rolled tag next to each Small/Big blind on the
// blind-select screen. Allocated when entering BLIND_SELECT and destroyed on
// exit so they don't bleed into other states.
static Sprite* _blind_tag_sprites[TAG_SLOT_COUNT] = {NULL, NULL};
static bool _blind_tag_banner_visible = false;
static int _blind_tag_banner_slot = -1;
static TagType _blind_tag_banner_type = TAG_MAX;
static bool _boss_blind_info_visible = false;
static enum BlindType _boss_blind_info_type = BLIND_TYPE_MAX;
// Fixed OBJ-tile slots reserved for the two preview sprites' tiles.
// Sits in charblock 0 past the joker tile range; sprite_index slots picked
// deliberately above any in-game OAM allocation.
#define TAG_BANNER_TID_BASE      500
#define TAG_BANNER_SPRITE_INDEX_BASE 100

// Pixel positions for tag preview sprites inside the blind-select panel. The
// current blind panel is raised by one tile, so y is adjusted per slot.
#define TAG_PREVIEW_SMALL_X 79
#define TAG_PREVIEW_BIG_X   119
#define TAG_PREVIEW_BASE_Y  144

typedef enum ShopItemType
{
    SHOP_ITEM_NONE,
    SHOP_ITEM_JOKER,
    SHOP_ITEM_VOUCHER,
    SHOP_ITEM_PACK,
} ShopItemType;

typedef struct ShopItem
{
    ShopItemType type;
    u8 price;
    u8 base_price;
    bool sold;
    bool rerollable;
    bool free;
    // For SHOP_ITEM_JOKER: the joker offered for sale.
    // For SHOP_ITEM_VOUCHER: the voucher offered for sale.
    // For SHOP_ITEM_PACK: a "preview" joker pulled from the available pool to
    // act as the temporary pack-area sprite. The preview is destroyed and
    // returned to availability when the pack is bought, rerolled, or the shop
    // is left, then the pack-open state generates fresh options.
    JokerObject* joker_object;
    // Pack metadata; only valid when type == SHOP_ITEM_PACK.
    PackType pack_type;
    PackSize pack_size;
    // Voucher metadata; only valid when type == SHOP_ITEM_VOUCHER.
    VoucherType voucher_type;
} ShopItem;

#define MAX_SHOP_VOUCHERS 1
#define MAX_SHOP_PACKS    2
#define MAX_SHOP_ITEMS    (MAX_SHOP_JOKERS + MAX_SHOP_VOUCHERS + MAX_SHOP_PACKS)
static ShopItem _shop_item_storage[MAX_SHOP_ITEMS];
static bool _shop_item_slot_used[MAX_SHOP_ITEMS];

// Stacks
static CardObject* played[MAX_SELECTION_SIZE] = {NULL};
static int played_top = -1;

static CardObject* hand[MAX_HAND_SIZE] = {NULL};
static int hand_top = -1;

static Card* deck[MAX_DECK_SIZE] = {NULL};
static int deck_top = -1;

static Card* discard_pile[MAX_DECK_SIZE] = {NULL};
static int discard_top = -1;

// Joker Special Variables
static int shortcut_joker_count = 0;

static int four_fingers_joker_count = 0;

static GameVariables game_vars;
static RunModifiers run_modifiers;

BITSET_DEFINE(_owned_vouchers_bitset, VOUCHER_MAX)

GBAL_UNUSED
static inline bool is_shop_joker_avail(int joker_id)
{
    return bitset_get_idx(&_avail_jokers_bitset, joker_id);
}

static inline void set_shop_joker_avail(int joker_id, bool avail)
{
    bitset_set_idx(&_avail_jokers_bitset, joker_id, avail);
}

static inline int get_num_shop_jokers_avail(void)
{
    return bitset_num_set_bits(&_avail_jokers_bitset);
}

static inline void reset_shop_jokers(void)
{
    int num_jokers = get_joker_registry_size();
    bitset_clear(&_avail_jokers_bitset);
    for (int i = 0; i < num_jokers; i++)
    {
        bitset_set_idx(&_avail_jokers_bitset, i, true);
    }
}

static inline bool no_avail_jokers(void)
{
    return bitset_is_empty(&_avail_jokers_bitset);
}

static int s_shop_random(void)
{
    return (int)random();
}

static ShopItem* shop_item_alloc(void)
{
    for (int i = 0; i < MAX_SHOP_ITEMS; i++)
    {
        if (!_shop_item_slot_used[i])
        {
            _shop_item_slot_used[i] = true;
            memset(&_shop_item_storage[i], 0, sizeof(_shop_item_storage[i]));
            return &_shop_item_storage[i];
        }
    }

    return NULL;
}

static void shop_item_free(ShopItem* shop_item)
{
    if (shop_item == NULL)
    {
        return;
    }

    int idx = (int)(shop_item - &_shop_item_storage[0]);
    if (idx < 0 || idx >= MAX_SHOP_ITEMS)
    {
        return;
    }

    _shop_item_slot_used[idx] = false;
    memset(shop_item, 0, sizeof(*shop_item));
}

static ShopItem* shop_item_new_joker(int joker_id)
{
    ShopItem* shop_item = shop_item_alloc();
    if (shop_item == NULL)
    {
        return NULL;
    }

    shop_item->type = SHOP_ITEM_JOKER;
    shop_item->sold = false;
    shop_item->rerollable = true;
    shop_item->free = false;
    shop_item->joker_object = joker_object_new(joker_new(joker_id));
    if (shop_item->joker_object == NULL)
    {
        shop_item_free(shop_item);
        return NULL;
    }

    shop_item->base_price = shop_item->joker_object->joker->value;
    shop_item->price = voucher_get_effective_price(&run_modifiers, shop_item->base_price);
    return shop_item;
}

static ShopItem* shop_item_new_voucher(VoucherType voucher_type)
{
    const VoucherInfo* info = voucher_get_info(voucher_type);
    if (info == NULL || !info->enabled)
    {
        return NULL;
    }

    ShopItem* shop_item = shop_item_alloc();
    if (shop_item == NULL)
    {
        return NULL;
    }

    shop_item->type = SHOP_ITEM_VOUCHER;
    shop_item->sold = false;
    shop_item->rerollable = true;
    shop_item->free = false;
    shop_item->voucher_type = voucher_type;
    shop_item->base_price = info->price;
    shop_item->price = voucher_get_effective_price(&run_modifiers, shop_item->base_price);
    shop_item->joker_object = joker_object_new_voucher_card(voucher_type);

    if (shop_item->joker_object == NULL)
    {
        shop_item_free(shop_item);
        return NULL;
    }

    return shop_item;
}

// Allocate a pack ShopItem. Each pack type has its own dedicated preview
// sprite (no joker is borrowed from the availability pool). The preview
// sprite is destroyed when the pack is bought, rerolled, or the shop is left,
// then the pack-open state freshly generates options.
static ShopItem* shop_item_new_pack(PackType pack_type, PackSize pack_size)
{
    const PackInfo* info = pack_get_info(pack_type, pack_size);
    if (info == NULL)
    {
        return NULL;
    }

    ShopItem* shop_item = shop_item_alloc();
    if (shop_item == NULL)
    {
        return NULL;
    }

    shop_item->type = SHOP_ITEM_PACK;
    shop_item->sold = false;
    shop_item->rerollable = true;
    shop_item->free = false;
    shop_item->pack_type = pack_type;
    shop_item->pack_size = pack_size;
    shop_item->base_price = info->price;
    shop_item->price = voucher_get_effective_price(&run_modifiers, shop_item->base_price);
    shop_item->joker_object = joker_object_new_pack_preview(pack_type);

    if (shop_item->joker_object == NULL)
    {
        shop_item_free(shop_item);
        return NULL;
    }

    return shop_item;
}

static SpriteObject* shop_item_get_sprite_object(ShopItem* shop_item)
{
    if (shop_item == NULL)
    {
        return NULL;
    }

    switch (shop_item->type)
    {
        case SHOP_ITEM_JOKER:
        case SHOP_ITEM_PACK:
        case SHOP_ITEM_VOUCHER:
            return shop_item->joker_object ? shop_item->joker_object->sprite_object : NULL;
        default:
            return NULL;
    }
}

static void shop_item_show_info(ShopItem* shop_item)
{
    if (shop_item == NULL)
    {
        clear_joker_info();
        return;
    }

    switch (shop_item->type)
    {
        case SHOP_ITEM_JOKER:
            show_joker_info(shop_item->joker_object);
            return;
        case SHOP_ITEM_VOUCHER:
            show_voucher_info(shop_item->voucher_type, shop_item->price);
            return;
        case SHOP_ITEM_PACK:
            show_pack_info(shop_item->pack_type, shop_item->pack_size, shop_item->price);
            return;
        default:
            clear_joker_info();
            return;
    }
}

static void shop_item_return_to_pool(ShopItem* shop_item)
{
    if (shop_item == NULL || shop_item->sold)
    {
        return;
    }

    switch (shop_item->type)
    {
        case SHOP_ITEM_JOKER:
            // Return the borrowed joker ID to the available pool.
            if (shop_item->joker_object != NULL &&
                shop_item->joker_object->joker != NULL)
            {
                set_shop_joker_avail(shop_item->joker_object->joker->id, true);
            }
            return;
        case SHOP_ITEM_VOUCHER:
            return;
        case SHOP_ITEM_PACK:
            // Pack preview sprites are dedicated assets (joker == NULL);
            // nothing to return to the availability pool.
            return;
        default:
            return;
    }
}

static void shop_item_destroy(ShopItem** shop_item_ptr)
{
    if (shop_item_ptr == NULL || *shop_item_ptr == NULL)
    {
        return;
    }

    ShopItem* shop_item = *shop_item_ptr;

    switch (shop_item->type)
    {
        case SHOP_ITEM_JOKER:
        case SHOP_ITEM_PACK:
        case SHOP_ITEM_VOUCHER:
            joker_object_destroy(&shop_item->joker_object);
            break;
        default:
            break;
    }

    shop_item_free(shop_item);
    *shop_item_ptr = NULL;
}

static int shop_item_count_type(ShopItemType type)
{
    int count = 0;
    ListItr itr = list_itr_create(&_shop_items_list);
    ShopItem* shop_item;
    while ((shop_item = list_itr_next(&itr)))
    {
        if (shop_item != NULL && shop_item->type == type)
        {
            count++;
        }
    }

    return count;
}

static int shop_item_list_idx_for_type_idx(ShopItemType type, int type_idx)
{
    if (type_idx < 0)
    {
        return UNDEFINED;
    }

    int list_idx = 0;
    int seen = 0;
    ListItr itr = list_itr_create(&_shop_items_list);
    ShopItem* shop_item;
    while ((shop_item = list_itr_next(&itr)))
    {
        if (shop_item != NULL && shop_item->type == type)
        {
            if (seen == type_idx)
            {
                return list_idx;
            }
            seen++;
        }
        list_idx++;
    }

    return UNDEFINED;
}

static ShopItem* shop_item_get_by_type_idx(ShopItemType type, int type_idx)
{
    int list_idx = shop_item_list_idx_for_type_idx(type, type_idx);
    if (list_idx == UNDEFINED)
    {
        return NULL;
    }

    return (ShopItem*)list_get_at_idx(&_shop_items_list, list_idx);
}

static void shop_item_refresh_price(ShopItem* shop_item)
{
    if (shop_item == NULL)
    {
        return;
    }

    if (shop_item->free)
    {
        shop_item->price = 0;
    }
    else
    {
        shop_item->price = voucher_get_effective_price(&run_modifiers, shop_item->base_price);
    }

    SpriteObject* sprite_object = shop_item_get_sprite_object(shop_item);
    if (sprite_object == NULL)
    {
        return;
    }

    if (shop_item->type == SHOP_ITEM_PACK)
    {
        erase_pack_price_under_sprite_object(sprite_object);
        print_pack_price_under_sprite_object(sprite_object, shop_item->price);
    }
    else
    {
        erase_price_under_sprite_object(sprite_object);
        print_price_under_sprite_object(sprite_object, shop_item->price);
    }
}

static void shop_items_refresh_prices(void)
{
    ListItr itr = list_itr_create(&_shop_items_list);
    ShopItem* shop_item;
    while ((shop_item = list_itr_next(&itr)))
    {
        shop_item_refresh_price(shop_item);
    }
}

static void shop_refresh_reroll_cost_text(void)
{
    tte_erase_rect_wrapper(SHOP_REROLL_RECT);
    tte_printf(
        "#{P:%d,%d; cx:0x%X000}$%d",
        SHOP_REROLL_RECT.left,
        SHOP_REROLL_RECT.top,
        TTE_WHITE_PB,
        reroll_cost
    );
}

static inline void played_push(CardObject* card_object)
{
    if (played_top >= MAX_SELECTION_SIZE - 1)
        return;
    played[++played_top] = card_object;
}

static inline CardObject* played_pop()
{
    if (played_top < 0)
        return NULL;
    return played[played_top--];
}

static inline void deck_push(Card* card)
{
    if (deck_top >= MAX_DECK_SIZE - 1)
        return;
    deck[++deck_top] = card;
}

static inline Card* deck_pop()
{
    if (deck_top < 0)
        return NULL;
    return deck[deck_top--];
}

static inline void discard_push(Card* card)
{
    if (discard_top >= MAX_DECK_SIZE - 1)
        return;
    discard_pile[++discard_top] = card;
}

static inline Card* discard_pop()
{
    if (discard_top < 0)
        return NULL;
    return discard_pile[discard_top--];
}

static inline void jokers_available_to_shop_init(void)
{
    reset_shop_jokers();
}

static void reroll_boss_blind(bool no_tiles)
{
    // Showdown blinds only show up on ante 8, 16, etc...
    next_boss_blind = roll_blind_type((ante % 8 == 0) && (ante > 0));
    if (!no_tiles)
    {
        apply_blind_tiles(next_boss_blind, BOSS_BLIND_TOKEN_LAYER);
    }
}

static void blind_tokens_init()
{
    reroll_boss_blind(true);

    sprite_destroy(&blind_select_tokens[SMALL_BLIND]);
    sprite_destroy(&blind_select_tokens[BIG_BLIND]);
    sprite_destroy(&blind_select_tokens[BOSS_BLIND]);

    blind_select_tokens[SMALL_BLIND] = blind_token_new(
        BLIND_TYPE_SMALL,
        CUR_BLIND_TOKEN_POS.x,
        CUR_BLIND_TOKEN_POS.y,
        SMALL_BLIND_TOKEN_LAYER
    );
    blind_select_tokens[BIG_BLIND] = blind_token_new(
        BLIND_TYPE_BIG,
        CUR_BLIND_TOKEN_POS.x,
        CUR_BLIND_TOKEN_POS.y,
        BIG_BLIND_TOKEN_LAYER
    );
    blind_select_tokens[BOSS_BLIND] = blind_token_new(
        next_boss_blind,
        CUR_BLIND_TOKEN_POS.x,
        CUR_BLIND_TOKEN_POS.y,
        BOSS_BLIND_TOKEN_LAYER
    );

    for (int i = 0; i < NUM_BLINDS_PER_ANTE; i++)
    {
        obj_hide(blind_select_tokens[i]->obj);
    }
}

void game_init()
{
    // Initialize all jokers list once
    _owned_jokers_list = list_create();
    _discarded_jokers_list = list_create();
    _expired_jokers_list = list_create();
    _shop_items_list = list_create();
    // TODO: Move this to an initialization of the play scoring states
    _joker_scored_itr = list_itr_create(&_owned_jokers_list);

    jokers_available_to_shop_init();
    voucher_run_modifiers_init(&run_modifiers);
    bitset_clear(&_owned_vouchers_bitset);

    max_hands = 4;
    max_discards = 4;
    hand_size = 8;
    hands = max_hands;
    discards = max_discards;
    reroll_cost = voucher_get_effective_reroll_cost(&run_modifiers, REROLL_BASE_COST);
    timer = TM_ZERO;
    current_blind = BLIND_TYPE_SMALL;
    blinds_states[0] = BLIND_STATE_CURRENT;
    blinds_states[1] = BLIND_STATE_UPCOMING;
    blinds_states[2] = BLIND_STATE_UPCOMING;
    ante = STARTING_ANTE;
    money = STARTING_MONEY;
    score = STARTING_SCORE;
    round = 0;
    hand_levels_init_run();

    // Initialize/reset unbeaten Boss/Showdown Blinds so they are all available
    init_unbeaten_blinds_list(false);
    init_unbeaten_blinds_list(true);
    boss_rolled_this_ante = false;

    pending_tags_clear(&_pending_tags);
    s_reroll_blind_tags();

    blind_tokens_init();
}

static inline void discarded_jokers_update_loop(void)
{
    if (list_is_empty(&_discarded_jokers_list))
    {
        return;
    }

    ListItr itr = list_itr_create(&_discarded_jokers_list);
    JokerObject* joker_object;

    while ((joker_object = list_itr_next(&itr)))
    {
        joker_object_update(joker_object);
        if (joker_object->sprite_object->x == joker_object->sprite_object->tx &&
            joker_object->sprite_object->y == joker_object->sprite_object->ty)
        {
            list_itr_remove_current_node(&itr);
            joker_object_destroy(&joker_object);
        }
    }
}

static inline void held_jokers_update_loop(void)
{
    const int spacing_lut[MAX_JOKERS_HELD_SIZE][MAX_JOKERS_HELD_SIZE] = {
        {0,  0,   0,   0,   0  },
        {13, -13, 0,   0,   0  },
        {26, 0,   -26, 0,   0  },
        {39, 13,  -13, -39, 0  },
        {40, 20,  0,   -20, -40}
    };

    FIXED hand_x = int2fx(HELD_JOKERS_POS.x);

    ListItr itr = list_itr_create(&_owned_jokers_list);
    JokerObject* joker;
    int jokers_top = list_get_len(&_owned_jokers_list) - 1;
    int i = 0;
    while ((joker = list_itr_next(&itr)))
    {
        joker->sprite_object->tx = hand_x - int2fx(spacing_lut[jokers_top][i++]);

        joker_object_update(joker);
    }
}

static inline void expired_jokers_update_loop(void)
{
    if (list_is_empty(&_expired_jokers_list))
    {
        return;
    }

    ListItr itr = list_itr_create(&_expired_jokers_list);
    JokerObject* joker_object;

    while ((joker_object = list_itr_next(&itr)))
    {
        joker_object_update(joker_object);

        // let just enough frames pass that we see it rotating and shrinking
        if (timer % FRAMES(EXPIRE_ANIMATION_FRAME_COUNT) == 0)
        {
            // get joker idx
            int expired_joker_idx = 0;
            ListItr joker_itr = list_itr_create(&_owned_jokers_list);
            JokerObject* expired_joker;
            while ((expired_joker = list_itr_next(&joker_itr)) && expired_joker != joker_object)
            {
                expired_joker_idx++;
            }

            // Removing expired Jokers here, instead of immediately like ones we
            // sell or discard allow us to have a small shrink animation without
            // the other owned Jokers rearranging themselves to fill the newly
            // freed space, therefore obscuring the animation
            remove_owned_joker(expired_joker_idx);
            list_itr_remove_current_node(&itr);
            joker_object_destroy(&joker_object);
        }
    }
}

static inline void jokers_update_loop(void)
{
    held_jokers_update_loop();
    discarded_jokers_update_loop();
    expired_jokers_update_loop();
}

void game_update()
{
    if (game_state != GAME_STATE_PAUSE)
    {
        timer++;
        jokers_update_loop();
    }

    state_info[game_state].on_update(&game_vars);
}

void game_change_state(enum GameState new_game_state)
{
    timer = TM_ZERO; // Reset the timer
    clear_joker_info();

    if (game_state >= 0 && game_state < GAME_STATE_MAX)
    {
        state_info[game_state].substate = 0;
        state_info[game_state].on_exit(&game_vars);
    }

    if (new_game_state >= 0 && new_game_state < GAME_STATE_MAX)
    {
        state_info[new_game_state].on_init(&game_vars);

        game_state = new_game_state;
    }
}

CardObject** get_hand_array(void)
{
    return hand;
}

int get_hand_top(void)
{
    return hand_top;
}

int hand_get_size(void)
{
    return hand_top + 1;
}

CardObject** get_played_array(void)
{
    return played;
}

int get_played_top(void)
{
    return played_top;
}

int get_scored_card_index(void)
{
    return scored_card_index;
}

bool is_joker_owned(int joker_id)
{
    ListItr itr = list_itr_create(&_owned_jokers_list);
    JokerObject* joker;

    while ((joker = list_itr_next(&itr)))
    {
        if (joker->joker->id == joker_id)
        {
            return true;
        }
    }
    return false;
}

List* get_jokers_list(void)
{
    return &_owned_jokers_list;
}

List* get_expired_jokers_list(void)
{
    return &_expired_jokers_list;
}

bool is_shortcut_joker_active(void)
{
    return shortcut_joker_count > 0;
}

int get_straight_and_flush_size(void)
{
    return four_fingers_joker_count > 0 ? STRAIGHT_AND_FLUSH_SIZE_FOUR_FINGERS
                                        : STRAIGHT_AND_FLUSH_SIZE_DEFAULT;
}

static void add_joker(JokerObject* joker_object)
{
    list_push_back(&_owned_jokers_list, joker_object);

    // TODO: Extract to on_joker_added() callback
    // In case the player gets multiple Four Fingers Jokers,
    // only change size when the first one is added
    if (joker_object->joker->id == FOUR_FINGERS_JOKER_ID)
    {
        four_fingers_joker_count++;
    }

    if (joker_object->joker->id == SHORTCUT_JOKER_ID)
    {
        shortcut_joker_count++;
    }
}

static void remove_owned_joker(int owned_joker_idx)
{
    // TODO: Extract to on_joker_removed() callback
    JokerObject* joker_object = list_get_at_idx(&_owned_jokers_list, owned_joker_idx);
    // In case the player gets multiple Four Fingers Jokers,
    // and only reset the size when all of them have been removed
    if (joker_object->joker->id == FOUR_FINGERS_JOKER_ID)
    {
        four_fingers_joker_count--;
    }

    if (joker_object->joker->id == SHORTCUT_JOKER_ID)
    {
        shortcut_joker_count--;
    }

    set_shop_joker_avail(joker_object->joker->id, true);
    list_remove_at_idx(&_owned_jokers_list, owned_joker_idx);
}

int get_deck_top(void)
{
    return deck_top;
}

int get_num_discards_remaining(void)
{
    return discards;
}

int get_num_hands_remaining(void)
{
    return hands;
}

int get_game_speed(void)
{
    return game_speed;
}

// for the future when a menu actually lets this variable be changed.
void set_game_speed(int new_game_speed)
{
    game_speed = new_game_speed;
}

int game_get_state_debug(void)
{
    return game_state;
}

int game_get_substate_debug(void)
{
    if (game_state < 0 || game_state >= GAME_STATE_MAX)
    {
        return UNDEFINED;
    }
    return state_info[game_state].substate;
}

int game_get_hand_state_debug(void)
{
    return hand_state;
}

int game_get_play_state_debug(void)
{
    return play_state;
}

u32 get_chips(void)
{
    return chips;
}

void set_chips(u32 new_chips)
{
    chips = new_chips;
}

u32 get_mult(void)
{
    return mult;
}

void set_mult(u32 new_mult)
{
    mult = new_mult;
}

int get_money(void)
{
    return money;
}

void set_money(int new_money)
{
    money = new_money;
}

void set_retrigger(bool new_retrigger)
{
    retrigger = new_retrigger;
}

void display_money()
{
    Rect money_text_rect = MONEY_TEXT_RECT;
    tte_erase_rect_wrapper(MONEY_TEXT_RECT);

    char money_str_buff[INT_MAX_DIGITS + 2]; // + 2 for null terminator and "$" sign
    snprintf(money_str_buff, sizeof(money_str_buff), "$%d", money);

    // Bias left so the number is centered and the "$" sign is on the left
    update_text_rect_to_center_str(&money_text_rect, money_str_buff, SCREEN_LEFT);

    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%s",
        money_text_rect.left,
        money_text_rect.top,
        TTE_YELLOW_PB,
        money_str_buff
    );
}

void display_chips(void)
{
    Rect chips_text_rect = CHIPS_TEXT_RECT;

    // In case of overflow, the rect overflow left by 1 char
    Rect chips_text_overflow_rect = chips_text_rect;
    chips_text_overflow_rect.left -= TTE_CHAR_SIZE;
    tte_erase_rect_wrapper(chips_text_overflow_rect);

    char chips_str_buff[UINT_MAX_DIGITS + 1];
    truncate_uint_to_suffixed_str(
        chips,
        rect_width(&chips_text_rect) / TTE_CHAR_SIZE,
        chips_str_buff
    );

    update_text_rect_to_right_align_str(&chips_text_rect, chips_str_buff, OVERFLOW_LEFT);

    tte_printf(
        "#{P:%d,%d; cx:0x%X000;}%s",
        chips_text_rect.left,
        chips_text_rect.top,
        TTE_WHITE_PB,
        chips_str_buff
    );
    check_flaming_score();
}

void display_mult(void)
{
    Rect mult_text_overflow_rect = MULT_TEXT_RECT;
    // In case of overflow the rect will overflow right by 1 char
    mult_text_overflow_rect.right += TTE_CHAR_SIZE;
    tte_erase_rect_wrapper(mult_text_overflow_rect);

    char mult_str_buff[UINT_MAX_DIGITS + 1];
    truncate_uint_to_suffixed_str(mult, rect_width(&MULT_TEXT_RECT) / TTE_CHAR_SIZE, mult_str_buff);

    tte_printf(
        "#{P:%d,%d; cx:0x%X000;}%s",
        MULT_TEXT_RECT.left,
        MULT_TEXT_RECT.top,
        TTE_WHITE_PB,
        mult_str_buff
    );

    check_flaming_score();
}

static inline void display_ante(int value)
{
    tte_printf(
        "#{P:%d,%d; cx:0xC000}%d#{cx:0xF000}/%d",
        ANTE_TEXT_RECT.left,
        ANTE_TEXT_RECT.top,
        value,
        MAX_ANTE
    );
}

// idx_a and idx_b are assumed to be valid indexes within the hand array
// no checks will be performed here for performance's sake
static inline void swap_cards_in_hand(int idx_a, int idx_b)
{
    CardObject* temp = hand[idx_a];
    hand[idx_a] = hand[idx_b];
    hand[idx_b] = temp;
}

static inline void sort_hand_by_suit(void)
{
    for (int idx_a = 0; idx_a < hand_top; idx_a++)
    {
        for (int idx_b = idx_a + 1; idx_b <= hand_top; idx_b++)
        {
            if (hand[idx_a] == NULL ||
                (hand[idx_b] != NULL && (hand[idx_a]->card->suit > hand[idx_b]->card->suit ||
                                         (hand[idx_a]->card->suit == hand[idx_b]->card->suit &&
                                          hand[idx_a]->card->rank > hand[idx_b]->card->rank))))
            {
                swap_cards_in_hand(idx_a, idx_b);
            }
        }
    }
}

static inline void sort_hand_by_rank(void)
{
    for (int idx_a = 0; idx_a < hand_top; idx_a++)
    {
        for (int idx_b = idx_a + 1; idx_b <= hand_top; idx_b++)
        {
            if (hand[idx_a] == NULL ||
                (hand[idx_b] != NULL && hand[idx_a]->card->rank > hand[idx_b]->card->rank))
            {
                swap_cards_in_hand(idx_a, idx_b);
            }
        }
    }
}

static inline bool shift_null_card_to_end(int null_card_idx)
{
    // Start by searching any non NULL cards after the NULL one
    // don't start at null_card_idx+1 to avoid potential illegal array access
    int non_null_card_idx = null_card_idx;
    for (; non_null_card_idx <= hand_top; non_null_card_idx++)
    {
        if (hand[non_null_card_idx] != NULL)
        {
            break;
        }
    }

    // return false if there are no non-NULL cards left/there are no more sprites to destroy
    if (non_null_card_idx > hand_top)
    {
        return false;
    }

    // If there is one, shift it and all the cards that follow forward
    // This way we close the gap and ensure the next card is not NULL

    // Iterating up to `hand_top - non_null_card_idx + 1` should end up out of bounds
    // but for some reason it doesn't pose any issue, and taking out the +1 breaks
    // the code, so I'll be elaving it here until someone figures it out ^^'
    for (int j = 0; j <= hand_top - non_null_card_idx + 1; j++)
    {
        hand[null_card_idx + j] = hand[non_null_card_idx + j];
    }

    return true;
}

static void reorder_card_sprites_layers(void)
{
    // Update the sprites in the hand by destroying them and creating new ones in the correct order
    // (This feels like a diabolical solution but like literally how else would you do this)
    for (int i = 0; i <= hand_top; i++)
    {
        // a NULL card will only happen if we rearrange the sprites without having sorted them
        // before. Any NULL CardObject will be sent to the end by shifting all elements forward
        if (hand[i] == NULL)
        {
            if (!shift_null_card_to_end(i))
            {
                break;
            }
        }

        // card_object_get_sprite() will not work here since we need the address
        sprite_destroy(&(hand[i]->sprite_object->sprite));
    }

    // Recreate the sprites for the remaining non NULL cards, in order
    for (int i = 0; i <= hand_top; i++)
    {
        if (hand[i] != NULL)
        {
            // Set the sprite for the card object
            card_object_set_sprite(hand[i], i);
            sprite_position(
                card_object_get_sprite(hand[i]),
                fx2int(hand[i]->sprite_object->x),
                fx2int(hand[i]->sprite_object->y)
            );
        }
    }
}

static void sort_cards(void)
{
    if (sort_by_suit)
    {
        sort_hand_by_suit();
    }
    else
    {
        sort_hand_by_rank();
    }

    reorder_card_sprites_layers();
}

static ContainedHandTypes compute_contained_hand_types(void)
{
    ContainedHandTypes hand_types = {0};

    // Idk if this is how Balatro does it but this is how I'm doing it
    if (hand_selections == 0 || hand_state == HAND_DISCARD)
    {
        return hand_types;
    }

    hand_types.HIGH_CARD = 1;

    u8 suits[NUM_SUITS];
    u8 ranks[NUM_RANKS];
    get_hand_distribution(ranks, suits);

    // The following can be optimized better but not sure how much it matters
    u8 n_of_a_kind = hand_contains_n_of_a_kind(ranks);

    // Pair and 2 Pair
    if (n_of_a_kind >= 2)
    {
        hand_types.PAIR = 1;

        if (hand_contains_two_pair(ranks))
        {
            hand_types.TWO_PAIR = 1;
        }
    }

    // 3 OAK
    if (n_of_a_kind >= 3)
    {
        hand_types.THREE_OF_A_KIND = 1;
    }

    // Straight
    if (hand_contains_straight(ranks))
    {
        hand_types.STRAIGHT = 1;
    }

    // Flush
    if (hand_contains_flush(suits))
    {
        hand_types.FLUSH = 1;
    }

    // Full House
    if (n_of_a_kind >= 3 && hand_contains_full_house(ranks))
    {
        hand_types.FULL_HOUSE = 1;
    }

    // 4 OAK
    if (n_of_a_kind >= 4)
    {
        hand_types.FOUR_OF_A_KIND = 1;
    }

    // Straight Flush
    if (hand_types.STRAIGHT && hand_types.FLUSH)
    {
        hand_types.STRAIGHT_FLUSH = 1;
    }

    // Royal Flush
    if (hand_types.STRAIGHT_FLUSH)
    {
        if (ranks[TEN] && ranks[JACK] && ranks[QUEEN] && ranks[KING] && ranks[ACE])
        {
            hand_types.ROYAL_FLUSH = 1;
        }
    }

    // 5 OAK
    if (n_of_a_kind >= 5)
    {
        hand_types.FIVE_OF_A_KIND = 1;
    }

    // Flush House and Five
    if (hand_types.FLUSH)
    {
        if (hand_types.FULL_HOUSE)
        {
            hand_types.FLUSH_HOUSE = 1;
        }

        if (hand_types.FIVE_OF_A_KIND)
        {
            hand_types.FLUSH_FIVE = 1;
        }
    }

    return hand_types;
}

ContainedHandTypes* get_contained_hands(void)
{
    return &_contained_hands;
}

enum HandType compute_hand_type(struct ContainedHandTypes contained_types)
{
    enum HandType ret;

    // test each pit see if it's set to 1, and return the first one
    for (ret = FLUSH_FIVE; ret > NONE; ret--)
    {
        // Shift the bit we want to check to the front and mask it with 1 to keep only that
        // Since the ContainedHandTypes is ordered the same way as the HandType enum, we
        // can shift right by ret-1 to have the bit we want at the front
        if ((contained_types.value >> (ret - 1)) & 0x1)
        {
            break;
        }
    }

    // If we broke early, ret contains the value of the HandType enum corresponding to
    // the position of the highest bit set to 1 in contained_types.value, which is the
    // most powerful poker hand contained in the current Hand
    // If not, then it contains NONE, which is what we're supposed to return when there
    // are no Hands contained in what we played
    return ret;
}

enum HandType* get_hand_type(void)
{
    return &hand_type;
}

// Returns true if the card is *considered* a face card
bool card_is_face(Card* card)
{
    // Card is a face card, or Pareidolia is present
    return (
        card->rank == JACK || card->rank == QUEEN || card->rank == KING ||
        is_joker_owned(PAREIDOLIA_JOKER_ID)
    );
}

/* Copies the appropriate item into the top left panel (blind/shop icon)
 * from where it was put outside the screenview
 */
static void bg_copy_current_item_to_top_left_panel(void)
{
    main_bg_se_copy_rect(TOP_LEFT_ITEM_SRC_RECT, TOP_LEFT_PANEL_POINT);
}

// Resets bottom row bg tiles of the top left panel (shop/blind) after
// it is dismissed to match the rest of the game panel background.
static inline void reset_top_left_panel_bottom_row()
{
    BG_POINT top_left_panel_bottom_row_pos = TOP_LEFT_PANEL_POINT;
    // Use the source rect height to offset to the bottom row point
    top_left_panel_bottom_row_pos.y += rect_height(&TOP_LEFT_ITEM_SRC_RECT) - 1;
    main_bg_se_copy_rect(TOP_LEFT_PANEL_BOTTOM_ROW_RESET_RECT, top_left_panel_bottom_row_pos);
}

void change_background_legacy(enum BackgroundId id)
{
    if (background == id)
    {
        return;
    }
    else if (id == BG_CARD_SELECTING)
    {
        tte_erase_rect_wrapper(HAND_SIZE_RECT_PLAYING);
        REG_WIN0V = (REG_WIN0V << 8) | 0x80; // Set window 0 top to 128

        if (background == BG_CARD_PLAYING)
        {
            int offset = 11;
            memcpy16(
                &se_mem[MAIN_BG_SBB][SE_ROW_LEN * offset],
                &background_gfxMap[SE_ROW_LEN * offset],
                SE_ROW_LEN * 8
            );
        }
        else
        {
            toggle_windows(true, true); // Enable window 0 for the hand shadow

            // Load the tiles and palette
            // Background
            GRIT_CPY(pal_bg_mem, background_gfxPal);
            GRIT_CPY(&tile8_mem[MAIN_BG_CBB], background_gfxTiles);
            GRIT_CPY(&se_mem[MAIN_BG_SBB], background_gfxMap);

            if (current_blind == BLIND_TYPE_BIG) // Change text and palette depending on blind type
            {
                main_bg_se_copy_rect(BIG_BLIND_TITLE_SRC_RECT, TOP_LEFT_BLIND_TITLE_POINT);
            }
            else if (current_blind > BLIND_TYPE_BIG)
            {
                main_bg_se_copy_rect(BOSS_BLIND_TITLE_SRC_RECT, TOP_LEFT_BLIND_TITLE_POINT);
                affine_background_set_color(blind_get_color(current_blind, BLIND_SHADOW_COLOR_INDEX)
                );
            }

            bg_copy_current_item_to_top_left_panel();

            // This would change the palette of the background to match the blind, but the backgroun
            // doesn't use the blind token's exact colors so a different approach is required
            memset16(
                &pal_bg_mem[BLIND_BG_PRIMARY_PID],
                blind_get_color(current_blind, BLIND_BACKGROUND_MAIN_COLOR_INDEX),
                1
            );
            memset16(
                &pal_bg_mem[BLIND_BG_SECONDARY_PID],
                blind_get_color(current_blind, BLIND_BACKGROUND_SECONDARY_COLOR_INDEX),
                1
            );
            memset16(
                &pal_bg_mem[BLIND_BG_SHADOW_PID],
                blind_get_color(current_blind, BLIND_BACKGROUND_SHADOW_COLOR_INDEX),
                1
            );

            for (int i = 0; i < NUM_ELEM_IN_ARR(game_playing_buttons); i++)
            {
                button_set_highlight(&game_playing_buttons[i], false);
            }
        }
    }
    else if (id == BG_CARD_PLAYING)
    {
        if (background != BG_CARD_SELECTING)
        {
            change_background(BG_CARD_SELECTING);
            background = BG_CARD_PLAYING;
        }

        REG_WIN0V = (REG_WIN0V << 8) | 0xA0; // Set window 0 bottom to 160
        toggle_windows(true, true);

        for (int i = 0; i <= 2; i++)
        {
            main_bg_se_move_rect_1_tile_vert(HAND_BG_RECT_SELECTING, SCREEN_DOWN);
        }

        tte_erase_rect_wrapper(HAND_SIZE_RECT_SELECT);
    }
    else if (id == BG_ROUND_END)
    {
        if (background != BG_CARD_SELECTING && background != BG_CARD_PLAYING)
        {
            change_background(BG_CARD_SELECTING);
            background = BG_ROUND_END;
        }

        // Disable window 0 so it doesn't make the cashout menu transparent
        toggle_windows(false, true);

        main_bg_se_clear_rect(ROUND_END_MENU_RECT);
        tte_erase_rect_wrapper(HAND_SIZE_RECT);
        tte_erase_rect_wrapper(HAND_LEVEL_RECT);
    }
    else if (id == BG_SHOP)
    {
        toggle_windows(false, true);
        tte_erase_rect_wrapper(HAND_LEVEL_RECT);

        GRIT_CPY(pal_bg_mem, background_shop_gfxPal);
        GRIT_CPY(&tile_mem[MAIN_BG_CBB], background_shop_gfxTiles);
        GRIT_CPY(&se_mem[MAIN_BG_SBB], background_shop_gfxMap);

        // Set the outline colors for the shop background. This is used for the alternate shop
        // palettes when opening packs
        memset16(&pal_bg_mem[SHOP_BOTTOM_PANEL_BORDER_PID], 0x213D, 1);
        memset16(&pal_bg_mem[SHOP_PANEL_SHADOW_PID], 0x10B4, 1);

        // Reset the shop lights to correct colors
        memset16(&pal_bg_mem[SHOP_LIGHTS_2_PID], SHOP_LIGHTS_2_CLR, 1);
        memset16(&pal_bg_mem[SHOP_LIGHTS_3_PID], SHOP_LIGHTS_3_CLR, 1);
        memset16(&pal_bg_mem[SHOP_LIGHTS_4_PID], SHOP_LIGHTS_4_CLR, 1);
        memset16(&pal_bg_mem[SHOP_LIGHTS_1_PID], SHOP_LIGHTS_1_CLR, 1);

        // Disable the button highlight colors
        memcpy16(&pal_bg_mem[REROLL_BTN_SELECTED_BORDER_PID], &pal_bg_mem[REROLL_BTN_PID], 1);
        memcpy16(
            &pal_bg_mem[NEXT_ROUND_BTN_SELECTED_BORDER_PID],
            &pal_bg_mem[NEXT_ROUND_BTN_PID],
            1
        );
    }
    else if (id == BG_PACK_OPEN)
    {
        toggle_windows(false, true);
        tte_erase_rect_wrapper(HAND_LEVEL_RECT);

        GRIT_CPY(pal_bg_mem, background_open_packPal);
        GRIT_CPY(&tile_mem[MAIN_BG_CBB], background_open_packTiles);
        GRIT_CPY(&se_mem[MAIN_BG_SBB], background_open_packMap);

        // The skip button art is stored in the offscreen part of the map,
        // matching the shop background's source-art convention.
        main_bg_se_copy_rect(PACK_OPEN_SKIP_BTN_SRC_RECT, PACK_OPEN_SKIP_BTN_POS);
    }
    else if (id == BG_BLIND_SELECT)
    {
        tte_erase_rect_wrapper(HAND_LEVEL_RECT);

        // If this is the first time we see this menu this Ante, roll a boss blind
        // This check is there for future safety, if we have any kind of pause menu
        // so we don't reroll the boss blind every time this menu is opened
        if (!boss_rolled_this_ante)
        {
            boss_rolled_this_ante = true;
            reroll_boss_blind(false);
            // Roll fresh per-ante tags alongside the boss.
            s_reroll_blind_tags();
        }

        for (int i = 0; i < NUM_BLINDS_PER_ANTE; i++)
        {
            obj_unhide(blind_select_tokens[i]->obj, 0);
        }

        // Default y position for the blind select tokens. 12 is the amount of tiles the background
        // is shifted down by
        const int default_y = 89 + (TILE_SIZE * 12);
        // TODO refactor magic numbers '80/120/160' into a map to loop with
        sprite_position(blind_select_tokens[SMALL_BLIND], 80, default_y);
        sprite_position(blind_select_tokens[BIG_BLIND], 120, default_y);
        sprite_position(blind_select_tokens[BOSS_BLIND], 160, default_y);

        toggle_windows(false, true);

        GRIT_CPY(pal_bg_mem, background_blind_select_gfxPal);
        GRIT_CPY(&tile_mem[MAIN_BG_CBB], background_blind_select_gfxTiles);
        GRIT_CPY(&se_mem[MAIN_BG_SBB], background_blind_select_gfxMap);

        // Copy boss blind colors to blind select palette
        memset16(
            &pal_bg_mem[1],
            blind_get_color(next_boss_blind, BLIND_BACKGROUND_MAIN_COLOR_INDEX),
            1
        );
        memset16(
            &pal_bg_mem[7],
            blind_get_color(next_boss_blind, BLIND_BACKGROUND_SHADOW_COLOR_INDEX),
            1
        );

        // Disable the button highlight colors
        // Select button PID is 15 and the outline is 18
        memcpy16(
            &pal_bg_mem[BLIND_SELECT_BTN_SELECTED_BORDER_PID],
            &pal_bg_mem[BLIND_SELECT_BTN_PID],
            1
        );
        // It seems the skip button (and score multiplier and deck) PB idx is
        // actually 5, not 10. 10 is the selected border color
        // Setting this palette value though doesn't seem to have an
        // effect.
        memcpy16(
            &pal_bg_mem[BLIND_SKIP_BTN_SELECTED_BORDER_PID],
            &pal_bg_mem[BLIND_SKIP_BTN_PID],
            1
        );

        for (int i = 0; i < NUM_BLINDS_PER_ANTE; i++)
        {
            Rect curr_blind_rect = SINGLE_BLIND_SELECT_RECT;

            // There's no gap between them
            curr_blind_rect.left += i * rect_width(&SINGLE_BLIND_SELECT_RECT);
            curr_blind_rect.right += i * rect_width(&SINGLE_BLIND_SELECT_RECT);

            if (blinds_states[i] != BLIND_STATE_CURRENT &&
                (i == BLIND_TYPE_SMALL || i == BLIND_TYPE_BIG)) // Make the skip button gray
            {
                BG_POINT skip_blind_btn_pos_dest = {
                    BLIND_SKIP_BTN_PREANIM_DEST_RECT.left,
                    BLIND_SKIP_BTN_PREANIM_DEST_RECT.top
                };
                skip_blind_btn_pos_dest.x = curr_blind_rect.left;

                Rect skip_blind_btn_rect_src = BLIND_SKIP_BTN_GRAY_RECT;
                skip_blind_btn_rect_src.top += i * rect_height(&BLIND_SKIP_BTN_GRAY_RECT);
                skip_blind_btn_rect_src.bottom += i * rect_height(&BLIND_SKIP_BTN_GRAY_RECT);

                main_bg_se_copy_rect(skip_blind_btn_rect_src, skip_blind_btn_pos_dest);
            }

            switch (blinds_states[i])
            {
                case BLIND_STATE_CURRENT: // Raise the blind panel up a bit
                {
                    // TODO: Replace copies with main_bg_se_copy_rect() of named rects
                    int x_from = 0;
                    int y_from = 27;

                    main_bg_se_copy_rect_1_tile_vert(curr_blind_rect, SCREEN_UP);

                    int x_to = curr_blind_rect.left;
                    int y_to = 31;

                    if (i == BLIND_TYPE_BIG)
                    {
                        y_from = 31;
                    }
                    else if (i > BLIND_TYPE_BIG)
                    {
                        x_from = x_to;
                        y_from = 30;
                    }

                    // Copy plain tiles onto the bottom of the raised blind panel to fill the gap
                    // created by the raise
                    Rect gap_fill_rect = {
                        x_from,
                        y_from,
                        x_from + rect_width(&SINGLE_BLIND_SELECT_RECT) - 1,
                        y_from
                    };
                    BG_POINT gap_fill_point = {x_to, y_to};
                    main_bg_se_copy_rect(gap_fill_rect, gap_fill_point);

                    // Move token up by a tile
                    sprite_position(
                        blind_select_tokens[i],
                        blind_select_tokens[i]->pos.x,
                        blind_select_tokens[i]->pos.y - TILE_SIZE
                    );
                    break;
                }
                case BLIND_STATE_UPCOMING: // Change the select icon to "NEXT"
                {
                    int x_from = 0;
                    int y_from = 20;

                    int x_to = 10 + (i * rect_width(&SINGLE_BLIND_SELECT_RECT));
                    int y_to = 20;

                    memcpy16(
                        &se_mem[MAIN_BG_SBB][x_to + 32 * y_to],
                        &se_mem[MAIN_BG_SBB][x_from + 32 * y_from],
                        3
                    );
                    break;
                }
                case BLIND_STATE_SKIPPED: // Change the select icon to "SKIP"
                {
                    int x_from = 3;
                    int y_from = 20;

                    int x_to = 10 + (i * 5);
                    int y_to = 20;

                    memcpy16(
                        &se_mem[MAIN_BG_SBB][x_to + 32 * y_to],
                        &se_mem[MAIN_BG_SBB][x_from + 32 * y_from],
                        3
                    );
                    break;
                }
                case BLIND_STATE_DEFEATED: // Change the select icon to "DEFEATED"
                {
                    int x_from = 6;
                    int y_from = 20;

                    int x_to = 10 + (i * 5);
                    int y_to = 20;

                    memcpy16(
                        &se_mem[MAIN_BG_SBB][x_to + 32 * y_to],
                        &se_mem[MAIN_BG_SBB][x_from + 32 * y_from],
                        3
                    );
                    break;
                }
                default:
                    break;
            }
        }
    }
    else if (id == BG_MAIN_MENU)
    {
        toggle_windows(false, false);

        tte_erase_rect_wrapper(HAND_LEVEL_RECT);
        tte_erase_screen();
        GRIT_CPY(pal_bg_mem, background_main_menu_gfxPal);
        GRIT_CPY(&tile_mem[MAIN_BG_CBB], background_main_menu_gfxTiles);
        GRIT_CPY(&se_mem[MAIN_BG_SBB], background_main_menu_gfxMap);

        // Disable the button highlight colors
        memcpy16(
            &pal_bg_mem[MAIN_MENU_PLAY_BUTTON_OUTLINE_PID],
            &pal_bg_mem[MAIN_MENU_PLAY_BUTTON_MAIN_COLOR_PID],
            1
        );
    }
    else
    {
        return; // Invalid background ID
    }

    background = id;
}

static void display_temp_score(u32 value)
{
    char temp_score_str_buff[UINT_MAX_DIGITS + 1];
    Rect temp_score_rect = TEMP_SCORE_RECT;
    truncate_uint_to_suffixed_str(
        value,
        rect_width(&temp_score_rect) / TTE_CHAR_SIZE,
        temp_score_str_buff
    );
    update_text_rect_to_center_str(&temp_score_rect, temp_score_str_buff, SCREEN_RIGHT);

    tte_erase_rect_wrapper(TEMP_SCORE_RECT);
    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%s",
        temp_score_rect.left,
        temp_score_rect.top,
        TTE_WHITE_PB,
        temp_score_str_buff
    );
}

static void display_score(u32 value)
{
    Rect score_rect = SCORE_RECT;
    // Clear the existing text before redrawing
    tte_erase_rect_wrapper(SCORE_RECT);

    char score_str_buff[UINT_MAX_DIGITS + 1];

    truncate_uint_to_suffixed_str(value, rect_width(&score_rect) / TTE_CHAR_SIZE, score_str_buff);
    update_text_rect_to_center_str(&score_rect, score_str_buff, SCREEN_RIGHT);

    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%s",
        score_rect.left,
        score_rect.top,
        TTE_WHITE_PB,
        score_str_buff
    );
}

static void display_deck_size(bool highlighted)
{
    tte_erase_rect_wrapper(DECK_SIZE_RECT);
    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%d/%d",
        DECK_SIZE_RECT.left,
        DECK_SIZE_RECT.top,
        highlighted ? TTE_YELLOW_PB : TTE_WHITE_PB,
        deck_get_size(),
        deck_get_max_size()
    );
}

// Show/Hide flaming score effect if we will score
// more than the required amount or not
static void check_flaming_score(void)
{
    u32 curr_score = u32_protected_mult(chips, mult);
    u32 required_score = blind_get_requirement(current_blind, ante);
    if (curr_score >= required_score && !score_flames_active)
    {
        // start flaming score
        score_flames_active = true;
        return;
    }
    if (curr_score < required_score && score_flames_active)
    {
        // stop flaming score and clear rect
        score_flames_active = false;

        Rect reset_rect = SCORE_FLAME_RESET;
        main_bg_se_copy_rect(reset_rect, SCORE_FLAME_CHIPS_POS);
        reset_rect.left += SCORE_FLAME_FRAME_WIDTH;
        reset_rect.right += SCORE_FLAME_FRAME_WIDTH;
        main_bg_se_copy_rect(reset_rect, SCORE_FLAME_MULT_POS);
    }
}

static void display_round(void)
{
    // tte_erase_rect_wrapper(ROUND_TEXT_RECT);
    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%d",
        ROUND_TEXT_RECT.left,
        ROUND_TEXT_RECT.top,
        TTE_YELLOW_PB,
        round
    );
}

static void display_hands(int value)
{
    // tte_erase_rect_wrapper(HANDS_TEXT_RECT);
    tte_printf("#{P:%d,%d; cx:0xD000}%d", HANDS_TEXT_RECT.left, HANDS_TEXT_RECT.top, hands); // Hand
}

static void display_discards(int value)
{
    // tte_erase_rect_wrapper(DISCARDS_TEXT_RECT);
    // Discard
    tte_printf(
        "#{P:%d,%d; cx:0xE000}%d",
        DISCARDS_TEXT_RECT.left,
        DISCARDS_TEXT_RECT.top,
        discards
    );
}

static void print_hand_type(const char* hand_type_str)
{
    if (hand_type_str == NULL)
        return; // NULL-checking paranoia

    Rect hand_type_rect = HAND_TYPE_RECT;
    update_text_rect_to_center_str(&hand_type_rect, hand_type_str, SCREEN_LEFT);
    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%s",
        hand_type_rect.left,
        hand_type_rect.top,
        TTE_WHITE_PB,
        hand_type_str
    );
}

static void set_hand(void)
{
    tte_erase_rect_wrapper(HAND_TYPE_RECT);
    tte_erase_rect_wrapper(HAND_LEVEL_RECT);
    _contained_hands = compute_contained_hand_types();
    hand_type = compute_hand_type(_contained_hands);

    const HandRunState* hand = hand_level_get(hand_type);

    chips = hand->chips;
    mult = hand->mult;

    print_hand_type(hand_level_get_display_name(hand_type));
    if (hand->level > 0)
    {
        tte_printf(
            "#{P:%d,%d; cx:0x%X000}Lv.%d",
            HAND_LEVEL_RECT.left,
            HAND_LEVEL_RECT.top,
            TTE_YELLOW_PB,
            hand->level
        );
    }
    display_chips();
    display_mult();
}

static bool card_object_is_blind_debuffed(const CardObject* card_object)
{
    return card_object != NULL && blind_card_is_debuffed(current_blind, card_object->card);
}

static void sync_card_debuff_visual(CardObject* card_object)
{
    if (card_object == NULL)
    {
        return;
    }

    card_object_set_debuffed_visual(card_object, card_object_is_blind_debuffed(card_object));
}

static u32 apply_card_scored_modifier_effects(CardObject* card_object)
{
    if (card_object == NULL || !card_has_scored_modifier_effect(card_object->card))
    {
        return 0;
    }

    CardModifierEffect effect = card_get_scored_modifier_effect(card_object->card);

    chips = u32_protected_add(chips, effect.chips);
    mult = u32_protected_add(mult, effect.mult);
    if (effect.xmult > 0)
    {
        mult = apply_fixed_xmult(mult, effect.xmult);
    }
    display_chips();
    display_mult();

    return effect.chips;
}

static u32 apply_fixed_xmult(u32 base_value, FIXED xmult)
{
    if (base_value == 0 || xmult <= 0)
    {
        return 0;
    }

    uint64_t scaled_value = ((uint64_t)base_value * (uint64_t)xmult) / FIX_ONE;
    return scaled_value > UINT32_MAX ? UINT32_MAX : (u32)scaled_value;
}

static int calculate_held_card_round_end_money(void)
{
    int round_end_money = 0;

    for (int i = 0; i <= hand_top; i++)
    {
        if (hand[i] == NULL || !card_has_round_end_modifier_effect(hand[i]->card))
        {
            continue;
        }

        round_end_money += (int)card_get_round_end_modifier_effect(hand[i]->card).money;
    }

    return round_end_money;
}

static PlanetType hand_type_get_debug_planet(enum HandType current_hand_type)
{
    enum HandType canonical_hand_type = hand_level_canonical_hand_type(current_hand_type);

    for (int planet = PLANET_PLUTO; planet < PLANET_MAX; planet++)
    {
        PlanetType planet_type = (PlanetType)planet;
        if (planet_get_hand_type(planet_type) == canonical_hand_type)
        {
            return planet_type;
        }
    }

    return PLANET_MAX;
}

static bool game_debug_apply_planet_to_selected_hand(void)
{
    if (hand_state != HAND_SELECT || hand_selections <= 0 || hand_type == NONE)
    {
        return false;
    }

    PlanetType planet = hand_type_get_debug_planet(hand_type);
    if (!planet_type_is_valid(planet) || !hand_level_upgrade_for_planet(planet))
    {
        return false;
    }

    play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
    set_hand();
    return true;
}

static void game_debug_cycle_suit_debuff_blind(void)
{
    // Cycle through the four suit-debuff boss blinds so the debuff overlay can be tested
    // without waiting for one to roll naturally.
    static const struct
    {
        enum BlindType type;
        const char* label; // shown in the debug overlay
    } suit_debuff_blinds[] = {
        {BLIND_TYPE_CLUB,   "THE CLUB   (CLUBS)   "},
        {BLIND_TYPE_GOAD,   "THE GOAD   (SPADES)  "},
        {BLIND_TYPE_HEAD,   "THE HEAD   (HEARTS)  "},
        {BLIND_TYPE_WINDOW, "THE WINDOW (DIAMONDS)"},
    };
    static const int num_suit_debuff_blinds = 4;

    int next = 0;
    for (int i = 0; i < num_suit_debuff_blinds; i++)
    {
        if (current_blind == suit_debuff_blinds[i].type)
        {
            next = (i + 1) % num_suit_debuff_blinds;
            break;
        }
    }
    current_blind = suit_debuff_blinds[next].type;

    // Force all hand cards to re-evaluate their debuff state next frame by resetting
    // the cached flag so card_object_set_debuffed_visual sees the change.
    for (int i = 0; i <= hand_top; i++)
    {
        if (hand[i] != NULL)
        {
            hand[i]->debuffed_visual = false;
        }
    }

    // Print the active blind name so the current debuff suit is visible on screen.
    tte_erase_rect_wrapper(JOKER_INFO_TEXT_RECT);
    tte_printf(
        "#{P:%d,%d; cx:0x%X000}DBG: %s",
        JOKER_INFO_TEXT_RECT.left,
        JOKER_INFO_TEXT_RECT.top,
        TTE_RED_PB,
        suit_debuff_blinds[next].label
    );
}

static void game_debug_enhance_opening_hand(void)
{
    static const CardEnhancement enhancements[] = {
        CARD_ENHANCEMENT_BONUS,
        CARD_ENHANCEMENT_MULT,
        CARD_ENHANCEMENT_WILD,
        CARD_ENHANCEMENT_GLASS,
        CARD_ENHANCEMENT_STEEL,
        CARD_ENHANCEMENT_GOLD,
    };

    int cards_to_enhance = hand_size;
    if (cards_to_enhance > deck_get_size())
    {
        cards_to_enhance = deck_get_size();
    }

    for (int i = 0; i < cards_to_enhance; i++)
    {
        Card* card = deck[deck_top - i];
        CardEnhancement enhancement =
            enhancements[rand() % (int)NUM_ELEM_IN_ARR(enhancements)];
        card_set_enhancement(card, enhancement);
    }
}

static bool can_discard_hand(void)
{
    return (discards > 0 && hand_state == HAND_SELECT && hand_selections > 0);
}

static bool game_deck_view_can_open(void)
{
    return game_state == GAME_STATE_PLAYING && hand_state == HAND_SELECT;
}

static void game_deck_view_set_gameplay_sprites_hidden(bool hidden)
{
    for (int i = 0; i <= hand_top; i++)
    {
        Sprite* sprite = card_object_get_sprite(hand[i]);
        if (sprite == NULL)
        {
            continue;
        }
        if (hidden)
        {
            obj_hide(sprite->obj);
        }
        else
        {
            obj_unhide(sprite->obj, 0);
        }
    }

    for (int i = 0; i <= played_top; i++)
    {
        Sprite* sprite = card_object_get_sprite(played[i]);
        if (sprite == NULL)
        {
            continue;
        }
        if (hidden)
        {
            obj_hide(sprite->obj);
        }
        else
        {
            obj_unhide(sprite->obj, 0);
        }
    }

    ListItr joker_itr = list_itr_create(&_owned_jokers_list);
    JokerObject* joker;
    while ((joker = list_itr_next(&joker_itr)))
    {
        Sprite* sprite = sprite_object_get_sprite(joker->sprite_object);
        if (sprite == NULL)
        {
            continue;
        }
        if (hidden)
        {
            obj_hide(sprite->obj);
        }
        else
        {
            obj_unhide(sprite->obj, 0);
        }
    }

    if (playing_blind_token != NULL)
    {
        if (hidden)
        {
            obj_hide(playing_blind_token->obj);
        }
        else
        {
            obj_unhide(playing_blind_token->obj, 0);
        }
    }
}

static char game_deck_view_rank_char(const Card* card)
{
    static const char ranks[NUM_RANKS] = {
        '2',
        '3',
        '4',
        '5',
        '6',
        '7',
        '8',
        '9',
        'T',
        'J',
        'Q',
        'K',
        'A',
    };

    if (card == NULL || card->rank >= NUM_RANKS)
    {
        return '?';
    }
    return ranks[card->rank];
}

static char game_deck_view_suit_char(const Card* card)
{
    static const char suits[NUM_SUITS] = {'D', 'C', 'H', 'S'};

    if (card == NULL || card->suit >= NUM_SUITS)
    {
        return '?';
    }
    return suits[card->suit];
}

static char game_deck_view_enhancement_char(const Card* card)
{
    if (card == NULL)
    {
        return '\0';
    }

    switch (card->enhancement)
    {
        case CARD_ENHANCEMENT_BONUS:
            return 'B';
        case CARD_ENHANCEMENT_MULT:
            return 'M';
        case CARD_ENHANCEMENT_WILD:
            return 'W';
        case CARD_ENHANCEMENT_GLASS:
            return 'G';
        case CARD_ENHANCEMENT_STEEL:
            return 'S';
        case CARD_ENHANCEMENT_STONE:
            return 'O';
        case CARD_ENHANCEMENT_GOLD:
            return '$';
        case CARD_ENHANCEMENT_LUCKY:
            return 'L';
        default:
            return '\0';
    }
}

static void game_deck_view_format_card_label(const Card* card, char* out, int out_size)
{
    if (out == NULL || out_size <= 0)
    {
        return;
    }

    char enhancement = game_deck_view_enhancement_char(card);
    if (enhancement == '\0')
    {
        snprintf(
            out,
            out_size,
            "%c%c ",
            game_deck_view_rank_char(card),
            game_deck_view_suit_char(card)
        );
    }
    else
    {
        snprintf(
            out,
            out_size,
            "%c%c%c",
            game_deck_view_rank_char(card),
            game_deck_view_suit_char(card),
            enhancement
        );
    }
}

static void game_deck_view_collect(void)
{
    deck_view_entry_count = deck_view_collect_entries(
        deck,
        deck_top,
        hand,
        hand_top,
        played,
        played_top,
        discard_pile,
        discard_top,
        deck_view_entries,
        (int)NUM_ELEM_IN_ARR(deck_view_entries),
        &deck_view_counts
    );
}

static int game_deck_view_suit_for_row(int row_idx)
{
    static const int suits[NUM_SUITS] = {SPADES, HEARTS, CLUBS, DIAMONDS};

    if (row_idx < 0 || row_idx >= NUM_SUITS)
    {
        return UNDEFINED;
    }
    return suits[row_idx];
}

static const char* game_deck_view_suit_label(int suit)
{
    static const char* labels[NUM_SUITS] = {"D", "C", "H", "S"};

    if (suit < 0 || suit >= NUM_SUITS)
    {
        return "?";
    }
    return labels[suit];
}

static int game_deck_view_count_entries_for_suit(int suit)
{
    int count = 0;
    for (int i = 0; i < deck_view_entry_count; i++)
    {
        const Card* card = deck_view_entries[i].card;
        if (card != NULL && card->suit == suit)
        {
            count++;
        }
    }
    return count;
}

static int game_deck_view_rows_for_suit(int suit)
{
    int count = game_deck_view_count_entries_for_suit(suit);
    return 1 + ((count + DECK_VIEW_COLS - 1) / DECK_VIEW_COLS);
}

static int game_deck_view_total_rows(void)
{
    int rows = 0;
    for (int i = 0; i < NUM_SUITS; i++)
    {
        rows += game_deck_view_rows_for_suit(game_deck_view_suit_for_row(i));
    }
    return rows;
}

static int game_deck_view_max_scroll_row(void)
{
    int rows = game_deck_view_total_rows();
    int max_scroll = rows - DECK_VIEW_VISIBLE_ROWS;
    return max_scroll > 0 ? max_scroll : 0;
}

static int game_deck_view_clamp_scroll_row(int scroll_row, int max_scroll_row)
{
    if (scroll_row < 0)
    {
        return 0;
    }
    if (scroll_row > max_scroll_row)
    {
        return max_scroll_row;
    }
    return scroll_row;
}

static void game_deck_view_draw_white_background(void)
{
    const u32 white_pixel =
        (JOKER_INFO_BG_PAL_IDX << 24) | (JOKER_INFO_BG_PAL_IDX << 16) |
        (JOKER_INFO_BG_PAL_IDX << 8) | JOKER_INFO_BG_PAL_IDX;
    memset32(&tile8_mem[MAIN_BG_CBB][JOKER_INFO_BG_TILE_ID], white_pixel, TILE_SIZE * TILE_SIZE / 4);
    pal_bg_mem[JOKER_INFO_BG_PAL_IDX] = CLR_WHITE;

    for (int y = DECK_VIEW_BG_RECT.top; y <= DECK_VIEW_BG_RECT.bottom; y++)
    {
        memset16(
            &se_mat[MAIN_BG_SBB][y][DECK_VIEW_BG_RECT.left],
            JOKER_INFO_BG_TILE_ID,
            rect_width(&DECK_VIEW_BG_RECT)
        );
    }
}

static int game_deck_view_first_entry_idx_for_suit(int suit)
{
    for (int i = 0; i < deck_view_entry_count; i++)
    {
        const Card* card = deck_view_entries[i].card;
        if (card != NULL && card->suit == suit)
        {
            return i;
        }
    }
    return UNDEFINED;
}

static void game_deck_view_print_card_row(int suit, int card_row, int screen_row)
{
    int suit_entry_idx = game_deck_view_first_entry_idx_for_suit(suit);
    int suit_count = game_deck_view_count_entries_for_suit(suit);

    if (suit_entry_idx == UNDEFINED || card_row < 0 || card_row * DECK_VIEW_COLS >= suit_count)
    {
        return;
    }

    int first_suit_card = card_row * DECK_VIEW_COLS;
    int last_suit_card = min(first_suit_card + DECK_VIEW_COLS, suit_count);
    for (int suit_card_idx = first_suit_card; suit_card_idx < last_suit_card; suit_card_idx++)
    {
        int entry_idx = suit_entry_idx + suit_card_idx;
        int col = suit_card_idx - first_suit_card;
        char label[4];
        DeckViewEntry* entry = &deck_view_entries[entry_idx];

        game_deck_view_format_card_label(entry->card, label, sizeof(label));
        tte_printf(
            "#{P:%d,%d; cx:0x%X000}%s",
            48 + col * 30,
            48 + screen_row * TTE_CHAR_SIZE,
            TTE_BLACK_PB,
            label
        );
    }
}

static void game_deck_view_print_suit_rows(int* logical_row, int* screen_row)
{
    for (int suit_row = 0; suit_row < NUM_SUITS; suit_row++)
    {
        int suit = game_deck_view_suit_for_row(suit_row);
        int suit_card_rows = game_deck_view_rows_for_suit(suit) - 1;

        if (*logical_row >= deck_view_scroll_row &&
            *logical_row < deck_view_scroll_row + DECK_VIEW_VISIBLE_ROWS)
        {
            tte_printf(
                "#{P:8,%d; cx:0x%X000}%s",
                48 + *screen_row * TTE_CHAR_SIZE,
                TTE_BLACK_PB,
                game_deck_view_suit_label(suit)
            );
            (*screen_row)++;
        }
        (*logical_row)++;

        for (int card_row = 0; card_row < suit_card_rows; card_row++)
        {
            if (*logical_row >= deck_view_scroll_row &&
                *logical_row < deck_view_scroll_row + DECK_VIEW_VISIBLE_ROWS)
            {
                game_deck_view_print_card_row(suit, card_row, *screen_row);
                (*screen_row)++;
            }
            (*logical_row)++;
        }
    }
}

static void game_deck_view_render(void)
{
    game_deck_view_collect();
    int max_scroll_row = game_deck_view_max_scroll_row();
    deck_view_scroll_row = game_deck_view_clamp_scroll_row(deck_view_scroll_row, max_scroll_row);

    game_deck_view_draw_white_background();
    tte_erase_rect_wrapper(DECK_VIEW_TEXT_RECT);
    tte_printf("#{P:8,8; cx:0x%X000}Deck", TTE_BLACK_PB);
    tte_printf(
        "#{P:8,24; cx:0x%X000}Draw:%d Hand:%d Discard:%d",
        TTE_BLACK_PB,
        deck_view_counts.draw,
        deck_view_counts.hand,
        deck_view_counts.discard
    );
    tte_printf(
        "#{P:8,32; cx:0x%X000}Played:%d Total:%d",
        TTE_BLACK_PB,
        deck_view_counts.played,
        deck_view_counts.total
    );

    int logical_row = 0;
    int screen_row = 0;
    game_deck_view_print_suit_rows(&logical_row, &screen_row);

    if (max_scroll_row > 0)
    {
        tte_printf(
            "#{P:8,144; cx:0x%X000}%d/%d",
            TTE_BLACK_PB,
            deck_view_scroll_row + 1,
            max_scroll_row + 1
        );
    }
    tte_printf("#{P:136,144; cx:0x%X000}B/START Back", TTE_BLACK_PB);
}

static void game_deck_view_restore_playing_screen(void)
{
    tte_erase_rect_wrapper(DECK_VIEW_TEXT_RECT);

    background = BG_NONE;
    if (hand_state == HAND_SELECT || hand_state == HAND_DRAW || hand_state == HAND_DISCARD)
    {
        change_background(BG_CARD_SELECTING);
    }
    else
    {
        change_background(BG_CARD_PLAYING);
    }

    display_round();
    display_score(score);
    display_chips();
    display_mult();
    display_hands(hands);
    display_discards(discards);
    display_money();

    display_deck_size(game_playing_selection_grid.selection.y == GAME_PLAYING_DECK_SEL_Y);

    if (hand_state == HAND_SELECT)
    {
        set_hand();
    }

    game_deck_view_set_gameplay_sprites_hidden(false);
}

static void game_deck_view_open(void)
{
    if (!game_deck_view_can_open())
    {
        return;
    }

    deck_view_previous_state = game_state;
    deck_view_previous_substate = state_info[game_state].substate;
    deck_view_previous_timer = timer;
    deck_view_scroll_row = 0;
    clear_joker_info();
    timer = TM_ZERO;
    state_info[GAME_STATE_DECK_VIEW].substate = 0;
    game_state = GAME_STATE_DECK_VIEW;
    state_info[GAME_STATE_DECK_VIEW].on_init(&game_vars);
}

static void game_deck_view_close(void)
{
    state_info[GAME_STATE_DECK_VIEW].on_exit(&game_vars);

    game_state = deck_view_previous_state;
    if (game_state >= 0 && game_state < GAME_STATE_MAX)
    {
        state_info[game_state].substate = deck_view_previous_substate;
    }
    timer = deck_view_previous_timer;

    deck_view_previous_state = GAME_STATE_UNDEFINED;
    deck_view_previous_substate = 0;
    deck_view_previous_timer = 0;
}

static void game_deck_view_on_init(GameVariables* vars)
{
    toggle_windows(false, false);
    game_deck_view_set_gameplay_sprites_hidden(true);
    game_deck_view_render();
}

static void game_deck_view_on_update(GameVariables* vars)
{
    if (key_hit(DESELECT_CARDS) || key_hit(PEEK_DECK))
    {
        play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
        game_deck_view_close();
        return;
    }

    int max_scroll_row = game_deck_view_max_scroll_row();
    int previous_scroll_row = deck_view_scroll_row;

    if (key_hit(KEY_UP))
    {
        deck_view_scroll_row--;
    }
    else if (key_hit(KEY_DOWN))
    {
        deck_view_scroll_row++;
    }
    else if (key_hit(KEY_LEFT))
    {
        deck_view_scroll_row -= DECK_VIEW_VISIBLE_ROWS;
    }
    else if (key_hit(KEY_RIGHT))
    {
        deck_view_scroll_row += DECK_VIEW_VISIBLE_ROWS;
    }

    deck_view_scroll_row = game_deck_view_clamp_scroll_row(deck_view_scroll_row, max_scroll_row);
    if (deck_view_scroll_row != previous_scroll_row)
    {
        game_deck_view_render();
    }
}

static void game_deck_view_on_exit(GameVariables* vars)
{
    game_deck_view_restore_playing_screen();
}

static void game_run_reset_cleanup(void)
{
    // Destroy any live hand cards (normally empty at round end, but needed for mid-round restart)
    for (int i = 0; i <= hand_top; i++)
    {
        if (hand[i] != NULL)
        {
            card_object_destroy(&hand[i]);
        }
    }
    hand_top = -1;
    hand_selections = 0;

    // Destroy any live played cards (normally empty at round end)
    for (int i = 0; i <= played_top; i++)
    {
        if (played[i] != NULL)
        {
            card_object_destroy(&played[i]);
        }
    }
    played_top = -1;

    // Destroy owned jokers and clear lists
    while (list_get_len(&_owned_jokers_list) > 0)
    {
        JokerObject* joker_object = list_get_at_idx(&_owned_jokers_list, 0);
        remove_owned_joker(0);
        joker_object_destroy(&joker_object);
    }

    tte_erase_screen();

    // For some reason that I haven't figured out yet,
    // if I don't destroy the blind tokens they won't
    // show up on the next run.
    sprite_destroy(&playing_blind_token);
    sprite_destroy(&round_end_blind_token);
    sprite_destroy(&blind_select_tokens[SMALL_BLIND]);
    sprite_destroy(&blind_select_tokens[BIG_BLIND]);
    sprite_destroy(&blind_select_tokens[BOSS_BLIND]);

    list_clear(&_owned_jokers_list);
    list_clear(&_discarded_jokers_list);
    list_clear(&_expired_jokers_list);
    shop_items_clear(false);

    game_init();
}

static bool game_pause_menu_can_open(void)
{
    if (game_state == GAME_STATE_PLAYING && hand_state == HAND_SELECT)
        return true;
    if (game_state == GAME_STATE_BLIND_SELECT &&
        state_info[game_state].substate == BLIND_SELECT)
        return true;
    if (game_state == GAME_STATE_SHOP && state_info[game_state].substate == GAME_SHOP_ACTIVE)
        return true;
    return false;
}

static void game_pause_menu_open(void)
{
    if (!game_pause_menu_can_open())
        return;

    pause_menu_previous_state = game_state;
    pause_menu_previous_substate = state_info[game_state].substate;
    pause_menu_previous_timer = timer;
    pause_menu_previous_background = background;
    pause_menu_previous_dispcnt = REG_DISPCNT;
    pause_menu_selection = 0;
    pause_menu_suppress_a_release = false;

    memcpy16(pause_menu_text_save, &se_mem[TTE_SBB], SE_ROW_LEN * SE_COL_LEN);

    clear_joker_info();
    timer = TM_ZERO;
    state_info[GAME_STATE_PAUSE].substate = 0;
    game_state = GAME_STATE_PAUSE;
    state_info[GAME_STATE_PAUSE].on_init(&game_vars);
}

static void game_pause_menu_close(void)
{
    if (game_state != GAME_STATE_PAUSE)
        return;

    state_info[GAME_STATE_PAUSE].on_exit(&game_vars);

    game_state = pause_menu_previous_state;
    if (game_state >= 0 && game_state < GAME_STATE_MAX)
    {
        state_info[game_state].substate = pause_menu_previous_substate;
    }
    timer = pause_menu_previous_timer;

    pause_menu_previous_state = GAME_STATE_UNDEFINED;
    pause_menu_previous_substate = 0;
    pause_menu_previous_timer = 0;
}

static void game_pause_menu_render(void)
{
    static const char* options[PAUSE_MENU_NUM_OPTIONS] = {"Resume", "Deck View", "Restart Run"};
    const int y_start = 56;
    const int x = 88;

    tte_erase_screen();
    tte_printf("#{P:%d,%d; cx:0x%X000}Paused", x + 16, y_start - 24, TTE_BLACK_PB);

    for (int i = 0; i < PAUSE_MENU_NUM_OPTIONS; i++)
    {
        const char* prefix = (i == pause_menu_selection) ? "> " : "  ";
        tte_printf(
            "#{P:%d,%d; cx:0x%X000}%s%s",
            x,
            y_start + i * 16,
            TTE_BLACK_PB,
            prefix,
            options[i]
        );
    }

    tte_printf("#{P:8,144; cx:0x%X000}A:Select B/START:Back", TTE_BLACK_PB);
}

static void game_pause_menu_process_input(void)
{
    if (key_hit(DESELECT_CARDS) || key_hit(PEEK_DECK))
    {
        play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
        game_pause_menu_close();
        return;
    }

    int prev_selection = pause_menu_selection;

    if (key_hit(KEY_UP))
    {
        pause_menu_selection--;
        if (pause_menu_selection < 0)
            pause_menu_selection = PAUSE_MENU_NUM_OPTIONS - 1;
    }
    else if (key_hit(KEY_DOWN))
    {
        pause_menu_selection++;
        if (pause_menu_selection >= PAUSE_MENU_NUM_OPTIONS)
            pause_menu_selection = 0;
    }

    if (key_hit(SELECT_CARD))
    {
        play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
        switch (pause_menu_selection)
        {
            case 0: // Resume
                pause_menu_suppress_a_release = true;
                game_pause_menu_close();
                break;
            case 1: // Deck View
                game_pause_menu_close();
                game_deck_view_open();
                break;
            case 2: // Restart Run
                game_pause_menu_restart_run();
                break;
        }
        return;
    }

    if (pause_menu_selection != prev_selection)
    {
        game_pause_menu_render();
    }
}

static void game_pause_menu_restart_run(void)
{
    game_state = GAME_STATE_UNDEFINED;
    game_run_reset_cleanup();
    game_start(GAME_STATE_BLIND_SELECT, false);
}

static void game_pause_menu_on_init(GameVariables* vars)
{
    REG_DISPCNT &= ~(DCNT_BG2 | DCNT_OBJ);
    game_deck_view_draw_white_background();
    game_pause_menu_render();
}

static void game_pause_menu_on_update(GameVariables* vars)
{
    game_pause_menu_process_input();
}

static void game_pause_menu_on_exit(GameVariables* vars)
{
    background = BG_NONE;
    change_background(pause_menu_previous_background);
    memcpy16(&se_mem[TTE_SBB], pause_menu_text_save, SE_ROW_LEN * SE_COL_LEN);
    REG_DISPCNT = pause_menu_previous_dispcnt;
    pause_menu_selection = 0;
}

static int deck_get_size(void)
{
    return deck_top + 1;
}

static int deck_get_max_size(void)
{
    // This is the max amount of cards that the player currently has in their possession
    return hand_top + played_top + deck_top + discard_top + 4;
}

static void increment_blind(enum BlindState increment_reason)
{
    // cannot do blind++ anymore, we need to go SMALL->BIG->next_boss->SMALL...
    switch (current_blind)
    {
        // defeated small blind: go to big
        case BLIND_TYPE_SMALL:
            current_blind = BLIND_TYPE_BIG;
            blinds_states[SMALL_BLIND] = increment_reason;
            blinds_states[BIG_BLIND] = BLIND_STATE_CURRENT;
            break;
        // defeated big blind: go to next boss
        case BLIND_TYPE_BIG:
            current_blind = next_boss_blind;
            blinds_states[BIG_BLIND] = increment_reason;
            blinds_states[BOSS_BLIND] = BLIND_STATE_CURRENT;
            break;
        // defeated a boss: reset everything
        default:
            current_blind = BLIND_TYPE_SMALL;
            blinds_states[SMALL_BLIND] = BLIND_STATE_CURRENT; // Reset the blinds to the first one
            blinds_states[BIG_BLIND] = BLIND_STATE_UPCOMING;  // Set the next blind to upcoming
            blinds_states[BOSS_BLIND] = BLIND_STATE_UPCOMING; // Set the next blind to upcoming
            break;
    }
}

// Roll fresh tags for both Small and Big blind slots in the current ante.
// Called at run start and whenever a new ante's blind-select screen is first
// shown. Tags persist until skipped or the ante completes.
static void s_reroll_blind_tags(void)
{
    _blind_tags[TAG_SLOT_SMALL] = tag_roll(ante);
    _blind_tags[TAG_SLOT_BIG] = tag_roll(ante);
}

// Map current_blind to its tag slot, or -1 if the blind isn't skippable.
static int s_current_blind_tag_slot(void)
{
    if (current_blind == BLIND_TYPE_SMALL)
        return TAG_SLOT_SMALL;
    if (current_blind == BLIND_TYPE_BIG)
        return TAG_SLOT_BIG;
    return -1;
}

static int s_tag_pb_for_slot(int slot)
{
    return (slot == TAG_SLOT_SMALL) ? TAG_PB_SMALL : TAG_PB_BIG;
}

static int s_tag_preview_x_for_slot(int slot)
{
    return (slot == TAG_SLOT_SMALL) ? TAG_PREVIEW_SMALL_X : TAG_PREVIEW_BIG_X;
}

static int s_tag_preview_y_for_slot(int slot)
{
    enum BlindTokens token = (slot == TAG_SLOT_SMALL) ? SMALL_BLIND : BIG_BLIND;
    return TAG_PREVIEW_BASE_Y - (blinds_states[token] == BLIND_STATE_CURRENT ? TILE_SIZE : 0);
}

static int s_current_blind_token(void)
{
    if (current_blind == BLIND_TYPE_SMALL)
    {
        return SMALL_BLIND;
    }
    if (current_blind == BLIND_TYPE_BIG)
    {
        return BIG_BLIND;
    }
    return BOSS_BLIND;
}

static int s_focused_blind_tag_slot(void)
{
    if (selection_x == SMALL_BLIND)
    {
        return TAG_SLOT_SMALL;
    }
    if (selection_x == BIG_BLIND)
    {
        return TAG_SLOT_BIG;
    }
    return -1;
}

static bool s_blind_select_focused_blind_is_current(void)
{
    return selection_x == s_current_blind_token();
}

static bool s_blind_select_focused_blind_can_skip(void)
{
    return s_blind_select_focused_blind_is_current() && current_blind <= BLIND_TYPE_BIG;
}

static void s_tag_sprite_destroy_all(void)
{
    sprite_destroy(&_blind_tag_sprites[TAG_SLOT_SMALL]);
    sprite_destroy(&_blind_tag_sprites[TAG_SLOT_BIG]);
}

// Load tile + palette data for the tag in `slot` and create its preview
// sprite. Hides the slot if there's no rolled tag or the blind has already
// been resolved.
static void s_tag_preview_show(int slot)
{
    if (slot < 0 || slot >= TAG_SLOT_COUNT)
        return;

    sprite_destroy(&_blind_tag_sprites[slot]);

    // Only show the preview if its blind is still pending (i.e., hasn't been
    // skipped or beaten this ante).
    enum BlindTokens token = (slot == TAG_SLOT_SMALL) ? SMALL_BLIND : BIG_BLIND;
    if (blinds_states[token] != BLIND_STATE_CURRENT &&
        blinds_states[token] != BLIND_STATE_UPCOMING)
    {
        return;
    }

    TagType type = _blind_tags[slot];
    if (type >= TAG_MAX)
        return;
    const TagInfo* info = tag_get_info(type);
    if (info == NULL)
        return;

    int gfx_index = info->gfx_index;
    int tid = TAG_BANNER_TID_BASE + slot * TAG_SPRITE_TILES;
    int pb = s_tag_pb_for_slot(slot);

    static const int TAG_TILE_WORDS = TAG_SPRITE_TILES * 8;
    memcpy32(
        &tile_mem[TILE_MEM_OBJ_CHARBLOCK0_IDX][tid],
        &tagsTiles[gfx_index * TAG_TILE_WORDS],
        TAG_TILE_WORDS
    );
    int bank = gfx_index % TAG_PALETTE_BANKS;
    memcpy16(&pal_obj_bank[pb], &tagsPal[bank * 16], 16);

    Sprite* sprite = sprite_new(
        ATTR0_SQUARE | ATTR0_4BPP,
        ATTR1_SIZE_8x8,
        tid,
        pb,
        TAG_BANNER_SPRITE_INDEX_BASE + slot
    );
    if (sprite != NULL)
    {
        sprite_position(sprite, s_tag_preview_x_for_slot(slot), s_tag_preview_y_for_slot(slot));
    }
    _blind_tag_sprites[slot] = sprite;
}

// Show both Small and Big tag previews. Skipped/beaten slots auto-hide.
static void s_tag_previews_show_all(void)
{
    s_tag_preview_show(TAG_SLOT_SMALL);
    s_tag_preview_show(TAG_SLOT_BIG);
}

// Apply an on-skip tag. Money tags are realized immediately; shop-time tags
// are pushed onto the pending queue.
static void s_apply_tag_on_skip(TagType type)
{
    const TagInfo* info = tag_get_info(type);
    if (info == NULL)
    {
        return;
    }
    switch (type)
    {
        case TAG_INVESTMENT:
            money += tag_investment_money();
            display_money();
            break;
        case TAG_HANDY:
            money += tag_handy_money(max_hands);
            display_money();
            break;
        case TAG_GARBAGE:
            money += tag_garbage_money(max_discards);
            display_money();
            break;
        default:
            // Non-money tags wait until their timing fires.
            pending_tags_push(&_pending_tags, type);
            break;
    }
}

static void s_blind_select_banner_print_wrapped(const char* text)
{
    if (text == NULL)
    {
        return;
    }

    int max_chars = rect_width(&BLIND_SELECT_INFO_TEXT_RECT) / TTE_CHAR_SIZE;
    int max_lines = rect_height(&BLIND_SELECT_INFO_TEXT_RECT) / TTE_CHAR_SIZE;
    const char* cursor = text;

    s_blind_select_info_background_draw();
    tte_erase_rect_wrapper(BLIND_SELECT_INFO_TEXT_RECT);

    for (int line = 0; line < max_lines && *cursor != '\0'; line++)
    {
        while (*cursor == ' ')
        {
            cursor++;
        }
        if (*cursor == '\0')
        {
            break;
        }

        int line_len = 0;
        int last_space = -1;
        while (cursor[line_len] != '\0' && line_len < max_chars)
        {
            if (cursor[line_len] == ' ')
            {
                last_space = line_len;
            }
            line_len++;
        }

        if (cursor[line_len] != '\0' && last_space > 0)
        {
            line_len = last_space;
        }

        char line_buf[40];
        int copy_len = min(line_len, (int)sizeof(line_buf) - 1);
        memcpy(line_buf, cursor, copy_len);
        line_buf[copy_len] = '\0';

        tte_printf(
            "#{P:%d,%d; cx:0x%X000}%s",
            BLIND_SELECT_INFO_TEXT_RECT.left,
            BLIND_SELECT_INFO_TEXT_RECT.top + line * TTE_CHAR_SIZE,
            TTE_BLACK_PB,
            line_buf
        );

        cursor += line_len;
    }
    blind_select_info_visible = true;
}

static void s_blind_select_info_background_draw(void)
{
    if (!blind_select_info_visible)
    {
        // Clamp to the buffer dimensions so a future rect bump can't silently
        // overrun blind_select_info_bg_restore (which lives next to
        // hand_run_state in EWRAM).
        int height = min(rect_height(&BLIND_SELECT_INFO_BG_RECT), BLIND_SELECT_INFO_BUF_ROWS);
        int width = min(rect_width(&BLIND_SELECT_INFO_BG_RECT), BLIND_SELECT_INFO_BUF_COLS);

        for (int y = 0; y < height; y++)
        {
            memcpy16(
                &blind_select_info_bg_restore[y][0],
                &se_mat[MAIN_BG_SBB][BLIND_SELECT_INFO_BG_RECT.top + y]
                       [BLIND_SELECT_INFO_BG_RECT.left],
                width
            );
        }
    }

    const u32 white_pixel =
        (JOKER_INFO_BG_PAL_IDX << 24) | (JOKER_INFO_BG_PAL_IDX << 16) |
        (JOKER_INFO_BG_PAL_IDX << 8) | JOKER_INFO_BG_PAL_IDX;
    memset32(&tile8_mem[MAIN_BG_CBB][JOKER_INFO_BG_TILE_ID], white_pixel, TILE_SIZE * TILE_SIZE / 4);
    pal_bg_mem[JOKER_INFO_BG_PAL_IDX] = CLR_WHITE;

    for (int y = BLIND_SELECT_INFO_BG_RECT.top; y <= BLIND_SELECT_INFO_BG_RECT.bottom; y++)
    {
        memset16(
            &se_mat[MAIN_BG_SBB][y][BLIND_SELECT_INFO_BG_RECT.left],
            JOKER_INFO_BG_TILE_ID,
            rect_width(&BLIND_SELECT_INFO_BG_RECT)
        );
    }
}

static void s_blind_select_info_clear(void)
{
    if (!blind_select_info_visible)
    {
        return;
    }

    tte_erase_rect_wrapper(BLIND_SELECT_INFO_TEXT_RECT);
    int height = min(rect_height(&BLIND_SELECT_INFO_BG_RECT), BLIND_SELECT_INFO_BUF_ROWS);
    int width = min(rect_width(&BLIND_SELECT_INFO_BG_RECT), BLIND_SELECT_INFO_BUF_COLS);

    for (int y = 0; y < height; y++)
    {
        memcpy16(
            &se_mat[MAIN_BG_SBB][BLIND_SELECT_INFO_BG_RECT.top + y]
                   [BLIND_SELECT_INFO_BG_RECT.left],
            &blind_select_info_bg_restore[y][0],
            width
        );
    }

    blind_select_info_visible = false;
}

// Print a label naming the tag rolled for the focused skippable blind.
static inline void s_blind_tag_banner_refresh(void)
{
    int slot = s_focused_blind_tag_slot();
    if (slot < 0)
        return;
    TagType type = _blind_tags[slot];
    if (type >= TAG_MAX)
        return;
    const TagInfo* info = tag_get_info(type);
    if (info == NULL)
        return;

    char banner_text[64];
    snprintf(banner_text, sizeof(banner_text), "Tag: %s (%s)", info->name, info->short_text);
    s_blind_select_banner_print_wrapped(banner_text);
    _blind_tag_banner_visible = true;
    _blind_tag_banner_slot = slot;
    _blind_tag_banner_type = type;
}

static inline void s_blind_tag_banner_erase(void)
{
    if (_blind_tag_banner_visible)
    {
        s_blind_select_info_clear();
    }
    _blind_tag_banner_visible = false;
    _blind_tag_banner_slot = -1;
    _blind_tag_banner_type = TAG_MAX;
}

static void s_blind_tag_banner_update_for_selection(void)
{
    int slot = s_focused_blind_tag_slot();
    bool show_banner =
        slot >= 0 &&
        (selection_y == 1 || !s_blind_select_focused_blind_is_current()) &&
        _blind_tags[slot] < TAG_MAX;

    if (!show_banner)
    {
        s_blind_tag_banner_erase();
        return;
    }

    if (_blind_tag_banner_visible &&
        _blind_tag_banner_slot == slot &&
        _blind_tag_banner_type == _blind_tags[slot])
    {
        return;
    }

    s_blind_tag_banner_refresh();
}

static inline void s_boss_blind_info_erase(void)
{
    if (_boss_blind_info_visible)
    {
        s_blind_select_info_clear();
    }
    _boss_blind_info_visible = false;
    _boss_blind_info_type = BLIND_TYPE_MAX;
}

static void s_boss_blind_info_update_for_selection(void)
{
    if (selection_x != BOSS_BLIND)
    {
        s_boss_blind_info_erase();
        return;
    }

    if (_boss_blind_info_visible && _boss_blind_info_type == next_boss_blind)
    {
        return;
    }

    const char* blind_name = blind_get_display_name(next_boss_blind);
    const char* effect_description = blind_get_effect_description(next_boss_blind);
    if (blind_name == NULL || effect_description == NULL)
    {
        s_boss_blind_info_erase();
        return;
    }

    char banner_text[80];
    snprintf(banner_text, sizeof(banner_text), "%s: %s", blind_name, effect_description);
    s_blind_select_banner_print_wrapped(banner_text);
    _boss_blind_info_visible = true;
    _boss_blind_info_type = next_boss_blind;
}

static void s_blind_select_info_update_for_selection(void)
{
    if (selection_x == BOSS_BLIND)
    {
        s_blind_tag_banner_erase();
        s_boss_blind_info_update_for_selection();
        return;
    }

    s_boss_blind_info_erase();
    s_blind_tag_banner_update_for_selection();
}

static inline void s_blind_focus_cursor_erase(void)
{
    tte_erase_rect_wrapper(BLIND_FOCUS_CURSOR_RECT);
}

static void s_blind_focus_cursor_refresh(void)
{
    s_blind_focus_cursor_erase();

    int cursor_x = 88 + selection_x * rect_width(&SINGLE_BLIND_SELECT_RECT) * TILE_SIZE;
    int cursor_y = blinds_states[selection_x] == BLIND_STATE_CURRENT ? 40 : 48;
    tte_printf(
        "#{P:%d,%d; cx:0x%X000}v",
        cursor_x,
        cursor_y,
        TTE_YELLOW_PB
    );
}

static void game_apply_current_blind_round_limits(void)
{
    hands = blind_get_hand_limit(current_blind, max_hands);
    discards = blind_get_discard_limit(current_blind, max_discards);
    display_hands(hands);
    display_discards(discards);

    // Clear per-round hand-restriction tracking so Eye/Mouth start each round fresh.
    hand_types_played_this_round = 0;
    first_hand_type_this_round = NONE;
}

static inline void deck_shuffle(void)
{
    for (int i = deck_top; i > 0; i--)
    {
        int j = rand() % (i + 1);
        Card* temp = deck[i];
        deck[i] = deck[j];
        deck[j] = temp;
    }
}

static void game_round_on_init(GameVariables* vars)
{
    hand_state = HAND_DRAW;
    cards_drawn = 0;
    hand_selections = 0;

    sprite_destroy(&playing_blind_token);
    playing_blind_token = blind_token_new(
        current_blind,
        CUR_BLIND_TOKEN_POS.x,
        CUR_BLIND_TOKEN_POS.y,
        PLAYING_BLIND_TOKEN_LAYER
    ); // Create the blind token sprite at the top left corner
    // TODO: Hide blind token and display it after sliding blind rect animation
    // if (playing_blind_token != NULL)
    //{
    //    obj_hide(playing_blind_token->obj); // Hide the blind token sprite for now
    //}
    sprite_destroy(&round_end_blind_token);
    round_end_blind_token = blind_token_new(
        current_blind,
        81,
        86,
        ROUND_END_BLIND_TOKEN_LAYER
    ); // Create the blind token sprite for round end

    if (round_end_blind_token != NULL)
    {
        obj_hide(round_end_blind_token->obj); // Hide the blind token sprite for now
    }

    Rect blind_req_text_rect = BLIND_REQ_TEXT_RECT;
    u32 blind_requirement = blind_get_requirement(current_blind, ante);

    char blind_req_str_buff[UINT_MAX_DIGITS + 1];

    truncate_uint_to_suffixed_str(
        blind_requirement,
        rect_width(&BLIND_REQ_TEXT_RECT) / TTE_CHAR_SIZE,
        blind_req_str_buff
    );

    // Update text rect for right alignment AFTER shortening the number
    update_text_rect_to_right_align_str(&blind_req_text_rect, blind_req_str_buff, OVERFLOW_RIGHT);

    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%s",
        blind_req_text_rect.left,
        blind_req_text_rect.top,
        TTE_RED_PB,
        blind_req_str_buff
    );
    tte_printf(
        "#{P:%d,%d; cx:0x%X000}$%d",
        BLIND_REWARD_RECT.left,
        BLIND_REWARD_RECT.top,
        TTE_YELLOW_PB,
        blind_get_reward(current_blind)
    ); // Blind reward

    deck_shuffle(); // Shuffle the deck at the start of the round
    if (debug_deal_enhanced_opening_hand)
    {
        game_debug_enhance_opening_hand();
        debug_deal_enhanced_opening_hand = false;
    }

    /* Note that since cards_in_hand_update_loop() handles card highlight there's no need
     * to call a selection changed callback to highlight the initial card, this wouldn't work
     * otherwise or for the buttons.
     */
    game_playing_selection_grid.selection = GAME_PLAYING_INIT_SEL;
}

static void game_main_menu_on_init(GameVariables* vars)
{
    affine_background_change_background(AFFINE_BG_MAIN_MENU);
    change_background(BG_MAIN_MENU);
    selection_x = MAIN_MENU_PLAY_BTN_IDX;
    main_menu_ace = card_object_new(card_new(SPADES, ACE));
    card_object_set_sprite(main_menu_ace, 0); // Set the sprite for the ace of spades
    main_menu_ace->sprite_object->sprite->obj->attr0 |=
        ATTR0_AFF_DBL; // Make the sprite double sized
    main_menu_ace->sprite_object->tx = int2fx(MAIN_MENU_ACE_T.x);
    main_menu_ace->sprite_object->x = main_menu_ace->sprite_object->tx;
    main_menu_ace->sprite_object->ty = int2fx(MAIN_MENU_ACE_T.y);
    main_menu_ace->sprite_object->y = main_menu_ace->sprite_object->ty;
    main_menu_ace->sprite_object->tscale = float2fx(0.8f);
}

static void game_main_menu_draw_test_options(void)
{
    tte_erase_rect_wrapper(MAIN_MENU_TEST_OPTIONS_RECT);
    tte_printf(
        "#{P:%d,%d; cx:0x%X000}Run",
        MAIN_MENU_TEST_OPTIONS_RECT.left,
        MAIN_MENU_TEST_OPTIONS_RECT.top,
        selection_x == MAIN_MENU_PLAY_BTN_IDX ? TTE_YELLOW_PB : TTE_WHITE_PB
    );
    tte_printf(
        "#{P:%d,%d; cx:0x%X000}Shop",
        MAIN_MENU_TEST_OPTIONS_RECT.left +
            MAIN_MENU_TEST_OPTION_SPACING_PX * MAIN_MENU_TEST_SHOP_BTN_IDX,
        MAIN_MENU_TEST_OPTIONS_RECT.top,
        selection_x == MAIN_MENU_TEST_SHOP_BTN_IDX ? TTE_YELLOW_PB : TTE_WHITE_PB
    );
    tte_printf(
        "#{P:%d,%d; cx:0x%X000}Enh",
        MAIN_MENU_TEST_OPTIONS_RECT.left +
            MAIN_MENU_TEST_OPTION_SPACING_PX * MAIN_MENU_TEST_ENHANCED_HAND_IDX,
        MAIN_MENU_TEST_OPTIONS_RECT.top,
        selection_x == MAIN_MENU_TEST_ENHANCED_HAND_IDX ? TTE_YELLOW_PB : TTE_WHITE_PB
    );
}

static void game_over_init(void)
{
    // Clears the round end menu
    main_bg_se_clear_rect(POP_MENU_ANIM_RECT);
    main_bg_se_copy_expand_3x3_rect(GAME_OVER_DIALOG_DEST_RECT, GAME_OVER_SRC_RECT_3X3_POS);
    main_bg_se_copy_rect(NEW_RUN_BTN_SRC_RECT, NEW_RUN_BTN_DEST_POS);
}

static void game_lose_on_init(GameVariables* vars)
{
    game_over_init();
    // Using the text color to match the "Game Over" text
    affine_background_set_color(TEXT_CLR_RED);
}

static void game_win_on_init(GameVariables* vars)
{
    game_over_init();
    // Using the text color to match the "You Win" text
    affine_background_set_color(TEXT_CLR_BLUE);
}

// General functions
static inline void set_seed(int seed)
{
    rng_seed = seed;
    srand(rng_seed);
}

// Playing state functions
static void game_playing_discard_on_pressed(void)
{
    if (!can_discard_hand())
        return;

    game_playing_execute_discard();

    // Move back to hand selection
    selection_grid_move_selection_vert(&game_playing_selection_grid, -1);
}

static void game_playing_execute_discard(void)
{
    if (!can_discard_hand())
        return;

    hand_state = HAND_DISCARD;
    display_discards(--discards);
    set_hand();
    score_all_jokers_for_event(JOKER_EVENT_ON_HAND_DISCARDED);
}

static void game_playing_sort_by_rank_on_pressed(void)
{
    hand_change_sort(false);
}

static void game_playing_sort_by_suit_on_pressed(void)
{
    hand_change_sort(true);
}

static void hand_deselect_all_cards(void)
{
    bool any_cards_deselected = false;
    for (int i = 0; i <= get_hand_top(); i++)
    {
        if (card_object_is_selected(hand[i]))
        {
            card_object_set_selected(hand[i], false);
            hand_selections--;
            any_cards_deselected = true;
        }
    }

    if (any_cards_deselected)
    {
        play_sfx(SFX_CARD_DESELECT, MM_BASE_PITCH_RATE, SFX_DEFAULT_VOLUME);
    }
}

static inline void hand_toggle_sort(void)
{
    sort_by_suit = !sort_by_suit;
    sort_cards();
}

static inline void hand_change_sort(bool to_sort_by_suit)
{
    if (to_sort_by_suit != sort_by_suit)
    {
        sort_by_suit = to_sort_by_suit;
        sort_cards();
    }
}

static void game_playing_play_hand_on_pressed(void)
{
    if (!can_play_hand())
        return;

    game_playing_execute_play_hand();

    // Move back to hand selection
    selection_grid_move_selection_vert(&game_playing_selection_grid, -1);
}

static void game_playing_execute_play_hand(void)
{
    if (!can_play_hand())
        return;

    // Record the played hand type for boss-blind round tracking (Eye/Mouth).
    if (hand_type != NONE)
    {
        hand_types_played_this_round |= (u16)(1U << (unsigned)hand_type);
        if (first_hand_type_this_round == NONE)
        {
            first_hand_type_this_round = hand_type;
        }
    }

    hand_state = HAND_PLAY;
    display_hands(--hands);
}

static int game_playing_hand_row_get_size(void)
{
    return hand_get_size();
}

// card moving logic

// true if and only if we are currently moving a card around
static bool moving_card = false;

// This will prevent us from moving cards around if we selected one
// by moving too fast after pressing the A button
static bool card_moved_too_fast = false;
static bool card_selected_instead_of_moved = false;

// After pressing A, if we press Left/Right too fast, we should select the card
// and change focus to the next one, instead of swapping them
// This should fix inputs sometimes not registering when quickly selecting cards
static const int card_swap_time_threshold = 6;
static int selection_hit_timer = UNDEFINED;

static bool game_playing_hand_row_on_selection_changed(
    SelectionGrid* selection_grid,
    int row_idx,
    const Selection* prev_selection,
    const Selection* new_selection
)
{
    int prev_card_idx = UNDEFINED;
    int next_card_idx = UNDEFINED;

    // Do not use FRAMES(x) here as we are counting real frames ignoring game speed
    card_moved_too_fast = (selection_hit_timer != UNDEFINED) &&
                          (timer - selection_hit_timer) < card_swap_time_threshold;

    if (prev_selection->y == GAME_PLAYING_HAND_SEL_Y)
    {
        prev_card_idx = hand_sel_idx_to_card_idx(prev_selection->x);
    }

    if (new_selection->y == GAME_PLAYING_HAND_SEL_Y)
    {
        next_card_idx = hand_sel_idx_to_card_idx(new_selection->x);
    }

    bool on_the_same_row = new_selection->y == prev_selection->y; // == GAME_PLAYING_HAND_SEL_Y

    if (on_the_same_row && key_is_down(SELECT_CARD) && !card_moved_too_fast &&
        !card_selected_instead_of_moved)
    {
        bool moved_by_one_tile = abs(new_selection->x - prev_selection->x) == 1;

        // Avoid swapping when selection wraps
        if (!moved_by_one_tile)
        {
            // Abort the selection if swapping so it doesn't wrap
            return false;
        }
        else
        {
            swap_cards_in_hand(prev_card_idx, next_card_idx);
            moving_card = true;
            reorder_card_sprites_layers();

            /* Not calling sprite_object_set_focus() because focus is handled by
             * cards_in_hand_update_loop() based on the selection grid value...
             */
            play_sfx(
                SFX_CARD_FOCUS,
                MM_BASE_PITCH_RATE + rand() % CARD_FOCUS_SFX_PITCH_OFFSET_RANGE,
                SFX_DEFAULT_VOLUME
            );
        }
    }
    else
    {
        // select current card if we tried moving it too fast
        if (key_released(SELECT_CARD) || (card_moved_too_fast && !moving_card))
        {
            hand_select_card(prev_card_idx);
            card_selected_instead_of_moved = true;
        }
        if (next_card_idx != UNDEFINED)
        {
            /* Not calling sprite_object_set_focus() because focus is handled by
             * cards_in_hand_update_loop() based on the selection grid value...
             */
            play_sfx(
                SFX_CARD_FOCUS,
                MM_BASE_PITCH_RATE + rand() % CARD_FOCUS_SFX_PITCH_OFFSET_RANGE,
                SFX_DEFAULT_VOLUME
            );
        }
    }

    if (new_selection->y == GAME_PLAYING_HAND_SEL_Y && key_is_down(JOKER_INFO_KEY))
    {
        show_card_info(hand[next_card_idx]);
    }

    return true;
}

static void game_playing_hand_row_on_key_transit(
    SelectionGrid* selection_grid,
    Selection* selection
)
{
    if (key_hit(SELECT_CARD))
    {
        selection_hit_timer = timer;
    }
    else if (key_hit(JOKER_INFO_KEY))
    {
        show_card_info(hand[hand_sel_idx_to_card_idx(selection->x)]);
    }
    else if (key_released(JOKER_INFO_KEY))
    {
        clear_joker_info();
    }
    else if (key_released(SELECT_CARD))
    {
        if (!pause_menu_suppress_a_release && !moving_card && !card_selected_instead_of_moved)
        {
            hand_select_card(hand_sel_idx_to_card_idx(selection->x));
        }
        if (pause_menu_suppress_a_release)
        {
            pause_menu_suppress_a_release = false;
        }
        moving_card = false;
        card_moved_too_fast = false;
        card_selected_instead_of_moved = false;
        selection_hit_timer = UNDEFINED;
    }
    else if (key_hit(DESELECT_CARDS))
    {
        hand_deselect_all_cards();
        set_hand();
    }
    // PLAY_HAND_KEY shares KEY_L with card info on this row. Use the bottom Play button to play.
    else if (key_hit(DISCARD_HAND_KEY))
    {
        game_playing_execute_discard();
    }
    else if (key_is_down(KEY_SELECT) && key_hit(PAUSE_GAME))
    {
        game_debug_apply_planet_to_selected_hand();
    }
    else if (key_hit(KEY_SELECT))
    {
        game_debug_cycle_suit_debuff_blind();
    }
}

static int game_playing_button_row_get_size(void)
{
    return NUM_ELEM_IN_ARR(game_playing_buttons);
}

static inline void game_playing_button_set_highlight(int btn_idx, bool highlight)
{
    button_set_highlight(&game_playing_buttons[btn_idx], highlight);
}

static bool game_playing_button_row_on_selection_changed(
    SelectionGrid* selection_grid,
    int row_idx,
    const Selection* prev_selection,
    const Selection* new_selection
)
{
    // The selection grid system only guarantees that the new selection is within bounds
    // but not the previous one...
    // As of writing (PR #348), this check is not strictly needed for this row but it is
    // left in, in case that ever changes. It can be reconsidered and removed.
    if (prev_selection->y == row_idx && prev_selection->x >= 0 &&
        prev_selection->x < game_playing_button_row_get_size())
    {
        game_playing_button_set_highlight(prev_selection->x, false);
    }

    if (new_selection->y == row_idx)
    {
        game_playing_button_set_highlight(new_selection->x, true);
    }

    return true;
}

static void game_playing_button_row_on_key_hit(SelectionGrid* selection_grid, Selection* selection)
{
    if (key_hit(SELECT_CARD))
    {
        button_press(&game_playing_buttons[selection->x]);
    }
}

static int game_playing_deck_row_get_size(void)
{
    return 1;
}

static bool game_playing_deck_row_on_selection_changed(
    SelectionGrid* selection_grid,
    int row_idx,
    const Selection* prev_selection,
    const Selection* new_selection
)
{
    bool deck_selected = new_selection->y == row_idx;
    bool deck_was_selected = prev_selection->y == row_idx;

    if (deck_selected != deck_was_selected)
    {
        display_deck_size(deck_selected);
    }

    return true;
}

static void game_playing_deck_row_on_key_transit(SelectionGrid* selection_grid, Selection* selection)
{
    if (key_hit(SELECT_CARD))
    {
        game_deck_view_open();
    }
}

static bool can_play_hand(void)
{
    if (hand_state != HAND_SELECT || hand_selections == 0)
        return false;

    // Boss blind hand-restriction validation. We silently reject the play here so the
    // existing button rejection path (no SFX/state change) is preserved; future visual
    // feedback can be added without changing this gate.
    if (!blind_psychic_allows(current_blind, hand_selections))
    {
        return false;
    }
    if (!blind_hand_type_is_allowed(
            current_blind,
            hand_type,
            hand_types_played_this_round,
            first_hand_type_this_round
        ))
    {
        return false;
    }
    return true;
}

/**
 * @brief Converts a selection index from the selection grid into a card index within the hand array
 * @param selection_index The selection index from the selection grid.
 * @return The index within the hand stack array.
 * Note that the result is not valid if hand size is 0.
 */
static inline int hand_sel_idx_to_card_idx(int selection_index)
{
    // This is because the hand is drawn from right to left.
    // There is no particular reason for why that was done, it's just how it was done.
    // Maybe one day it can be reverted and made consistent so this conversion is not needed.
    return hand_get_size() - selection_index - 1;
}

static void hand_select_card(int index)
{
    if (index < 0 || index >= hand_get_size() || hand_state != HAND_SELECT || hand[index] == NULL)
        return;

    if (card_object_is_selected(hand[index]))
    {
        card_object_set_selected(hand[index], false);
        hand_selections--;
        play_sfx(SFX_CARD_DESELECT, MM_BASE_PITCH_RATE, SFX_DEFAULT_VOLUME);
    }
    else if (hand_selections < MAX_SELECTION_SIZE)
    {
        card_object_set_selected(hand[index], true);
        hand_selections++;
        play_sfx(SFX_CARD_SELECT, MM_BASE_PITCH_RATE, SFX_DEFAULT_VOLUME);
    }
    set_hand();
}

static inline void game_playing_process_hand_select_input(void)
{
    selection_grid_process_input(&game_playing_selection_grid);
}

static inline void card_draw(void)
{
    if (deck_top < 0 || hand_top >= hand_size - 1 || hand_top >= MAX_HAND_SIZE - 1)
        return;

    CardObject* card_object = card_object_new(deck_pop());

    const FIXED deck_x = int2fx(CARD_DRAW_POS.x);
    const FIXED deck_y = int2fx(CARD_DRAW_POS.y);

    card_object->sprite_object->x = deck_x;
    card_object->sprite_object->y = deck_y;

    hand[++hand_top] = card_object;

    // Sort the hand after drawing a card
    sort_cards();

    play_sfx(
        SFX_CARD_DRAW,
        MM_BASE_PITCH_RATE + cards_drawn * PITCH_STEP_DRAW_SFX,
        SFX_DEFAULT_VOLUME
    );
}

static inline void game_playing_handle_round_over(void)
{
    enum GameState next_state = GAME_STATE_ROUND_END;

    if (score >= blind_get_requirement(current_blind, ante))
    {
        if (current_blind > BLIND_TYPE_BIG)
        {
            if (ante < MAX_ANTE)
            {
                display_ante(++ante);

                // mark current boss blind as beaten and allow for reroll
                set_blind_beaten(next_boss_blind);
                boss_rolled_this_ante = false;
            }
            else
            {
                next_state = GAME_STATE_WIN;
            }
        }
    }
    else if (hands == 0)
    {
        next_state = GAME_STATE_LOSE;
    }

    game_change_state(next_state);
}

static inline void card_in_hand_loop_handle_discard_and_shuffling(
    int card_idx,
    FIXED* hand_x,
    FIXED* hand_y,
    bool* break_loop
)
{
    if (hand_state != HAND_DISCARD && hand_state != HAND_SHUFFLING)
    {
        // Assumes hand_state is one of these
        return;
    }

    *break_loop = false;
    if (card_object_is_selected(hand[card_idx]) || hand_state == HAND_SHUFFLING)
    {
        if (!discarded_card)
        {
            *hand_x = int2fx(CARD_DISCARD_PNT.x);
            *hand_y = int2fx(CARD_DISCARD_PNT.y);

            if (!sound_played)
            {
                play_sfx(
                    SFX_CARD_DRAW,
                    MM_BASE_PITCH_RATE + cards_drawn * PITCH_STEP_DISCARD_SFX,
                    SFX_DEFAULT_VOLUME
                );
                sound_played = true;
            }

            if (hand[card_idx]->sprite_object->x >= *hand_x)
            {
                discard_push(hand[card_idx]->card);
                card_object_destroy(&hand[card_idx]);
                reorder_card_sprites_layers();

                hand_top--;
                // This technically isn't drawing cards, I'm just reusing the variable
                cards_drawn++;
                sound_played = false;
                timer = TM_ZERO;

                *hand_y = hand[card_idx]->sprite_object->y;
                *hand_x = hand[card_idx]->sprite_object->x;
            }

            discarded_card = true;
        }
        else
        {
            if (hand_state == HAND_DISCARD)
            {
                // Don't raise the card if we're mass discarding, it looks stupid.
                *hand_y -= int2fx(15);
            }
            else // hand_state == HAND_SHUFFLING
            {
                *hand_y += int2fx(24);
            }
            *hand_x =
                *hand_x + (int2fx(card_idx) - int2fx(hand_top) / 2) * -HAND_SPACING_LUT[hand_top];
        }
    }
    else
    {
        *hand_x = *hand_x + (int2fx(card_idx) - int2fx(hand_top) / 2) * -HAND_SPACING_LUT[hand_top];
    }

    if (card_idx == 0 && discarded_card == false && timer % FRAMES(10) == 0)
    {
        // This is never reached in the case of HAND_SHUFFLING. Not sure why but that's how it's
        // supposed to be.
        hand_state = HAND_DRAW;
        sound_played = false;
        cards_drawn = 0;
        hand_selections = 0;
        timer = TM_ZERO;
        *break_loop = true;
        return;
    };
}

static inline void select_flush_and_straight_cards_in_played_hand(void)
{
    // Special handling because Four Fingers might be active
    bool final_selection[MAX_SELECTION_SIZE] = {false};

    // Will be 4 if Four Fingers is in effect, otherwise 5
    int min_len = get_straight_and_flush_size();

    // if we have a flush in our hand
    if (hand_type == FLUSH || hand_type == STRAIGHT_FLUSH || hand_type == ROYAL_FLUSH)
    {
        bool flush_selection[MAX_HAND_SIZE] = {false};
        find_flush_in_played_cards(played, played_top, min_len, flush_selection);
        // Add the results into the final selection
        for (int i = 0; i <= played_top; i++)
        {
            final_selection[i] = flush_selection[i];
        }
    }

    // If we have a straight in our hand
    if (hand_type == STRAIGHT || hand_type == STRAIGHT_FLUSH || hand_type == ROYAL_FLUSH)
    {
        bool straight_selection[MAX_HAND_SIZE] = {false};
        find_straight_in_played_cards(
            played,
            played_top,
            is_shortcut_joker_active(),
            min_len,
            straight_selection
        );
        // Add the results into the final selection
        for (int i = 0; i <= played_top; i++)
        {
            final_selection[i] = final_selection[i] || straight_selection[i];
        }
        // If Four Fingers is active, pairs can happen in a valid straight
        // If Four Fingers is not active, pairs are impossible so this will not affect things
        select_paired_cards_in_hand(played, played_top, final_selection);
    }

    // Finally, set mark the cards as selected based final_selection
    for (int i = 0; i <= played_top; i++)
    {
        if (final_selection[i])
        {
            card_object_set_selected(played[i], true);
        }
    }
}

static inline void select_all_five_cards_in_played_hand(void)
{
    for (int i = 0; i <= played_top; i++)
    {
        card_object_set_selected(played[i], true);
    }
}

static inline void select_four_of_a_kind_cards_in_played_hand(void)
{
    // find four cards with the same rank
    // If there are 5 cards selected we just need to find the one card that doesn't match, and
    // select the others
    if (played_top >= 3)
    {
        int unmatched_index = -1;

        for (int i = 0; i <= played_top; i++)
        {
            if (played[i]->card->rank != played[(i + 1) % played_top]->card->rank &&
                played[i]->card->rank != played[(i + 2) % played_top]->card->rank)
            {
                unmatched_index = i;
                break;
            }
        }

        for (int i = 0; i <= played_top; i++)
        {
            if (i != unmatched_index)
            {
                card_object_set_selected(played[i], true);
            }
        }
    }
    else // If there are only 4 cards selected we know they match
    {
        for (int i = 0; i <= played_top; i++)
        {
            card_object_set_selected(played[i], true);
        }
    }
}

static inline void select_three_of_a_kind_cards_in_played_hand(void)
{
    // find three cards with the same rank
    for (int i = 0; i <= played_top - 1; i++)
    {
        for (int j = i + 1; j <= played_top; j++)
        {
            if (played[i]->card->rank == played[j]->card->rank)
            {
                card_object_set_selected(played[i], true);
                card_object_set_selected(played[j], true);

                for (int k = j + 1; k <= played_top; k++)
                {
                    if (played[i]->card->rank == played[k]->card->rank &&
                        !card_object_is_selected(played[k]))
                    {
                        card_object_set_selected(played[k], true);
                        break;
                    }
                }

                break;
            }
        }

        if (card_object_is_selected(played[i]))
            break;
    }
}

static inline void select_two_pair_cards_in_played_hand(void)
{
    // find two pairs of cards with the same rank
    int i;

    for (i = 0; i <= played_top - 1; i++)
    {
        for (int j = i + 1; j <= played_top; j++)
        {
            if (played[i]->card->rank == played[j]->card->rank)
            {
                card_object_set_selected(played[i], true);
                card_object_set_selected(played[j], true);

                break;
            }
        }

        if (card_object_is_selected(played[i]))
            break;
    }

    for (; i <= played_top - 1; i++) // Find second pair
    {
        for (int j = i + 1; j <= played_top; j++)
        {
            if (played[i]->card->rank == played[j]->card->rank &&
                !card_object_is_selected(played[i]) && !card_object_is_selected(played[j]))
            {
                card_object_set_selected(played[i], true);
                card_object_set_selected(played[j], true);
                break;
            }
        }
    }
}

static inline void select_pair_cards_in_played_hand(void)
{
    // find two cards with the same rank
    for (int i = 0; i <= played_top - 1; i++)
    {
        for (int j = i + 1; j <= played_top; j++)
        {
            if (played[i]->card->rank == played[j]->card->rank)
            {
                card_object_set_selected(played[i], true);
                card_object_set_selected(played[j], true);
                break;
            }
        }

        if (card_object_is_selected(played[i]))
            break;
    }
}

static inline void select_highcard_cards_in_played_hand(void)
{
    // find the card with the highest rank in the hand
    int highest_rank_index = 0;

    for (int i = 0; i <= played_top; i++)
    {
        if (played[i]->card->rank > played[highest_rank_index]->card->rank)
        {
            highest_rank_index = i;
        }
    }

    card_object_set_selected(played[highest_rank_index], true);
}

// returns true if a joker was scored, false otherwise
static bool check_and_score_joker_for_event(
    ListItr* starting_joker_itr,
    CardObject* card_object,
    enum JokerEvent joker_event
)
{
    JokerObject* joker;

    while ((joker = list_itr_next(starting_joker_itr)))
    {
        if (joker_object_score(joker, card_object, joker_event))
        {
            return true;
        }
    }
    return false;
}

static void score_all_jokers_for_event(enum JokerEvent joker_event)
{
    ListItr itr = list_itr_create(&_owned_jokers_list);

    while (check_and_score_joker_for_event(&itr, NULL, joker_event))
    {
    }
}

static inline bool game_round_is_over(void)
{
    return hands == 0 || score >= blind_get_requirement(current_blind, ante);
}

// Basically a copy of HAND_DISCARD
// returns true if the current card has been discarded
static bool play_ended_played_cards_update(int played_idx)
{
    if (!discarded_card && timer > FRAMES(40))
    {
        // play the sound only once per card, when it is pushed off-screen to the right
        if (!sound_played)
        {
            play_sfx(
                SFX_CARD_DRAW,
                MM_BASE_PITCH_RATE + cards_drawn * PITCH_STEP_DISCARD_SFX,
                SFX_DEFAULT_VOLUME
            );
            sound_played = true;
        }

        // card has exited the screen, now discard it and set it to NULL
        if (played[played_idx]->sprite_object->x >= int2fx(CARD_DISCARD_PNT.x))
        {
            if (played[played_idx]->to_destroy)
            {
                card_destroy(&played[played_idx]->card);
            }
            else
            {
                discard_push(played[played_idx]->card); // Push the card to the discard pile
            }
            card_object_destroy(&played[played_idx]);

            // played_top--;
            cards_drawn++; // This technically isn't drawing cards, I'm just reusing the variable
            sound_played = false; // Allow for the sound for the next card to be played

            // we reached hand_top, all cards have been discarded
            if (played_idx == played_top)
            {
                if (game_round_is_over())
                {
                    hand_state = HAND_SHUFFLING;
                }
                else
                {
                    hand_state = HAND_DRAW;
                }

                play_state = PLAY_STARTING;
                cards_drawn = 0;
                hand_selections = 0;
                played_top = -1; // Reset the played stack
                scored_card_index = 0;
                _joker_scored_itr = list_itr_create(&_owned_jokers_list);
                timer = TM_ZERO;
            }

            return true; // return early to avoid accessing played[played_idx] == NULL
        }

        // put target X position off screen to the right
        played[played_idx]->sprite_object->tx = int2fx(CARD_DISCARD_PNT.x);
        discarded_card = true;
    }

    return false;
}

static inline void play_starting_played_cards_update(int played_idx)
{
    bool card_selected = card_object_is_selected(played[played_top - scored_card_index]);
    if (played_idx == played_top && (timer % FRAMES(10) == 0 || !card_selected) &&
        timer > FRAMES(40))
    {
        scored_card_index--;

        if (scored_card_index == 0)
        {
            _joker_scored_itr = list_itr_create(&_owned_jokers_list);
            timer = TM_ZERO;
            play_state = PLAY_BEFORE_SCORING;
        }
    }

    played[played_idx]->sprite_object->tx =
        int2fx(HAND_PLAY_POS.x) + (int2fx(played_top - played_idx) - int2fx(played_top) / 2) * -27;
    played[played_idx]->sprite_object->ty = int2fx(HAND_PLAY_POS.y);

    card_selected = card_object_is_selected(played[played_idx]);
    if (card_selected && played_top - played_idx >= scored_card_index)
    {
        played[played_idx]->sprite_object->ty -= int2fx(10);
    }
}

// returns true if the scoring loop has returned early
static inline bool play_before_scoring_cards_update(void)
{
    // Activate Jokers with an effect just before the hand is scored
    if (check_and_score_joker_for_event(&_joker_scored_itr, NULL, JOKER_EVENT_ON_HAND_PLAYED))
    {
        return true;
    }

    play_state = PLAY_SCORING_CARDS;
    return false;
}

// returns true if the scoring loop has returned early
static inline bool play_scoring_cards_update(void)
{
    if (timer % FRAMES(30) == 0 && timer > FRAMES(40))
    {
        // We are about to score played Cards.
        // Start from the current card index
        // and seek the next scoring card
        while (scored_card_index <= played_top &&
               !card_object_is_selected(played[scored_card_index]))
        {
            scored_card_index++;
        }

        // go to the next state if there are no cards left to score
        if (scored_card_index > played_top)
        {
            // reuse these variables for held cards
            _joker_scored_itr = list_itr_create(&_owned_jokers_list);
            scored_card_index = hand_top;

            play_state = PLAY_SCORING_HELD_CARDS;

            return false;
        }

        tte_erase_rect_wrapper(PLAYED_CARDS_SCORES_RECT);

        CardObject* scored_card_object = played[scored_card_index];

        if (card_object_is_selected(scored_card_object))
        {
            bool debuffed = card_object_is_blind_debuffed(scored_card_object);
            // Offset of 1 tile to keep the text on the card
            tte_set_pos(
                fx2int(scored_card_object->sprite_object->x) + TILE_SIZE,
                SCORED_CARD_TEXT_Y
            );

            // Set text color to blue from background memory
            tte_set_special(TTE_BLUE_PB * TTE_SPECIAL_PB_MULT_OFFSET);

            u32 displayed_card_score = 0;
            if (!debuffed)
            {
                u8 card_value = card_get_value(scored_card_object->card);
                chips = u32_protected_add(chips, card_value);
                displayed_card_score = card_value + apply_card_scored_modifier_effects(scored_card_object);
            }

            // Write the score to a character buffer variable
            char score_buffer[INT_MAX_DIGITS + 2]; // for '+' and null terminator
            snprintf(score_buffer, sizeof(score_buffer), "+%lu", displayed_card_score);
            tte_write(score_buffer);

            card_object_shake(scored_card_object, SFX_CHIPS_CARD);
            display_chips();
        }

        // Debuffed cards still form hands, but they score no card effects and skip
        // card-scored Joker events for this first boss-blind implementation.
        _joker_scored_itr = list_itr_create(&_owned_jokers_list);
        _joker_card_scored_end_itr = list_itr_create(&_owned_jokers_list);

        play_state = PLAY_SCORING_CARD_JOKERS;
        return true;
    }

    return false;
}

// Activate "on scored" Jokers for the previous scored card if any
// returns true if the scoring loop has returned early
static inline bool play_scoring_card_jokers_update(void)
{
    if (timer % FRAMES(30) == 0 && timer > FRAMES(40))
    {
        tte_erase_rect_wrapper(PLAYED_CARDS_SCORES_RECT);

        if (card_object_is_blind_debuffed(played[scored_card_index]))
        {
            scored_card_index++;
            play_state = PLAY_SCORING_CARDS;
            return false;
        }

        // since we sought the next scoring card index in the previous state,
        // scored_card_index is guaranteed to be a scoring card
        if (check_and_score_joker_for_event(
                &_joker_scored_itr,
                played[scored_card_index],
                JOKER_EVENT_ON_CARD_SCORED
            ))
        {
            return true;
        }

        // Trigger all Jokers that have an effect when a card finishes scoring
        // (e.g. retriggers) after activating all the other scored_card Jokers normally
        if (check_and_score_joker_for_event(
                &_joker_card_scored_end_itr,
                played[scored_card_index],
                JOKER_EVENT_ON_CARD_SCORED_END
            ))
        {
            // If we just scored a retrigger, return early and go back to the
            // previous state score the same card again without incrementing
            // scored_card_index to score the current card again
            if (retrigger)
            {
                retrigger = false;
                play_state = PLAY_SCORING_CARDS;
            }
            return true;
        }

        // Glass cards have a 1 in 4 chance to break (be destroyed) after scoring.
        CardObject* scored_card = played[scored_card_index];
        if (scored_card != NULL && scored_card->card != NULL &&
            scored_card->card->enhancement == CARD_ENHANCEMENT_GLASS &&
            !card_object_is_blind_debuffed(scored_card))
        {
            if (rand() % CARD_MODIFIER_GLASS_BREAK_CHANCE_DENOM == 0)
            {
                scored_card->to_destroy = true;
            }
        }

        // increment index to start seeking the next scoring card from the next card
        scored_card_index++;
        play_state = PLAY_SCORING_CARDS;
    }

    return false;
}

// returns true if the scoring loop has returned early
static inline bool play_scoring_held_cards_update(int played_idx)
{
    if (played_idx == 0 && (timer % FRAMES(30) == 0) && timer > FRAMES(40))
    {
        tte_erase_rect_wrapper(HELD_CARDS_SCORES_RECT);

        // Go through all held cards and see if they activate Jokers
        for (; scored_card_index >= 0; scored_card_index--)
        {
            CardObject* held_card = hand[scored_card_index];
            if (held_card != NULL && card_has_held_in_hand_modifier_effect(held_card->card))
            {
                CardModifierEffect effect = card_get_held_in_hand_modifier_effect(held_card->card);
                if (effect.xmult > 0)
                {
                    mult = apply_fixed_xmult(mult, effect.xmult);

                    tte_set_pos(fx2int(held_card->sprite_object->x) + TILE_SIZE, HELD_CARD_TEXT_Y);
                    tte_set_special(TTE_RED_PB * TTE_SPECIAL_PB_MULT_OFFSET);
                    tte_write("X1.5");

                    card_object_shake(held_card, SFX_XMULT);
                    display_mult();
                }
            }

            if (check_and_score_joker_for_event(
                    &_joker_scored_itr,
                    held_card,
                    JOKER_EVENT_ON_CARD_HELD
                ))
            {
                card_object_shake(held_card, SFX_CARD_SELECT);
                return true;
            }
            _joker_scored_itr = list_itr_create(&_owned_jokers_list);
        }

        scored_card_index = 0;
        _joker_round_end_itr = list_itr_create(&_owned_jokers_list);
        play_state = PLAY_SCORING_INDEPENDENT_JOKERS;
    }

    return false;
}

// Score Jokers normally (independent)
// returns true if the scoring loop has returned early
static inline bool play_scoring_independent_jokers_update(int played_idx)
{
    if (played_idx == 0 && (timer % FRAMES(30) == 0) && timer > FRAMES(40))
    {

        tte_erase_rect_wrapper(PLAYED_CARDS_SCORES_RECT);

        if (check_and_score_joker_for_event(&_joker_scored_itr, NULL, JOKER_EVENT_INDEPENDENT))
        {
            return true;
        }

        scored_card_index =
            played_top + 1; // Reset the scored card index to the top of the played stack

        play_state = PLAY_SCORING_HAND_SCORED_END;
    }

    return false;
}

// Trigger hand end effect for all jokers once they are done scoring
static inline bool play_scoring_hand_scored_end_update(int played_idx)
{
    if (played_idx == 0 && (timer % FRAMES(30) == 0) && timer > FRAMES(40))
    {

        tte_erase_rect_wrapper(PLAYED_CARDS_SCORES_RECT);

        bool scored = check_and_score_joker_for_event(
            &_joker_round_end_itr,
            NULL,
            JOKER_EVENT_ON_HAND_SCORED_END
        );

        if (scored)
        {
            return true;
        }

        timer = TM_ZERO;
        play_state = PLAY_ENDING;
    }

    return false;
}

// This is the reverse of PLAY_STARTING. The cards get reset back to their neutral position
// sequentially
static inline void play_ending_played_cards_update(int played_idx)
{
    bool card_selected = card_object_is_selected(played[played_top - scored_card_index]);
    if (played_idx == played_top && (timer % FRAMES(10) == 0 || !card_selected) &&
        timer > FRAMES(40))
    {
        scored_card_index--;

        /* SFX_CHIPS_ACCUM has been pitch shifted to perserve high frequencies in downsampling.
         * Now it needs to be pitch shifted back to the original frequency.
         */
        int static const CHIPS_ACCUM_SFX_PITCH_RATIO = 2;

        if (scored_card_index == 0)
        {
            play_sfx(
                SFX_CHIPS_ACCUM,
                CHIPS_ACCUM_SFX_PITCH_RATIO * MM_BASE_PITCH_RATE,
                SFX_DEFAULT_VOLUME
            );
            timer = TM_ZERO;
            play_state = PLAY_ENDED;
        }
    }

    if (card_object_is_selected(played[played_idx]) && played_top - played_idx >= scored_card_index)
    {
        played[played_idx]->sprite_object->ty = int2fx(HAND_PLAY_POS.y);
    }
}

static inline void played_cards_update_loop(void)
{
    // So this one is a bit fucking weird because I have to work kinda backwards for everything
    // because of the order of the pushed cards from the hand to the play stack (also crazy that the
    // company that published Balatro is called "Playstack" and this is a play stack, but I digress)
    for (int played_idx = 0; played_idx <= played_top; played_idx++)
    {
        if (played[played_idx] == NULL)
        {
            continue;
        }

        if (card_object_get_sprite(played[played_idx]) == NULL)
        {
            // Set the sprite for the played card object
            card_object_set_sprite(played[played_idx], played_idx + MAX_HAND_SIZE);
        }

        switch (play_state)
        {
            case PLAY_STARTING:

                play_starting_played_cards_update(played_idx);
                break;

            case PLAY_BEFORE_SCORING:

                if (play_before_scoring_cards_update())
                {
                    return;
                }
                break;

            case PLAY_SCORING_CARDS:

                if (play_scoring_cards_update())
                {
                    return;
                }
                break;

            case PLAY_SCORING_CARD_JOKERS:

                if (play_scoring_card_jokers_update())
                {
                    return;
                }
                break;

            case PLAY_SCORING_HELD_CARDS:

                if (play_scoring_held_cards_update(played_idx))
                {
                    return;
                }
                break;

            case PLAY_SCORING_INDEPENDENT_JOKERS:

                if (play_scoring_independent_jokers_update(played_idx))
                {
                    return;
                }
                break;

            case PLAY_SCORING_HAND_SCORED_END:

                if (play_scoring_hand_scored_end_update(played_idx))
                {
                    return;
                }
                break;

            case PLAY_ENDING:

                play_ending_played_cards_update(played_idx);
                break;

            case PLAY_ENDED:

                if (play_ended_played_cards_update(played_idx))
                {
                    // we continue here instead of returning for performance
                    // to instantly go to the next card to discard at played_idx+1,
                    // instead of  starting over from index 0 and going up
                    // to that card again
                    continue;
                }
                break;
        }

        played[played_idx]->sprite_object->tscale = FIX_ONE;
        sync_card_debuff_visual(played[played_idx]);
        card_object_update(played[played_idx]);
    }
}

static inline int hand_get_max_size(void)
{
    return hand_size;
}

static inline void game_playing_process_input_and_state(void)
{
    if (hand_state == HAND_SELECT)
    {
        if (key_hit(PEEK_DECK) && !key_is_down(KEY_SELECT))
        {
            game_pause_menu_open();
            return;
        }

        game_playing_process_hand_select_input();
    }
    else if (play_state == PLAY_ENDING)
    {
        if (mult > 0)
        {
            // protect against score overflow
            temp_score = u32_protected_mult(chips, mult);
            lerped_temp_score = int2fx(temp_score);
            lerped_score = int2fx(score);

            display_temp_score(temp_score);

            chips = 0;
            mult = 0;
            display_mult();
            display_chips();

            static const int SCORE_CALC_SFX_PITCH_SHIFT = -102; // -10% OF MM_BASE_PITCH_RATE
            static const int SCORE_CALC_SFX_VOLUME = 204;       // 80% MM_FULL_VOLUME

            // The chips calculation SFX is the same as button
            play_sfx(
                SFX_BUTTON,
                MM_BASE_PITCH_RATE + SCORE_CALC_SFX_PITCH_SHIFT,
                SCORE_CALC_SFX_VOLUME
            );
        }
    }
    else if (play_state == PLAY_ENDED && timer % FRAMES(TM_SCORE_LERP_INTERVAL) == 0)
    {
        /* Using fixed point in case the score is lower than NUM_SCORE_LERP_STEPS and then
         * then the division rounds it down to 0 and it's never added to the total.
         * The operation is equivalent to
         * fxdiv(int2fx(temp_score * get_game_speed()), int2fx(NUM_SCORE_LERP_STEPS))
         */
        lerped_temp_score -= int2fx(temp_score * get_game_speed()) / NUM_SCORE_LERP_STEPS;
        lerped_score += int2fx(temp_score * get_game_speed()) / NUM_SCORE_LERP_STEPS;

        if (lerped_temp_score > 0)
        {
            // Set the score display first because it's more important
            // in case there isn't enough time within the frame to display both
            display_score(fx2uint(lerped_score));

            display_temp_score(fx2uint(lerped_temp_score));
        }
        else
        {
            score = u32_protected_add(score, temp_score);
            temp_score = 0;
            lerped_temp_score = 0;
            lerped_score = 0;

            tte_erase_rect_wrapper(TEMP_SCORE_RECT); // Just erase the temp score

            display_score(score);
        }
    }
}

static inline void game_playing_process_card_draw()
{
    if (hand_state == HAND_DRAW && cards_drawn < hand_size)
    {
        if (timer % FRAMES(10) == 0) // Draw a card every 10 frames
        {
            cards_drawn++;
            card_draw();
        }
    }
    else if (hand_state == HAND_DRAW)
    {
        hand_state = HAND_SELECT; // Change the hand state to select after drawing all the cards
        cards_drawn = 0;
        timer = TM_ZERO;
    }
}

static inline void game_playing_discarded_cards_loop(void)
{
    // Discarded cards loop (mainly for shuffling)
    if (hand_get_size() == 0 && hand_state == HAND_SHUFFLING && discard_top >= -1 &&
        timer > FRAMES(UNDISCARD_START_WAIT))
    {
        // Change the background to the round end background. This is how it works in Balatro, so
        // I'm doing it this way too.
        change_background(BG_ROUND_END);

        // We take each discarded card and put it back into the deck with a short animation
        static CardObject* discarded_card_object = NULL;
        if (discarded_card_object == NULL)
        {
            discarded_card_object = card_object_new(discard_pop());
            // discarded_card_object->sprite = sprite_new(ATTR0_SQUARE | ATTR0_4BPP | ATTR0_AFF,
            // ATTR1_SIZE_32,
            // card_sprite_lut[discarded_card_object->card->suit][discarded_card_object->card->rank],
            // 0, 0);
            // Set the sprite for the discarded card object
            card_object_set_sprite(discarded_card_object, 0);
            sprite_object_reset_transform(discarded_card_object->sprite_object);

            discarded_card_object->sprite_object->tx = int2fx(204);
            discarded_card_object->sprite_object->ty = int2fx(112);
            discarded_card_object->sprite_object->x = int2fx(240);
            discarded_card_object->sprite_object->y = int2fx(80);

            card_object_update(discarded_card_object);
        }
        else
        {
            for (int i = 0; i < UNDISCARD_UPDATES_PER_FRAME; i++)
            {
                card_object_update(discarded_card_object);
            }

            if (discarded_card_object->sprite_object->y >= discarded_card_object->sprite_object->ty)
            {
                deck_push(discarded_card_object->card); // Put the card back into the deck
                card_object_destroy(&discarded_card_object);

                play_sfx(
                    SFX_CARD_DRAW,
                    MM_BASE_PITCH_RATE + PITCH_STEP_UNDISCARD_SFX,
                    SFX_DEFAULT_VOLUME
                );
            }
        }

        // If there are no more discarded cards, stop shuffling
        if (discard_top == -1 && discarded_card_object == NULL)
        {
            // After HAND_SHUFFLING the round is over
            game_playing_handle_round_over();
        }
    }
}

static inline void select_cards_in_played_hand()
{
    switch (hand_type) // select the cards that apply to the hand type
    {
        case NONE:
            break;
        case HIGH_CARD:
            select_highcard_cards_in_played_hand();
            break;
        case PAIR:
            select_pair_cards_in_played_hand();
            break;
        case TWO_PAIR:
            select_two_pair_cards_in_played_hand();
            break;
        case THREE_OF_A_KIND:
            select_three_of_a_kind_cards_in_played_hand();
            break;
        case FOUR_OF_A_KIND:
            select_four_of_a_kind_cards_in_played_hand();
            break;
        case STRAIGHT:
            /* FALL THROUGH */
        case FLUSH:
            /* FALL THROUGH */
        case STRAIGHT_FLUSH:
            /* FALL THROUGH */
        case ROYAL_FLUSH:
            select_flush_and_straight_cards_in_played_hand();
            break;
        case FULL_HOUSE:
            /* FALL THROUGH */
        case FIVE_OF_A_KIND:
            /* FALL THROUGH */
        case FLUSH_HOUSE:
            /* FALL THROUGH */
        case FLUSH_FIVE: // Select all played cards in the hand
            select_all_five_cards_in_played_hand();
            break;
    }
}

static inline void cards_in_hand_update_loop(void)
{
    int selected_card_idx = hand_sel_idx_to_card_idx(game_playing_selection_grid.selection.x);

    // TODO: Break this function up into smaller ones, Gods be good
    // Start from the end of the hand and work backwards because that's how Balatro does it
    for (int i = hand_top + 1; i >= 0; i--)
    {
        if (hand[i] != NULL)
        {
            FIXED hand_x = int2fx(HAND_START_POS.x);
            FIXED hand_y = int2fx(HAND_START_POS.y);

            switch (hand_state)
            {
                case HAND_DRAW:
                    hand_x =
                        hand_x + (int2fx(i) - int2fx(hand_top) / 2) * -HAND_SPACING_LUT[hand_top];
                    break;
                case HAND_SELECT:
                    bool is_focused =
                        (i == selected_card_idx &&
                         game_playing_selection_grid.selection.y == GAME_PLAYING_HAND_SEL_Y);

                    if (is_focused && !card_object_is_selected(hand[i]))
                    {
                        hand_y -= int2fx(CARD_FOCUSED_UNSEL_Y);
                    }
                    else if (!is_focused && card_object_is_selected(hand[i]))
                    {
                        hand_y -= int2fx(CARD_UNFOCUSED_SEL_Y);
                    }
                    else if (is_focused && card_object_is_selected(hand[i]))
                    {
                        hand_y -= int2fx(CARD_FOCUSED_SEL_Y);
                    }

                    if (i != selected_card_idx && hand[i]->sprite_object->y > hand_y)
                    {
                        hand[i]->sprite_object->y = hand_y;
                        hand[i]->sprite_object->vy = 0;
                    }

                    hand_x =
                        hand_x + (int2fx(i) - int2fx(hand_top) / 2) *
                                     -HAND_SPACING_LUT[hand_top]; // TODO: Change this later to
                                                                  // reference a 2D LUT of positions
                    break;
                case HAND_SHUFFLING:
                    /* FALL THROUGH */
                case HAND_DISCARD: // TODO: Add sound
                    bool break_loop;
                    card_in_hand_loop_handle_discard_and_shuffling(
                        i,
                        &hand_x,
                        &hand_y,
                        &break_loop
                    );
                    if (break_loop)
                        break;

                    break;
                case HAND_PLAY:
                    hand_x =
                        hand_x + (int2fx(i) - int2fx(hand_top) / 2) * -HAND_SPACING_LUT[hand_top];
                    hand_y += int2fx(24);

                    if (card_object_is_selected(hand[i]) && discarded_card == false &&
                        timer % FRAMES(10) == 0)
                    {
                        card_object_set_selected(hand[i], false);
                        played_push(hand[i]);
                        sprite_destroy(&hand[i]->sprite_object->sprite);
                        hand[i] = NULL;
                        reorder_card_sprites_layers();

                        play_sfx(
                            SFX_CARD_DRAW,
                            MM_BASE_PITCH_RATE + cards_drawn * PITCH_STEP_DISCARD_SFX,
                            SFX_DEFAULT_VOLUME
                        );

                        hand_top--;
                        hand_selections--;
                        cards_drawn++;

                        discarded_card = true;
                        continue; // hand[i] is NULL; skip position update this iteration
                    }

                    if (i == 0 && discarded_card == false && timer % FRAMES(10) == 0)
                    {
                        hand_state = HAND_PLAYING;
                        cards_drawn = 0;
                        hand_selections = 0;
                        timer = TM_ZERO;
                        scored_card_index = played_top + 1;

                        select_cards_in_played_hand();
                    }

                    break;
                // Don't need to do anything here, just wait for the player to select cards
                case HAND_PLAYING:
                    hand_x =
                        hand_x + (int2fx(i) - int2fx(hand_top) / 2) * -HAND_SPACING_LUT[hand_top];
                    hand_y += int2fx(24);
                    break;
            }

            hand[i]->sprite_object->tx = hand_x;
            hand[i]->sprite_object->ty = hand_y;
            sync_card_debuff_visual(hand[i]);
            card_object_update(hand[i]);
        }
    }
}

static inline void game_playing_ui_text_update(void)
{
    static int last_hand_size = 0;
    static int last_deck_size = 0;

    if (last_hand_size != hand_get_size() || last_deck_size != deck_get_size())
    {
        if (background == BG_CARD_SELECTING)
        {
            // Hand size/max size
            tte_printf(
                "#{P:%d,%d; cx:0x%X000}%d/%d",
                HAND_SIZE_RECT_SELECT.left,
                HAND_SIZE_RECT_SELECT.top,
                TTE_WHITE_PB,
                hand_get_size(),
                hand_get_max_size()
            );
        }
        else if (background == BG_CARD_PLAYING)
        {
            // Hand size/max size
            tte_printf(
                "#{P:%d,%d; cx:0x%X000}%d/%d",
                HAND_SIZE_RECT_PLAYING.left,
                HAND_SIZE_RECT_PLAYING.top,
                TTE_WHITE_PB,
                hand_get_size(),
                hand_get_max_size()
            );
        }

        // TODO: the text will overflow if deck max size exceeds 99,
        // we will need a fix at some point for this
        display_deck_size(game_playing_selection_grid.selection.y == GAME_PLAYING_DECK_SEL_Y);

        last_hand_size = hand_get_size();
        last_deck_size = deck_get_size();
    }
}

static inline void game_playing_process_flaming_score(void)
{
    static u8 flame_score_frame = 0;

    if (score_flames_active)
    {
        if (timer % SCORE_FLAMES_ANIM_FREQ == 0)
        {
            Rect frame_rect = SCORE_FLAME_FRAMES_START;
            flame_score_frame = (flame_score_frame + 1) % NUM_SCORE_FLAMES_FRAMES;

            // chips flame (blue)
            frame_rect.top += flame_score_frame;
            frame_rect.bottom += flame_score_frame;
            main_bg_se_copy_rect(frame_rect, SCORE_FLAME_CHIPS_POS);

            // mult flame (red)
            frame_rect.left += SCORE_FLAME_FRAME_WIDTH;
            frame_rect.right += SCORE_FLAME_FRAME_WIDTH;
            main_bg_se_copy_rect(frame_rect, SCORE_FLAME_MULT_POS);
        }
    }
}

static void game_playing_on_update(GameVariables* vars)
{
    // Background logic (thissss might be moved to the card'ssss logic later. I'm a sssssnake)
    if (hand_state == HAND_DRAW || hand_state == HAND_DISCARD || hand_state == HAND_SELECT)
    {
        change_background(BG_CARD_SELECTING);
    }
    else if (hand_state != HAND_SHUFFLING)
    {
        change_background(BG_CARD_PLAYING);
    }

    game_playing_process_input_and_state();

    // Card logic

    game_playing_process_card_draw();

    game_playing_discarded_cards_loop();

    discarded_card = false;

    cards_in_hand_update_loop();
    played_cards_update_loop();

    game_playing_ui_text_update();

    // animate score flames if we exceed the score requirement
    game_playing_process_flaming_score();
}

static int calculate_interest_reward(void)
{
    int reward = (money / 5) * voucher_get_effective_interest_per_5(&run_modifiers);
    int max_interest = voucher_get_effective_interest_cap(&run_modifiers);
    if (reward > max_interest)
        reward = max_interest;
    return reward;
}

static void game_round_end_on_exit(GameVariables* vars)
{
    // Cleanup blind tokens from this round to avoid accumulating
    // allocated blind sprites each round
    blind_reward = 0;
    hand_reward = 0;
    interest_reward = 0;
    gold_card_reward = 0;
    sprite_destroy(&playing_blind_token);
    sprite_destroy(&round_end_blind_token);
    // TODO: Reuse sprites for blind selection?
}

static void game_round_end_on_update(GameVariables* vars)
{
    if (state_info[game_state].substate == ROUND_END_EXIT)
    {
        game_change_state(GAME_STATE_SHOP);
        return;
    }

    int substate = state_info[game_state].substate;
    round_end_state_actions[substate]();
}

static void game_round_end_start()
{
    // Reset static variables to default values upon re-entering the round end state
    if (timer == TM_RESET_STATIC_VARS)
    {
        change_background(BG_ROUND_END); // Change the background to the round end background
        state_info[game_state].substate = START_EXPAND_POPUP; // Change the state to the next one
        timer = TM_ZERO;                                      // Reset the timer
        blind_reward = blind_get_reward(current_blind);
        hand_reward = hands;
        gold_card_reward = calculate_held_card_round_end_money();
        score_all_jokers_for_event(JOKER_EVENT_ON_ROUND_END);
        interest_reward = calculate_interest_reward();
        interest_to_count = interest_reward;
        interest_start_time = UNDEFINED;
    }
}

static void game_round_end_start_expand_popup()
{
    main_bg_se_copy_rect_1_tile_vert(POP_MENU_ANIM_RECT, SCREEN_UP);

    if (timer == TM_END_POP_MENU_ANIM)
    {
        state_info[game_state].substate = DISPLAY_FINISHED_BLIND;
        timer = TM_ZERO;
    }
}

static void game_round_end_extend_black_panel_down(int black_panel_bottom)
{
    Rect single_line_rect = ROUND_END_MENU_RECT;
    single_line_rect.bottom = black_panel_bottom;
    single_line_rect.top = single_line_rect.bottom - 1;
    main_bg_se_copy_rect_1_tile_vert(single_line_rect, SCREEN_DOWN);
}

static void game_round_end_display_finished_blind()
{
    obj_unhide(round_end_blind_token->obj, 0);

    int current_ante = ante;

    // Beating the boss blind increases the ante, so we need to display the previous ante value
    if (current_blind > BLIND_TYPE_BIG)
        current_ante--;

    Rect blind_req_rect = ROUND_END_BLIND_REQ_RECT;
    u32 blind_req = blind_get_requirement(current_blind, current_ante);

    /* Not bothering to truncate here because there are 8 tiles
     * and the blind requirement will not increase past ante 8
     * so there's enough room for sure.
     */
    char blind_req_str_buff[UINT_MAX_DIGITS + 1];
    snprintf(blind_req_str_buff, sizeof(blind_req_str_buff), "%lu", blind_req);

    update_text_rect_to_right_align_str(&blind_req_rect, blind_req_str_buff, OVERFLOW_RIGHT);

    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%s",
        blind_req_rect.left,
        blind_req_rect.top,
        TTE_RED_PB,
        blind_req_str_buff
    );

    if (timer == TM_START_ROUND_END_REWARDS_ANIM)
    {
        game_round_end_extend_black_panel_down(ROUND_END_BLACK_PANEL_INIT_BOTTOM_SE);
    }

    if (timer >= TM_END_DISPLAY_FIN_BLIND)
    {
        state_info[game_state].substate = DISPLAY_SCORE_MIN;
        timer = TM_ZERO;
    }
}

static void game_round_end_display_score_min()
{
    const int timer_offset = timer - 1;
    const int x_from = 0;
    const int y_from = 29;
    const int x_to = 13;
    const int y_to = 11;

    memcpy16(
        &se_mem[MAIN_BG_SBB][x_to + timer_offset + 32 * y_to],
        &se_mem[MAIN_BG_SBB][x_from + timer_offset + 32 * y_from],
        1
    );

    if (timer >= TM_END_DISPLAY_SCORE_MIN)
    {
        state_info[game_state].substate = UPDATE_BLIND_REWARD;
        timer = TM_ZERO;
    }
}

static void game_round_end_update_blind_reward()
{
    if (timer % FRAMES(20) != 0)
        return;

    // TODO: Add sound effect here

    if (blind_reward > 0)
    {
        blind_reward--;
        tte_printf(
            "#{P:%d,%d; cx:0x%X000}$%d",
            BLIND_REWARD_RECT.left,
            BLIND_REWARD_RECT.top,
            TTE_YELLOW_PB,
            blind_reward
        );
        tte_printf(
            "#{P:%d,%d; cx:0x%X000}$%d",
            ROUND_END_BLIND_REWARD_RECT.left,
            ROUND_END_BLIND_REWARD_RECT.top,
            TTE_YELLOW_PB,
            blind_get_reward(current_blind) - blind_reward
        );
    }
    else if (timer > FRAMES(20))
    {
        tte_erase_rect_wrapper(BLIND_REWARD_RECT);
        tte_erase_rect_wrapper(BLIND_REQ_TEXT_RECT);
        obj_hide(playing_blind_token->obj);
        affine_background_load_palette(affine_background_gfxPal);
        state_info[game_state].substate = BLIND_PANEL_EXIT;
        timer = TM_ZERO;
    }
}

static void game_round_end_panel_exit()
{
    // TODO: make heads or tails of what's going on here and replace
    // magic numbers.
    if (timer < 8)
    {
        main_bg_se_copy_rect_1_tile_vert(TOP_LEFT_PANEL_ANIM_RECT, SCREEN_UP);

        if (timer == 1) // Copied from shop. Feels slightly too niche of a function for me
                        // personally to make one.
        {
            reset_top_left_panel_bottom_row();
        }
        else if (timer == 2)
        {
            int y = 5;
            memset16(&se_mem[MAIN_BG_SBB][32 * (y - 1)], 0x0001, 1);
            memset16(&se_mem[MAIN_BG_SBB][1 + 32 * (y - 1)], 0x0002, 7);
            memset16(&se_mem[MAIN_BG_SBB][8 + 32 * (y - 1)], 0x0401, 1);
        }
    }
    else if (timer > FRAMES(20))
    {
        memset16(&pal_bg_mem[REWARD_PANEL_BORDER_PID], 0x1483, 1);
        state_info[game_state].substate = DISPLAY_REWARDS;
        timer = TM_ZERO;
    }
}

static inline void game_round_end_print_separator_ellipsis(void)
{
    int x =
        (ROUND_END_REWARDS_ELLIPSIS_POS.x + timer - TM_REWARDS_ELLIPSIS_PRINT_START) * TILE_SIZE;
    int y = (ROUND_END_REWARDS_ELLIPSIS_POS.y) * TILE_SIZE;

    tte_printf("#{P:%d,%d; cx:0x%X000}.", x, y, TTE_WHITE_PB);
}

// TODO: Allow for more generic rewards and consolidate with game_round_end_print_interest_reward()
static inline void game_round_end_print_hand_reward(int hand_y_offset)
{
    int hand_y = ROUND_END_REWARDS_ELLIPSIS_POS.y + hand_y_offset;
    if (timer == TM_DISPLAY_REWARDS_CONT_WAIT)
    {
        game_round_end_extend_black_panel_down(hand_y);

        tte_printf(
            "#{P:%d,%d; cx:0x%X000}%d #{cx:0x%X000}Hands",
            ROUND_END_REWARD_TEXT_X,
            hand_y * TILE_SIZE,
            TTE_BLUE_PB,
            hand_reward,
            TTE_WHITE_PB
        );
    }
    // Increment the hand reward text until the hand reward variable is depleted
    else if (timer > TM_HAND_REWARD_INCR_WAIT && timer % FRAMES(TM_REWARD_INCREMENT_INTERVAL) == 0)
    {
        hand_reward--;
        tte_printf(
            "#{P:%d, %d; cx:0x%X000}$%d",
            ROUND_END_REWARD_AMOUNT_X,
            hand_y * TILE_SIZE,
            TTE_YELLOW_PB,
            hands - hand_reward
        );
        if (hand_reward == 0)
        {
            interest_start_time = timer + TM_REWARD_DISPLAY_INTERVAL;
        }
    }
}

static inline void game_round_end_print_interest_reward(int interest_y_offset)
{
    int interest_y = ROUND_END_REWARDS_ELLIPSIS_POS.y + interest_y_offset;

    if (timer == interest_start_time)
    {
        game_round_end_extend_black_panel_down(interest_y);

        tte_printf(
            "#{P:%d,%d; cx:0x%X000}%d #{cx:0x%X000}Interest",
            ROUND_END_REWARD_TEXT_X,
            interest_y * TILE_SIZE,
            TTE_YELLOW_PB,
            interest_reward,
            TTE_WHITE_PB
        );
    }
    // Increment the interest reward text until the interest reward variable is depleted
    else if (timer > interest_start_time + TM_REWARD_DISPLAY_INTERVAL &&
             timer % FRAMES(TM_REWARD_INCREMENT_INTERVAL) == 0)
    {
        interest_to_count--;
        tte_printf(
            "#{P:%d, %d; cx:0x%X000}$%d",
            ROUND_END_REWARD_AMOUNT_X,
            interest_y * TILE_SIZE,
            TTE_YELLOW_PB,
            interest_reward - interest_to_count
        );
    }
}

static void game_round_end_display_rewards()
{
    int hand_y_offset = 0;
    int interest_y_offset = 0;

    if (hands > 0)
    {
        hand_y_offset = 1;
    }
    else
    {
        interest_start_time = TM_DISPLAY_REWARDS_CONT_WAIT;
    }

    if (interest_reward > 0)
    {
        interest_y_offset = hand_y_offset + 1;
    }

    // Once all rewards are accounted for go to the next state
    if (hand_reward <= 0 && interest_to_count <= 0)
    {
        timer = TM_ZERO;
        state_info[game_state].substate = DISPLAY_CASHOUT;
    }
    else if (timer == TM_START_ROUND_END_REWARDS_ANIM)
    {
        game_round_end_extend_black_panel_down(ROUND_END_REWARDS_ELLIPSIS_POS.y);
    }
    else if (timer < TM_REWARDS_ELLIPSIS_PRINT_END)
    {
        game_round_end_print_separator_ellipsis();
    }
    else if (timer >= TM_DISPLAY_REWARDS_CONT_WAIT && hand_reward > 0)
    {
        game_round_end_print_hand_reward(hand_y_offset);
    }
    else if (interest_start_time != UNDEFINED && timer >= interest_start_time &&
             interest_to_count > 0)
    {
        game_round_end_print_interest_reward(interest_y_offset);
    }
}

static inline void game_round_end_cashout(void)
{
    // Reward the player
    money += hands + blind_get_reward(current_blind) + calculate_interest_reward() +
             gold_card_reward;
    display_money();

    hands = max_hands;          // Reset the hands to the maximum
    discards = max_discards;    // Reset the discards to the maximum
    display_hands(hands);       // Set the hands display
    display_discards(discards); // Set the discards display

    // Clear per-round hand-restriction tracking so Eye/Mouth do not leak into the next round.
    hand_types_played_this_round = 0;
    first_hand_type_this_round = NONE;

    score = 0;
    display_score(score); // Set the score display
}

static void game_round_end_display_cashout()
{
    if (timer == FRAMES(40))
    {
        // Put the "cash out" button onto the round end panel
        main_bg_se_copy_expand_3x3_rect(CASHOUT_DEST_RECT, CASHOUT_SRC_3X3_RECT_POS);

        int cashout_amount =
            hands + blind_get_reward(current_blind) + calculate_interest_reward() + gold_card_reward;

        bool omit_space = cashout_amount >= 10;
        tte_printf(
            "#{P:%d, %d; cx:0x%X000}Cash Out:%s$%d",
            CASHOUT_TEXT_RECT.left,
            CASHOUT_TEXT_RECT.top,
            TTE_WHITE_PB,
            omit_space ? "" : " ",
            cashout_amount
        );
    }

    // Wait until the player presses A to cash out
    else if (timer > FRAMES(40) && key_hit(SELECT_CARD))
    {
        game_round_end_cashout();

        state_info[game_state].substate = DISMISS_ROUND_END_PANEL; // Go to the next state
        timer = TM_ZERO;

        obj_hide(round_end_blind_token->obj);          // Hide the blind token object
        tte_erase_rect_wrapper(BLIND_TOKEN_TEXT_RECT); // Erase the blind token text
    }
}

static void game_round_end_dismiss_round_end_panel()
{
    Rect round_end_down = ROUND_END_MENU_RECT;
    round_end_down.top--;
    main_bg_se_copy_rect_1_tile_vert(round_end_down, SCREEN_DOWN);

    if (timer >= TM_DISMISS_ROUND_END_TM)
    {
        timer = TM_ZERO;
        state_info[game_state].substate = ROUND_END_EXIT;
    }
}

static Rect get_text_rect_under_sprite_object_with_gap(SpriteObject* sprite_object, int gap)
{
    int height = 0;
    int width = 0;

    if (sprite_object_get_dimensions(sprite_object, &width, &height) == false)
    {
        // fallback
        height = CARD_SPRITE_SIZE;
        width = CARD_SPRITE_SIZE;
    }

    Rect ret_rect = {0};

    ret_rect.left = fx2int(sprite_object->tx);
    ret_rect.top = fx2int(sprite_object->ty) + height + gap;
    ret_rect.right = ret_rect.left + width;
    ret_rect.bottom = ret_rect.top + TTE_CHAR_SIZE;

    return ret_rect;
}

static Rect get_text_rect_under_sprite_object(SpriteObject* sprite_object)
{
    return get_text_rect_under_sprite_object_with_gap(sprite_object, TILE_SIZE);
}

static void print_price_under_sprite_object_with_gap(SpriteObject* sprite_object, int price, int gap)
{
    Rect price_rect = get_text_rect_under_sprite_object_with_gap(sprite_object, gap);

    char price_str_buff[INT_MAX_DIGITS + 2]; // + 2 for null-terminator and "$"

    snprintf(price_str_buff, sizeof(price_str_buff), "$%d", price);

    update_text_rect_to_center_str(&price_rect, price_str_buff, SCREEN_LEFT);

    tte_printf("#{P:%d,%d; cx:0x%X000}$%d", price_rect.left, price_rect.top, TTE_YELLOW_PB, price);
}

static void print_price_under_sprite_object(SpriteObject* sprite_object, int price)
{
    print_price_under_sprite_object_with_gap(sprite_object, price, TILE_SIZE);
}

static void print_pack_price_under_sprite_object(SpriteObject* sprite_object, int price)
{
    Rect price_rect = get_text_rect_under_sprite_object_with_gap(sprite_object, PACK_PRICE_GAP_PX);
    if (fx2int(sprite_object->tx) > SHOP_PACK_X)
    {
        price_rect.left += PACK_RIGHT_PRICE_X_OFFSET;
        price_rect.right += PACK_RIGHT_PRICE_X_OFFSET;
    }

    char price_str_buff[INT_MAX_DIGITS + 2]; // + 2 for null-terminator and "$"

    snprintf(price_str_buff, sizeof(price_str_buff), "$%d", price);

    update_text_rect_to_center_str(&price_rect, price_str_buff, SCREEN_LEFT);

    tte_printf("#{P:%d,%d; cx:0x%X000}$%d", price_rect.left, price_rect.top, TTE_YELLOW_PB, price);
}


static void erase_price_under_sprite_object(SpriteObject* sprite_object)
{
    Rect price_rect = get_text_rect_under_sprite_object(sprite_object);

    // Add SPRITE_FOCUS_RAISE_PX to cover the focused case
    price_rect.bottom = price_rect.bottom + TTE_CHAR_SIZE + SPRITE_FOCUS_RAISE_PX;

    tte_erase_rect_wrapper(price_rect);
}

static void erase_pack_price_under_sprite_object(SpriteObject* sprite_object)
{
    Rect price_rect = get_text_rect_under_sprite_object_with_gap(sprite_object, PACK_PRICE_GAP_PX);
    if (fx2int(sprite_object->tx) > SHOP_PACK_X)
    {
        price_rect.left += PACK_RIGHT_PRICE_X_OFFSET;
        price_rect.right += PACK_RIGHT_PRICE_X_OFFSET;
    }

    // Add SPRITE_FOCUS_RAISE_PX to cover the focused case
    price_rect.bottom = price_rect.bottom + TTE_CHAR_SIZE + SPRITE_FOCUS_RAISE_PX;

    tte_erase_rect_wrapper(price_rect);
}

static void draw_joker_info_background(void)
{
    if (!joker_info_visible)
    {
        int height = rect_height(&JOKER_INFO_BG_RECT);
        int width = rect_width(&JOKER_INFO_BG_RECT);

        for (int y = 0; y < height; y++)
        {
            memcpy16(
                &joker_info_bg_restore[y][0],
                &se_mat[MAIN_BG_SBB][JOKER_INFO_BG_RECT.top + y][JOKER_INFO_BG_RECT.left],
                width
            );
        }
    }

    const u32 white_pixel =
        (JOKER_INFO_BG_PAL_IDX << 24) | (JOKER_INFO_BG_PAL_IDX << 16) |
        (JOKER_INFO_BG_PAL_IDX << 8) | JOKER_INFO_BG_PAL_IDX;
    memset32(&tile8_mem[MAIN_BG_CBB][JOKER_INFO_BG_TILE_ID], white_pixel, TILE_SIZE * TILE_SIZE / 4);
    pal_bg_mem[JOKER_INFO_BG_PAL_IDX] = CLR_WHITE;

    for (int y = JOKER_INFO_BG_RECT.top; y <= JOKER_INFO_BG_RECT.bottom; y++)
    {
        memset16(
            &se_mat[MAIN_BG_SBB][y][JOKER_INFO_BG_RECT.left],
            JOKER_INFO_BG_TILE_ID,
            rect_width(&JOKER_INFO_BG_RECT)
        );
    }
}

static void clear_joker_info(void)
{
    if (!joker_info_visible)
    {
        return;
    }

    tte_erase_rect_wrapper(JOKER_INFO_TEXT_RECT);
    int height = rect_height(&JOKER_INFO_BG_RECT);
    int width = rect_width(&JOKER_INFO_BG_RECT);

    for (int y = 0; y < height; y++)
    {
        memcpy16(
            &se_mat[MAIN_BG_SBB][JOKER_INFO_BG_RECT.top + y][JOKER_INFO_BG_RECT.left],
            &joker_info_bg_restore[y][0],
            width
        );
    }

    joker_info_visible = false;
}

static void show_joker_info(JokerObject* joker_object)
{
    if (joker_object == NULL || joker_object->joker == NULL)
    {
        clear_joker_info();
        return;
    }

    int joker_id = joker_object->joker->id;

    draw_joker_info_background();
    tte_erase_rect_wrapper(JOKER_INFO_TEXT_RECT);
    tte_printf(
        "#{P:0,128; cx:0x%X000}%s (%s)\n%s\n%s",
        TTE_BLACK_PB,
        joker_get_display_name(joker_id),
        joker_get_rarity_name(joker_object->joker->rarity),
        joker_get_effect_line_1(joker_id),
        joker_get_effect_line_2(joker_id)
    );
    joker_info_visible = true;
}

static void show_voucher_info(VoucherType voucher_type, int price)
{
    const VoucherInfo* info = voucher_get_info(voucher_type);
    if (info == NULL)
    {
        clear_joker_info();
        return;
    }

    draw_joker_info_background();
    tte_erase_rect_wrapper(JOKER_INFO_TEXT_RECT);
    tte_printf(
        "#{P:0,128; cx:0x%X000}%s  $%d\n%s\n%s",
        TTE_BLACK_PB,
        voucher_get_display_name(voucher_type),
        price,
        voucher_get_effect_line_1(voucher_type),
        voucher_get_effect_line_2(voucher_type)
    );
    joker_info_visible = true;
}

static const char* card_rank_display_name(u8 rank)
{
    static const char* rank_names[] = {
        "2",
        "3",
        "4",
        "5",
        "6",
        "7",
        "8",
        "9",
        "10",
        "Jack",
        "Queen",
        "King",
        "Ace",
    };

    return rank < NUM_ELEM_IN_ARR(rank_names) ? rank_names[rank] : "?";
}

static const char* card_suit_display_name(u8 suit)
{
    static const char* suit_names[] = {
        "Diamonds",
        "Clubs",
        "Hearts",
        "Spades",
    };

    return suit < NUM_ELEM_IN_ARR(suit_names) ? suit_names[suit] : "?";
}

static const char* card_enhancement_display_name(CardEnhancement enhancement)
{
    switch (enhancement)
    {
        case CARD_ENHANCEMENT_BONUS:
            return "Bonus Card";
        case CARD_ENHANCEMENT_MULT:
            return "Mult Card";
        case CARD_ENHANCEMENT_WILD:
            return "Wild Card";
        case CARD_ENHANCEMENT_GLASS:
            return "Glass Card";
        case CARD_ENHANCEMENT_STEEL:
            return "Steel Card";
        case CARD_ENHANCEMENT_STONE:
            return "Stone Card";
        case CARD_ENHANCEMENT_GOLD:
            return "Gold Card";
        case CARD_ENHANCEMENT_LUCKY:
            return "Lucky Card";
        case CARD_ENHANCEMENT_NONE:
        default:
            return "Base Card";
    }
}

static const char* card_enhancement_effect_line(CardEnhancement enhancement)
{
    switch (enhancement)
    {
        case CARD_ENHANCEMENT_BONUS:
            return "+30 chips when scored";
        case CARD_ENHANCEMENT_MULT:
            return "+4 Mult when scored";
        case CARD_ENHANCEMENT_WILD:
            return "Counts as any suit";
        case CARD_ENHANCEMENT_GLASS:
            return "X2 Mult when scored. 1 in 4 chance to be destroyed";
        case CARD_ENHANCEMENT_STEEL:
            return "X1.5 Mult while held";
        case CARD_ENHANCEMENT_GOLD:
            return "$3 at round end if held";
        case CARD_ENHANCEMENT_STONE:
            return "Stone behavior pending";
        case CARD_ENHANCEMENT_LUCKY:
            return "Lucky behavior pending";
        case CARD_ENHANCEMENT_NONE:
        default:
            return "No enhancement";
    }
}

static void show_card_info(CardObject* card_object)
{
    if (card_object == NULL || card_object->card == NULL)
    {
        clear_joker_info();
        return;
    }

    Card* card = card_object->card;
    CardEnhancement enhancement = card->enhancement;

    draw_joker_info_background();
    tte_erase_rect_wrapper(JOKER_INFO_TEXT_RECT);
    if (enhancement == CARD_ENHANCEMENT_NONE)
    {
        tte_printf(
            "#{P:0,128; cx:0x%X000}%s of %s",
            TTE_BLACK_PB,
            card_rank_display_name(card->rank),
            card_suit_display_name(card->suit)
        );
    }
    else
    {
        tte_printf(
            "#{P:0,128; cx:0x%X000}%s of %s\n%s\n%s",
            TTE_BLACK_PB,
            card_rank_display_name(card->rank),
            card_suit_display_name(card->suit),
            card_enhancement_display_name(enhancement),
            card_enhancement_effect_line(enhancement)
        );
    }
    joker_info_visible = true;
}

static void show_pack_info(PackType pack_type, PackSize pack_size, int price)
{
    const PackInfo* info = pack_get_info(pack_type, pack_size);
    if (info == NULL)
    {
        clear_joker_info();
        return;
    }

    const char* line_1 = "Choose Joker";
    const char* line_2 = "Adds to jokers";
    if (pack_type == PACK_CELESTIAL)
    {
        line_1 = "Choose Planet";
        line_2 = "Levels a hand";
    }
    else if (pack_type == PACK_ARCANA)
    {
        line_1 = "Choose Tarot";
        line_2 = "Enhances cards";
    }
    else if (pack_type == PACK_STANDARD)
    {
        line_1 = "Choose Card";
        line_2 = "Adds to deck";
    }

    draw_joker_info_background();
    tte_erase_rect_wrapper(JOKER_INFO_TEXT_RECT);
    tte_printf(
        "#{P:0,128; cx:0x%X000}%s  $%d\n%s %d/%d\n%s",
        TTE_BLACK_PB,
        pack_get_display_name(pack_type, pack_size),
        price,
        line_1,
        info->picks_allowed,
        info->options_count,
        line_2
    );
    joker_info_visible = true;
}

static void shop_items_clear(bool return_to_pool)
{
    ListItr itr = list_itr_create(&_shop_items_list);
    ShopItem* shop_item;

    while ((shop_item = list_itr_next(&itr)))
    {
        if (return_to_pool)
        {
            shop_item_return_to_pool(shop_item);
        }
        shop_item_destroy(&shop_item);
    }

    list_clear(&_shop_items_list);
    _shop_items_list = list_create();
}

static inline int game_shop_get_rand_available_joker_id(void)
{
    // Roll for what rarity the joker will be
    int joker_rarity = joker_get_random_rarity();

    // Now determine how many jokers are available based on the rarity
    int jokers_avail_size = get_num_shop_jokers_avail();

    if (jokers_avail_size == 0)
        return UNDEFINED;

    int matching_joker_ids[jokers_avail_size];
    int fallback_random_idx = random() % jokers_avail_size;
    int fallback_random_joker_id = UNDEFINED;
    int match_count = 0;

    BitsetItr itr = bitset_itr_create(&_avail_jokers_bitset);

    int i = 0;
    int joker_id = UNDEFINED;
    while ((joker_id = bitset_itr_next(&itr)) != UNDEFINED)
    {
        if (i++ == fallback_random_idx)
            fallback_random_joker_id = joker_id;
        const JokerInfo* info = get_joker_registry_entry(joker_id);
        if (info->rarity == joker_rarity)
        {
            matching_joker_ids[match_count++] = joker_id;
        }
    }

    int selected_joker_id =
        (match_count > 0) ? matching_joker_ids[random() % match_count] : fallback_random_joker_id;

    return selected_joker_id;
}

// Coupon Tag: zero the price of every shop item in the current shop. Called
// once after shop items are generated. Reroll does NOT re-apply Coupon; rerolling
// away the free items spends the tag.
static void s_apply_coupon_to_shop_items(void)
{
    ListItr itr = list_itr_create(&_shop_items_list);
    ShopItem* shop_item;
    while ((shop_item = list_itr_next(&itr)))
    {
        if (shop_item == NULL)
        {
            continue;
        }
        if (shop_item->type == SHOP_ITEM_JOKER && shop_item->joker_object != NULL)
        {
            shop_item->free = true;
            shop_item->price = 0;
            erase_price_under_sprite_object(shop_item->joker_object->sprite_object);
            print_price_under_sprite_object(shop_item->joker_object->sprite_object, 0);
        }
        else if (shop_item->type == SHOP_ITEM_PACK)
        {
            SpriteObject* pack_sprite = shop_item_get_sprite_object(shop_item);
            shop_item->free = true;
            shop_item->price = 0;
            if (pack_sprite != NULL)
            {
                erase_price_under_sprite_object(pack_sprite);
                print_pack_price_under_sprite_object(pack_sprite, 0);
            }
        }
        else if (shop_item->type == SHOP_ITEM_VOUCHER && shop_item->joker_object != NULL)
        {
            shop_item->free = true;
            shop_item->price = 0;
            erase_price_under_sprite_object(shop_item->joker_object->sprite_object);
            print_price_under_sprite_object(shop_item->joker_object->sprite_object, 0);
        }
    }
}

static void s_pending_tags_apply_shop_start(TagType type, void* ctx)
{
    (void)ctx;
    if (type == TAG_COUPON)
    {
        s_apply_coupon_to_shop_items();
    }
}

static void game_shop_create_items(void)
{
    tte_erase_rect_wrapper(SHOP_PRICES_TEXT_RECT);

    shop_items_clear(false);

    for (int i = 0; i < MAX_SHOP_JOKERS; i++)
    {
        if (no_avail_jokers())
            break;

        int joker_id = 0;
#ifdef TEST_JOKER_ID0 // Allow defining an ID for a joker to always appear in shop and be tested
        if (is_shop_joker_avail(TEST_JOKER_ID0))
        {
            joker_id = TEST_JOKER_ID0;
        }
        else
#endif
#ifdef TEST_JOKER_ID1
            if (is_shop_joker_avail(TEST_JOKER_ID1))
        {
            joker_id = TEST_JOKER_ID1;
        }
        else
#endif
        {
            joker_id = game_shop_get_rand_available_joker_id();
        }

        // If for some reason only no joker is left, don't make another
        if (joker_id == UNDEFINED)
            break;

        set_shop_joker_avail(joker_id, false);

        ShopItem* shop_item = shop_item_new_joker(joker_id);
        SpriteObject* sprite_object = shop_item_get_sprite_object(shop_item);
        if (shop_item == NULL || sprite_object == NULL)
        {
            shop_item_destroy(&shop_item);
            break;
        }

        sprite_object->x = int2fx(SHOP_JOKER_X + i * CARD_SPRITE_SIZE);
        sprite_object->y = int2fx(160);
        sprite_object->tx = sprite_object->x;
        sprite_object->ty = int2fx(ITEM_SHOP_Y);

        print_price_under_sprite_object(sprite_object, shop_item->price);

        sprite_position(
            sprite_object_get_sprite(sprite_object),
            fx2int(sprite_object->x),
            fx2int(sprite_object->y)
        );

        list_push_back(&_shop_items_list, shop_item);
    }

    for (int i = 0; i < MAX_SHOP_VOUCHERS; i++)
    {
        int voucher_id = voucher_pick_available_id(&_owned_vouchers_bitset, s_shop_random);
        if (voucher_id < 0)
        {
            break;
        }

        ShopItem* voucher_item = shop_item_new_voucher((VoucherType)voucher_id);
        SpriteObject* voucher_sprite_object = shop_item_get_sprite_object(voucher_item);
        if (voucher_item == NULL || voucher_sprite_object == NULL)
        {
            shop_item_destroy(&voucher_item);
            continue;
        }

        voucher_sprite_object->x  = int2fx(SHOP_JOKER_X + (MAX_SHOP_JOKERS + i) * CARD_SPRITE_SIZE);
        voucher_sprite_object->y  = int2fx(160);
        voucher_sprite_object->tx = voucher_sprite_object->x;
        voucher_sprite_object->ty = int2fx(ITEM_SHOP_Y);

        print_price_under_sprite_object(voucher_sprite_object, voucher_item->price);

        sprite_position(
            sprite_object_get_sprite(voucher_sprite_object),
            fx2int(voucher_sprite_object->x),
            fx2int(voucher_sprite_object->y)
        );

        list_push_back(&_shop_items_list, voucher_item);
    }

    for (int i = 0; i < MAX_SHOP_PACKS; i++)
    {
        static const PackType shop_pack_types[] = {
            PACK_BUFFOON,
            PACK_CELESTIAL,
            PACK_ARCANA,
            PACK_STANDARD,
        };
        ShopItem* pack_item = NULL;
        int pack_start_idx = random() % (int)NUM_ELEM_IN_ARR(shop_pack_types);
        for (int attempt = 0;
             attempt < (int)NUM_ELEM_IN_ARR(shop_pack_types) && pack_item == NULL;
             attempt++)
        {
            PackType pack_type = shop_pack_types
                [(pack_start_idx + attempt) % (int)NUM_ELEM_IN_ARR(shop_pack_types)];
            pack_item = shop_item_new_pack(pack_type, PACK_SIZE_NORMAL);
        }
        SpriteObject* pack_sprite_object = shop_item_get_sprite_object(pack_item);
        if (pack_item == NULL || pack_sprite_object == NULL)
        {
            shop_item_destroy(&pack_item);
            continue;
        }

        pack_sprite_object->x  = int2fx(SHOP_PACK_X + i * SHOP_PACK_SPACING);
        pack_sprite_object->y  = int2fx(160);
        pack_sprite_object->tx = pack_sprite_object->x;
        pack_sprite_object->ty = int2fx(PACK_SHOP_Y);

        print_pack_price_under_sprite_object(pack_sprite_object, pack_item->price);

        sprite_position(
            sprite_object_get_sprite(pack_sprite_object),
            fx2int(pack_sprite_object->x),
            fx2int(pack_sprite_object->y)
        );

        list_push_back(&_shop_items_list, pack_item);
    }

    // Drain shop-start tags (e.g. Coupon) onto the freshly generated items.
    // Reroll re-enters this function, but by then the queue is already empty,
    // so free-shop tags only apply to the first generated shop inventory.
    pending_tags_drain_for_timing(
        &_pending_tags,
        TAG_APPLY_NEXT_SHOP_START,
        s_pending_tags_apply_shop_start,
        NULL
    );
}

// Intro sequence (menu and shop icon coming into frame)
static void game_shop_intro()
{
    main_bg_se_copy_rect_1_tile_vert(SHOP_POP_MENU_ANIM_RECT, SCREEN_UP);

    if (timer == TM_CREATE_SHOP_ITEMS_WAIT)
    {
        reroll_cost = voucher_get_effective_reroll_cost(&run_modifiers, REROLL_BASE_COST);
        game_shop_create_items();
    }

    if (timer >= TM_SHIFT_SHOP_ICON_WAIT) // Shift the shop icon
    {
        int timer_offset = timer - 6;

        // TODO: Extract to generic function?
        for (int y = 0; y < timer_offset; y++)
        {
            int y_from = 26 + y - timer_offset;
            int y_to = 0 + y;

            Rect from = {0, y_from, 8, y_from};
            BG_POINT to = {0, y_to};

            main_bg_se_copy_rect(from, to);
        }
    }

    if (timer == TM_END_GAME_SHOP_INTRO)
    {
        state_info[game_state].substate = GAME_SHOP_ACTIVE;
        timer = TM_ZERO; // Reset the timer
    }
}

static int jokers_sel_row_get_size(void)
{
    return list_get_len(&_owned_jokers_list);
}

static bool jokers_sel_row_on_selection_changed(
    SelectionGrid* selection_grid,
    int row_idx,
    const Selection* prev_selection,
    const Selection* new_selection
)
{
    // swap Jokers if the A button is held down and all Jokers are on the same row
    bool swapping =
        key_is_down(SELECT_CARD) && new_selection->y == row_idx && prev_selection->y == row_idx;

    if (prev_selection->y == row_idx)
    {
        JokerObject* joker_object =
            (JokerObject*)list_get_at_idx(&_owned_jokers_list, prev_selection->x);
        // Don't change focus from current Joker if swapping
        if (joker_object != NULL && !swapping)
        {
            erase_price_under_sprite_object(joker_object->sprite_object);
            sprite_object_set_focus(joker_object->sprite_object, false);
        }
    }

    if (new_selection->y == row_idx)
    {
        JokerObject* joker_object =
            (JokerObject*)list_get_at_idx(&_owned_jokers_list, new_selection->x);
        if (joker_object != NULL)
        {
            if (!swapping)
            {
                sprite_object_set_focus(joker_object->sprite_object, true);
            }
            // If we land on this row while the A button is being held, we are in swapping mode
            // This means that we need to hide the price, whether we were already
            // on this row or if we come from another
            if (!key_is_down(SELECT_CARD))
            {
                print_price_under_sprite_object(
                    joker_object->sprite_object,
                    joker_get_sell_value(joker_object->joker)
                );
            }

            if (key_is_down(JOKER_INFO_KEY))
            {
                show_joker_info(joker_object);
            }
        }
        else if (key_is_down(JOKER_INFO_KEY))
        {
            clear_joker_info();
        }
    }
    else if (key_is_down(JOKER_INFO_KEY))
    {
        clear_joker_info();
    }

    if (swapping)
    {
        list_swap(
            &_owned_jokers_list,
            (unsigned int)prev_selection->x,
            (unsigned int)new_selection->x
        );
    }

    return true;
}

static inline void joker_start_discard_animation(JokerObject* joker_object)
{
    joker_object->sprite_object->tx = int2fx(JOKER_DISCARD_TARGET.x);
    joker_object->sprite_object->ty = int2fx(JOKER_DISCARD_TARGET.y);
    list_push_back(&_discarded_jokers_list, joker_object);
}

static inline void game_sell_joker(int joker_idx)
{
    if (joker_idx < 0 || joker_idx >= list_get_len(&_owned_jokers_list))
        return;

    JokerObject* joker_object = (JokerObject*)list_get_at_idx(&_owned_jokers_list, joker_idx);
    money += joker_get_sell_value(joker_object->joker);
    display_money();
    erase_price_under_sprite_object(joker_object->sprite_object);

    remove_owned_joker(joker_idx);

    joker_start_discard_animation(joker_object);
}

static void jokers_sel_row_on_key_transit(SelectionGrid* selection_grid, Selection* selection)
{
    JokerObject* joker_object = (JokerObject*)list_get_at_idx(&_owned_jokers_list, selection->x);
    if (joker_object != NULL)
    {
        if (key_hit(JOKER_INFO_KEY))
        {
            show_joker_info(joker_object);
        }
        else if (key_released(JOKER_INFO_KEY))
        {
            clear_joker_info();
        }

        if (key_hit(SELECT_CARD))
        {
            erase_price_under_sprite_object(joker_object->sprite_object);
        }
        else if (key_released(SELECT_CARD))
        {
            print_price_under_sprite_object(
                joker_object->sprite_object,
                joker_get_sell_value(joker_object->joker)
            );
        }
    }
    else if (key_released(JOKER_INFO_KEY))
    {
        clear_joker_info();
    }

    if (key_hit(SELL_KEY))
    {
        clear_joker_info();
        int sold_joker_idx = selection->x;

        // Move the selection away from the jokers so it doesn't point to an invalid place
        // Do this before selling the joker so valid row sizes are used
        selection_grid_move_selection_vert(selection_grid, SCREEN_DOWN);

        game_sell_joker(sold_joker_idx);
    }
}

// Shop input
static int shop_top_row_get_size(void)
{
    // + 1 to account for next round button
    return shop_item_count_type(SHOP_ITEM_JOKER) + shop_item_count_type(SHOP_ITEM_VOUCHER) + 1;
}

static inline void add_to_held_jokers(JokerObject* joker_object)
{
    joker_object->sprite_object->ty = int2fx(HELD_JOKERS_POS.y);
    add_joker(joker_object);
}

static bool shop_top_row_selection_x_to_item(int x, ShopItemType* type, int* type_idx)
{
    if (x <= NEXT_ROUND_BTN_SEL_X)
    {
        return false;
    }

    int joker_count = shop_item_count_type(SHOP_ITEM_JOKER);
    int voucher_count = shop_item_count_type(SHOP_ITEM_VOUCHER);
    int joker_x_max = NEXT_ROUND_BTN_SEL_X + joker_count;

    if (x <= joker_x_max)
    {
        if (type != NULL)
        {
            *type = SHOP_ITEM_JOKER;
        }
        if (type_idx != NULL)
        {
            *type_idx = x - 1;
        }
        return true;
    }

    int voucher_x_max = joker_x_max + voucher_count;
    if (x <= voucher_x_max)
    {
        if (type != NULL)
        {
            *type = SHOP_ITEM_VOUCHER;
        }
        if (type_idx != NULL)
        {
            *type_idx = x - 1 - joker_count;
        }
        return true;
    }

    return false;
}

static inline void game_shop_buy_joker(int shop_joker_idx)
{
    int list_idx = shop_item_list_idx_for_type_idx(SHOP_ITEM_JOKER, shop_joker_idx);
    ShopItem* shop_item = (ShopItem*)list_get_at_idx(&_shop_items_list, list_idx);
    if (shop_item == NULL || shop_item->type != SHOP_ITEM_JOKER)
    {
        return;
    }

    JokerObject* joker_object = shop_item->joker_object;

    money -= shop_item->price;           // Deduct the money spent on the joker
    display_money();                     // Update the money display
    erase_price_under_sprite_object(joker_object->sprite_object);
    sprite_object_set_focus(joker_object->sprite_object, false);
    add_to_held_jokers(joker_object);
    shop_item->joker_object = NULL;
    shop_item->sold = true;
    list_remove_at_idx(&_shop_items_list, list_idx); // Remove the item from the shop
    shop_item_destroy(&shop_item);
}

static inline void game_shop_buy_voucher(int shop_voucher_idx)
{
    int list_idx = shop_item_list_idx_for_type_idx(SHOP_ITEM_VOUCHER, shop_voucher_idx);
    ShopItem* shop_item = (ShopItem*)list_get_at_idx(&_shop_items_list, list_idx);
    if (shop_item == NULL || shop_item->type != SHOP_ITEM_VOUCHER)
    {
        return;
    }

    JokerObject* voucher_object = shop_item->joker_object;
    if (voucher_object == NULL)
    {
        return;
    }

    VoucherType voucher_type = shop_item->voucher_type;
    if (!voucher_mark_owned(&_owned_vouchers_bitset, voucher_type))
    {
        return;
    }

    money -= shop_item->price;
    display_money();
    erase_price_under_sprite_object(voucher_object->sprite_object);
    sprite_object_set_focus(voucher_object->sprite_object, false);

    voucher_apply_to_run_modifiers(&run_modifiers, voucher_type);

    if (voucher_type == VOUCHER_GRABBER || voucher_type == VOUCHER_NACHO_TONG)
    {
        max_hands = voucher_get_effective_hand_count(&run_modifiers, 4);
        hands = max_hands;
        display_hands(hands);
    }
    else if (voucher_type == VOUCHER_WASTEFUL || voucher_type == VOUCHER_RECYCLOMANCY)
    {
        max_discards = voucher_get_effective_discard_count(&run_modifiers, 4);
        discards = max_discards;
        display_discards(discards);
    }

    if (voucher_type == VOUCHER_REROLL_SURPLUS || voucher_type == VOUCHER_REROLL_GLUT)
    {
        reroll_cost = voucher_get_effective_reroll_cost(&run_modifiers, reroll_cost);
        shop_refresh_reroll_cost_text();
    }

    shop_item->joker_object = NULL;
    shop_item->sold = true;
    list_remove_at_idx(&_shop_items_list, list_idx);
    shop_item_destroy(&shop_item);
    shop_items_refresh_prices();
}

static void shop_top_row_on_key_transit(SelectionGrid* selection_grid, Selection* selection)
{
    ShopItem* selected_shop_item = NULL;
    ShopItemType selected_type = SHOP_ITEM_NONE;
    int selected_idx = UNDEFINED;

    if (shop_top_row_selection_x_to_item(selection->x, &selected_type, &selected_idx))
    {
        selected_shop_item = shop_item_get_by_type_idx(selected_type, selected_idx);
    }

    if (key_hit(JOKER_INFO_KEY))
    {
        shop_item_show_info(selected_shop_item);
    }
    else if (key_released(JOKER_INFO_KEY))
    {
        clear_joker_info();
    }

    if (!key_hit(SELECT_CARD))
        return;

    if (selection->x == NEXT_ROUND_BTN_SEL_X)
    {
        clear_joker_info();
        play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);

        // Go to next blind selection game state
        state_info[game_state].substate = GAME_SHOP_EXIT; // Go to the outro sequence state
        timer = TM_ZERO;                                  // Reset the timer
        reroll_cost = voucher_get_effective_reroll_cost(&run_modifiers, REROLL_BASE_COST);

        memcpy16(
            &pal_bg_mem[NEXT_ROUND_BTN_SELECTED_BORDER_PID],
            &pal_bg_mem[SHOP_PANEL_SHADOW_PID],
            1
        );

        // memcpy16(&pal_bg_mem[16], &pal_bg_mem[6], 1);
        // This changes the color of the button to a dark red.
        // However, it shares a palette with the shop icon, so it will change the color of the shop
        // icon as well. And I don't care enough to fix it right now.
    }
    else
    {
        ShopItem* shop_item = selected_shop_item;
        if (shop_item == NULL || money < shop_item->price)
        {
            return;
        }

        clear_joker_info();
        if (shop_item->type == SHOP_ITEM_JOKER)
        {
            JokerObject* joker_object = shop_item->joker_object;
            if (joker_object == NULL || list_get_len(&_owned_jokers_list) >= MAX_JOKERS_HELD_SIZE)
            {
                return;
            }

            game_shop_buy_joker(selected_idx);
        }
        else if (shop_item->type == SHOP_ITEM_VOUCHER)
        {
            game_shop_buy_voucher(selected_idx);
        }

        // In Balatro the selection actually stays on the purchased joker it's easier to just move
        // it left
        selection_grid_move_selection_horz(selection_grid, -1);
    }
}

static bool shop_top_row_on_selection_changed(
    SelectionGrid* selection_grid,
    int row_idx,
    const Selection* prev_selection,
    const Selection* new_selection
)
{
    // The selection grid system only guarantees that the new selection is within bounds
    // but not the previous one...
    // This allows using INIT_SEL = {-1, 1} and move to set the initial selection in a hacky way...
    if (prev_selection->y == row_idx && prev_selection->x >= 0 &&
        prev_selection->x < shop_top_row_get_size())
    {
        if (prev_selection->x == NEXT_ROUND_BTN_SEL_X)
        {
            // Remove next round button highlight
            memcpy16(
                &pal_bg_mem[NEXT_ROUND_BTN_SELECTED_BORDER_PID],
                &pal_bg_mem[NEXT_ROUND_BTN_PID],
                1
            );
        }
        else
        {
            ShopItemType prev_type = SHOP_ITEM_NONE;
            int prev_idx = UNDEFINED;
            if (!shop_top_row_selection_x_to_item(prev_selection->x, &prev_type, &prev_idx))
            {
                return true;
            }
            ShopItem* shop_item = shop_item_get_by_type_idx(prev_type, prev_idx);
            SpriteObject* sprite_object = shop_item_get_sprite_object(shop_item);
            if (sprite_object != NULL)
            {
                sprite_object_set_focus(sprite_object, false);
            }
        }
    }

    if (new_selection->y == row_idx)
    {
        if (new_selection->x == NEXT_ROUND_BTN_SEL_X)
        {
            // Highlight next round button
            memset16(&pal_bg_mem[NEXT_ROUND_BTN_SELECTED_BORDER_PID], BTN_HIGHLIGHT_COLOR, 1);
        }
        else
        {
            ShopItemType new_type = SHOP_ITEM_NONE;
            int new_idx = UNDEFINED;
            if (!shop_top_row_selection_x_to_item(new_selection->x, &new_type, &new_idx))
            {
                return true;
            }
            ShopItem* shop_item = shop_item_get_by_type_idx(new_type, new_idx);
            SpriteObject* sprite_object = shop_item_get_sprite_object(shop_item);
            if (sprite_object != NULL)
            {
                sprite_object_set_focus(sprite_object, true);
            }
            if (key_is_down(JOKER_INFO_KEY))
            {
                shop_item_show_info(shop_item);
            }
        }
    }
    else if (key_is_down(JOKER_INFO_KEY))
    {
        clear_joker_info();
    }

    return true;
}

static int shop_pack_row_get_size(void)
{
    return shop_item_count_type(SHOP_ITEM_PACK);
}

static void shop_pack_row_on_key_transit(SelectionGrid* selection_grid, Selection* selection)
{
    ShopItem* selected_shop_item = shop_item_get_by_type_idx(SHOP_ITEM_PACK, selection->x);

    if (key_hit(JOKER_INFO_KEY))
    {
        shop_item_show_info(selected_shop_item);
    }
    else if (key_released(JOKER_INFO_KEY))
    {
        clear_joker_info();
    }

    if (!key_hit(SELECT_CARD) || selected_shop_item == NULL || money < selected_shop_item->price)
    {
        return;
    }

    int pack_item_idx = shop_item_list_idx_for_type_idx(SHOP_ITEM_PACK, selection->x);
    if (pack_item_idx == UNDEFINED)
    {
        return;
    }

    clear_joker_info();
    game_shop_open_pack(pack_item_idx);
}

static bool shop_pack_row_on_selection_changed(
    SelectionGrid* selection_grid,
    int row_idx,
    const Selection* prev_selection,
    const Selection* new_selection
)
{
    if (prev_selection->y == row_idx && prev_selection->x >= 0 &&
        prev_selection->x < shop_pack_row_get_size())
    {
        ShopItem* shop_item = shop_item_get_by_type_idx(SHOP_ITEM_PACK, prev_selection->x);
        SpriteObject* sprite_object = shop_item_get_sprite_object(shop_item);
        if (sprite_object != NULL)
        {
            sprite_object_set_focus(sprite_object, false);
        }
    }

    if (new_selection->y == row_idx)
    {
        ShopItem* shop_item = shop_item_get_by_type_idx(SHOP_ITEM_PACK, new_selection->x);
        SpriteObject* sprite_object = shop_item_get_sprite_object(shop_item);
        if (sprite_object != NULL)
        {
            sprite_object_set_focus(sprite_object, true);
        }

        if (key_is_down(JOKER_INFO_KEY))
        {
            shop_item_show_info(shop_item);
        }
    }
    else if (key_is_down(JOKER_INFO_KEY))
    {
        clear_joker_info();
    }

    return true;
}

static bool shop_try_set_selection(Selection new_selection)
{
    Selection prev_selection = shop_selection_grid.selection;

    if (new_selection.y < 0 || new_selection.y >= shop_selection_grid.num_rows)
    {
        return false;
    }

    int new_row_size = shop_selection_grid.rows[new_selection.y].get_size();
    if (new_selection.x < 0 || new_selection.x >= new_row_size)
    {
        return false;
    }

    bool proceed_selection =
        shop_selection_grid.rows[prev_selection.y].on_selection_changed(
            &shop_selection_grid,
            prev_selection.y,
            &prev_selection,
            &new_selection
        );

    if (proceed_selection)
    {
        proceed_selection = shop_selection_grid.rows[new_selection.y].on_selection_changed(
            &shop_selection_grid,
            new_selection.y,
            &prev_selection,
            &new_selection
        );
    }

    if (proceed_selection)
    {
        shop_selection_grid.selection = new_selection;
    }

    return proceed_selection;
}

static bool shop_process_vertical_item_grid_input(void)
{
    int vert_tri_input = bit_tribool(key_hit(KEY_ANY), KI_DOWN, KI_UP);
    if (vert_tri_input == 0)
    {
        return false;
    }

    Selection selection = shop_selection_grid.selection;

    if (selection.y == 2 && vert_tri_input < 0)
    {
        Selection new_selection = {selection.x + 1, 1};
        shop_try_set_selection(new_selection);
        return true;
    }

    if (selection.y == 1 && vert_tri_input > 0)
    {
        if (selection.x == NEXT_ROUND_BTN_SEL_X)
        {
            Selection new_selection = {0, 3};
            shop_try_set_selection(new_selection);
            return true;
        }

        Selection new_selection = {selection.x - 1, 2};
        int pack_row_size = shop_pack_row_get_size();
        if (pack_row_size > 0 && new_selection.x >= pack_row_size)
        {
            new_selection.x = pack_row_size - 1;
        }
        shop_try_set_selection(new_selection);
        return true;
    }

    if (selection.y == 3 && vert_tri_input < 0)
    {
        Selection new_selection = {NEXT_ROUND_BTN_SEL_X, 1};
        shop_try_set_selection(new_selection);
        return true;
    }

    if (selection.y == 2 && vert_tri_input > 0)
    {
        return true;
    }

    return false;
}

static bool shop_process_horizontal_reroll_input(void)
{
    int horz_tri_input = bit_tribool(key_hit(KEY_ANY), KI_RIGHT, KI_LEFT);
    if (horz_tri_input == 0)
    {
        return false;
    }

    Selection selection = shop_selection_grid.selection;

    if (selection.y == 2 && selection.x == 0 && horz_tri_input < 0)
    {
        Selection new_selection = {0, 3};
        shop_try_set_selection(new_selection);
        return true;
    }

    if (selection.y == 3 && horz_tri_input > 0)
    {
        Selection new_selection = {0, 2};
        shop_try_set_selection(new_selection);
        return true;
    }

    return false;
}

static int shop_reroll_row_get_size()
{
    return 1; // Only the reroll button
}

static bool shop_reroll_row_on_selection_changed(
    SelectionGrid* selection_grid,
    int row_idx,
    const Selection* prev_selection,
    const Selection* new_selection
)
{
    if (row_idx == prev_selection->y)
    {
        // Remove highlight
        memcpy16(&pal_bg_mem[REROLL_BTN_SELECTED_BORDER_PID], &pal_bg_mem[REROLL_BTN_PID], 1);

        if (new_selection->y == 1 && new_selection->x != NEXT_ROUND_BTN_SEL_X)
        {
            ShopItemType new_type = SHOP_ITEM_NONE;
            int new_idx = UNDEFINED;
            if (!shop_top_row_selection_x_to_item(new_selection->x, &new_type, &new_idx))
            {
                return true;
            }
            ShopItem* shop_item = shop_item_get_by_type_idx(new_type, new_idx);
            SpriteObject* sprite_object = shop_item_get_sprite_object(shop_item);
            if (sprite_object != NULL)
            {
                sprite_object_set_focus(sprite_object, true);
            }
        }
    }
    else if (row_idx == new_selection->y)
    {
        memset16(&pal_bg_mem[REROLL_BTN_SELECTED_BORDER_PID], BTN_HIGHLIGHT_COLOR, 1);
    }

    return true;
}

static inline void game_shop_reroll(int* reroll_cost)
{
    money -= *reroll_cost;
    display_money(); // Update the money display

    shop_items_clear(true);

    game_shop_create_items();

    ListItr itr = list_itr_create(&_shop_items_list);
    ShopItem* shop_item;

    while ((shop_item = list_itr_next(&itr)))
    {
        SpriteObject* sprite_object = shop_item_get_sprite_object(shop_item);
        if (sprite_object != NULL)
        {
            // Set the y position to the target position
            sprite_object->y = sprite_object->ty;

            // Give the joker a little wiggle animation
            if ((shop_item->type == SHOP_ITEM_JOKER || shop_item->type == SHOP_ITEM_PACK ||
                 shop_item->type == SHOP_ITEM_VOUCHER) &&
                shop_item->joker_object != NULL)
            {
                joker_object_shake(shop_item->joker_object, UNDEFINED);
            }
        }
    }

    (*reroll_cost)++;
    shop_refresh_reroll_cost_text();
}

static void shop_reroll_row_on_key_transit(SelectionGrid* selection_grid, Selection* selection)
{
    if (!key_hit(SELECT_CARD))
    {
        return;
    }

    if (money >= reroll_cost)
    {
        // TODO: Add money sound effect
        play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
        game_shop_reroll(&reroll_cost);
    }
}

// Shop menu input and selection
static void game_shop_process_user_input()
{
    if (key_hit(PEEK_DECK) && !key_is_down(KEY_SELECT))
    {
        game_pause_menu_open();
        return;
    }

    if (timer == TM_SHOP_PRC_INPUT_START)
    {
        // TODO: Move to on_init?
        // The selection grid is initialized outside of bounds and moved
        // to trigger the selection change so the initial selection is visible
        shop_selection_grid.selection = SHOP_INIT_SEL;
        selection_grid_move_selection_horz(&shop_selection_grid, 1);
        shop_refresh_reroll_cost_text();
    }

    // Shop input logic
    if (!shop_process_horizontal_reroll_input() && !shop_process_vertical_item_grid_input())
    {
        selection_grid_process_input(&shop_selection_grid);
    }
}

// Outro sequence (menu and shop icon going out of frame)
static void game_shop_outro()
{
    // Shift the shop panel
    main_bg_se_move_rect_1_tile_vert(SHOP_POP_MENU_ANIM_RECT, SCREEN_DOWN);

    main_bg_se_copy_rect_1_tile_vert(TOP_LEFT_PANEL_ANIM_RECT, SCREEN_UP);

    // TODO: make heads or tails of what's going on here and replace
    // magic numbers.
    if (timer == 1)
    {
        tte_erase_rect_wrapper(SHOP_PRICES_TEXT_RECT); // Erase the shop prices text

        ListItr itr = list_itr_create(&_shop_items_list);
        ShopItem* shop_item;
        while ((shop_item = list_itr_next(&itr)))
        {
            SpriteObject* sprite_object = shop_item_get_sprite_object(shop_item);
            if (sprite_object != NULL)
            {
                sprite_object->ty = int2fx(160);
            }
        }

        reset_top_left_panel_bottom_row();
    }
    else if (timer == 2)
    {
        int y = 5;
        memset16(&se_mat[MAIN_BG_SBB][y - 1][0], 0x0001, 1);
        memset16(&se_mat[MAIN_BG_SBB][y - 1][1], 0x0002, 7);
        memset16(&se_mat[MAIN_BG_SBB][y - 1][8], SE_HFLIP | 0x0001, 1);
    }

    if (timer >= MENU_POP_OUT_ANIM_FRAMES)
    {
        state_info[game_state].substate = GAME_SHOP_MAX; // Go to the next state
        timer = TM_ZERO;                                 // Reset the timer
    }
}

static inline void game_shop_lights_anim_frame(void)
{
    // Shift palette around the border of the shop icon
    COLOR shifted_palette[4];
    memcpy16(&shifted_palette[0], &pal_bg_mem[SHOP_LIGHTS_2_PID], 1);
    memcpy16(&shifted_palette[1], &pal_bg_mem[SHOP_LIGHTS_3_PID], 1);
    memcpy16(&shifted_palette[2], &pal_bg_mem[SHOP_LIGHTS_4_PID], 1);
    memcpy16(&shifted_palette[3], &pal_bg_mem[SHOP_LIGHTS_1_PID], 1);

    // Circularly shift the palette
    int last = shifted_palette[3];

    for (int i = 3; i > 0; --i)
    {
        shifted_palette[i] = shifted_palette[i - 1];
    }

    shifted_palette[0] = last;

    // Copy the shifted palette to the next 4 slots
    memcpy16(&pal_bg_mem[SHOP_LIGHTS_2_PID], &shifted_palette[0], 1);
    memcpy16(&pal_bg_mem[SHOP_LIGHTS_3_PID], &shifted_palette[1], 1);
    memcpy16(&pal_bg_mem[SHOP_LIGHTS_4_PID], &shifted_palette[2], 1);
    memcpy16(&pal_bg_mem[SHOP_LIGHTS_1_PID], &shifted_palette[3], 1);
}

static void game_shop_on_update(GameVariables* vars)
{
    change_background(BG_SHOP);

    if (!list_is_empty(&_shop_items_list))
    {
        ListItr itr = list_itr_create(&_shop_items_list);
        ShopItem* shop_item;
        while ((shop_item = list_itr_next(&itr)))
        {
            if (shop_item != NULL && shop_item->joker_object != NULL &&
                (shop_item->type == SHOP_ITEM_JOKER || shop_item->type == SHOP_ITEM_PACK ||
                 shop_item->type == SHOP_ITEM_VOUCHER))
            {
                joker_object_update(shop_item->joker_object);
            }
        }
    }

    if (timer % 20 == 0)
    {
        game_shop_lights_anim_frame();
    }

    if (state_info[game_state].substate == GAME_SHOP_MAX)
    {
        // Real "leave shop" path: only here do we consume the blind. The
        // previous behavior put this in shop's on_exit, which broke when the
        // shop transitioned to GAME_STATE_PACK_OPEN and back.
        increment_blind(BLIND_STATE_DEFEATED);
        game_change_state(GAME_STATE_BLIND_SELECT);
        return;
    }

    int substate = state_info[game_state].substate;

    shop_state_actions[substate]();
}

// Set when the shop is transitioning to GAME_STATE_PACK_OPEN, so that
// game_shop_on_exit knows not to tear down the shop items list.
static bool _shop_paused_for_pack = false;
// Saved shop substate/timer so the shop can resume mid-flow when the pack
// finishes.
static int _shop_paused_substate = 0;
static int _shop_paused_timer = 0;
static int _shop_removed_pack_item_idx = 0;

static void game_shop_on_exit(GameVariables* vars)
{
    if (_shop_paused_for_pack)
    {
        // Pack-open will return us to the shop; keep shop items alive and do
        // not advance the blind. The blind is consumed only when we leave the
        // shop for real (see game_shop_on_update -> GAME_SHOP_MAX path).
        return;
    }

    shop_items_clear(true);
}

static void game_shop_reseed_selection_after_pack_return(void)
{
    Selection prev_selection = shop_selection_grid.selection;
    Selection new_selection = {NEXT_ROUND_BTN_SEL_X, 1};
    int top_row_size = shop_top_row_get_size();

    if (top_row_size > 0)
    {
        // Shop item idx N was displayed at top-row x=N+1. Once it is gone,
        // the nearest stable target to its left is x=N, clamped to the row.
        int target_x = _shop_removed_pack_item_idx;
        if (target_x < NEXT_ROUND_BTN_SEL_X)
        {
            target_x = NEXT_ROUND_BTN_SEL_X;
        }
        if (target_x >= top_row_size)
        {
            target_x = top_row_size - 1;
        }
        new_selection.x = target_x;
    }

    if (shop_top_row_on_selection_changed(&shop_selection_grid, 1, &prev_selection, &new_selection))
    {
        shop_selection_grid.selection = new_selection;
    }
}

static void game_shop_restore_after_pack_return(void)
{
    change_background(BG_SHOP);

    for (int frame = 1; frame <= TM_END_GAME_SHOP_INTRO; frame++)
    {
        main_bg_se_copy_rect_1_tile_vert(SHOP_POP_MENU_ANIM_RECT, SCREEN_UP);

        if (frame >= TM_SHIFT_SHOP_ICON_WAIT)
        {
            int timer_offset = frame - 6;
            for (int y = 0; y < timer_offset; y++)
            {
                int y_from = 26 + y - timer_offset;
                int y_to = y;

                Rect from = {0, y_from, 8, y_from};
                BG_POINT to = {0, y_to};

                main_bg_se_copy_rect(from, to);
            }
        }
    }

    tte_erase_rect_wrapper(SHOP_PRICES_TEXT_RECT);

    ListItr itr = list_itr_create(&_shop_items_list);
    ShopItem* shop_item;
    while ((shop_item = list_itr_next(&itr)))
    {
        SpriteObject* sprite_object = shop_item_get_sprite_object(shop_item);
        if (sprite_object == NULL)
        {
            continue;
        }

        sprite_object->x = sprite_object->tx;
        sprite_object->y = sprite_object->ty;
        sprite_position(
            sprite_object_get_sprite(sprite_object),
            fx2int(sprite_object->x),
            fx2int(sprite_object->y)
        );

        if (shop_item->type == SHOP_ITEM_PACK)
        {
            print_pack_price_under_sprite_object(sprite_object, shop_item->price);
        }
        else if (shop_item->type == SHOP_ITEM_JOKER || shop_item->type == SHOP_ITEM_VOUCHER)
        {
            print_price_under_sprite_object(sprite_object, shop_item->price);
        }
    }

    shop_refresh_reroll_cost_text();
}

// ----------------------------------------------------------------------------
// Pack-open state
// ----------------------------------------------------------------------------

#define PACK_OPEN_MAX_OPTIONS 8
#define PACK_ARCANA_MAX_TARGETS 2

enum GamePackOpenStates
{
    PACK_OPEN_INTRO,
    PACK_OPEN_PICKING,
    PACK_OPEN_EXIT,
    PACK_OPEN_MAX
};

static PackInfo _current_pack;
static PackOption _pack_options[PACK_OPEN_MAX_OPTIONS];
static JokerObject* _pack_planet_option_objects[PACK_OPEN_MAX_OPTIONS];
static JokerObject* _pack_tarot_option_objects[PACK_OPEN_MAX_OPTIONS];
static CardObject* _pack_card_option_objects[PACK_OPEN_MAX_OPTIONS];
static CardObject* _pack_target_objects[MAX_HAND_SIZE];
static bool _pack_target_selected[MAX_HAND_SIZE];
static int _pack_options_count = 0;
static int _pack_picks_remaining = 0;
static int _pack_selection_idx = 0;
static bool _pack_skip_selected = false;
static int _pack_target_selection_idx = 0;
static int _pack_target_count = 0;
static int _pack_target_options_count = 0;
static bool _pack_arcana_target_row_selected = false;

// Random source used by the pure pick helper, wired to the game's random()
// in non-test builds.
static int s_pack_random(void)
{
    int r = (int)random();
    return r < 0 ? -r : r;
}

static const char* s_pack_standard_rank_display_name(u8 rank)
{
    static const char* rank_names[] = {
        "2",
        "3",
        "4",
        "5",
        "6",
        "7",
        "8",
        "9",
        "10",
        "Jack",
        "Queen",
        "King",
        "Ace",
    };

    return rank < NUM_ELEM_IN_ARR(rank_names) ? rank_names[rank] : "?";
}

static const char* s_pack_standard_suit_display_name(u8 suit)
{
    static const char* suit_names[] = {
        "Diamonds",
        "Clubs",
        "Hearts",
        "Spades",
    };

    return suit < NUM_ELEM_IN_ARR(suit_names) ? suit_names[suit] : "?";
}

static const char* s_pack_standard_enhancement_display_name(CardEnhancement enhancement)
{
    switch (enhancement)
    {
        case CARD_ENHANCEMENT_BONUS:
            return "Bonus Card";
        case CARD_ENHANCEMENT_MULT:
            return "Mult Card";
        case CARD_ENHANCEMENT_WILD:
            return "Wild Card";
        case CARD_ENHANCEMENT_GLASS:
            return "Glass Card";
        case CARD_ENHANCEMENT_STEEL:
            return "Steel Card";
        case CARD_ENHANCEMENT_STONE:
            return "Stone Card";
        case CARD_ENHANCEMENT_GOLD:
            return "Gold Card";
        case CARD_ENHANCEMENT_LUCKY:
            return "Lucky Card";
        case CARD_ENHANCEMENT_NONE:
        default:
            return "";
    }
}

static const char* s_pack_standard_edition_display_name(CardEdition edition)
{
    switch (edition)
    {
        case CARD_EDITION_FOIL:
            return "Foil";
        case CARD_EDITION_HOLOGRAPHIC:
            return "Holographic";
        case CARD_EDITION_POLYCHROME:
            return "Polychrome";
        case CARD_EDITION_NONE:
        default:
            return "";
    }
}

static const char* s_pack_standard_seal_display_name(CardSeal seal)
{
    switch (seal)
    {
        case CARD_SEAL_GOLD:
            return "Gold Seal";
        case CARD_SEAL_RED:
            return "Red Seal";
        case CARD_SEAL_BLUE:
            return "Blue Seal";
        case CARD_SEAL_PURPLE:
            return "Purple Seal";
        case CARD_SEAL_NONE:
        default:
            return "";
    }
}

static void s_pack_clear_text(void);
static void s_pack_refresh_ui(void);
static void s_pack_draw_standard_options_text(void);

// Hide all currently-shop-resident sprites so they do not bleed into the
// pack-open view, and unhide them on exit. This is intentionally minimal
// (no animations) to keep first-pass scope small.
static void s_pack_set_shop_sprites_hidden(bool hidden)
{
    ListItr itr = list_itr_create(&_shop_items_list);
    ShopItem* shop_item;
    while ((shop_item = list_itr_next(&itr)))
    {
        if (shop_item == NULL || shop_item->joker_object == NULL)
            continue;
        Sprite* sprite = sprite_object_get_sprite(shop_item->joker_object->sprite_object);
        if (sprite == NULL)
            continue;
        if (hidden)
        {
            obj_hide(sprite->obj);
        }
        else
        {
            obj_unhide(sprite->obj, 0);
        }
    }
}

static void s_pack_clear_options(void)
{
    for (int i = 0; i < _pack_options_count; i++)
    {
        PackOption* opt = &_pack_options[i];
        if (opt->type == PACK_OPTION_JOKER && opt->joker != NULL)
        {
            // Returning the joker ID to availability so the bitset reflects
            // ownership. Caller decides whether the option was picked or
            // skipped before invoking this.
            set_shop_joker_avail(opt->joker->joker->id, true);
            joker_object_destroy(&opt->joker);
        }
        if (_pack_planet_option_objects[i] != NULL)
        {
            joker_object_destroy(&_pack_planet_option_objects[i]);
        }
        if (_pack_tarot_option_objects[i] != NULL)
        {
            joker_object_destroy(&_pack_tarot_option_objects[i]);
        }
        if (_pack_card_option_objects[i] != NULL)
        {
            Card* generated_card = _pack_card_option_objects[i]->card;
            card_object_destroy(&_pack_card_option_objects[i]);
            if (generated_card != NULL)
            {
                card_destroy(&generated_card);
            }
        }
        opt->type = PACK_OPTION_NONE;
        opt->joker = NULL;
        _pack_planet_option_objects[i] = NULL;
        _pack_tarot_option_objects[i] = NULL;
        _pack_card_option_objects[i] = NULL;
    }
    _pack_options_count = 0;
    s_pack_clear_text();
}

static void s_pack_destroy_target_objects(void)
{
    for (int i = 0; i < _pack_target_options_count; i++)
    {
        if (_pack_target_objects[i] != NULL)
        {
            card_object_destroy(&_pack_target_objects[i]);
        }
        _pack_target_selected[i] = false;
    }

    _pack_target_options_count = 0;
    _pack_target_count = 0;
    _pack_target_selection_idx = 0;
}

static void s_pack_clear_text(void)
{
    tte_erase_rect_wrapper(SHOP_PRICES_TEXT_RECT);
    tte_erase_rect_wrapper(PACK_OPEN_TEXT_CLEAR_RECT);
    tte_erase_rect_wrapper(PACK_OPEN_OPTION_TEXT_RECT);
    tte_erase_rect_wrapper(PACK_OPEN_SKIP_CURSOR_RECT);
}

static bool s_pack_option_is_pickable(int option_idx)
{
    if (option_idx < 0 || option_idx >= _pack_options_count)
        return false;

    PackOption* opt = &_pack_options[option_idx];
    switch (opt->type)
    {
        case PACK_OPTION_JOKER:
            return opt->joker != NULL;
        case PACK_OPTION_PLANET:
        case PACK_OPTION_TAROT:
            return true;
        case PACK_OPTION_PLAYING_CARD:
            return _pack_card_option_objects[option_idx] != NULL &&
                   _pack_card_option_objects[option_idx]->card != NULL;
        default:
            return false;
    }
}

static void s_pack_clamp_selection_to_pickable(void)
{
    if (_pack_options_count <= 0)
        return;

    if (_pack_selection_idx < 0)
        _pack_selection_idx = 0;
    if (_pack_selection_idx >= _pack_options_count)
        _pack_selection_idx = _pack_options_count - 1;

    if (s_pack_option_is_pickable(_pack_selection_idx))
        return;

    for (int i = 0; i < _pack_options_count; i++)
    {
        if (s_pack_option_is_pickable(i))
        {
            _pack_selection_idx = i;
            return;
        }
    }
}

static SpriteObject* s_pack_get_option_sprite_object(int option_idx)
{
    PackOption* opt = &_pack_options[option_idx];
    if (opt->type == PACK_OPTION_JOKER && opt->joker != NULL)
    {
        return opt->joker->sprite_object;
    }
    if (opt->type == PACK_OPTION_PLANET && _pack_planet_option_objects[option_idx] != NULL)
    {
        return _pack_planet_option_objects[option_idx]->sprite_object;
    }
    if (opt->type == PACK_OPTION_TAROT && _pack_tarot_option_objects[option_idx] != NULL)
    {
        return _pack_tarot_option_objects[option_idx]->sprite_object;
    }
    if (opt->type == PACK_OPTION_PLAYING_CARD && _pack_card_option_objects[option_idx] != NULL)
    {
        return _pack_card_option_objects[option_idx]->sprite_object;
    }

    return NULL;
}

// Position option sprites in a horizontal row centered around mid-screen.
static void s_pack_layout_option_sprites(void)
{
    const int area_left = 72;
    const int area_width = SCREEN_WIDTH - area_left;
    int spacing = CARD_SPRITE_SIZE + 24;
    if (_pack_options_count > 1)
    {
        int max_spacing = (area_width - CARD_SPRITE_SIZE) / (_pack_options_count - 1);
        if (spacing > max_spacing)
        {
            spacing = max_spacing;
        }
    }

    int total_width =
        CARD_SPRITE_SIZE + ((_pack_options_count > 1) ? spacing * (_pack_options_count - 1) : 0);
    int start_x = area_left + (area_width - total_width) / 2;
    int row_y = (_current_pack.type == PACK_ARCANA) ? 56 : 80;

    for (int i = 0; i < _pack_options_count; i++)
    {
        SpriteObject* so = s_pack_get_option_sprite_object(i);
        if (so == NULL)
            continue;
        so->x = int2fx(start_x + i * spacing);
        so->y = int2fx(row_y);
        so->tx = so->x;
        so->ty = so->y;
        sprite_position(sprite_object_get_sprite(so), fx2int(so->x), fx2int(so->y));
        sprite_object_set_focus(so, false);
    }
}

static void s_pack_update_focus(void)
{
    for (int i = 0; i < _pack_options_count; i++)
    {
        SpriteObject* so = s_pack_get_option_sprite_object(i);
        if (so == NULL)
            continue;
        bool focused = !_pack_skip_selected && i == _pack_selection_idx;
        if (_current_pack.type == PACK_ARCANA)
        {
            focused = focused && !_pack_arcana_target_row_selected;
        }
        sprite_object_set_focus(so, focused);
    }
}

static void s_pack_draw_skip_cursor(void)
{
    tte_erase_rect_wrapper(PACK_OPEN_SKIP_CURSOR_RECT);
    pal_bg_mem[PACK_OPEN_SKIP_BTN_HIGHLIGHT_PID] =
        _pack_skip_selected ? BTN_HIGHLIGHT_COLOR
                            : background_open_packPal[PACK_OPEN_SKIP_BTN_HIGHLIGHT_PID];
}

static void s_pack_draw_planet_options_text(void)
{
    tte_erase_rect_wrapper(PACK_OPEN_TEXT_CLEAR_RECT);
    tte_erase_rect_wrapper(PACK_OPEN_OPTION_TEXT_RECT);

    const char* selected_planet_name = "Planet";
    const char* selected_hand_name = "Hand";
    if (_pack_selection_idx >= 0 && _pack_selection_idx < _pack_options_count)
    {
        PackOption* selected_opt = &_pack_options[_pack_selection_idx];
        if (selected_opt->type == PACK_OPTION_PLANET)
        {
            PlanetType planet = selected_opt->planet;
            enum HandType hand_type = planet_get_hand_type(planet);
            const char* planet_name = planet_get_display_name(planet);
            const char* hand_name = hand_level_get_display_name(hand_type);
            selected_planet_name = planet_name ? planet_name : selected_planet_name;
            selected_hand_name = hand_name ? hand_name : selected_hand_name;
        }
    }

    char pack_line[32];
    char selected_line[32];
    snprintf(
        pack_line,
        sizeof(pack_line),
        "%s Pick %d",
        pack_get_display_name(_current_pack.type, _current_pack.size),
        _pack_picks_remaining
    );
    snprintf(
        selected_line,
        sizeof(selected_line),
        "%s - %s",
        selected_planet_name,
        selected_hand_name
    );

    Rect pack_line_rect = PACK_OPEN_TITLE_TEXT_RECT;
    Rect selected_line_rect = PACK_OPEN_DETAIL_TEXT_RECT;
    update_text_rect_to_center_str(&pack_line_rect, pack_line, SCREEN_LEFT);
    update_text_rect_to_center_str(&selected_line_rect, selected_line, SCREEN_LEFT);

    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%s",
        pack_line_rect.left,
        pack_line_rect.top,
        TTE_WHITE_PB,
        pack_line
    );
    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%s",
        selected_line_rect.left,
        selected_line_rect.top,
        TTE_WHITE_PB,
        selected_line
    );
}

static void s_pack_draw_tarot_options_text(void)
{
    tte_erase_rect_wrapper(PACK_OPEN_TEXT_CLEAR_RECT);
    tte_erase_rect_wrapper(PACK_OPEN_OPTION_TEXT_RECT);

    const char* selected_tarot_name = "Tarot";
    const char* effect_desc = "";
    if (_pack_selection_idx >= 0 && _pack_selection_idx < _pack_options_count)
    {
        PackOption* selected_opt = &_pack_options[_pack_selection_idx];
        if (selected_opt->type == PACK_OPTION_TAROT)
        {
            selected_tarot_name = tarot_get_display_name(selected_opt->tarot);
            effect_desc = tarot_get_effect_description(selected_opt->tarot);
        }
    }

    char pack_line[32];
    snprintf(
        pack_line,
        sizeof(pack_line),
        "%s Pick %d",
        pack_get_display_name(_current_pack.type, _current_pack.size),
        _pack_picks_remaining
    );

    Rect pack_line_rect = PACK_OPEN_TITLE_TEXT_RECT;
    Rect name_rect = PACK_OPEN_DETAIL_TEXT_RECT;
    Rect effect_rect = PACK_OPEN_EFFECT_TEXT_RECT;
    update_text_rect_to_center_str(&pack_line_rect, pack_line, SCREEN_LEFT);
    update_text_rect_to_center_str(&name_rect, selected_tarot_name, SCREEN_LEFT);
    update_text_rect_to_center_str(&effect_rect, effect_desc, SCREEN_LEFT);
    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%s",
        pack_line_rect.left,
        pack_line_rect.top,
        TTE_WHITE_PB,
        pack_line
    );
    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%s",
        name_rect.left,
        name_rect.top,
        TTE_WHITE_PB,
        selected_tarot_name
    );
    if (effect_desc[0] != '\0')
    {
        tte_printf(
            "#{P:%d,%d; cx:0x%X000}%s",
            effect_rect.left,
            effect_rect.top,
            TTE_WHITE_PB,
            effect_desc
        );
    }
}

static void s_pack_draw_standard_options_text(void)
{
    tte_erase_rect_wrapper(PACK_OPEN_TEXT_CLEAR_RECT);
    tte_erase_rect_wrapper(PACK_OPEN_OPTION_TEXT_RECT);

    const char* selected_rank = "Card";
    const char* selected_suit = "";
    const char* selected_modifier = "";
    if (_pack_selection_idx >= 0 && _pack_selection_idx < _pack_options_count)
    {
        CardObject* selected_card_object = _pack_card_option_objects[_pack_selection_idx];
        if (selected_card_object != NULL && selected_card_object->card != NULL)
        {
            Card* selected_card = selected_card_object->card;
            selected_rank = s_pack_standard_rank_display_name(selected_card->rank);
            selected_suit = s_pack_standard_suit_display_name(selected_card->suit);
            if (selected_card->enhancement != CARD_ENHANCEMENT_NONE)
            {
                selected_modifier =
                    s_pack_standard_enhancement_display_name(
                        (CardEnhancement)selected_card->enhancement
                    );
            }
            else if (selected_card->edition != CARD_EDITION_NONE)
            {
                selected_modifier =
                    s_pack_standard_edition_display_name((CardEdition)selected_card->edition);
            }
            else if (selected_card->seal != CARD_SEAL_NONE)
            {
                selected_modifier = s_pack_standard_seal_display_name((CardSeal)selected_card->seal);
            }
        }
    }

    char pack_line[32];
    char selected_line[32];
    snprintf(
        pack_line,
        sizeof(pack_line),
        "%s Pick %d",
        pack_get_display_name(_current_pack.type, _current_pack.size),
        _pack_picks_remaining
    );
    snprintf(selected_line, sizeof(selected_line), "%s of %s", selected_rank, selected_suit);

    Rect pack_line_rect = PACK_OPEN_TITLE_TEXT_RECT;
    Rect selected_line_rect = PACK_OPEN_DETAIL_TEXT_RECT;
    Rect modifier_line_rect = PACK_OPEN_EFFECT_TEXT_RECT;
    update_text_rect_to_center_str(&pack_line_rect, pack_line, SCREEN_LEFT);
    update_text_rect_to_center_str(&selected_line_rect, selected_line, SCREEN_LEFT);
    update_text_rect_to_center_str(&modifier_line_rect, selected_modifier, SCREEN_LEFT);

    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%s",
        pack_line_rect.left,
        pack_line_rect.top,
        TTE_WHITE_PB,
        pack_line
    );
    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%s",
        selected_line_rect.left,
        selected_line_rect.top,
        TTE_WHITE_PB,
        selected_line
    );
    if (selected_modifier[0] != '\0')
    {
        tte_printf(
            "#{P:%d,%d; cx:0x%X000}%s",
            modifier_line_rect.left,
            modifier_line_rect.top,
            TTE_WHITE_PB,
            selected_modifier
        );
    }
}

static void s_pack_clear_target_selection(void)
{
    for (int i = 0; i < MAX_HAND_SIZE; i++)
    {
        _pack_target_selected[i] = false;
    }

    for (int i = 0; i < _pack_target_options_count; i++)
    {
        if (_pack_target_objects[i] != NULL)
        {
            card_object_set_selected(_pack_target_objects[i], false);
            sprite_object_set_focus(_pack_target_objects[i]->sprite_object, false);
        }
    }
    _pack_target_count = 0;
}

static bool s_pack_add_target_card(Card* card)
{
    if (card == NULL || _pack_target_options_count >= MAX_HAND_SIZE)
        return false;

    CardObject* card_object = card_object_new(card);
    if (card_object == NULL)
        return false;

    int target_idx = _pack_target_options_count++;
    _pack_target_objects[target_idx] = card_object;
    return true;
}

static void s_pack_set_target_card_sprites(void)
{
    for (int i = 0; i < _pack_target_options_count; i++)
    {
        if (_pack_target_objects[i] == NULL)
            continue;

        // Visually left-to-right target cards overlap like the normal hand:
        // leftmost cards use later object slots so they sit behind cards to
        // their right.
        int layer = _pack_target_options_count - 1 - i;
        card_object_set_sprite(_pack_target_objects[i], layer);
    }
}

static bool s_pack_target_card_is_after(CardObject* lhs, CardObject* rhs)
{
    if (lhs == NULL || lhs->card == NULL)
        return false;
    if (rhs == NULL || rhs->card == NULL)
        return true;

    if (lhs->card->rank != rhs->card->rank)
        return lhs->card->rank < rhs->card->rank;
    return lhs->card->suit < rhs->card->suit;
}

static void s_pack_sort_target_cards_by_rank(void)
{
    for (int i = 1; i < _pack_target_options_count; i++)
    {
        CardObject* current = _pack_target_objects[i];
        int j = i - 1;
        while (j >= 0 && s_pack_target_card_is_after(_pack_target_objects[j], current))
        {
            _pack_target_objects[j + 1] = _pack_target_objects[j];
            j--;
        }
        _pack_target_objects[j + 1] = current;
    }
}

static int s_pack_create_tarot_target_objects(void)
{
    s_pack_destroy_target_objects();

    Card* candidates[MAX_DECK_SIZE];
    int candidate_count = 0;

    for (int i = 0; i <= deck_top && candidate_count < MAX_DECK_SIZE; i++)
    {
        candidates[candidate_count++] = deck[i];
    }

    for (int i = 0; i <= discard_top && candidate_count < MAX_DECK_SIZE; i++)
    {
        candidates[candidate_count++] = discard_pile[i];
    }

    for (int i = 0; i <= hand_top && candidate_count < MAX_DECK_SIZE; i++)
    {
        if (hand[i] != NULL)
        {
            candidates[candidate_count++] = hand[i]->card;
        }
    }

    while (_pack_target_options_count < hand_size && candidate_count > 0)
    {
        int candidate_idx = s_pack_random() % candidate_count;
        s_pack_add_target_card(candidates[candidate_idx]);
        candidates[candidate_idx] = candidates[candidate_count - 1];
        candidate_count--;
    }

    s_pack_sort_target_cards_by_rank();
    s_pack_set_target_card_sprites();
    return _pack_target_options_count;
}

static void s_pack_update_target_card_layout(void)
{
    if (_pack_target_options_count <= 0)
        return;

    int selected_idx = _pack_target_selection_idx;
    for (int i = 0; i < _pack_target_options_count; i++)
    {
        CardObject* card_object = _pack_target_objects[i];
        if (card_object == NULL)
            continue;

        FIXED hand_x = int2fx(HAND_START_POS.x) +
                       (int2fx(i) - int2fx(_pack_target_options_count - 1) / 2) *
                           HAND_SPACING_LUT[_pack_target_options_count - 1];
        FIXED hand_y = int2fx(104);
        bool focused = _pack_arcana_target_row_selected && !_pack_skip_selected &&
                       (i == selected_idx);

        if (_pack_target_selected[i])
        {
            hand_y -= int2fx(focused ? CARD_FOCUSED_SEL_Y : CARD_UNFOCUSED_SEL_Y);
        }
        else if (focused)
        {
            hand_y -= int2fx(CARD_FOCUSED_UNSEL_Y);
        }

        card_object->sprite_object->tx = hand_x;
        card_object->sprite_object->ty = hand_y;
        card_object_update(card_object);
    }
}

static void s_pack_snap_target_card_layout(void)
{
    for (int i = 0; i < _pack_target_options_count; i++)
    {
        CardObject* card_object = _pack_target_objects[i];
        if (card_object == NULL)
            continue;
        SpriteObject* so = card_object->sprite_object;
        so->x = so->tx;
        so->y = so->ty;
        so->vx = 0;
        so->vy = 0;
        if (so->sprite != NULL)
        {
            sprite_position(so->sprite, fx2int(so->x), fx2int(so->y));
        }
    }
}

static bool s_pack_discard_has_room(void)
{
    return discard_top < MAX_DECK_SIZE - 1;
}

static bool s_pack_pick_standard_card(int option_idx)
{
    if (option_idx < 0 || option_idx >= _pack_options_count || !s_pack_discard_has_room())
    {
        return false;
    }

    CardObject* card_object = _pack_card_option_objects[option_idx];
    if (card_object == NULL || card_object->card == NULL)
    {
        return false;
    }

    Card* picked_card = card_object->card;
    // Transfer ownership to the run's discard pile so the card joins the
    // existing discard-to-deck shuffle path. Detaching prevents pack cleanup
    // from destroying the persistent card through this temporary view.
    card_object->card = NULL;
    card_object_destroy(&_pack_card_option_objects[option_idx]);
    discard_push(picked_card);
    _pack_options[option_idx].type = PACK_OPTION_NONE;

    if (_pack_picks_remaining > 0)
    {
        _pack_picks_remaining--;
    }
    return true;
}

static void s_pack_apply_tarot(TarotType tarot)
{
    if (!tarot_validate_target_count(tarot, _pack_target_count))
        return;

    CardEnhancement enhancement = tarot_get_target_enhancement(tarot);
    for (int i = 0; i < _pack_target_options_count; i++)
    {
        if (_pack_target_objects[i] != NULL && _pack_target_selected[i])
        {
            card_set_enhancement(_pack_target_objects[i]->card, enhancement);
        }
    }

    PackOption* opt = &_pack_options[_pack_selection_idx];
    if (opt->type == PACK_OPTION_TAROT && opt->tarot == tarot)
    {
        if (_pack_tarot_option_objects[_pack_selection_idx] != NULL)
        {
            joker_object_destroy(&_pack_tarot_option_objects[_pack_selection_idx]);
        }
        opt->type = PACK_OPTION_NONE;
    }

    if (_pack_picks_remaining > 0)
        _pack_picks_remaining--;

    s_pack_clear_target_selection();

    if (_pack_picks_remaining == 0)
    {
        state_info[GAME_STATE_PACK_OPEN].substate = PACK_OPEN_EXIT;
    }
    else
    {
        s_pack_clamp_selection_to_pickable();
        _pack_arcana_target_row_selected = _pack_target_options_count > 0;
        state_info[GAME_STATE_PACK_OPEN].substate = PACK_OPEN_PICKING;
        s_pack_refresh_ui();
    }
}

static void s_pack_refresh_ui(void)
{
    s_pack_clamp_selection_to_pickable();
    s_pack_update_focus();
    s_pack_draw_skip_cursor();
    if (_current_pack.type == PACK_CELESTIAL)
    {
        s_pack_draw_planet_options_text();
    }
    else if (_current_pack.type == PACK_ARCANA)
    {
        s_pack_draw_tarot_options_text();
        s_pack_update_target_card_layout();
    }
    else if (_current_pack.type == PACK_STANDARD)
    {
        s_pack_draw_standard_options_text();
    }
}

static void game_pack_open_on_init(GameVariables* vars)
{
    s_pack_clear_text();
    change_background(BG_PACK_OPEN);

    // Hide the shop's existing item sprites while the pack is open.
    s_pack_set_shop_sprites_hidden(true);
    s_pack_clear_text();

    _pack_options_count = 0;
    _pack_selection_idx = 0;
    _pack_skip_selected = false;
    _pack_picks_remaining = _current_pack.picks_allowed;
    _pack_target_selection_idx = 0;
    _pack_target_count = 0;
    _pack_target_options_count = 0;
    _pack_arcana_target_row_selected = false;
    memset(_pack_target_selected, 0, sizeof(_pack_target_selected));
    memset(_pack_target_objects, 0, sizeof(_pack_target_objects));
    memset(_pack_planet_option_objects, 0, sizeof(_pack_planet_option_objects));
    memset(_pack_tarot_option_objects, 0, sizeof(_pack_tarot_option_objects));
    memset(_pack_card_option_objects, 0, sizeof(_pack_card_option_objects));

    int n = _current_pack.options_count;
    if (n > PACK_OPEN_MAX_OPTIONS)
        n = PACK_OPEN_MAX_OPTIONS;

    if (_current_pack.type == PACK_CELESTIAL)
    {
        PlanetType picked_planets[PACK_OPEN_MAX_OPTIONS] = {0};
        int picked = pack_pick_distinct_planets(n, picked_planets, s_pack_random);
        for (int i = 0; i < picked; i++)
        {
            PackOption* opt = &_pack_options[_pack_options_count++];
            opt->type = PACK_OPTION_PLANET;
            opt->planet = picked_planets[i];
            _pack_planet_option_objects[_pack_options_count - 1] =
                joker_object_new_planet_card(picked_planets[i]);
        }
    }
    else if (_current_pack.type == PACK_ARCANA)
    {
        TarotType picked_tarots[PACK_OPEN_MAX_OPTIONS] = {0};
        int picked = pack_pick_distinct_tarots(n, picked_tarots, s_pack_random);
        for (int i = 0; i < picked; i++)
        {
            PackOption* opt = &_pack_options[_pack_options_count++];
            opt->type = PACK_OPTION_TAROT;
            opt->tarot = picked_tarots[i];
            _pack_tarot_option_objects[_pack_options_count - 1] =
                joker_object_new_tarot_card(picked_tarots[i]);
        }
        if (s_pack_create_tarot_target_objects() > 0)
        {
            _pack_arcana_target_row_selected = true;
        }
    }
    else if (_current_pack.type == PACK_STANDARD)
    {
        PackStandardCard picked_cards[PACK_OPEN_MAX_OPTIONS] = {0};
        int picked = pack_generate_standard_card_options(n, picked_cards, s_pack_random);
        for (int i = 0; i < picked; i++)
        {
            Card* card = card_new(picked_cards[i].suit, picked_cards[i].rank);
            if (card == NULL)
            {
                continue;
            }
            card_set_enhancement(card, picked_cards[i].enhancement);
            card_set_edition(card, picked_cards[i].edition);
            card_set_seal(card, picked_cards[i].seal);

            CardObject* card_object = card_object_new(card);
            if (card_object == NULL)
            {
                card_destroy(&card);
                continue;
            }

            PackOption* opt = &_pack_options[_pack_options_count++];
            opt->type = PACK_OPTION_PLAYING_CARD;
            _pack_card_option_objects[_pack_options_count - 1] = card_object;
        }

        for (int i = 0; i < _pack_options_count; i++)
        {
            if (_pack_card_option_objects[i] != NULL)
            {
                card_object_set_sprite(_pack_card_option_objects[i], _pack_options_count - 1 - i);
            }
        }
    }
    else
    {
        // Generate option_count distinct jokers. The preview joker that lived in
        // the bought pack area has already been freed before transitioning here,
        // so its ID is back in the availability bitset and may be drawn again.
        int picked_ids[PACK_OPEN_MAX_OPTIONS] = {0};
        int picked = pack_pick_distinct_joker_ids(
            &_avail_jokers_bitset,
            (int)get_joker_registry_size(),
            n,
            picked_ids,
            s_pack_random
        );

        for (int i = 0; i < picked; i++)
        {
            int joker_id = picked_ids[i];
            // Mark unavailable while owned by the pack, mirroring shop behavior.
            set_shop_joker_avail(joker_id, false);
            PackOption* opt = &_pack_options[_pack_options_count++];
            opt->type = PACK_OPTION_JOKER;
            opt->joker = joker_object_new(joker_new(joker_id));
        }
    }

    s_pack_layout_option_sprites();
    s_pack_update_target_card_layout();
    s_pack_snap_target_card_layout();
    s_pack_refresh_ui();

    state_info[GAME_STATE_PACK_OPEN].substate = PACK_OPEN_PICKING;
}

static void game_pack_open_on_update(GameVariables* vars)
{
    int substate = state_info[GAME_STATE_PACK_OPEN].substate;

    // Animate option sprites regardless of substate.
    for (int i = 0; i < _pack_options_count; i++)
    {
        PackOption* opt = &_pack_options[i];
        if (opt->type == PACK_OPTION_JOKER && opt->joker != NULL)
        {
            joker_object_update(opt->joker);
        }
        else if (opt->type == PACK_OPTION_PLANET && _pack_planet_option_objects[i] != NULL)
        {
            joker_object_update(_pack_planet_option_objects[i]);
        }
        else if (opt->type == PACK_OPTION_TAROT && _pack_tarot_option_objects[i] != NULL)
        {
            joker_object_update(_pack_tarot_option_objects[i]);
        }
        else if (opt->type == PACK_OPTION_PLAYING_CARD && _pack_card_option_objects[i] != NULL)
        {
            card_object_update(_pack_card_option_objects[i]);
        }
    }
    if (_current_pack.type == PACK_ARCANA)
    {
        s_pack_update_target_card_layout();
    }

    if (substate == PACK_OPEN_PICKING)
    {
        if (_pack_options_count == 0)
        {
            // Nothing to pick; just exit.
            state_info[GAME_STATE_PACK_OPEN].substate = PACK_OPEN_EXIT;
            return;
        }

        if (_current_pack.type == PACK_ARCANA)
        {
            if (key_hit(KEY_UP))
            {
                if (_pack_arcana_target_row_selected)
                {
                    _pack_arcana_target_row_selected = false;
                }
                else if (_pack_skip_selected)
                {
                    _pack_skip_selected = false;
                }
                s_pack_refresh_ui();
                play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
            }
            else if (key_hit(KEY_DOWN))
            {
                if (!_pack_skip_selected && !_pack_arcana_target_row_selected &&
                    _pack_target_options_count > 0)
                {
                    _pack_arcana_target_row_selected = true;
                }
                else if (!_pack_skip_selected)
                {
                    _pack_skip_selected = true;
                }
                s_pack_refresh_ui();
                play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
            }
            else if (!_pack_skip_selected && _pack_arcana_target_row_selected &&
                     key_hit(KEY_LEFT) && _pack_target_selection_idx > 0)
            {
                _pack_target_selection_idx--;
                s_pack_update_target_card_layout();
                s_pack_refresh_ui();
                play_sfx(SFX_CARD_FOCUS, MM_BASE_PITCH_RATE, SFX_DEFAULT_VOLUME);
            }
            else if (!_pack_skip_selected && _pack_arcana_target_row_selected &&
                     key_hit(KEY_RIGHT) &&
                     _pack_target_selection_idx < _pack_target_options_count - 1)
            {
                _pack_target_selection_idx++;
                s_pack_update_target_card_layout();
                s_pack_refresh_ui();
                play_sfx(SFX_CARD_FOCUS, MM_BASE_PITCH_RATE, SFX_DEFAULT_VOLUME);
            }
            else if (!_pack_skip_selected && !_pack_arcana_target_row_selected &&
                     key_hit(KEY_LEFT) && _pack_selection_idx > 0)
            {
                do
                {
                    _pack_selection_idx--;
                } while (_pack_selection_idx > 0 && !s_pack_option_is_pickable(_pack_selection_idx));
                s_pack_refresh_ui();
                play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
            }
            else if (!_pack_skip_selected && !_pack_arcana_target_row_selected &&
                     key_hit(KEY_RIGHT) && _pack_selection_idx < _pack_options_count - 1)
            {
                do
                {
                    _pack_selection_idx++;
                } while (_pack_selection_idx < _pack_options_count - 1 &&
                         !s_pack_option_is_pickable(_pack_selection_idx));
                s_pack_refresh_ui();
                play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
            }
            else if (key_hit(SELECT_CARD))
            {
                if (_pack_skip_selected)
                {
                    play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
                    state_info[GAME_STATE_PACK_OPEN].substate = PACK_OPEN_EXIT;
                    return;
                }

                if (_pack_arcana_target_row_selected &&
                    _pack_target_objects[_pack_target_selection_idx] != NULL)
                {
                    if (_pack_target_selected[_pack_target_selection_idx])
                    {
                        _pack_target_selected[_pack_target_selection_idx] = false;
                        card_object_set_selected(
                            _pack_target_objects[_pack_target_selection_idx],
                            false
                        );
                        _pack_target_count--;
                        play_sfx(SFX_CARD_DESELECT, MM_BASE_PITCH_RATE, SFX_DEFAULT_VOLUME);
                    }
                    else if (_pack_target_count < PACK_ARCANA_MAX_TARGETS)
                    {
                        _pack_target_selected[_pack_target_selection_idx] = true;
                        card_object_set_selected(
                            _pack_target_objects[_pack_target_selection_idx],
                            true
                        );
                        _pack_target_count++;
                        play_sfx(SFX_CARD_SELECT, MM_BASE_PITCH_RATE, SFX_DEFAULT_VOLUME);
                    }
                    s_pack_update_target_card_layout();
                    s_pack_refresh_ui();
                }
                else
                {
                    PackOption* opt = &_pack_options[_pack_selection_idx];
                    if (opt->type == PACK_OPTION_TAROT &&
                        tarot_validate_target_count(opt->tarot, _pack_target_count))
                    {
                        play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
                        s_pack_apply_tarot(opt->tarot);
                    }
                }
            }
            else if (key_hit(DESELECT_CARDS) || key_hit(KEY_SELECT))
            {
                play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
                state_info[GAME_STATE_PACK_OPEN].substate = PACK_OPEN_EXIT;
            }

            return;
        }

        if (key_hit(KEY_DOWN) && !_pack_skip_selected)
        {
            _pack_skip_selected = true;
            s_pack_refresh_ui();
            play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
        }
        else if (key_hit(KEY_UP) && _pack_skip_selected)
        {
            _pack_skip_selected = false;
            s_pack_refresh_ui();
            play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
        }
        else if (!_pack_skip_selected && key_hit(KEY_LEFT) && _pack_selection_idx > 0)
        {
            do
            {
                _pack_selection_idx--;
            } while (_pack_selection_idx > 0 && !s_pack_option_is_pickable(_pack_selection_idx));
            s_pack_refresh_ui();
            play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
        }
        else if (!_pack_skip_selected && key_hit(KEY_RIGHT) && _pack_selection_idx < _pack_options_count - 1)
        {
            do
            {
                _pack_selection_idx++;
            } while (_pack_selection_idx < _pack_options_count - 1 &&
                     !s_pack_option_is_pickable(_pack_selection_idx));
            s_pack_refresh_ui();
            play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
        }
        else if (key_hit(SELECT_CARD))
        {
            if (_pack_skip_selected)
            {
                play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
                state_info[GAME_STATE_PACK_OPEN].substate = PACK_OPEN_EXIT;
                return;
            }

            // Pick highlighted option.
            PackOption* opt = &_pack_options[_pack_selection_idx];
            if (opt->type == PACK_OPTION_JOKER && opt->joker != NULL)
            {
                if (list_get_len(&_owned_jokers_list) < MAX_JOKERS_HELD_SIZE)
                {
                    JokerObject* picked_joker = opt->joker;
                    // Transfer ownership: the joker stays unavailable
                    // (mirrors game_shop_buy_joker minus the price).
                    erase_price_under_sprite_object(picked_joker->sprite_object);
                    add_to_held_jokers(picked_joker);
                    opt->joker = NULL;
                    opt->type = PACK_OPTION_NONE;
                    if (_pack_picks_remaining > 0)
                        _pack_picks_remaining--;
                }
                else
                {
                    // TODO: Show "no room" feedback. For now treat as a
                    // forced-skip path and exit.
                    _pack_picks_remaining = 0;
                }
            }
            else if (opt->type == PACK_OPTION_PLANET)
            {
                if (hand_level_upgrade_for_planet(opt->planet))
                {
                    if (_pack_planet_option_objects[_pack_selection_idx] != NULL)
                    {
                        joker_object_destroy(&_pack_planet_option_objects[_pack_selection_idx]);
                    }
                    opt->type = PACK_OPTION_NONE;
                    if (_pack_picks_remaining > 0)
                        _pack_picks_remaining--;
                }
            }
            else if (opt->type == PACK_OPTION_PLAYING_CARD)
            {
                if (!s_pack_pick_standard_card(_pack_selection_idx))
                {
                    // No room in the run-card capacity; exit and let normal
                    // cleanup destroy the unclaimed generated options.
                    _pack_picks_remaining = 0;
                }
            }
            if (_pack_picks_remaining == 0)
            {
                state_info[GAME_STATE_PACK_OPEN].substate = PACK_OPEN_EXIT;
            }
            else if (_pack_selection_idx >= _pack_options_count)
            {
                _pack_selection_idx = _pack_options_count - 1;
                s_pack_refresh_ui();
            }
            else
            {
                s_pack_refresh_ui();
            }
        }
        else if (key_hit(DESELECT_CARDS) || key_hit(KEY_SELECT))
        {
            // Skip the rest of the pack.
            play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
            state_info[GAME_STATE_PACK_OPEN].substate = PACK_OPEN_EXIT;
        }
    }
    else if (substate == PACK_OPEN_EXIT)
    {
        state_info[GAME_STATE_PACK_OPEN].substate = PACK_OPEN_MAX;
    }

    if (state_info[GAME_STATE_PACK_OPEN].substate == PACK_OPEN_MAX)
    {
        // Return to shop. Restore shop substate so the shop resumes input
        // handling instead of replaying its intro.
        _shop_paused_for_pack = false;
        game_change_state(GAME_STATE_SHOP);
        state_info[GAME_STATE_SHOP].substate = _shop_paused_substate;
        timer = _shop_paused_timer;
        game_shop_restore_after_pack_return();
        game_shop_reseed_selection_after_pack_return();
    }
}

static void game_pack_open_on_exit(GameVariables* vars)
{
    s_pack_destroy_target_objects();

    // Destroy any remaining option jokers and return their IDs to the
    // availability bitset. The picked option (if any) was already detached
    // from _pack_options during PACK_OPEN_PICKING.
    s_pack_clear_options();

    // Make shop sprites visible again for the return trip.
    s_pack_set_shop_sprites_hidden(false);
    tte_erase_rect_wrapper(PACK_OPEN_SKIP_CURSOR_RECT);
}

// Trigger a transition from the shop to the pack-open state for the given
// pack area. The pack's preview joker is destroyed here (returning its ID
// to availability) so the pack-open state can freely roll fresh jokers.
static void game_shop_open_pack(int shop_pack_idx)
{
    ShopItem* shop_item = (ShopItem*)list_get_at_idx(&_shop_items_list, shop_pack_idx);
    if (shop_item == NULL || shop_item->type != SHOP_ITEM_PACK)
    {
        return;
    }

    money -= shop_item->price;
    display_money();

    _current_pack.type = shop_item->pack_type;
    _current_pack.size = shop_item->pack_size;
    const PackInfo* info = pack_get_info(shop_item->pack_type, shop_item->pack_size);
    if (info != NULL)
    {
        _current_pack = *info;
    }

    // Destroy preview joker and return its ID to availability before opening
    // the pack so it can be drawn fresh. Celestial pack previews have no
    // backing joker (joker == NULL) so there is nothing to return.
    if (shop_item->joker_object != NULL &&
        shop_item->joker_object->joker != NULL)
    {
        set_shop_joker_avail(shop_item->joker_object->joker->id, true);
    }
    erase_pack_price_under_sprite_object(shop_item_get_sprite_object(shop_item));
    shop_item->sold = true;
    list_remove_at_idx(&_shop_items_list, shop_pack_idx);
    shop_item_destroy(&shop_item);

    // Save shop substate/timer so we resume cleanly on return.
    _shop_paused_substate = state_info[GAME_STATE_SHOP].substate;
    _shop_paused_timer = timer;
    _shop_removed_pack_item_idx = shop_pack_idx;
    _shop_paused_for_pack = true;

    game_change_state(GAME_STATE_PACK_OPEN);
}

static void game_blind_select_on_init(GameVariables* vars)
{
    change_background(BG_BLIND_SELECT);
    selection_x = s_current_blind_token();
    selection_y = 0;

    play_sfx(SFX_POP, MM_BASE_PITCH_RATE, SFX_DEFAULT_VOLUME);
}

static void game_blind_select_on_update(GameVariables* vars)
{
    if (state_info[game_state].substate == BLIND_SELECT_MAX)
    {
        game_change_state(GAME_STATE_PLAYING);
        return;
    }

    int substate = state_info[game_state].substate;
    blind_select_state_actions[substate]();
}

static inline void game_blind_select_erase_blind_reqs_and_rewards()
{
    for (enum BlindTokens curr_blind = SMALL_BLIND; curr_blind < NUM_BLINDS_PER_ANTE; curr_blind++)
    {
        Rect blind_req_and_reward_rect = SINGLE_BLIND_SEL_REQ_SCORE_RECT;

        // To account for both raised blind and reward
        blind_req_and_reward_rect.top -= TILE_SIZE;
        blind_req_and_reward_rect.bottom += TILE_SIZE;

        // To account for overflow
        blind_req_and_reward_rect.right += TILE_SIZE;

        blind_req_and_reward_rect.left +=
            curr_blind * rect_width(&SINGLE_BLIND_SELECT_RECT) * TILE_SIZE;
        blind_req_and_reward_rect.right +=
            curr_blind * rect_width(&SINGLE_BLIND_SELECT_RECT) * TILE_SIZE;

        tte_erase_rect_wrapper(blind_req_and_reward_rect);
    }
}

static enum BlindType get_blind_type_from_token(enum BlindTokens blind)
{
    enum BlindType blind_type;
    switch (blind)
    {
        case SMALL_BLIND:
            blind_type = BLIND_TYPE_SMALL;
            break;
        case BIG_BLIND:
            blind_type = BLIND_TYPE_BIG;
            break;
        default:
            blind_type = next_boss_blind;
            break;
    }
    return blind_type;
}

static Rect game_blind_select_get_req_score_rect(enum BlindTokens blind)
{
    Rect blind_req_score_rect = SINGLE_BLIND_SEL_REQ_SCORE_RECT;

    blind_req_score_rect.left += blind * rect_width(&SINGLE_BLIND_SELECT_RECT) * TILE_SIZE;
    blind_req_score_rect.right += blind * rect_width(&SINGLE_BLIND_SELECT_RECT) * TILE_SIZE;

    if (blinds_states[blind] == BLIND_STATE_CURRENT)
    {
        // Current blind is raised
        blind_req_score_rect.top -= TILE_SIZE;
        blind_req_score_rect.bottom -= TILE_SIZE;
    }

    return blind_req_score_rect;
}

static inline void game_blind_select_print_blind_req(enum BlindTokens blind)
{
    Rect blind_req_score_rect = game_blind_select_get_req_score_rect(blind);

    u32 blind_req = blind_get_requirement(get_blind_type_from_token(blind), ante);

    char blind_req_str_buff[UINT_MAX_DIGITS + 1];
    truncate_uint_to_suffixed_str(
        blind_req,
        rect_width(&blind_req_score_rect) / TTE_CHAR_SIZE,
        blind_req_str_buff
    );

    update_text_rect_to_right_align_str(&blind_req_score_rect, blind_req_str_buff, OVERFLOW_RIGHT);

    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%s",
        blind_req_score_rect.left,
        blind_req_score_rect.top,
        TTE_RED_PB,
        blind_req_str_buff
    );
}

static inline void game_blind_select_print_blind_reward(enum BlindTokens blind)
{
    int blind_reward = blind_get_reward(get_blind_type_from_token(blind));
    Rect blind_reward_rect = game_blind_select_get_req_score_rect(blind);

    // The reward is right below the score.
    blind_reward_rect.top += TILE_SIZE;
    blind_reward_rect.bottom += TILE_SIZE;

    char blind_reward_str_buff[UINT_MAX_DIGITS + 2]; // +2 for null terminator and "$"
    snprintf(blind_reward_str_buff, sizeof(blind_reward_str_buff), "$%d", blind_reward);

    update_text_rect_to_right_align_str(&blind_reward_rect, blind_reward_str_buff, OVERFLOW_RIGHT);

    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%s",
        blind_reward_rect.left,
        blind_reward_rect.top,
        TTE_YELLOW_PB,
        blind_reward_str_buff
    );
}

static void game_blind_select_print_blinds_reqs_and_rewards(void)
{
    for (enum BlindTokens curr_blind = 0; curr_blind < NUM_BLINDS_PER_ANTE; curr_blind++)
    {
        game_blind_select_print_blind_req(curr_blind);
        game_blind_select_print_blind_reward(curr_blind);
    }
}

static void game_blind_select_start_anim_seq()
{
    main_bg_se_copy_rect_1_tile_vert(POP_MENU_ANIM_RECT, SCREEN_UP);

    for (int i = 0; i < NUM_BLINDS_PER_ANTE; i++)
    {
        sprite_position(
            blind_select_tokens[i],
            blind_select_tokens[i]->pos.x,
            blind_select_tokens[i]->pos.y - TILE_SIZE
        );
    }

    if (timer == TM_END_ANIM_SEQ)
    {
        game_blind_select_print_blinds_reqs_and_rewards();
        s_tag_previews_show_all();
        state_info[game_state].substate = BLIND_SELECT;
        timer = TM_ZERO; // Reset the timer
    }
}

static void game_blind_select_handle_input()
{
    if (key_hit(PEEK_DECK) && !key_is_down(KEY_SELECT))
    {
        game_pause_menu_open();
        return;
    }

    if (timer == TM_BLIND_SELECT_START && current_blind > BLIND_TYPE_BIG)
    {
        selection_y = 0;
    }

    // Blind select input logic
    if (key_hit(KEY_LEFT) && selection_x > SMALL_BLIND)
    {
        selection_x--;
        if (!s_blind_select_focused_blind_can_skip())
        {
            selection_y = 0;
        }
    }
    else if (key_hit(KEY_RIGHT) && selection_x < BOSS_BLIND)
    {
        selection_x++;
        if (!s_blind_select_focused_blind_can_skip())
        {
            selection_y = 0;
        }
    }
    else if (key_hit(KEY_UP))
    {
        selection_y = 0;
    }
    else if (key_hit(KEY_DOWN) && s_blind_select_focused_blind_can_skip())
    {
        selection_y = 1;
    }
    else if (key_hit(SELECT_CARD))
    {
        if (selection_y == 0 && s_blind_select_focused_blind_is_current()) // Blind selected
        {
            game_blind_select_erase_blind_reqs_and_rewards();
            s_blind_focus_cursor_erase();
            s_blind_tag_banner_erase();
            s_boss_blind_info_erase();
            play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
            state_info[game_state].substate = BLIND_SELECTED_ANIM_SEQ;
            timer = TM_ZERO;
            ++round;
            display_round();
            game_apply_current_blind_round_limits();
            score_all_jokers_for_event(JOKER_EVENT_ON_BLIND_SELECTED);
        }
        else if (selection_y == 1 && s_blind_select_focused_blind_can_skip())
        {
            game_blind_select_erase_blind_reqs_and_rewards();
            s_blind_focus_cursor_erase();
            s_blind_tag_banner_erase();
            s_boss_blind_info_erase();
            play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);

            // Apply the pre-rolled tag for the skipped blind. Money tags are
            // realized immediately; shop-time tags (Coupon) queue onto
            // _pending_tags and fire when the next shop creates items.
            int slot = s_current_blind_tag_slot();
            if (slot >= 0 && _blind_tags[slot] < TAG_MAX)
            {
                s_apply_tag_on_skip(_blind_tags[slot]);
            }

            increment_blind(BLIND_STATE_SKIPPED);

            selection_x = s_current_blind_token();
            selection_y = 0; // Reset selection to first option

            background = UNDEFINED; // Force refresh of the background
            change_background(BG_BLIND_SELECT);

            // TODO: Create a generic vertical move by any number of tiles to avoid for loops?
            for (int i = 0; i < 12; i++)
            {
                main_bg_se_copy_rect_1_tile_vert(POP_MENU_ANIM_RECT, SCREEN_UP);
            }

            for (int i = 0; i < NUM_BLINDS_PER_ANTE; i++)
            {
                sprite_position(
                    blind_select_tokens[i],
                    blind_select_tokens[i]->pos.x,
                    blind_select_tokens[i]->pos.y - (TILE_SIZE * 12)
                );
            }

            game_blind_select_print_blinds_reqs_and_rewards();
            s_tag_previews_show_all();

            timer = TM_ZERO;
        }
    }

    if (selection_y == 0)
    {
        if (s_blind_select_focused_blind_is_current())
        {
            memset16(&pal_bg_mem[BLIND_SELECT_BTN_SELECTED_BORDER_PID], 0xFFFF, 1);
        }
        else
        {
            memcpy16(
                &pal_bg_mem[BLIND_SELECT_BTN_SELECTED_BORDER_PID],
                &pal_bg_mem[BLIND_SELECT_BTN_PID],
                1
            );
        }
        memcpy16(
            &pal_bg_mem[BLIND_SKIP_BTN_SELECTED_BORDER_PID],
            &pal_bg_mem[BLIND_SKIP_BTN_PID],
            1
        );
    }
    else
    {
        memcpy16(
            &pal_bg_mem[BLIND_SELECT_BTN_SELECTED_BORDER_PID],
            &pal_bg_mem[BLIND_SELECT_BTN_PID],
            1
        );
        if (s_blind_select_focused_blind_can_skip())
        {
            memset16(&pal_bg_mem[BLIND_SKIP_BTN_SELECTED_BORDER_PID], 0xFFFF, 1);
        }
        else
        {
            memcpy16(
                &pal_bg_mem[BLIND_SKIP_BTN_SELECTED_BORDER_PID],
                &pal_bg_mem[BLIND_SKIP_BTN_PID],
                1
            );
        }
    }
    s_blind_select_info_update_for_selection();
    s_blind_focus_cursor_refresh();
}

static void game_blind_select_selected_anim_seq()
{
    if (timer < 15)
    {
        Rect blinds_rect = POP_MENU_ANIM_RECT;
        blinds_rect.top -= 1; // Because of the raised blind
        main_bg_se_move_rect_1_tile_vert(blinds_rect, SCREEN_DOWN);

        for (int i = 0; i < NUM_BLINDS_PER_ANTE; i++)
        {
            sprite_position(
                blind_select_tokens[i],
                blind_select_tokens[i]->pos.x,
                blind_select_tokens[i]->pos.y + TILE_SIZE
            );
        }
    }
    else if (timer >= MENU_POP_OUT_ANIM_FRAMES)
    {
        for (int i = 0; i < NUM_BLINDS_PER_ANTE; i++)
        {
            obj_hide(blind_select_tokens[i]->obj);
        }

        state_info[game_state].substate = DISPLAY_BLIND_PANEL; // Reset the state
        timer = TM_ZERO;                                       // Reset the timer
    }
}

static void game_blind_select_display_blind_panel()
{
    if (timer >= TM_DISP_BLIND_PANEL_FINISH)
    {
        state_info[game_state].substate = BLIND_SELECT_MAX;
        return;
    }

    // Switches to the selecting background and clears the blind panel area
    if (timer == TM_DISP_BLIND_PANEL_START)
    {
        change_background(BG_CARD_SELECTING);

        main_bg_se_clear_rect(ROUND_END_MENU_RECT);

        // Need to clear the top left panel as a side effect of change_background()
        main_bg_se_copy_expand_3w_row(TOP_LEFT_PANEL_ANIM_RECT, TOP_LEFT_PANEL_EMPTY_3W_ROW_POS);

        reset_top_left_panel_bottom_row();
    }

    // Shift the blind panel down onto screen
    for (int y = 0; y < timer; y++)
    {
        int y_from = 26 + y - timer;
        int y_to = 0 + y;

        Rect from = {0, y_from, 8, y_from};
        BG_POINT to = {0, y_to};

        main_bg_se_copy_rect(from, to);
    }
}

static void game_blind_select_on_exit(GameVariables* vars)
{
    selection_y = 0;
    background = UNDEFINED;
    s_blind_focus_cursor_erase();
    s_blind_tag_banner_erase();
    s_boss_blind_info_erase();
    s_blind_select_info_clear();
    s_tag_sprite_destroy_all();
}

static inline void game_start(enum GameState first_state, bool deal_enhanced_opening_hand)
{
    set_seed(rng_seed);
    // set_seed(9); // 9 is a full house
    debug_deal_enhanced_opening_hand = deal_enhanced_opening_hand;

    affine_background_change_background(AFFINE_BG_GAME);
    tte_erase_rect_wrapper(MAIN_MENU_TEST_OPTIONS_RECT);

    // Normally I would just cache these and hide/unhide but I didn't feel like dealing with
    // defining a layer for it
    if (main_menu_ace != NULL)
    {
        card_destroy(&main_menu_ace->card);
        card_object_destroy(&main_menu_ace);
    }

    hands = max_hands;
    discards = max_discards;
    money = (first_state == GAME_STATE_SHOP) ? TEST_SHOP_STARTING_MONEY : STARTING_MONEY;

    // Fill the deck with all the cards. Later on this can be replaced with a more dynamic system
    // that allows for different decks and card types.
    for (int suit = 0; suit < NUM_SUITS; suit++)
    {
        for (int rank = 0; rank < NUM_RANKS; rank++)
        {
            Card* card = card_new(suit, rank);
            deck_push(card);
        }
    }

    change_background(BG_BLIND_SELECT);

    display_deck_size(false);

    display_round();      // Set the round display
    display_score(score); // Set the score display

    display_chips(); // Set the chips display
    display_mult();  // Set the multiplier display

    display_hands(hands);       // Hand
    display_discards(discards); // Discard

    display_money(); // Set the money display

    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%d#{cx:0x%X000}/%d",
        ANTE_TEXT_RECT.left,
        ANTE_TEXT_RECT.top,
        TTE_YELLOW_PB,
        ante,
        TTE_WHITE_PB,
        MAX_ANTE
    ); // Ante

    game_change_state(first_state);
}

static void game_main_menu_on_update(GameVariables* vars)
{
    change_background(BG_MAIN_MENU);

    card_object_update(main_menu_ace);
    main_menu_ace->sprite_object->trotation = lu_sin((timer << 8) / 2) / 3;
    main_menu_ace->sprite_object->rotation = main_menu_ace->sprite_object->trotation;

    // Seed randomization
    rng_seed++;
    // If the keys have changed, make it more pseudo-random
    if (key_curr_state() != key_prev_state())
    {
        rng_seed *= 2;
    }

    if (key_hit(KEY_LEFT) || key_hit(KEY_UP))
    {
        if (selection_x > 0)
        {
            selection_x--;
        }
    }
    else if (key_hit(KEY_RIGHT) || key_hit(KEY_DOWN))
    {
        if (selection_x < MAIN_MENU_IMPLEMENTED_BUTTONS - 1)
        {
            selection_x++;
        }
    }

    game_main_menu_draw_test_options();

    if (selection_x == MAIN_MENU_PLAY_BTN_IDX)
    {
        memset16(&pal_bg_mem[MAIN_MENU_PLAY_BUTTON_OUTLINE_PID], BTN_HIGHLIGHT_COLOR, 1);

        if (key_hit(SELECT_CARD))
        {
            play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
            game_start(GAME_STATE_BLIND_SELECT, false);
        }
    }
    else if (selection_x == MAIN_MENU_TEST_ENHANCED_HAND_IDX)
    {
        memcpy16(
            &pal_bg_mem[MAIN_MENU_PLAY_BUTTON_OUTLINE_PID],
            &pal_bg_mem[MAIN_MENU_PLAY_BUTTON_MAIN_COLOR_PID],
            1
        );

        if (key_hit(SELECT_CARD))
        {
            play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
            game_start(GAME_STATE_BLIND_SELECT, true);
        }
    }
    else if (selection_x == MAIN_MENU_TEST_SHOP_BTN_IDX)
    {
        memcpy16(
            &pal_bg_mem[MAIN_MENU_PLAY_BUTTON_OUTLINE_PID],
            &pal_bg_mem[MAIN_MENU_PLAY_BUTTON_MAIN_COLOR_PID],
            1
        );

        if (key_hit(SELECT_CARD))
        {
            play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
            game_start(GAME_STATE_SHOP, false);
        }
    }
    else
    {
        memcpy16(
            &pal_bg_mem[MAIN_MENU_PLAY_BUTTON_OUTLINE_PID],
            &pal_bg_mem[MAIN_MENU_PLAY_BUTTON_MAIN_COLOR_PID],
            1
        );
    }
}

static void game_over_anim_frame(void)
{
    main_bg_se_move_rect_1_tile_vert(GAME_OVER_ANIM_RECT, SCREEN_UP);
}

static inline void game_over_process_user_input()
{
    if (key_hit(SELECT_CARD))
    {
        play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
        game_change_state(GAME_STATE_BLIND_SELECT);
    }
}

static void game_lose_on_update(GameVariables* vars)
{
    if (timer < GAME_OVER_ANIM_FRAMES)
    {
        game_over_anim_frame();
    }
    else if (timer == GAME_OVER_ANIM_FRAMES)
    {
        tte_printf(
            "#{P:%d,%d; cx:0x%X000}GAME OVER",
            GAME_LOSE_MSG_TEXT_RECT.left,
            GAME_LOSE_MSG_TEXT_RECT.top,
            TTE_RED_PB
        );
    }

    game_over_process_user_input();
}

// This function isn't set in stone. This is just a placeholder
// allowing the player to restart the game. Thought it would be nice to have
// util we decide what we want to do after a game over.
static void game_over_on_exit(GameVariables* vars)
{
    game_run_reset_cleanup();

    display_round();
    display_score(score);
    display_chips();
    display_mult();
    display_hands(hands);
    display_discards(discards);
    display_money();
    // Ante
    tte_printf(
        "#{P:%d,%d; cx:0x%X000}%d#{cx:0x%X000}/%d",
        ANTE_TEXT_RECT.left,
        ANTE_TEXT_RECT.top,
        TTE_YELLOW_PB,
        ante,
        TTE_WHITE_PB,
        MAX_ANTE
    );

    affine_background_load_palette(affine_background_gfxPal);
}

static void game_win_on_update(GameVariables* vars)
{
    if (timer < GAME_OVER_ANIM_FRAMES)
    {
        game_over_anim_frame();
    }
    else if (timer == GAME_OVER_ANIM_FRAMES)
    {
        tte_printf(
            "#{P:%d,%d; cx:0x%X000}YOU WIN",
            GAME_WIN_MSG_TEXT_RECT.left,
            GAME_WIN_MSG_TEXT_RECT.top,
            TTE_BLUE_PB
        );
    }

    game_over_process_user_input();
}
