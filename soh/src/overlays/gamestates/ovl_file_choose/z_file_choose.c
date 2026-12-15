#include "soh/Enhancements/SkulltulaShuffleRules.h"
#include "soh/Enhancements/randomizer/LocalWorldWalletRules.h"
#include "soh/Enhancements/MoDebugMode.h"
#include "file_choose.h"

#include <string.h>
#include <stdio.h>

#include "textures/title_static/title_static.h"
#include "textures/parameter_static/parameter_static.h"
#include <textures/icon_item_static/icon_item_static.h>
#include <textures/icon_item_24_static/icon_item_24_static.h>
#include <textures/icon_item_dungeon_static/icon_item_dungeon_static.h>
#include <textures/parameter_static/parameter_static.h>
#include "textures/message_static/message_static.h"
#include "soh/frame_interpolation.h"
#include <soh/GameVersions.h>
#include "objects/object_mag/object_mag.h"
#include "objects/gameplay_keep/gameplay_keep.h"
#include "soh_assets.h"
#include "soh/Enhancements/boss-rush/BossRush.h"
#include "soh/Enhancements/FileSelectEnhancements.h"
#include "soh/Enhancements/randomizer/LocalWorldShuffle.h"
#include "soh/Enhancements/NewGameConfig.h"
#include "soh/Enhancements/game-interactor/GameInteractor_Hooks.h"
#include <assert.h>
#include "z64save.h"
#include "variables.h"
#include "soh/SaveManager.h"
#include "soh/OTRGlobals.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/ShipUtils.h"
#include <libultraship/bridge/consolevariablebridge.h>
#include <libultraship/bridge/resourcebridge.h>

#define MIN_QUEST (ResourceMgr_GameHasOriginal() ? QUEST_NORMAL : QUEST_MASTER)

static const ALIGN_ASSET(2) char sLocalItemShuffleSubtitleTex[] =
    "__OTR__objects/object_mag/gTitleLocalItemShuffleSubtitleTex";
static const ALIGN_ASSET(2) char sLocalItemShuffleSubtitleStandardTex[] =
    "__OTR__objects/object_mag/gTitleLocalItemShuffleSubtitleStandardTex";
#define MAX_QUEST QUEST_GREGFORCE

// #region SOH [Enhancement] - Hide Quest Modes
// Step from quest in the given direction (1 or -1) to the next visible quest, wrapping around at the ends
static s8 NextVisibleQuest(s8 quest, s8 dir) {
    // Try each quest at most once, so this can't loop forever if every quest is hidden
    for (int32_t tries = MAX_QUEST - MIN_QUEST + 1; tries > 0; --tries) {
        quest += dir;
        if (quest > MAX_QUEST) {
            quest = MIN_QUEST;
        } else if (quest < MIN_QUEST) {
            quest = MAX_QUEST;
        }
        if (!SohFileSelect_IsQuestHidden(quest)) {
            break;
        }
    }

    return quest;
}
// #endregion

void Sram_InitDebugSave(void);
void Sram_InitBossRushSave();

void FileChoose_DrawTextureI8(GraphicsContext* gfxCtx, const void* texture, s16 texWidth, s16 texHeight, s16 rectLeft,
                              s16 rectTop, s16 rectWidth, s16 rectHeight, s16 dsdx, s16 dtdy) {
    OPEN_DISPS(gfxCtx);
    gDPLoadTextureBlock(POLY_OPA_DISP++, texture, G_IM_FMT_I, G_IM_SIZ_8b, texWidth, texHeight, 0,
                        G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                        G_TX_NOLOD);

    gSPTextureRectangle(POLY_OPA_DISP++, rectLeft << 2, rectTop << 2, (rectLeft + rectWidth) << 2,
                        (rectTop + rectHeight) << 2, G_TX_RENDERTILE, 0, 0, dsdx, dtdy);

    CLOSE_DISPS(gfxCtx);
}

void FileChoose_DrawImageRGBA32(GraphicsContext* gfxCtx, s16 centerX, s16 centerY, const char* source, u32 width,
                                u32 height) {
    u8* curTexture;
    s32 textureCount;
    u32 rectLeft;
    u32 rectTop;
    u32 textureHeight;
    s32 remainingSize;
    s32 textureSize;
    s32 pad;
    s32 i;

    OPEN_DISPS(gfxCtx);

    rectLeft = centerX - (width / 2);
    rectTop = centerY - (height / 2);

    gDPSetTileCustom(POLY_OPA_DISP++, G_IM_FMT_RGBA, G_IM_SIZ_32b, width, height, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                     G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);

    gDPSetTextureImage(POLY_OPA_DISP++, G_IM_FMT_RGBA, G_IM_SIZ_32b, width, source);

    gDPLoadSync(POLY_OPA_DISP++);
    gDPLoadTile(POLY_OPA_DISP++, G_TX_LOADTILE, 0, 0, (width - 1) << 2, (height - 1) << 2);

    gSPTextureRectangle(POLY_OPA_DISP++, rectLeft << 2, rectTop << 2, (rectLeft + (s32)width) << 2,
                        (rectTop + height) << 2, G_TX_RENDERTILE, 0, 0, 1 << 10, 1 << 10);
    CLOSE_DISPS(gfxCtx);
}

// Match the active texture mode while preserving the artwork's aspect ratio and alpha.
static void FileChoose_DrawLocalShuffleSubtitle(GraphicsContext* gfxCtx, u8 alpha) {
    const char* logo = ResourceMgr_GameHasOriginal() ? gTitleZeldaShieldLogoTex : gTitleZeldaShieldLogoMQTex;
    // Alternate assets can remain enabled with Reloaded disabled. Match the
    // resolved logo texture rather than the global alternate-assets preference.
    const u16 logoWidth = ResourceGetTexWidthByName(logo);
    const bool hdLogo = logoWidth > 160 && logoWidth != (u16)-1;
    const char* texture = hdLogo ? sLocalItemShuffleSubtitleTex : sLocalItemShuffleSubtitleStandardTex;
    OPEN_DISPS(gfxCtx);
    Gfx_SetupDL_39Opa(gfxCtx);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, alpha);
    gDPSetTileCustom(POLY_OPA_DISP++, G_IM_FMT_RGBA, G_IM_SIZ_32b, 128, 32, 0,
                     G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    gDPSetTextureImage(POLY_OPA_DISP++, G_IM_FMT_RGBA, G_IM_SIZ_32b, 128, texture);
    gDPLoadSync(POLY_OPA_DISP++);
    gDPLoadTile(POLY_OPA_DISP++, G_TX_LOADTILE, 0, 0, 127 << 2, 31 << 2);
    gSPTextureRectangle(POLY_OPA_DISP++, 118 << 2, 158 << 2, 246 << 2, 201 << 2,
                        G_TX_RENDERTILE, 0, 0, 1 << 10, (32 << 10) / 43);
    CLOSE_DISPS(gfxCtx);
}

void FileChoose_DrawTextRec(GraphicsContext* gfxCtx, s32 r, s32 g, s32 b, s32 a, f32 x, f32 y, f32 z, s32 s, s32 t,
                            f32 dx, f32 dy) {
    f32 unk;
    s32 ulx, uly, lrx, lry;
    f32 w, h;
    s32 dsdx, dtdy;

    OPEN_DISPS(gfxCtx);
    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, r, g, b, a);

    w = 8.0f * z;
    h = 12.0f * z;
    unk = (1.0f / z) * 1024;
    dsdx = unk * dx;
    dtdy = dy * unk;

    ulx = (x - w) * 4.0f;
    uly = (y - h) * 4.0f;
    lrx = (x + w) * 4.0f;
    lry = (y + h) * 4.0f;
    gSPTextureRectangle(POLY_OPA_DISP++, ulx, uly, lrx, lry, G_TX_RENDERTILE, s, t, dsdx, dtdy);
    CLOSE_DISPS(gfxCtx);
}

static s16 sUnused = 106;

static s16 sScreenFillAlpha = 255;

static Gfx sScreenFillSetupDL[] = {
    gsDPPipeSync(),
    gsSPClearGeometryMode(G_ZBUFFER | G_SHADE | G_CULL_BOTH | G_FOG | G_LIGHTING | G_TEXTURE_GEN |
                          G_TEXTURE_GEN_LINEAR | G_LOD | G_SHADING_SMOOTH),
    gsDPSetOtherMode(G_AD_DISABLE | G_CD_MAGICSQ | G_CK_NONE | G_TC_FILT | G_TF_BILERP | G_TT_NONE | G_TL_TILE |
                         G_TD_CLAMP | G_TP_NONE | G_CYC_1CYCLE | G_PM_1PRIMITIVE,
                     G_AC_NONE | G_ZS_PIXEL | G_RM_CLD_SURF | G_RM_CLD_SURF2),
    gsDPSetCombineMode(G_CC_PRIMITIVE, G_CC_PRIMITIVE),
    gsSPEndDisplayList(),
};

static s16 sFileInfoBoxPartWidths[] = { 36, 36, 36, 36, 24 };

s16 sWindowContentColors[2][3] = {
    { 100, 150, 255 }, // blue
    { 100, 100, 100 }, // gray
};

static int FileChoose_IsSaveCompatible(const SaveFileMetaInfo* restrict meta) {
    bool valid = !meta->configBlocked;
    if (meta->requiresMasterQuest) {
        valid = valid && ResourceMgr_GameHasMasterQuest();
    }
    if (meta->requiresOriginal) {
        valid = valid && ResourceMgr_GameHasOriginal();
    }
    return valid;
}

void FileChoose_SetView(FileChooseContext* this, f32 eyeX, f32 eyeY, f32 eyeZ) {
    Vec3f eye;
    Vec3f lookAt;
    Vec3f up;

    lookAt.x = lookAt.y = lookAt.z = 0.0f;
    up.x = up.z = 0.0f;

    eye.x = eyeX;
    eye.y = eyeY;
    eye.z = eyeZ;

    up.y = 1.0f;

    func_800AA358(&this->view, &eye, &lookAt, &up);
    func_800AAA50(&this->view, 0x7F);
}

Gfx* FileChoose_QuadTextureIA8(Gfx* gfx, void* texture, s16 width, s16 height, s16 point) {
    gDPLoadTextureBlock(gfx++, texture, G_IM_FMT_IA, G_IM_SIZ_8b, width, height, 0, G_TX_NOMIRROR | G_TX_WRAP,
                        G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);

    gSP1Quadrangle(gfx++, point, point + 2, point + 3, point + 1, 0);

    return gfx;
}

void FileChoose_InitModeUpdate(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    if (this->menuMode == FS_MENU_MODE_INIT) {
        this->menuMode = FS_MENU_MODE_CONFIG;
        this->configMode = CM_FADE_IN_START;
        this->nextTitleLabel = FS_TITLE_OPEN_FILE;
    }
}

void FileChoose_InitModeDraw(GameState* thisx) {
}

/**
 * Fade in the menu window and title label.
 * If a file is occupied fade in the name, name box, and connector.
 * Fade in the copy erase and options button according to the window alpha.
 */
void FileChoose_FadeInMenuElements(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    s16 i;

    this->titleAlpha[0] += VREG(1);
    this->windowAlpha += VREG(2);

    for (i = 0; i < 3; i++) {
        this->fileButtonAlpha[i] = this->windowAlpha;

        if (Save_GetSaveMetaInfo(i)->valid) {
            this->nameBoxAlpha[i] = this->nameAlpha[i] = this->windowAlpha;
            this->connectorAlpha[i] += VREG(1);
            if (this->connectorAlpha[i] >= 255) {
                this->connectorAlpha[i] = 255;
            }
        }
    }

    this->actionButtonAlpha[FS_BTN_ACTION_COPY] = this->actionButtonAlpha[FS_BTN_ACTION_ERASE] =
        this->optionButtonAlpha = this->windowAlpha;
}

/**
 * Converts a numerical value to ones-tens-hundreds digits
 */
void FileChoose_SplitNumber(u16 value, s16* hundreds, s16* tens, s16* ones) {
    *hundreds = 0;
    *tens = 0;
    *ones = value;

    while (true) {
        if ((*ones - 100) < 0) {
            break;
        }
        (*hundreds)++;
        *ones -= 100;
    }

    while (true) {
        if ((*ones - 10) < 0) {
            break;
        }
        (*tens)++;
        *ones -= 10;
    }
}

/**
 * Reduce the alpha of the black screen fill to create a fade in effect.
 * Additionally, slide the window from the right to the center of the screen.
 * Update function for `CM_FADE_IN_START`
 */
void FileChoose_StartFadeIn(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    FileChoose_FadeInMenuElements(&this->state);
    sScreenFillAlpha -= 40;
    this->windowPosX -= 20;

    if (this->windowPosX <= -94) {
        this->windowPosX = -94;
        this->configMode = CM_FADE_IN_END;
        sScreenFillAlpha = 0;
    }
}

/**
 * Finish fading in the remaining menu elements.
 * Fade in the controls text at the bottom of the screen.
 * Update function for `CM_FADE_IN_END`
 */
void FileChoose_FinishFadeIn(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    this->controlsAlpha += VREG(1);
    FileChoose_FadeInMenuElements(&this->state);

    if (this->titleAlpha[0] >= 255) {
        this->titleAlpha[0] = 255;
        this->controlsAlpha = 255;
        this->windowAlpha = 200;
        this->configMode = CM_MAIN_MENU;
        GameInteractor_ExecuteOnPresentFileSelect();
    }
}

void SpriteLoad(FileChooseContext* this, Sprite* sprite) {
    OPEN_DISPS(this->state.gfxCtx);

    /*
     * Due to macro expansion and the token-pasting operator (##), we cannot pass sprite->im_siz in directly.
     * Instead we must call gDPLoadTextureBlock with the raw IM_SIZ define name itself to properly expand the correct
     * defines internally.
     */

    if (sprite->im_siz == G_IM_SIZ_4b) {
        gDPLoadTextureBlock(POLY_OPA_DISP++, sprite->tex, sprite->im_fmt, G_IM_SIZ_32b, sprite->width, sprite->height,
                            0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                            G_TX_NOLOD, G_TX_NOLOD);
    } else if (sprite->im_siz == G_IM_SIZ_8b) {
        gDPLoadTextureBlock(POLY_OPA_DISP++, sprite->tex, sprite->im_fmt, G_IM_SIZ_8b, sprite->width, sprite->height, 0,
                            G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                            G_TX_NOLOD);
    } else if (sprite->im_siz == G_IM_SIZ_16b) {
        gDPLoadTextureBlock(POLY_OPA_DISP++, sprite->tex, sprite->im_fmt, G_IM_SIZ_16b, sprite->width, sprite->height,
                            0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                            G_TX_NOLOD, G_TX_NOLOD);
    } else {
        gDPLoadTextureBlock(POLY_OPA_DISP++, sprite->tex, sprite->im_fmt, G_IM_SIZ_32b, sprite->width, sprite->height,
                            0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                            G_TX_NOLOD, G_TX_NOLOD);
    }

    CLOSE_DISPS(this->state.gfxCtx);
}

void SpriteDraw(FileChooseContext* this, Sprite* sprite, int left, int top, int width, int height) {
    int width_factor = (1 << 10) * sprite->width / width;
    int height_factor = (1 << 10) * sprite->height / height;

    OPEN_DISPS(this->state.gfxCtx);

    gSPWideTextureRectangle(POLY_OPA_DISP++, left << 2, top << 2, (left + width) << 2, (top + height) << 2,
                            G_TX_RENDERTILE, 0, 0, width_factor, height_factor);

    CLOSE_DISPS(this->state.gfxCtx);
}

// Display order is independent of the saved enum values.
enum {
    SHUFFLE_CONFIG_ITEM_ROW,
    SHUFFLE_CONFIG_ENEMY_ROW,
    SHUFFLE_CONFIG_WORLD_ROW,
    SHUFFLE_CONFIG_SKULLTULA_ROW,
    SHUFFLE_CONFIG_SHOP_ROW,
    SHUFFLE_CONFIG_BANK_ROW,
    SHUFFLE_CONFIG_GREGFORCE_ROW,
    SHUFFLE_CONFIG_LAYOUT_ROW,
    SHUFFLE_CONFIG_ROW_COUNT,
    SHUFFLE_CONFIG_VISIBLE_ROWS = 7,
};

static const char* const sShuffleConfigLabels[SHUFFLE_CONFIG_ROW_COUNT] = {
    "Local Item Shuffle", "Local Enemy Shuffle", "Local World Shuffle", "Skulltula Shuffle",
    "Custom Shop Items", "Bank Hylia", "Gregforce Quest", "MQ Dungeon Layout",
};

static void FileChoose_DrawFrozenShuffleOptions(FileChooseContext* this, const SaveFileMetaInfo* meta, u8 alpha) {
    const NewGameConfigSaveData* config = &meta->shuffleConfig;
    const bool enabled[SHUFFLE_CONFIG_ROW_COUNT] = {
        config->itemShuffle || config->policy == NEW_GAME_CONFIG_LEGACY,
        config->enemyShuffle,
        config->worldShuffle,
        config->skulltulaRulesVersion,
        config->customShopItems,
        config->bankHylia,
        NewGameConfig_GregforceEnabled(config),
        meta->shuffleDungeonLayout != NEW_GAME_DUNGEON_ORIGINAL,
    };
    s16 y = 92;
    for (u8 row = 0; row < SHUFFLE_CONFIG_ROW_COUNT; ++row) {
        if (!enabled[row]) continue;
        const char* label = sShuffleConfigLabels[row];
        if (row == SHUFFLE_CONFIG_WORLD_ROW && config->worldShuffle == NEW_GAME_CONFIG_GLOBAL)
            label = "Global World Shuffle";
        if (row == SHUFFLE_CONFIG_LAYOUT_ROW && meta->shuffleDungeonLayout == NEW_GAME_DUNGEON_MIXED)
            label = "Mixed Dungeon Layout";
        Interface_DrawTextLine(this->state.gfxCtx, label, 228, y, 220, 220, 220, alpha, 0.65f, true);
        y += 14;
    }
}

void DrawSeedHashSprites(FileChooseContext* this) {
    OPEN_DISPS(this->state.gfxCtx);
    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);

    // Draw icons on the main menu, when a rando file is selected, and on name entry when quest selection is set to
    // rando
    if (this->configMode == CM_MAIN_MENU &&
        (this->selectMode != SM_CONFIRM_FILE || Save_GetSaveMetaInfo(this->selectedFileIndex)->randoSave == 1)) {

        if (this->fileInfoAlpha[this->selectedFileIndex] > 0 &&
            Save_GetSaveMetaInfo(this->selectedFileIndex)->randoSave) {
            // Use file info alpha to match fading
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0xFF, 0xFF, 0xFF, this->fileInfoAlpha[this->selectedFileIndex]);

            u16 xStart = 64;
            // Draw Seed Icons for specific file
            for (unsigned int i = 0; i < 5; i++) {
                SpriteLoad(this, GetSeedTexture(Save_GetSaveMetaInfo(this->selectedFileIndex)->seedHash[i]));
                SpriteDraw(this, GetSeedTexture(Save_GetSaveMetaInfo(this->selectedFileIndex)->seedHash[i]),
                           xStart + (40 * i), 10, 24, 24);
            }
        }
    }

    if (this->selectedFileIndex < 3 &&
        Save_GetSaveMetaInfo(this->selectedFileIndex)->gregforceSave &&
        this->configMode == CM_MAIN_MENU && this->fileInfoAlpha[this->selectedFileIndex] > 0) {
        Interface_DrawTextLine(this->state.gfxCtx, "Gregforce", 112, 12, 255, 220, 100,
                               this->fileInfoAlpha[this->selectedFileIndex], 1.0f, true);
    }
    if (this->selectedFileIndex < 3 && this->configMode == CM_MAIN_MENU &&
        Save_GetSaveMetaInfo(this->selectedFileIndex)->localWorldShuffle &&
        this->fileInfoAlpha[this->selectedFileIndex] > 0) {
        Interface_DrawTextLine(this->state.gfxCtx, "Shuffle Mode", 84, 12, 255, 255, 255,
                               this->fileInfoAlpha[this->selectedFileIndex], 0.8f, true);
        Interface_DrawTextLine(this->state.gfxCtx,
            LocalWorldShuffle_RatingName(Save_GetSaveMetaInfo(this->selectedFileIndex)->localWorldSeedRating),
            84, 26, 220, 220, 220, this->fileInfoAlpha[this->selectedFileIndex], 0.65f, true);
        const SaveFileMetaInfo* meta = Save_GetSaveMetaInfo(this->selectedFileIndex);
        if (this->menuMode == FS_MENU_MODE_SELECT && this->selectMode == SM_CONFIRM_FILE && meta->valid &&
            !meta->configBlocked) {
            FileChoose_DrawFrozenShuffleOptions(this, meta, this->fileInfoAlpha[this->selectedFileIndex]);
        }
    }

    // Draw Seed Icons for spoiler log:
    // 1. On Name Entry if a rando seed has been generated
    // 2. On Quest Menu if a spoiler has been dropped and the Randomizer quest option is currently hovered.
    if ((Randomizer_IsSeedGenerated() || Randomizer_IsSpoilerLoaded()) &&
        (((this->configMode == CM_NAME_ENTRY || this->configMode == CM_ROTATE_TO_NAME_ENTRY ||
           this->configMode == CM_NAME_ENTRY_TO_RANDOMIZER_SETTINGS_MENU || this->configMode == CM_START_NAME_ENTRY ||
           this->configMode == CM_START_RANDOMIZER_SETTINGS_MENU) ||
          this->configMode == CM_RANDOMIZER_SETTINGS_MENU) &&
         gSaveContext.ship.quest.id == QUEST_RANDOMIZER)) {

        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF);
        u16 xStart = 64;
        for (unsigned int i = 0; i < 5; i++) {
            SpriteLoad(this, GetSeedTexture(GetSeedIconIndex(i)));
            SpriteDraw(this, GetSeedTexture(GetSeedIconIndex(i)), xStart + (40 * i), 10, 24, 24);
        }
    }

    gDPPipeSync(POLY_OPA_DISP++);

    CLOSE_DISPS(this->state.gfxCtx);
}

u8 generating;
int retries = 0;
bool fileSelectSpoilerFileLoaded = false;

void FileChoose_UpdateRandomizer() {
    if (Randomizer_IsGenerating() && generating == 0) {
        generating = 1;
        Audio_PlaySequenceWithSeqPlayerIO(SEQ_PLAYER_BGM_MAIN, NA_BGM_HORSE, 0, 7, 1);
        return;
    } else if (!Randomizer_IsGenerating() && generating) {
        if (Randomizer_IsSeedGenerated()) {
            Audio_PlayFanfare(NA_BGM_HORSE_GOAL);
            retries = 0;
        } else {
            Sfx_PlaySfxCentered(NA_SE_SY_OCARINA_ERROR);
        }
        Audio_PlaySequenceWithSeqPlayerIO(SEQ_PLAYER_BGM_MAIN, NA_BGM_FILE_SELECT, 0, 7, 1);
        generating = 0;
        return;
    } else if (generating) {
        return;
    }

    if (!SpoilerFileExists(CVarGetString(CVAR_GENERAL("SpoilerLog"), "")) &&
        !CVarGetInteger(CVAR_RANDOMIZER_SETTING("DontGenerateSpoiler"), 0)) {
        CVarSetString(CVAR_GENERAL("SpoilerLog"), "");
        Randomizer_SetSpoilerLoaded(false);
    }

    if (CVarGetInteger(CVAR_GENERAL("RandomizerNewFileDropped"), 0) != 0 ||
        !(Randomizer_IsSeedGenerated() || Randomizer_IsSpoilerLoaded()) &&
            SpoilerFileExists(CVarGetString(CVAR_GENERAL("SpoilerLog"), "")) && !fileSelectSpoilerFileLoaded) {
        if (CVarGetInteger(CVAR_GENERAL("RandomizerNewFileDropped"), 0) != 0) {
            if (SpoilerFileExists(CVarGetString(CVAR_GENERAL("RandomizerDroppedFile"), ""))) {
                CVarSetString(CVAR_GENERAL("SpoilerLog"), CVarGetString(CVAR_GENERAL("RandomizerDroppedFile"), ""));
                Sfx_PlaySfxCentered(NA_SE_SY_CORRECT_CHIME);
            } else {
                Sfx_PlaySfxCentered(NA_SE_SY_ERROR);
            }
        }
        const char* fileLoc = CVarGetString(CVAR_GENERAL("SpoilerLog"), "");
        CVarSetInteger(CVAR_GENERAL("RandomizerNewFileDropped"), 0);
        CVarSetString(CVAR_GENERAL("RandomizerDroppedFile"), "");
        if (!Ship_IsCStringEmpty(fileLoc)) {
            Randomizer_ParseSpoiler(fileLoc);
            fileSelectSpoilerFileLoaded = true;
        }

        if (SpoilerFileExists(CVarGetString(CVAR_GENERAL("SpoilerLog"), "")) &&
            CVarGetInteger(CVAR_RANDOMIZER_SETTING("DontGenerateSpoiler"), 0)) {
            remove(fileLoc);
        }
    }
}

static s16 sLastFileChooseButtonIndex;

/**
 * Update the cursor and wait for the player to select a button to change menus accordingly.
 * If an empty file is selected, enter the name entry config mode.
 * If an occupied file is selected, enter the `Select` menu mode.
 * If copy, erase, or options is selected, set config mode accordingly.
 * Lastly, set any warning labels if appropriate.
 * Update function for `CM_MAIN_MENU`
 */
static void FileChoose_EndShuffleSession(FileChooseContext* this);

void FileChoose_UpdateMainMenu(GameState* thisx) {
    static u8 emptyName[] = { 0x3E, 0x3E, 0x3E, 0x3E, 0x3E, 0x3E, 0x3E, 0x3E };
    static u8 emptyNameNES[] = { 0xDF, 0xDF, 0xDF, 0xDF, 0xDF, 0xDF, 0xDF, 0xDF };
    static u8 linkName[] = { 0x15, 0x2C, 0x31, 0x2E, 0x3E, 0x3E, 0x3E, 0x3E };
    static u8 linkNameNES[] = { 0xB6, 0xCD, 0xD2, 0xCF, 0xDF, 0xDF, 0xDF, 0xDF };
    static u8 linkNameJP[] = { 0x81, 0x87, 0x61, 0xDF, 0xDF, 0xDF, 0xDF, 0xDF };

    FileChooseContext* this = (FileChooseContext*)thisx;
    if (this->localShuffleActive) FileChoose_EndShuffleSession(this);
    Input* input = &this->state.input[0];
    bool dpad = CVarGetInteger(CVAR_SETTING("DpadInText"), 0);
    u8* defaultName;
    u8 isDefaultNameOptionSet;

    FileChoose_UpdateRandomizer();
    if (generating) {
        return;
    }

    if (CHECK_BTN_ALL(input->press.button, BTN_START) || CHECK_BTN_ALL(input->press.button, BTN_A)) {
        if (this->buttonIndex <= FS_BTN_MAIN_FILE_3) {
            if (!Save_GetSaveMetaInfo(this->buttonIndex)->valid) {
                Audio_PlaySfxGeneral(NA_SE_SY_FSEL_DECIDE_L, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                     &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
                this->prevConfigMode = this->configMode;
                this->configMode = CM_ROTATE_TO_QUEST_MENU;
                this->logoAlpha = 0;
                this->kbdButton = FS_KBD_BTN_NONE;
                this->charPage = FS_CHAR_PAGE_ENG;
                this->kbdX = 0;
                this->kbdY = 0;
                this->charIndex = 0;
                this->charBgAlpha = 0;

                isDefaultNameOptionSet = CVarGetInteger(CVAR_ENHANCEMENT("LinkDefaultName"), 0);
                this->newFileNameCharCount = isDefaultNameOptionSet ? 4 : 0;
                this->nameEntryBoxPosX = 120;
                this->nameEntryBoxAlpha = 0;
                if (gSaveContext.language == LANGUAGE_JPN) { // Japanese
                    if (isDefaultNameOptionSet) {
                        // Set player name to "リンク" ("Link" in Katakana, 3 characters long) when playing in Japanese.
                        defaultName = &linkNameJP;
                        this->newFileNameCharCount = 3;
                    } else {
                        defaultName = &emptyNameNES;
                    }
                    this->charPage = FS_CHAR_PAGE_HIRA; // Default to Hiragana Keyboard
                } else if (ResourceMgr_GetGameRegion(0) == GAME_REGION_PAL) {
                    defaultName = isDefaultNameOptionSet ? &linkName : &emptyName;
                } else { // GAME_REGION_NTSC
                    defaultName = isDefaultNameOptionSet ? &linkNameNES : &emptyNameNES;
                }
                memcpy(Save_GetSaveMetaInfo(this->buttonIndex)->playerName, defaultName, 8);
            } else if (!FileChoose_IsSaveCompatible(Save_GetSaveMetaInfo(this->buttonIndex))) {
                Audio_PlaySfxGeneral(NA_SE_SY_FSEL_ERROR, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                     &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
            } else if (this->n64ddFlags[this->buttonIndex] == this->n64ddFlag) {
                Audio_PlaySfxGeneral(NA_SE_SY_FSEL_DECIDE_L, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                     &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
                this->actionTimer = 8;
                this->selectMode = SM_FADE_MAIN_TO_SELECT;
                this->selectedFileIndex = this->buttonIndex;
                this->menuMode = FS_MENU_MODE_SELECT;
                this->nextTitleLabel = FS_TITLE_OPEN_FILE;
            } else if (!this->n64ddFlags[this->buttonIndex]) {
                Audio_PlaySfxGeneral(NA_SE_SY_FSEL_ERROR, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                     &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
            }
        } else {
            if (this->warningLabel == FS_WARNING_NONE) {
                Audio_PlaySfxGeneral(NA_SE_SY_FSEL_DECIDE_L, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                     &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
                this->prevConfigMode = this->configMode;

                if (this->buttonIndex == FS_BTN_MAIN_COPY) {
                    this->configMode = CM_SETUP_COPY_SOURCE;
                    this->nextTitleLabel = FS_TITLE_COPY_FROM;
                } else if (this->buttonIndex == FS_BTN_MAIN_ERASE) {
                    this->configMode = CM_SETUP_ERASE_SELECT;
                    this->nextTitleLabel = FS_TITLE_ERASE_FILE;
                } else {
                    this->configMode = CM_MAIN_TO_OPTIONS;
                    this->kbdButton = 0;
                    this->kbdX = 0;
                    this->kbdY = 0;
                    this->charBgAlpha = 0;
                    this->newFileNameCharCount = 0;
                    this->nameEntryBoxPosX = 120;
                }

                sLastFileChooseButtonIndex = -1;

                this->actionTimer = 8;
            } else {
                Audio_PlaySfxGeneral(NA_SE_SY_FSEL_ERROR, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                     &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
            }
        }
    } else {
        if ((ABS(this->stickRelY) > 30) || (dpad && CHECK_BTN_ANY(input->press.button, BTN_DDOWN | BTN_DUP))) {
            Audio_PlaySfxGeneral(NA_SE_SY_FSEL_CURSOR, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                 &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);

            if ((this->stickRelY > 30) || (dpad && CHECK_BTN_ALL(input->press.button, BTN_DUP))) {
                this->buttonIndex--;
                if (this->buttonIndex < FS_BTN_MAIN_FILE_1) {
                    this->buttonIndex = FS_BTN_MAIN_OPTIONS;
                }
            } else {
                this->buttonIndex++;
                if (this->buttonIndex > FS_BTN_MAIN_OPTIONS) {
                    this->buttonIndex = FS_BTN_MAIN_FILE_1;
                }
            }
        }

        if (this->buttonIndex == FS_BTN_MAIN_COPY) {
            if (!Save_GetSaveMetaInfo(0)->valid && !Save_GetSaveMetaInfo(1)->valid && !Save_GetSaveMetaInfo(2)->valid) {
                this->warningButtonIndex = this->buttonIndex;
                this->warningLabel = FS_WARNING_NO_FILE_COPY;
                this->emptyFileTextAlpha = 255;
            } else if (Save_GetSaveMetaInfo(0)->valid && Save_GetSaveMetaInfo(1)->valid &&
                       Save_GetSaveMetaInfo(2)->valid) {
                this->warningButtonIndex = this->buttonIndex;
                this->warningLabel = FS_WARNING_NO_EMPTY_FILES;
                this->emptyFileTextAlpha = 255;
            } else {
                this->warningLabel = FS_WARNING_NONE;
            }
        } else if (this->buttonIndex == FS_BTN_MAIN_ERASE) {
            if (!Save_GetSaveMetaInfo(0)->valid && !Save_GetSaveMetaInfo(1)->valid && !Save_GetSaveMetaInfo(2)->valid) {
                this->warningButtonIndex = this->buttonIndex;
                this->warningLabel = FS_WARNING_NO_FILE_ERASE;
                this->emptyFileTextAlpha = 255;
            } else {
                this->warningLabel = FS_WARNING_NONE;
            }
        } else {
            this->warningLabel = FS_WARNING_NONE;
        }

        if (sLastFileChooseButtonIndex != this->buttonIndex) {
            GameInteractor_ExecuteOnUpdateFileSelectSelection(this->buttonIndex);
            sLastFileChooseButtonIndex = this->buttonIndex;
        }
    }
}

void FileChoose_UpdateStickDirectionPromptAnim(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    f32 arrowAnimTween;
    f32 new_var3;       // likely fake temp
    s32 new_var2 = 155; // likely fake temp
    f32 stickAnimTween;

    arrowAnimTween = this->arrowAnimTween;
    stickAnimTween = this->stickAnimTween;
    if (this->arrowAnimState == 0) {
        arrowAnimTween += 0.027f;
        if (arrowAnimTween > 1.0f) {
            arrowAnimTween = 1.0f;
            this->arrowAnimState = 1;
        }

    } else {
        arrowAnimTween -= 0.027f;
        if (arrowAnimTween < 0.0f) {
            arrowAnimTween = 0.0f;
            this->arrowAnimState = 0;
        }
    }

    this->arrowAnimTween = arrowAnimTween;
    if (this->stickAnimState == 0) {
        stickAnimTween += 0.027f;
        if (stickAnimTween > 1.0f) {
            stickAnimTween = 1.0f;
            this->stickAnimState = 1;
        }

    } else {
        stickAnimTween = 0.0f;
        this->stickAnimState = 0;
    }

    this->stickAnimTween = stickAnimTween;
    this->stickLeftPrompt.arrowColorR = (u8)(155 - ((s32)(75.0f * arrowAnimTween)));
    this->stickLeftPrompt.arrowColorG = (u8)(new_var2 - (s32)(55.0f * arrowAnimTween));
    new_var3 = (75.0f * arrowAnimTween);
    this->stickLeftPrompt.arrowColorB = (u8)(255 - ((s32)(75.0f * arrowAnimTween)));
    this->stickLeftPrompt.arrowColorA = (u8)(200 - ((s32)(50.0f * arrowAnimTween)));
    this->stickRightPrompt.arrowColorR = (u8)(new_var2 - (s32)new_var3);
    this->stickRightPrompt.arrowColorG = (u8)(155 - (s32)new_var3);
    this->stickRightPrompt.arrowColorB = (u8)(255 - ((s32)(75.0f * arrowAnimTween)));
    this->stickRightPrompt.arrowColorA = (u8)(200 - ((s32)(50.0f * arrowAnimTween)));
    this->stickRightPrompt.arrowTexX = 260.0f;
    this->stickLeftPrompt.arrowTexX = 63.0f;
    this->stickRightPrompt.stickTexX = 244.0f;
    this->stickLeftPrompt.stickTexX = 79.0f;
    this->stickRightPrompt.stickTexX += (8.0f * stickAnimTween);
    this->stickLeftPrompt.stickTexX -= (8.0f * stickAnimTween);
    this->stickLeftPrompt.arrowTexY = this->stickRightPrompt.arrowTexY = 135.0f;
    this->stickLeftPrompt.stickTexY = this->stickRightPrompt.stickTexY = 139.0f;
}

void FileChoose_StartQuestMenu(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    this->logoAlpha += 25;

    if (this->logoAlpha >= 255) {
        this->logoAlpha = 255;
        this->configMode = CM_QUEST_MENU;

        GameInteractor_ExecuteOnUpdateFileQuestSelection(this->questType[this->buttonIndex]);
    }
}

void FileChoose_StartBossRushMenu(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    this->logoAlpha -= 25;
    this->bossRushUIAlpha = 0;
    this->bossRushArrowOffset = 0;

    if (this->logoAlpha <= 0) {
        this->logoAlpha = 0;
        this->configMode = CM_BOSS_RUSH_MENU;
    }
}

void FileChoose_StartRandomizerMenu(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    this->logoAlpha -= 25;
    this->randomizerUIAlpha = 0;
    this->randomizerArrowOffset = 0;

    if (this->logoAlpha <= 0) {
        this->logoAlpha = 0;
        this->configMode = CM_RANDOMIZER_SETTINGS_MENU;
    }
}

static u8 sLocalShuffleReviewIndex = 1;
static u8 sShuffleConfigFirstVisibleRow;

typedef enum {
    SHUFFLE_CONFIRM_NONE,
    SHUFFLE_CONFIRM_EXIT_CONFIG,
    SHUFFLE_CONFIRM_CANCEL_WORKER,
    SHUFFLE_CONFIRM_REJECT,
    SHUFFLE_CONFIRM_DISCARD,
    SHUFFLE_CONFIRM_REPLACE,
} ShuffleConfirmAction;

static void FileChoose_RejectLocalSeed(FileChooseContext* this);
static void FileChoose_GenerateLocalSeed(FileChooseContext* this);

static void FileChoose_OpenShuffleConfirmation(FileChooseContext* this, ShuffleConfirmAction action) {
    this->localShuffleConfirmAction = action;
    this->localShuffleConfirmYes = false;
}

static void FileChoose_ReturnToShuffleConfig(FileChooseContext* this) {
    LocalWorldShuffle_CancelSeedReview();
    Sfx_PlaySfxCentered(NA_SE_SY_FSEL_CLOSE);
    this->localShuffleToken = 0;
    this->configMode = CM_SHUFFLE_CONFIG;
}

static bool FileChoose_IsShufflePanel(FileChooseContext* this) {
    return this->configMode >= CM_ROTATE_TO_SHUFFLE_CONFIG && this->configMode <= CM_SHUFFLE_DRAIN;
}

static void FileChoose_EndShuffleSession(FileChooseContext* this) {
    LocalWorldShuffle_CancelSeedReview();
    LocalWorldShuffle_WaitForSharedState();
    this->localShuffleActive = false;
    this->localShuffleConfirmAction = SHUFFLE_CONFIRM_NONE;
    this->localShuffleToken = 0;
    this->localShuffleSlot = 0xFF;
}

static bool FileChoose_UpdateShuffleConfirmation(FileChooseContext* this) {
    const ShuffleConfirmAction action = this->localShuffleConfirmAction;
    if (action == SHUFFLE_CONFIRM_NONE) return false;

    Input* input = &this->state.input[0];
    if (CHECK_BTN_ALL(input->press.button, BTN_B)) {
        this->localShuffleConfirmAction = SHUFFLE_CONFIRM_NONE;
        return true;
    }
    if (CHECK_BTN_ANY(input->press.button, BTN_A | BTN_START)) {
        this->localShuffleConfirmAction = SHUFFLE_CONFIRM_NONE;
        if (!this->localShuffleConfirmYes) return true;

        switch (action) {
            case SHUFFLE_CONFIRM_EXIT_CONFIG:
                FileChoose_EndShuffleSession(this);
                this->configMode = CM_RANDOMIZER_SETTINGS_MENU_TO_QUEST;
                break;
            case SHUFFLE_CONFIRM_CANCEL_WORKER:
                LocalWorldShuffle_CancelSeedReview();
                this->localShuffleToken = 0;
                this->configMode = CM_SHUFFLE_DRAIN;
                break;
            case SHUFFLE_CONFIRM_REJECT:
                FileChoose_RejectLocalSeed(this);
                break;
            case SHUFFLE_CONFIRM_DISCARD:
                FileChoose_ReturnToShuffleConfig(this);
                break;
            case SHUFFLE_CONFIRM_REPLACE:
                FileChoose_GenerateLocalSeed(this);
                break;
            default:
                break;
        }
        return true;
    }

    const bool dpad = CVarGetInteger(CVAR_SETTING("DpadInText"), 0);
    if (ABS(this->stickRelY) > 30 || (dpad && CHECK_BTN_ANY(input->press.button, BTN_DUP | BTN_DDOWN))) {
        this->localShuffleConfirmYes = !this->localShuffleConfirmYes;
        Sfx_PlaySfxCentered(NA_SE_SY_FSEL_CURSOR);
    }
    return true;
}

static void FileChoose_BeginShuffleSession(FileChooseContext* this) {
    FileChoose_EndShuffleSession(this);
    this->localShuffleActive = true;
    this->localShuffleSlot = this->buttonIndex;
    this->localShuffleRow = 0;
    sShuffleConfigFirstVisibleRow = 0;
    this->localShuffleMasterQuest = NEW_GAME_DUNGEON_ORIGINAL;
    this->localShuffleConfig = (NewGameConfigSaveData){
        .policy = NEW_GAME_CONFIG_LOCKED,
        .itemShuffle = NEW_GAME_CONFIG_LOCAL,
        .enemyShuffle = NEW_GAME_CONFIG_LOCAL,
        .bankHylia = NEW_GAME_CONFIG_OFF,
        .mapMania = NEW_GAME_CONFIG_OFF,
        .requireChildWallet = NEW_GAME_CONFIG_ON,
        .itemBackend = NEW_GAME_BACKEND_LOCAL_WORLD,
        .itemRulesVersion = NEW_GAME_LOCAL_WORLD_RULES_V6,
        .enemyBackend = NEW_GAME_BACKEND_HYBRID_ENEMY,
        .enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_DEFAULT,
        .sectionVersion = NEW_GAME_CONFIG_VERSION_V4,
        .customShopItems = NEW_GAME_CONFIG_OFF,
    };
    const s32 lakeDiagnostic = NewGameConfig_LakeDiagnostic();
    if (lakeDiagnostic) this->localShuffleMasterQuest = !ResourceMgr_GameHasOriginal();
    if (lakeDiagnostic == 1 || lakeDiagnostic == 3 || lakeDiagnostic == 4 || lakeDiagnostic == 6 ||
        lakeDiagnostic == 8 || lakeDiagnostic == 10 || lakeDiagnostic == 12 || lakeDiagnostic == 14 ||
        lakeDiagnostic == 16 || lakeDiagnostic == 18 || lakeDiagnostic == 20 || lakeDiagnostic == 22 ||
        lakeDiagnostic == 24 || lakeDiagnostic == 26 || lakeDiagnostic == 28 ||
        lakeDiagnostic == 30 || lakeDiagnostic == 31 || lakeDiagnostic == 33 || lakeDiagnostic == 34 ||
        lakeDiagnostic == 35 || lakeDiagnostic == 36 || lakeDiagnostic == 38 || lakeDiagnostic == 39) {
        this->localShuffleConfig = (NewGameConfigSaveData){
            .policy = NEW_GAME_CONFIG_LOCKED,
            .enemyShuffle = NEW_GAME_CONFIG_LOCAL,
            .enemyBackend = NEW_GAME_BACKEND_HYBRID_ENEMY,
            .enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V1,
            .sectionVersion = NEW_GAME_CONFIG_VERSION_V4,
            .enemySeed = 112,
        };
        if (lakeDiagnostic == 3) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V2;
        if (lakeDiagnostic == 4) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V3;
        if (lakeDiagnostic == 6) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V4;
        if (lakeDiagnostic == 8) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V5;
        if (lakeDiagnostic == 10) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V6;
        if (lakeDiagnostic == 12) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V7;
        if (lakeDiagnostic == 14) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V8;
        if (lakeDiagnostic == 16) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V9;
        if (lakeDiagnostic == 18) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V10;
        if (lakeDiagnostic == 20) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V11;
        if (lakeDiagnostic == 22) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V12;
        if (lakeDiagnostic == 24) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V13;
        if (lakeDiagnostic == 26 || lakeDiagnostic == 28)
            this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V14;
        if (lakeDiagnostic == 30 || lakeDiagnostic == 31)
            this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V15;
        if (lakeDiagnostic == 33 || lakeDiagnostic == 34)
            this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V16;
        if (lakeDiagnostic == 35 || lakeDiagnostic == 36)
            this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V17;
        if (lakeDiagnostic == 38 || lakeDiagnostic == 39)
            this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V18;
    } else if (lakeDiagnostic == 2 || lakeDiagnostic == 5 || lakeDiagnostic == 7 || lakeDiagnostic == 9 ||
               lakeDiagnostic == 11 || lakeDiagnostic == 13 || lakeDiagnostic == 15 || lakeDiagnostic == 17 ||
               lakeDiagnostic == 19 || lakeDiagnostic == 21 || lakeDiagnostic == 23 || lakeDiagnostic == 25 ||
               lakeDiagnostic == 27 || lakeDiagnostic == 29 || lakeDiagnostic == 32 || lakeDiagnostic == 37 || lakeDiagnostic == 40) {
        this->localShuffleConfig.enemyShuffle = NEW_GAME_CONFIG_LOCAL;
        this->localShuffleConfig.enemyBackend = NEW_GAME_BACKEND_HYBRID_ENEMY;
        this->localShuffleConfig.enemyRulesVersion =
            lakeDiagnostic == 5 ? NEW_GAME_HYBRID_ENEMY_RULES_V3 : NEW_GAME_HYBRID_ENEMY_RULES_V1;
        if (lakeDiagnostic == 7) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V4;
        if (lakeDiagnostic == 9) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V5;
        if (lakeDiagnostic == 11) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V6;
        if (lakeDiagnostic == 13) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V7;
        if (lakeDiagnostic == 15) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V8;
        if (lakeDiagnostic == 17) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V9;
        if (lakeDiagnostic == 19) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V10;
        if (lakeDiagnostic == 21) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V11;
        if (lakeDiagnostic == 23) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V12;
        if (lakeDiagnostic == 25) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V13;
        if (lakeDiagnostic == 27) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V14;
        if (lakeDiagnostic == 29) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V15;
        if (lakeDiagnostic == 32) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V16;
        if (lakeDiagnostic == 37) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V17;
        if (lakeDiagnostic == 40) this->localShuffleConfig.enemyRulesVersion = NEW_GAME_HYBRID_ENEMY_RULES_V18;
        this->localShuffleConfig.sectionVersion = NEW_GAME_CONFIG_VERSION_V4;
    }
    this->randomizerIndex = 1;
}

static void FileChoose_RotateToShuffleConfig(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    this->windowRot += VREG(16);
    if (this->windowRot >= 628.0f) {
        this->windowRot = 628.0f;
        this->configMode = CM_START_SHUFFLE_CONFIG;
    }
}

static void FileChoose_StartShuffleConfig(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    this->logoAlpha = MAX(this->logoAlpha - 25, 0);
    this->randomizerUIAlpha = MIN(this->randomizerUIAlpha + 25, 255);
    if (this->logoAlpha == 0) this->configMode = CM_SHUFFLE_CONFIG;
}

static u8 FileChoose_ScrollToShuffleRow(u8 first, u8 selected) {
    if (selected < first) return selected;
    if (selected >= first + SHUFFLE_CONFIG_VISIBLE_ROWS) return selected - SHUFFLE_CONFIG_VISIBLE_ROWS + 1;
    return first;
}
static const u8 sShuffleConfigCategories[SHUFFLE_CONFIG_ROW_COUNT] = {
    [SHUFFLE_CONFIG_ITEM_ROW] = 0,
    [SHUFFLE_CONFIG_ENEMY_ROW] = 1,
    [SHUFFLE_CONFIG_SHOP_ROW] = 4,
    [SHUFFLE_CONFIG_BANK_ROW] = 2,
};

static const u8 sShuffleConfigOnValues[SHUFFLE_CONFIG_LAYOUT_ROW] = {
    [SHUFFLE_CONFIG_ITEM_ROW] = NEW_GAME_CONFIG_LOCAL,
    [SHUFFLE_CONFIG_ENEMY_ROW] = NEW_GAME_CONFIG_LOCAL,
    [SHUFFLE_CONFIG_WORLD_ROW] = NEW_GAME_CONFIG_LOCAL,
    [SHUFFLE_CONFIG_SKULLTULA_ROW] = NEW_GAME_SKULLTULA_RULES_V2,
    [SHUFFLE_CONFIG_SHOP_ROW] = NEW_GAME_CONFIG_ON,
    [SHUFFLE_CONFIG_BANK_ROW] = NEW_GAME_CONFIG_ON,
    [SHUFFLE_CONFIG_GREGFORCE_ROW] = NEW_GAME_CONFIG_ON,
};

static void FileChoose_ShuffleConfigFields(NewGameConfigSaveData* config, u8* layout, u8** fields) {
    fields[SHUFFLE_CONFIG_ITEM_ROW] = &config->itemShuffle;
    fields[SHUFFLE_CONFIG_ENEMY_ROW] = &config->enemyShuffle;
    fields[SHUFFLE_CONFIG_WORLD_ROW] = &config->worldShuffle;
    fields[SHUFFLE_CONFIG_SKULLTULA_ROW] = &config->skulltulaRulesVersion;
    fields[SHUFFLE_CONFIG_SHOP_ROW] = &config->customShopItems;
    fields[SHUFFLE_CONFIG_BANK_ROW] = &config->bankHylia;
    fields[SHUFFLE_CONFIG_GREGFORCE_ROW] = &config->gregforceEnabled;
    fields[SHUFFLE_CONFIG_LAYOUT_ROW] = layout;
}

static bool FileChoose_ShuffleChoiceAvailable(const FileChooseContext* this, u8 row, u8 value) {
    if (row == SHUFFLE_CONFIG_LAYOUT_ROW) {
        if (NewGameConfig_LakeDiagnostic()) {
            return value == this->localShuffleMasterQuest;
        }
        if (value == 2) return ResourceMgr_GameHasOriginal() && ResourceMgr_GameHasMasterQuest();
        return value ? ResourceMgr_GameHasMasterQuest() : ResourceMgr_GameHasOriginal();
    }
    if (row == SHUFFLE_CONFIG_SKULLTULA_ROW || row == SHUFFLE_CONFIG_WORLD_ROW ||
        row == SHUFFLE_CONFIG_GREGFORCE_ROW)
        return !NewGameConfig_LakeDiagnostic() || value == 0;
    if (row == SHUFFLE_CONFIG_SHOP_ROW && this->localShuffleConfig.itemShuffle == NEW_GAME_CONFIG_OFF) {
        return value == NEW_GAME_CONFIG_OFF;
    }
    return NewGameConfig_IsAvailable(sShuffleConfigCategories[row], value, QUEST_LOCAL_WORLD_SHUFFLE);
}

static void FileChoose_SetShuffleBackends(NewGameConfigSaveData* config) {
    const bool world = config->worldShuffle == NEW_GAME_CONFIG_LOCAL;
    const bool items = config->itemShuffle == NEW_GAME_CONFIG_LOCAL;
    const bool enemies = config->enemyShuffle == NEW_GAME_CONFIG_LOCAL;
    config->itemBackend = items ? NEW_GAME_BACKEND_LOCAL_WORLD : NEW_GAME_BACKEND_NONE;
    config->itemRulesVersion = items ? NEW_GAME_LOCAL_WORLD_RULES_V6 : 0;
    config->requireChildWallet = items || enemies ? NEW_GAME_CONFIG_ON : NEW_GAME_CONFIG_OFF;
    if (!items) {
        config->customShopItems = NEW_GAME_CONFIG_OFF;
    }
    config->sectionVersion = world ? NEW_GAME_CONFIG_VERSION_V7 :
                             config->skulltulaRulesVersion ? NEW_GAME_CONFIG_VERSION_V5 :
                             (enemies ? NEW_GAME_CONFIG_VERSION_V4 : NEW_GAME_CONFIG_VERSION_V3);
    config->worldRulesVersion = world ? NEW_GAME_WORLD_RULES_V3 : 0;
    for (u8 i = 0; i < NEW_GAME_GLOBAL_WORLD_PAIR_COUNT; ++i) {
        config->worldAssignments[i] = world ? i : 0;
    }
    config->worldSeed = 0;
    config->worldMasterQuest = 0;
    config->worldPermutation = 0;
    config->skulltulaSeed = 0;
    config->skulltulaMasterQuest = 0;
    config->enemyBackend = enemies ? NEW_GAME_BACKEND_HYBRID_ENEMY : NEW_GAME_BACKEND_NONE;
    config->enemyRulesVersion = enemies ? NEW_GAME_HYBRID_ENEMY_RULES_DEFAULT : 0;
    config->enemySeed = 0;
}

static void FileChoose_UpdateShuffleConfig(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    Input* input = &this->state.input[0];
    this->randomizerUIAlpha = MIN(this->randomizerUIAlpha + 25, 255);
    if (FileChoose_UpdateShuffleConfirmation(this)) return;
    if (CHECK_BTN_ALL(input->press.button, BTN_B)) {
        FileChoose_OpenShuffleConfirmation(this, SHUFFLE_CONFIRM_EXIT_CONFIG);
        return;
    }

    const bool dpad = CVarGetInteger(CVAR_SETTING("DpadInText"), 0);
    if (ABS(this->stickRelY) > 30 || (dpad && CHECK_BTN_ANY(input->press.button, BTN_DUP | BTN_DDOWN))) {
        const s16 direction = this->stickRelY < -30 || (dpad && CHECK_BTN_ALL(input->press.button, BTN_DDOWN)) ? 1 : -1;
        this->localShuffleRow = (this->localShuffleRow + direction + SHUFFLE_CONFIG_ROW_COUNT) % SHUFFLE_CONFIG_ROW_COUNT;
        sShuffleConfigFirstVisibleRow = FileChoose_ScrollToShuffleRow(sShuffleConfigFirstVisibleRow, this->localShuffleRow);
        Sfx_PlaySfxCentered(NA_SE_SY_FSEL_CURSOR);
    } else if (ABS(this->stickRelX) > 30 || (dpad && CHECK_BTN_ANY(input->press.button, BTN_DLEFT | BTN_DRIGHT))) {
        NewGameConfigSaveData candidate = this->localShuffleConfig;
        u8 masterQuest = this->localShuffleMasterQuest;
        u8* fields[SHUFFLE_CONFIG_ROW_COUNT];
        FileChoose_ShuffleConfigFields(&candidate, &masterQuest, fields);
        const u8 row = this->localShuffleRow;
        u8 value = NEW_GAME_CONFIG_OFF;
        if (row == SHUFFLE_CONFIG_LAYOUT_ROW) {
            const bool left = this->stickRelX < -30 || (dpad && CHECK_BTN_ALL(input->press.button, BTN_DLEFT));
            value = (*fields[row] + (left ? 2 : 1)) % 3;
            if (!FileChoose_ShuffleChoiceAvailable(this, row, value))
                value = (value + (left ? 2 : 1)) % 3;
        } else if (*fields[row] == NEW_GAME_CONFIG_OFF) {
            value = sShuffleConfigOnValues[row];
        }
        if (FileChoose_ShuffleChoiceAvailable(this, row, value)) {
            *fields[row] = value;
            if (row != SHUFFLE_CONFIG_SHOP_ROW && row != SHUFFLE_CONFIG_BANK_ROW && !NewGameConfig_LakeDiagnostic()) {
                FileChoose_SetShuffleBackends(&candidate);
                candidate.dungeonMqMask = 0;
                candidate.gregforceSeed = 0;
                candidate.dungeonLayout = candidate.gregforceEnabled ? masterQuest : 0;
                if (candidate.gregforceEnabled) candidate.sectionVersion = NEW_GAME_CONFIG_VERSION_V9;
                else if (masterQuest == 2) candidate.sectionVersion = NEW_GAME_CONFIG_VERSION_V8;
            }
            if (!NewGameConfig_LakeDiagnostic() ||
                !NewGameConfig_ValidateForCreation(&candidate, QUEST_LOCAL_WORLD_SHUFFLE, masterQuest)) {
                this->localShuffleConfig = candidate;
                this->localShuffleMasterQuest = masterQuest;
                Sfx_PlaySfxCentered(NA_SE_SY_FSEL_CURSOR);
            }
        }
    }
    if (CHECK_BTN_ANY(input->press.button, BTN_A | BTN_START) &&
        !NewGameConfig_ValidateForCreation(&this->localShuffleConfig, QUEST_LOCAL_WORLD_SHUFFLE,
                                           this->localShuffleMasterQuest)) {
        this->configMode = CM_RANDOMIZER_SETTINGS_MENU;
        this->randomizerUIAlpha = 255;
        Sfx_PlaySfxCentered(NA_SE_SY_FSEL_DECIDE_L);
    }
}

static void FileChoose_DrainShuffle(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    if (LocalWorldShuffle_IsGenerating()) LocalWorldShuffle_PollGeneration();
    if (!LocalWorldShuffle_IsGenerating()) {
        this->configMode = CM_SHUFFLE_CONFIG;
        this->randomizerUIAlpha = 255;
        Audio_PlaySequenceWithSeqPlayerIO(SEQ_PLAYER_BGM_MAIN, NA_BGM_FILE_SELECT, 0, 7, 1);
    }
}


static void FileChoose_LocalShuffleSound(u16 sound) {
    Audio_PlaySfxGeneral(sound, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                         &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
}

static void FileChoose_RejectLocalSeed(FileChooseContext* this) {
    LocalWorldShuffle_CancelSeedReview();
    this->localShuffleToken = 0;
    FileChoose_LocalShuffleSound(NA_SE_SY_FSEL_CLOSE);
    CVarSetInteger(CVAR_GENERAL("OnFileSelectNameEntry"), 0);
    this->configMode = CM_RANDOMIZER_SETTINGS_MENU;
    this->randomizerIndex = 1;
    this->randomizerUIAlpha = 255;
    sLocalShuffleReviewIndex = 1;
}

static void FileChoose_PlayLocalSeedResult(void) {
    u16 fanfare = NA_BGM_SMALL_ITEM_GET;
    switch (LocalWorldShuffle_ReviewedSeedRating()) {
        case LOCAL_WORLD_RATING_STANDARD:
            fanfare = NA_BGM_HEART_GET;
            break;
        case LOCAL_WORLD_RATING_TRICKY:
            fanfare = NA_BGM_ITEM_GET;
            break;
        case LOCAL_WORLD_RATING_GLITCHES:
            fanfare = NA_BGM_APPEAR;
            break;
        case LOCAL_WORLD_RATING_UNVERIFIED:
        default:
            break;
    }
    Audio_PlayFanfare(fanfare);
}

static void FileChoose_GenerateLocalSeed(FileChooseContext* this) {
    FileChoose_LocalShuffleSound(NA_SE_SY_FSEL_DECIDE_L);
    if (!Sram_StageLocalShuffle(this)) {
        FileChoose_LocalShuffleSound(NA_SE_SY_FSEL_ERROR);
    } else if (LocalWorldShuffle_IsGenerating()) {
        Audio_PlaySequenceWithSeqPlayerIO(SEQ_PLAYER_BGM_MAIN, NA_BGM_OPEN_TRE_BOX, 0, 7, -1);
    } else if (LocalWorldShuffle_SeedReviewPending()) {
        FileChoose_PlayLocalSeedResult();
    }
    sLocalShuffleReviewIndex = 1;
}

static void FileChoose_UpdateLocalShuffleMenu(FileChooseContext* this) {
    if (!this->localShuffleActive || this->buttonIndex != this->localShuffleSlot ||
        this->questType[this->buttonIndex] != QUEST_LOCAL_WORLD_SHUFFLE) {
        FileChoose_EndShuffleSession(this);
        this->configMode = CM_RANDOMIZER_SETTINGS_MENU_TO_QUEST;
        return;
    }
    // Keep a completed future owned by its original session until the dialog closes.
    if (FileChoose_UpdateShuffleConfirmation(this)) return;
    if (LocalWorldShuffle_IsGenerating()) {
        if (CHECK_BTN_ALL(this->state.input[0].press.button, BTN_B)) {
            FileChoose_OpenShuffleConfirmation(this, SHUFFLE_CONFIRM_CANCEL_WORKER);
            return;
        }
        const s32 result = LocalWorldShuffle_PollGeneration();
        if (result != 0) {
            if (result > 0) {
                FileChoose_PlayLocalSeedResult();
            } else {
                Sfx_PlaySfxCentered(NA_SE_SY_OCARINA_ERROR);
            }
            Audio_PlaySequenceWithSeqPlayerIO(SEQ_PLAYER_BGM_MAIN, NA_BGM_FILE_SELECT, 0, 7, 1);
        }
        return;
    }
    Input* input = &this->state.input[0];
    const bool review = LocalWorldShuffle_SeedReviewPending();
    u8* selection = review ? &sLocalShuffleReviewIndex : &this->randomizerIndex;
    const s16 count = review ? 2 : 3;
    const bool dpad = CVarGetInteger(CVAR_SETTING("DpadInText"), 0);
    this->randomizerUIAlpha = MIN(this->randomizerUIAlpha + 25, 255);
    if (ABS(this->stickRelY) > 30 || (dpad && CHECK_BTN_ANY(input->press.button, BTN_DDOWN | BTN_DUP))) {
        const s16 direction = this->stickRelY < -30 || CHECK_BTN_ALL(input->press.button, BTN_DDOWN) ? 1 : -1;
        *selection = (*selection + direction + count) % count;
        FileChoose_LocalShuffleSound(NA_SE_SY_FSEL_CURSOR);
    }
    if (CHECK_BTN_ALL(input->press.button, BTN_B)) {
        if (review) {
            FileChoose_OpenShuffleConfirmation(this, SHUFFLE_CONFIRM_REJECT);
        } else if (LocalWorldShuffle_HasReviewedSeed()) {
            FileChoose_OpenShuffleConfirmation(this, SHUFFLE_CONFIRM_DISCARD);
        } else {
            FileChoose_ReturnToShuffleConfig(this);
        }
        return;
    }
    if (!CHECK_BTN_ANY(input->press.button, BTN_A | BTN_START)) return;
    if (review) {
        if (sLocalShuffleReviewIndex != 0) {
            FileChoose_OpenShuffleConfirmation(this, SHUFFLE_CONFIRM_REJECT);
            return;
        }
        LocalWorldShuffle_ChooseSeedReview(true);
        const s32 result = LocalWorldShuffle_PollSeedReview();
        if (result == 2) {
            FileChoose_RejectLocalSeed(this);
        } else if (result == 1) {
            FileChoose_LocalShuffleSound(NA_SE_SY_FSEL_DECIDE_L);
            this->randomizerIndex = 0;
        }
        return;
    }
    if (this->randomizerIndex == 1) {
        if (LocalWorldShuffle_HasReviewedSeed()) {
            FileChoose_OpenShuffleConfirmation(this, SHUFFLE_CONFIRM_REPLACE);
        } else {
            FileChoose_GenerateLocalSeed(this);
        }
    } else if (!LocalWorldShuffle_HasReviewedSeed()) {
        FileChoose_LocalShuffleSound(NA_SE_SY_FSEL_ERROR);
    } else if (this->randomizerIndex == 0) {
        FileChoose_LocalShuffleSound(NA_SE_SY_FSEL_DECIDE_L);
        this->prevConfigMode = this->configMode;
        this->configMode = CM_ROTATE_TO_NAME_ENTRY;
        CVarSetInteger(CVAR_GENERAL("OnFileSelectNameEntry"), 1);
    } else {
        FileChoose_LocalShuffleSound(NA_SE_SY_FSEL_DECIDE_L);
        LocalWorldShuffle_ReopenSeedReview();
        sLocalShuffleReviewIndex = 1;
    }
}

void FileChoose_UpdateQuestMenu(GameState* thisx) {
    FileChoose_UpdateStickDirectionPromptAnim(thisx);
    FileChooseContext* this = (FileChooseContext*)thisx;
    Input* input = &this->state.input[0];
    s8 i = 0;
    bool dpad = CVarGetInteger(CVAR_SETTING("DpadInText"), 0);
    void* defaultName;

    FileChoose_UpdateRandomizer();

    // #region SOH [Enhancement] - Hide Quest Modes
    // If the current quest type was hidden after being selected (i.e., CVar changed while on the quest menu), advance
    // to the next visible one.
    if (SohFileSelect_IsQuestHidden(this->questType[this->buttonIndex])) {
        this->questType[this->buttonIndex] = NextVisibleQuest(this->questType[this->buttonIndex], 1);
    }
    // #endregion

    // #region SOH [Enhancement] - Hide Quest Modes
    if (SohFileSelect_CountVisibleQuests() > 1 &&
        (ABS(this->stickRelX) > 30 || (dpad && CHECK_BTN_ANY(input->press.button, BTN_DLEFT | BTN_DRIGHT)))) {
        // Cycle through quest types, skipping any that are hidden (i.e., Master Quest without O2R,
        // Randomizer/Boss Rush when their CVars are set).  Wraps around if past min/max.
        if (this->stickRelX > 30 || (dpad && CHECK_BTN_ANY(input->press.button, BTN_DRIGHT))) {
            this->questType[this->buttonIndex] = NextVisibleQuest(this->questType[this->buttonIndex], 1);
        } else if (this->stickRelX < -30 || (dpad && CHECK_BTN_ANY(input->press.button, BTN_DLEFT))) {
            this->questType[this->buttonIndex] = NextVisibleQuest(this->questType[this->buttonIndex], -1);
        }
        // #endregion

        Audio_PlaySfxGeneral(NA_SE_SY_FSEL_CURSOR, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                             &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);

        GameInteractor_ExecuteOnUpdateFileQuestSelection(this->questType[this->buttonIndex]);
    }

    if (CHECK_BTN_ALL(input->press.button, BTN_A)) {
        gSaveContext.ship.quest.id = this->questType[this->buttonIndex];

        if (this->questType[this->buttonIndex] == QUEST_BOSSRUSH) {
            Audio_PlaySfxGeneral(NA_SE_SY_FSEL_DECIDE_L, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                 &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
            this->prevConfigMode = this->configMode;
            this->configMode = CM_ROTATE_TO_BOSS_RUSH_MENU;
            return;
        } else if (this->questType[this->buttonIndex] == QUEST_LOCAL_WORLD_SHUFFLE) {
            FileChoose_BeginShuffleSession(this);
            this->randomizerUIAlpha = 0;
            this->prevConfigMode = this->configMode;
            this->configMode = CM_ROTATE_TO_SHUFFLE_CONFIG;
            FileChoose_LocalShuffleSound(NA_SE_SY_FSEL_DECIDE_L);
            return;
        } else if (this->questType[this->buttonIndex] == QUEST_RANDOMIZER) {
            Audio_PlaySfxGeneral(NA_SE_SY_FSEL_DECIDE_L, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                 &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
            this->prevConfigMode = this->configMode;
            this->configMode = CM_ROTATE_TO_RANDOMIZER_SETTINGS_MENU;
        } else {
            Audio_PlaySfxGeneral(NA_SE_SY_FSEL_DECIDE_L, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                 &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
            osSyncPrintf("Selected Dungeon Quest: %d\n", IS_MASTER_QUEST);
            this->prevConfigMode = this->configMode;
            this->configMode = CM_ROTATE_TO_NAME_ENTRY;
            this->logoAlpha = 0;
            return;
        }
    }

    if (CHECK_BTN_ALL(input->press.button, BTN_B)) {
        this->configMode = CM_QUEST_TO_MAIN;
        sLastFileChooseButtonIndex = -1;
        return;
    }
}

void FileChoose_UpdateRandomizerMenu(GameState* thisx) {
    FileChoose_UpdateStickDirectionPromptAnim(thisx);
    FileChooseContext* this = (FileChooseContext*)thisx;
    Input* input = &this->state.input[0];
    bool dpad = CVarGetInteger(CVAR_SETTING("DpadInText"), 0);

    if (this->questType[this->buttonIndex] == QUEST_LOCAL_WORLD_SHUFFLE) {
        FileChoose_UpdateLocalShuffleMenu(this);
        return;
    }
    FileChoose_UpdateRandomizer();

    if (generating) {
        return;
    }

    // Fade in elements after opening Randomizer options menu
    this->randomizerUIAlpha += 25;
    if (this->randomizerUIAlpha > 255) {
        this->randomizerUIAlpha = 255;
    }

    // Move menu selection up or down.
    if (ABS(this->stickRelY) > 30 || (dpad && CHECK_BTN_ANY(input->press.button, BTN_DDOWN | BTN_DUP))) {
        // Move down
        if (this->stickRelY < -30 || (dpad && CHECK_BTN_ANY(input->press.button, BTN_DDOWN))) {
            // When selecting past the last option, cycle back to the first option.
            if ((this->randomizerIndex + 1) > RSM_OPEN_RANDOMIZER_SETTINGS) {
                this->randomizerIndex = RSM_START_RANDOMIZER;
            } else {
                this->randomizerIndex++;
            }
        } else if (this->stickRelY > 30 || (dpad && CHECK_BTN_ANY(input->press.button, BTN_DUP))) {
            // When selecting past the first option, cycle back to the last option and offset the list to view it
            // properly.
            if ((this->randomizerIndex - 1) < RSM_START_RANDOMIZER) {
                this->randomizerIndex = RSM_OPEN_RANDOMIZER_SETTINGS;
            } else {
                this->randomizerIndex--;
            }
        }

        GameInteractor_ExecuteOnUpdateFileRandomizerOptionSelection(this->randomizerIndex);

        Audio_PlaySfxGeneral(NA_SE_SY_FSEL_CURSOR, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                             &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
    }

    if (CHECK_BTN_ALL(input->press.button, BTN_B)) {
        this->configMode = CM_RANDOMIZER_SETTINGS_MENU_TO_QUEST;
        return;
    }

    if (CHECK_BTN_ALL(input->press.button, BTN_A)) {
        if (this->randomizerIndex == RSM_START_RANDOMIZER) {
            if (Randomizer_IsSeedGenerated() || Randomizer_IsSpoilerLoaded()) {
                SohFileSelect_ShowPresetModal();
                Audio_PlaySfxGeneral(NA_SE_SY_FSEL_DECIDE_L, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                     &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);

                this->prevConfigMode = this->configMode;
                this->configMode = CM_ROTATE_TO_NAME_ENTRY;
                CVarSetInteger(CVAR_GENERAL("OnFileSelectNameEntry"), 1);
            } else {
                Sfx_PlaySfxCentered(NA_SE_SY_OCARINA_ERROR);
            }
        } else if (this->randomizerIndex == RSM_GENERATE_RANDOMIZER) {
            Randomizer_GenerateRandomizer();
        } else if (this->randomizerIndex == RSM_OPEN_RANDOMIZER_SETTINGS) {
            Audio_PlaySfxGeneral(NA_SE_SY_FSEL_DECIDE_L, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                 &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
            Randomizer_ShowRandomizerMenu();
        }
    }
}

/**
 * Update function for `CM_UNUSED_31`
 */
void FileChoose_UnusedCM31(GameState* thisx) {
}

/**
 * Delay the next config mode from running until `XREG(73)` reaches 254.
 * Because the timer increments by 2, the delay is 127 frames (assuming the value was not changed by reg editor).
 * Unused in the final game, was possibly used for debugging.
 * Update function for `CM_UNUSED_DELAY`
 */
void FileChoose_UnusedCMDelay(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    XREG(73) += 2;

    if (XREG(73) == 254) {
        this->configMode = this->nextConfigMode;
        XREG(73) = 0;
    }
}

/**
 * Rotate the window from the main menu to the name entry menu.
 * Update function for `CM_ROTATE_TO_NAME_ENTRY`
 */
void FileChoose_RotateToNameEntry(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    this->windowRot += VREG(16);

    if (this->prevConfigMode == CM_RANDOMIZER_SETTINGS_MENU) {
        if (this->windowRot >= 942.0f) {
            this->windowRot = 628.0f;
            this->configMode = CM_START_NAME_ENTRY;
        }
    } else {
        if (this->windowRot >= 628.0f) {
            this->windowRot = 628.0f;
            this->configMode = CM_START_NAME_ENTRY;
        }
    }
}

/**
 * Rotate the window from the main menu to the options menu.
 * Update function for `CM_MAIN_TO_OPTIONS`
 */
void FileChoose_RotateToOptions(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    this->windowRot += VREG(16);

    if (this->windowRot >= 314.0f) {
        this->windowRot = 314.0f;
        this->configMode = CM_START_OPTIONS;
    }
}

/**
 * Rotate the window from the options menu to the main menu.
 * Update function for `CM_NAME_ENTRY_TO_MAIN` and `CM_OPTIONS_TO_MAIN`
 */
void FileChoose_RotateToMain(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    if (this->configMode == CM_QUEST_TO_MAIN || this->configMode == CM_OPTIONS_TO_MAIN) {
        this->windowRot -= VREG(16);
    } else if (this->configMode == CM_NAME_ENTRY_TO_MAIN) {
        this->windowRot += VREG(16);
    }

    if (this->windowRot <= 0.0f || this->windowRot >= 942.0f) {
        this->windowRot = 0.0f;
        this->configMode = CM_MAIN_MENU;
    }
}

void FileChoose_RotateToQuest(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    if (this->configMode == CM_NAME_ENTRY_TO_QUEST_MENU || this->configMode == CM_BOSS_RUSH_TO_QUEST ||
        this->configMode == CM_RANDOMIZER_SETTINGS_MENU_TO_QUEST) {
        this->windowRot -= VREG(16);

        if (this->windowRot <= 314.0f) {
            if (SohFileSelect_CountVisibleQuests() > 1) {
                this->windowRot = 314.0f;
                this->configMode = CM_START_QUEST_MENU;
            } else {
                this->windowRot = 0.0f;
                this->configMode = CM_MAIN_MENU;
            }
        }
    } else {
        this->windowRot += VREG(16);

        if (this->windowRot >= 314.0f) {
            if (SohFileSelect_CountVisibleQuests() > 1) {
                this->windowRot = 314.0f;
                this->configMode = CM_START_QUEST_MENU;
            } else {
                this->windowRot = 628.0f;

                // Only one quest is visible, so select it as if it was picked on the quest menu
                this->questType[this->buttonIndex] = NextVisibleQuest(MAX_QUEST, 1);
                gSaveContext.ship.quest.id = this->questType[this->buttonIndex];

                switch (this->questType[this->buttonIndex]) {
                    case QUEST_LOCAL_WORLD_SHUFFLE:
                        FileChoose_BeginShuffleSession(this);
                        this->randomizerUIAlpha = 0;
                        this->configMode = CM_START_SHUFFLE_CONFIG;
                        break;
                    case QUEST_RANDOMIZER:
                        this->configMode = CM_START_RANDOMIZER_SETTINGS_MENU;
                        break;
                    case QUEST_BOSSRUSH:
                        this->configMode = CM_START_BOSS_RUSH_MENU;
                        break;
                    default:
                        this->configMode = CM_START_NAME_ENTRY;

                        // Needed to come back to main menu
                        this->prevConfigMode = CM_MAIN_MENU;
                        break;
                }
            }
        }
    }
}

void FileChoose_RotateToBossRush(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    this->windowRot += VREG(16);

    if (this->windowRot >= 628.0f) {
        this->windowRot = 628.0f;
        this->configMode = CM_START_BOSS_RUSH_MENU;
    }
}

void FileChoose_RotateToRandomizer(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    if (this->configMode == CM_NAME_ENTRY_TO_RANDOMIZER_SETTINGS_MENU) {
        this->windowRot -= VREG(16);

        if (this->windowRot <= 314.0f) {
            this->windowRot = 628.0f;
            this->configMode = CM_START_RANDOMIZER_SETTINGS_MENU;
        }
    } else {
        this->windowRot += VREG(16);

        if (this->windowRot >= 628.0f) {
            this->windowRot = 628.0f;
            this->configMode = CM_START_RANDOMIZER_SETTINGS_MENU;
        }
    }
}

static void (*gConfigModeUpdateFuncs[])(GameState*) = {
    FileChoose_StartFadeIn,         FileChoose_FinishFadeIn,
    FileChoose_UpdateMainMenu,      FileChoose_SetupCopySource,
    FileChoose_SelectCopySource,    FileChoose_SetupCopyDest1,
    FileChoose_SetupCopyDest2,      FileChoose_SelectCopyDest,
    FileChoose_ExitToCopySource1,   FileChoose_ExitToCopySource2,
    FileChoose_SetupCopyConfirm1,   FileChoose_SetupCopyConfirm2,
    FileChoose_CopyConfirm,         FileChoose_ReturnToCopyDest,
    FileChoose_CopyAnim1,           FileChoose_CopyAnim2,
    FileChoose_CopyAnim3,           FileChoose_CopyAnim4,
    FileChoose_CopyAnim5,           FileChoose_ExitCopyToMain,
    FileChoose_SetupEraseSelect,    FileChoose_EraseSelect,
    FileChoose_SetupEraseConfirm1,  FileChoose_SetupEraseConfirm2,
    FileChoose_EraseConfirm,        FileChoose_ExitToEraseSelect1,
    FileChoose_ExitToEraseSelect2,  FileChoose_EraseAnim1,
    FileChoose_EraseAnim2,          FileChoose_EraseAnim3,
    FileChoose_ExitEraseToMain,     FileChoose_UnusedCM31,
    FileChoose_RotateToNameEntry,   FileChoose_UpdateKeyboardCursor,
    FileChoose_StartNameEntry,      FileChoose_RotateToMain,
    FileChoose_RotateToOptions,     FileChoose_UpdateOptionsMenu,
    FileChoose_StartOptions,        FileChoose_RotateToMain,
    FileChoose_UnusedCMDelay,       FileChoose_RotateToQuest,
    FileChoose_UpdateQuestMenu,     FileChoose_StartQuestMenu,
    FileChoose_RotateToMain,        FileChoose_RotateToQuest,
    FileChoose_RotateToBossRush,    FileChoose_UpdateBossRushMenu,
    FileChoose_StartBossRushMenu,   FileChoose_RotateToQuest,
    FileChoose_RotateToRandomizer,  FileChoose_UpdateRandomizerMenu,
    FileChoose_StartRandomizerMenu, FileChoose_RotateToQuest,
    FileChoose_RotateToRandomizer,
    FileChoose_RotateToShuffleConfig, FileChoose_StartShuffleConfig,
    FileChoose_UpdateShuffleConfig, FileChoose_DrainShuffle,
};

static void (*gConfigModeUpdateFuncsNES[])(GameState*) = {
    FileChoose_StartFadeIn,         FileChoose_FinishFadeIn,
    FileChoose_UpdateMainMenu,      FileChoose_SetupCopySource,
    FileChoose_SelectCopySource,    FileChoose_SetupCopyDest1,
    FileChoose_SetupCopyDest2,      FileChoose_SelectCopyDest,
    FileChoose_ExitToCopySource1,   FileChoose_ExitToCopySource2,
    FileChoose_SetupCopyConfirm1,   FileChoose_SetupCopyConfirm2,
    FileChoose_CopyConfirm,         FileChoose_ReturnToCopyDest,
    FileChoose_CopyAnim1,           FileChoose_CopyAnim2,
    FileChoose_CopyAnim3,           FileChoose_CopyAnim4,
    FileChoose_CopyAnim5,           FileChoose_ExitCopyToMain,
    FileChoose_SetupEraseSelect,    FileChoose_EraseSelect,
    FileChoose_SetupEraseConfirm1,  FileChoose_SetupEraseConfirm2,
    FileChoose_EraseConfirm,        FileChoose_ExitToEraseSelect1,
    FileChoose_ExitToEraseSelect2,  FileChoose_EraseAnim1,
    FileChoose_EraseAnim2,          FileChoose_EraseAnim3,
    FileChoose_ExitEraseToMain,     FileChoose_UnusedCM31,
    FileChoose_RotateToNameEntry,   FileChoose_UpdateKeyboardCursorNES,
    FileChoose_StartNameEntryNES,   FileChoose_RotateToMain,
    FileChoose_RotateToOptions,     FileChoose_UpdateOptionsMenuNES,
    FileChoose_StartOptionsNES,     FileChoose_RotateToMain,
    FileChoose_UnusedCMDelay,       FileChoose_RotateToQuest,
    FileChoose_UpdateQuestMenu,     FileChoose_StartQuestMenu,
    FileChoose_RotateToMain,        FileChoose_RotateToQuest,
    FileChoose_RotateToBossRush,    FileChoose_UpdateBossRushMenu,
    FileChoose_StartBossRushMenu,   FileChoose_RotateToQuest,
    FileChoose_RotateToRandomizer,  FileChoose_UpdateRandomizerMenu,
    FileChoose_StartRandomizerMenu, FileChoose_RotateToQuest,
    FileChoose_RotateToRandomizer,
    FileChoose_RotateToShuffleConfig, FileChoose_StartShuffleConfig,
    FileChoose_UpdateShuffleConfig, FileChoose_DrainShuffle,
};

/**
 * Updates the alpha of the cursor to make it pulsate.
 * On the debug rom, this function also handles switching languages with controller 3.
 */
void FileChoose_PulsateCursor(GameState* thisx) {
    static s16 cursorAlphaTargets[] = { 70, 200 };
    FileChooseContext* this = (FileChooseContext*)thisx;
    s16 alphaStep;

    alphaStep = ABS(this->highlightColor[3] - cursorAlphaTargets[this->highlightPulseDir]) / XREG(35);

    if (this->highlightColor[3] >= cursorAlphaTargets[this->highlightPulseDir]) {
        this->highlightColor[3] -= alphaStep;
    } else {
        this->highlightColor[3] += alphaStep;
    }

    XREG(35)--;

    if (XREG(35) == 0) {
        this->highlightColor[3] = cursorAlphaTargets[this->highlightPulseDir];
        XREG(35) = XREG(36 + this->highlightPulseDir);
        this->highlightPulseDir ^= 1;
    }
}

void FileChoose_ConfigModeUpdate(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    // #region SOH [NTSC] Reload Fonts If Language Has Changed
    static s32 previousLanguage = LANGUAGE_ENG;
    if (previousLanguage != gSaveContext.language) {
        if (ResourceMgr_GetGameRegion(0) == GAME_REGION_PAL && gSaveContext.language != LANGUAGE_JPN) {
            Font_LoadOrderedFont(&this->font);
        } else { // GAME_REGION_NTSC
            Font_LoadOrderedFontNTSC(&this->font);
        }
        previousLanguage = gSaveContext.language;
    }
    // #endregion

    if (ResourceMgr_GetGameRegion(0) == GAME_REGION_PAL && gSaveContext.language != LANGUAGE_JPN) {
        gConfigModeUpdateFuncs[this->configMode](&this->state);
    } else { // GAME_REGION_NTSC
        gConfigModeUpdateFuncsNES[this->configMode](&this->state);
    }
}

void FileChoose_SetWindowVtx(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    s16 i;
    s16 j;
    s16 x;
    s16 tmp;
    s16 tmp2;
    s16 tmp3;

    this->windowVtx = Graph_Alloc(this->state.gfxCtx, sizeof(Vtx) * 80);
    tmp = this->windowPosX - 90;

    for (x = 0, i = 0; i < 4; i++) {
        tmp += 0x40;
        tmp2 = (i == 3) ? 0x30 : 0x40;

        for (j = 0, tmp3 = 0x50; j < 5; j++, x += 4, tmp3 -= 0x20) {
            this->windowVtx[x].v.ob[0] = this->windowVtx[x + 2].v.ob[0] = tmp;

            this->windowVtx[x + 1].v.ob[0] = this->windowVtx[x + 3].v.ob[0] = tmp + tmp2;

            this->windowVtx[x].v.ob[1] = this->windowVtx[x + 1].v.ob[1] = tmp3;

            this->windowVtx[x + 2].v.ob[1] = this->windowVtx[x + 3].v.ob[1] = tmp3 - 0x20;

            this->windowVtx[x].v.ob[2] = this->windowVtx[x + 1].v.ob[2] = this->windowVtx[x + 2].v.ob[2] =
                this->windowVtx[x + 3].v.ob[2] = 0;

            this->windowVtx[x].v.flag = this->windowVtx[x + 1].v.flag = this->windowVtx[x + 2].v.flag =
                this->windowVtx[x + 3].v.flag = 0;

            this->windowVtx[x].v.tc[0] = this->windowVtx[x].v.tc[1] = this->windowVtx[x + 1].v.tc[1] =
                this->windowVtx[x + 2].v.tc[0] = 0;

            this->windowVtx[x + 1].v.tc[0] = this->windowVtx[x + 3].v.tc[0] = tmp2 * 0x20;

            this->windowVtx[x + 2].v.tc[1] = this->windowVtx[x + 3].v.tc[1] = 0x400;

            this->windowVtx[x].v.cn[0] = this->windowVtx[x + 2].v.cn[0] = this->windowVtx[x].v.cn[1] =
                this->windowVtx[x + 2].v.cn[1] = this->windowVtx[x].v.cn[2] = this->windowVtx[x + 2].v.cn[2] =
                    this->windowVtx[x + 1].v.cn[0] = this->windowVtx[x + 3].v.cn[0] = this->windowVtx[x + 1].v.cn[1] =
                        this->windowVtx[x + 3].v.cn[1] = this->windowVtx[x + 1].v.cn[2] =
                            this->windowVtx[x + 3].v.cn[2] = this->windowVtx[x].v.cn[3] =
                                this->windowVtx[x + 2].v.cn[3] = this->windowVtx[x + 1].v.cn[3] =
                                    this->windowVtx[x + 3].v.cn[3] = 255;
        }
    }
}

static s16 D_80812818[] = { 0x001A, 0x000A, 0x000A, 0x000A };
static s16 D_80812820[] = { 0x0020, 0x000C, 0x000C, 0x000C };
static s16 D_80812828[] = { 0x0010, 0x000C, 0x000C, 0x000C };
static s16 D_80812830[] = { 0x0040, 0x0054, 0x0068, 0x0274, 0x0278, 0x027C };
static s16 D_8081283C[] = { 0x0040, 0x0054, 0x0068, 0x0278 };
static s16 D_80812844[] = { 0x0274, 0x0278 };
static s16 D_80812848[] = { 0x0274, 0x0278 };

void FileChoose_SetWindowContentVtx(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    s16 phi_t2;
    s16 phi_t0;
    s16 phi_t5;
    s16 phi_a1;
    s16 phi_ra;
    s16 temp_t1;

    this->windowContentVtx = Graph_Alloc(this->state.gfxCtx, 0x288 * sizeof(Vtx));

    for (phi_t2 = 0; phi_t2 < 0x288; phi_t2 += 4) {
        this->windowContentVtx[phi_t2].v.ob[0] = this->windowContentVtx[phi_t2 + 2].v.ob[0] = 0x12C;
        this->windowContentVtx[phi_t2 + 1].v.ob[0] = this->windowContentVtx[phi_t2 + 3].v.ob[0] =
            this->windowContentVtx[phi_t2].v.ob[0] + 0x10;

        this->windowContentVtx[phi_t2].v.ob[1] = this->windowContentVtx[phi_t2 + 1].v.ob[1] = 0;
        this->windowContentVtx[phi_t2 + 2].v.ob[1] = this->windowContentVtx[phi_t2 + 3].v.ob[1] =
            this->windowContentVtx[phi_t2].v.ob[1] - 0x10;

        this->windowContentVtx[phi_t2].v.ob[2] = this->windowContentVtx[phi_t2 + 1].v.ob[2] =
            this->windowContentVtx[phi_t2 + 2].v.ob[2] = this->windowContentVtx[phi_t2 + 3].v.ob[2] = 0;

        this->windowContentVtx[phi_t2].v.flag = this->windowContentVtx[phi_t2 + 1].v.flag =
            this->windowContentVtx[phi_t2 + 2].v.flag = this->windowContentVtx[phi_t2 + 3].v.flag = 0;

        this->windowContentVtx[phi_t2].v.tc[0] = this->windowContentVtx[phi_t2].v.tc[1] =
            this->windowContentVtx[phi_t2 + 1].v.tc[1] = this->windowContentVtx[phi_t2 + 2].v.tc[0] = 0;

        this->windowContentVtx[phi_t2 + 1].v.tc[0] = this->windowContentVtx[phi_t2 + 2].v.tc[1] =
            this->windowContentVtx[phi_t2 + 3].v.tc[0] = this->windowContentVtx[phi_t2 + 3].v.tc[1] = 0x200;

        this->windowContentVtx[phi_t2].v.cn[0] = this->windowContentVtx[phi_t2 + 1].v.cn[0] =
            this->windowContentVtx[phi_t2 + 2].v.cn[0] = this->windowContentVtx[phi_t2 + 3].v.cn[0] =
                this->windowContentVtx[phi_t2].v.cn[1] = this->windowContentVtx[phi_t2 + 1].v.cn[1] =
                    this->windowContentVtx[phi_t2 + 2].v.cn[1] = this->windowContentVtx[phi_t2 + 3].v.cn[1] =
                        this->windowContentVtx[phi_t2].v.cn[2] = this->windowContentVtx[phi_t2 + 1].v.cn[2] =
                            this->windowContentVtx[phi_t2 + 2].v.cn[2] = this->windowContentVtx[phi_t2 + 3].v.cn[2] =
                                this->windowContentVtx[phi_t2].v.cn[3] = this->windowContentVtx[phi_t2 + 1].v.cn[3] =
                                    this->windowContentVtx[phi_t2 + 2].v.cn[3] =
                                        this->windowContentVtx[phi_t2 + 3].v.cn[3] = 0xFF;
    }

    this->windowContentVtx[0].v.ob[0] = this->windowContentVtx[2].v.ob[0] = this->windowPosX;
    this->windowContentVtx[1].v.ob[0] = this->windowContentVtx[3].v.ob[0] = this->windowContentVtx[0].v.ob[0] + 0x80;
    this->windowContentVtx[0].v.ob[1] = this->windowContentVtx[1].v.ob[1] = 0x48;
    this->windowContentVtx[2].v.ob[1] = this->windowContentVtx[3].v.ob[1] = this->windowContentVtx[0].v.ob[1] - 0x10;
    this->windowContentVtx[1].v.tc[0] = this->windowContentVtx[3].v.tc[0] = 0x1000;

    for (phi_a1 = 0, phi_t2 = 4; phi_a1 < 3; phi_a1++) {
        phi_t0 = this->windowPosX - 6;

        for (phi_t5 = 0; phi_t5 < 5; phi_t5++, phi_t2 += 4) {
            this->windowContentVtx[phi_t2].v.ob[0] = this->windowContentVtx[phi_t2 + 2].v.ob[0] = phi_t0;
            this->windowContentVtx[phi_t2 + 1].v.ob[0] = this->windowContentVtx[phi_t2 + 3].v.ob[0] =
                this->windowContentVtx[phi_t2].v.ob[0] + sFileInfoBoxPartWidths[phi_t5];

            this->windowContentVtx[phi_t2].v.ob[1] = this->windowContentVtx[phi_t2 + 1].v.ob[1] =
                this->fileNamesY[phi_a1] + 0x2C;

            this->windowContentVtx[phi_t2 + 2].v.ob[1] = this->windowContentVtx[phi_t2 + 3].v.ob[1] =
                this->windowContentVtx[phi_t2].v.ob[1] - 0x38;

            this->windowContentVtx[phi_t2 + 1].v.tc[0] = this->windowContentVtx[phi_t2 + 3].v.tc[0] =
                sFileInfoBoxPartWidths[phi_t5] << 5;
            this->windowContentVtx[phi_t2 + 2].v.tc[1] = this->windowContentVtx[phi_t2 + 3].v.tc[1] = 0x700;
            phi_t0 += sFileInfoBoxPartWidths[phi_t5];
        }
    }

    phi_t0 = this->windowPosX - 6;
    phi_ra = 0x2C;

    for (phi_t5 = 0; phi_t5 < 3; phi_t5++, phi_t2 += 20, phi_ra -= 0x10) {
        this->windowContentVtx[phi_t2].v.ob[0] = this->windowContentVtx[phi_t2 + 2].v.ob[0] = phi_t0;

        this->windowContentVtx[phi_t2 + 1].v.ob[0] = this->windowContentVtx[phi_t2 + 3].v.ob[0] =
            this->windowContentVtx[phi_t2].v.ob[0] + 0x40;

        this->windowContentVtx[phi_t2].v.ob[1] = this->windowContentVtx[phi_t2 + 1].v.ob[1] =
            this->buttonYOffsets[phi_t5] + phi_ra;
        this->windowContentVtx[phi_t2 + 2].v.ob[1] = this->windowContentVtx[phi_t2 + 3].v.ob[1] =
            this->windowContentVtx[phi_t2].v.ob[1] - 0x10;

        this->windowContentVtx[phi_t2 + 1].v.tc[0] = this->windowContentVtx[phi_t2 + 3].v.tc[0] = 0x800;

        this->windowContentVtx[phi_t2 + 4].v.ob[0] = this->windowContentVtx[phi_t2 + 6].v.ob[0] = phi_t0 + 0x40;

        this->windowContentVtx[phi_t2 + 5].v.ob[0] = this->windowContentVtx[phi_t2 + 7].v.ob[0] =
            this->windowContentVtx[phi_t2 + 4].v.ob[0] + 0x6C;

        this->windowContentVtx[phi_t2 + 4].v.ob[1] = this->windowContentVtx[phi_t2 + 5].v.ob[1] =
            this->buttonYOffsets[phi_t5] + phi_ra;

        this->windowContentVtx[phi_t2 + 6].v.ob[1] = this->windowContentVtx[phi_t2 + 7].v.ob[1] =
            this->windowContentVtx[phi_t2 + 4].v.ob[1] - 0x10;

        this->windowContentVtx[phi_t2 + 5].v.tc[0] = this->windowContentVtx[phi_t2 + 7].v.tc[0] = 0xD80;

        if ((this->configMode == CM_COPY_ANIM_2) && (phi_t5 == this->copyDestFileIndex)) {
            temp_t1 = this->fileNamesY[phi_t5] + 0x2C;
        } else if (((this->configMode == CM_COPY_ANIM_3) || (this->configMode == CM_COPY_ANIM_4)) &&
                   (phi_t5 == this->copyDestFileIndex)) {
            temp_t1 = this->buttonYOffsets[phi_t5] + phi_ra;
        } else {
            temp_t1 = phi_ra + this->buttonYOffsets[phi_t5] + this->fileNamesY[phi_t5];
        }

        this->windowContentVtx[phi_t2 + 8].v.ob[0] = this->windowContentVtx[phi_t2 + 10].v.ob[0] = phi_t0 + 0xA8;

        this->windowContentVtx[phi_t2 + 9].v.ob[0] = this->windowContentVtx[phi_t2 + 11].v.ob[0] =
            this->windowContentVtx[phi_t2 + 8].v.ob[0] + 0x2C;

        this->windowContentVtx[phi_t2 + 8].v.ob[1] = this->windowContentVtx[phi_t2 + 9].v.ob[1] = temp_t1;
        this->windowContentVtx[phi_t2 + 10].v.ob[1] = this->windowContentVtx[phi_t2 + 11].v.ob[1] =
            this->windowContentVtx[phi_t2 + 8].v.ob[1] - 0x10;

        this->windowContentVtx[phi_t2 + 9].v.tc[0] = this->windowContentVtx[phi_t2 + 11].v.tc[0] = 0x580;
        this->windowContentVtx[phi_t2 + 12].v.ob[0] = this->windowContentVtx[phi_t2 + 14].v.ob[0] = phi_t0 + 0x34;
        this->windowContentVtx[phi_t2 + 13].v.ob[0] = this->windowContentVtx[phi_t2 + 15].v.ob[0] =
            this->windowContentVtx[phi_t2 + 12].v.ob[0] + 0x18;

        this->windowContentVtx[phi_t2 + 12].v.ob[1] = this->windowContentVtx[phi_t2 + 13].v.ob[1] =
            this->buttonYOffsets[phi_t5] + phi_ra;

        this->windowContentVtx[phi_t2 + 14].v.ob[1] = this->windowContentVtx[phi_t2 + 15].v.ob[1] =
            this->windowContentVtx[phi_t2 + 12].v.ob[1] - 0x10;

        this->windowContentVtx[phi_t2 + 13].v.tc[0] = this->windowContentVtx[phi_t2 + 15].v.tc[0] = 0x300;
        this->windowContentVtx[phi_t2 + 16].v.ob[0] = this->windowContentVtx[phi_t2 + 18].v.ob[0] = phi_t0 + 0x9C;
        this->windowContentVtx[phi_t2 + 17].v.ob[0] = this->windowContentVtx[phi_t2 + 19].v.ob[0] =
            this->windowContentVtx[phi_t2 + 16].v.ob[0] + 0x18;

        this->windowContentVtx[phi_t2 + 16].v.ob[1] = this->windowContentVtx[phi_t2 + 17].v.ob[1] =
            this->buttonYOffsets[phi_t5] + phi_ra;

        this->windowContentVtx[phi_t2 + 18].v.ob[1] = this->windowContentVtx[phi_t2 + 19].v.ob[1] =
            this->windowContentVtx[phi_t2 + 16].v.ob[1] - 0x10;

        this->windowContentVtx[phi_t2 + 17].v.tc[0] = this->windowContentVtx[phi_t2 + 19].v.tc[0] = 0x300;
    }

    phi_ra = 0x2C;

    for (phi_t5 = 0; phi_t5 < 3; phi_t5++, phi_ra -= WREG(38)) {
        if (Save_GetSaveMetaInfo(phi_t5)->valid) {
            phi_t0 = this->windowPosX - WREG(39);

            if ((this->configMode == 0xF) && (phi_t5 == this->copyDestFileIndex)) {
                temp_t1 = this->fileNamesY[phi_t5] + 0x2C;
            } else if (((this->configMode == CM_COPY_ANIM_3) || (this->configMode == CM_COPY_ANIM_4)) &&
                       (phi_t5 == this->copyDestFileIndex)) {
                temp_t1 = this->buttonYOffsets[phi_t5] + phi_ra;
            } else {
                temp_t1 = phi_ra + this->buttonYOffsets[phi_t5] + this->fileNamesY[phi_t5];
            }

            temp_t1 += 2;

            for (phi_a1 = 0; phi_a1 < 8; phi_a1++, phi_t2 += 4, phi_t0 += WREG(40)) {
                this->windowContentVtx[phi_t2].v.ob[0] = this->windowContentVtx[phi_t2 + 2].v.ob[0] =
                    WREG(41) + phi_t0 + 0x40;
                this->windowContentVtx[phi_t2 + 1].v.ob[0] = this->windowContentVtx[phi_t2 + 3].v.ob[0] =
                    this->windowContentVtx[phi_t2].v.ob[0] + WREG(42);
                this->windowContentVtx[phi_t2].v.ob[1] = this->windowContentVtx[phi_t2 + 1].v.ob[1] = temp_t1 - 3;
                this->windowContentVtx[phi_t2 + 2].v.ob[1] = this->windowContentVtx[phi_t2 + 3].v.ob[1] =
                    this->windowContentVtx[phi_t2].v.ob[1] - WREG(43);
            }

            phi_t0 = this->windowPosX - 14;
            temp_t1 -= 0x16;

            for (phi_a1 = 0; phi_a1 < 4; phi_a1++, phi_t2 += 4) {
                this->windowContentVtx[phi_t2].v.ob[0] = this->windowContentVtx[phi_t2 + 2].v.ob[0] = phi_t0;
                this->windowContentVtx[phi_t2 + 1].v.ob[0] = this->windowContentVtx[phi_t2 + 3].v.ob[0] =
                    this->windowContentVtx[phi_t2].v.ob[0] + D_80812820[phi_a1];
                this->windowContentVtx[phi_t2].v.ob[1] = this->windowContentVtx[phi_t2 + 1].v.ob[1] = temp_t1;
                this->windowContentVtx[phi_t2 + 2].v.ob[1] = this->windowContentVtx[phi_t2 + 3].v.ob[1] =
                    this->windowContentVtx[phi_t2].v.ob[1] - D_80812828[phi_a1];
                phi_t0 += D_80812818[phi_a1];
            }

            this->windowContentVtx[phi_t2 - 15].v.tc[0] = this->windowContentVtx[phi_t2 - 13].v.tc[0] = 0x400;

            phi_t0 = this->windowPosX + 63;
            temp_t1 += 4;

            for (phi_a1 = 0; phi_a1 < 20; phi_a1++, phi_t2 += 4, phi_t0 += 9) {
                this->windowContentVtx[phi_t2].v.ob[0] = this->windowContentVtx[phi_t2 + 2].v.ob[0] = phi_t0;
                this->windowContentVtx[phi_t2 + 1].v.ob[0] = this->windowContentVtx[phi_t2 + 3].v.ob[0] =
                    this->windowContentVtx[phi_t2].v.ob[0] + 0xA;
                this->windowContentVtx[phi_t2].v.ob[1] = this->windowContentVtx[phi_t2 + 1].v.ob[1] = temp_t1;
                this->windowContentVtx[phi_t2 + 2].v.ob[1] = this->windowContentVtx[phi_t2 + 3].v.ob[1] =
                    this->windowContentVtx[phi_t2].v.ob[1] - 0xA;

                if (phi_a1 == 9) {
                    phi_t0 = this->windowPosX + 54;
                    temp_t1 -= 8;
                }
            }

            phi_t0 = this->windowPosX + 4;
            temp_t1 -= 0xA;

            for (phi_a1 = 0; phi_a1 < 10; phi_a1++, phi_t2 += 4, phi_t0 += 0x10) {
                this->windowContentVtx[phi_t2].v.ob[0] = this->windowContentVtx[phi_t2 + 2].v.ob[0] = phi_t0;
                this->windowContentVtx[phi_t2 + 1].v.ob[0] = this->windowContentVtx[phi_t2 + 3].v.ob[0] =
                    this->windowContentVtx[phi_t2].v.ob[0] + 0x10;
                this->windowContentVtx[phi_t2].v.ob[1] = this->windowContentVtx[phi_t2 + 1].v.ob[1] = temp_t1;
                this->windowContentVtx[phi_t2 + 2].v.ob[1] = this->windowContentVtx[phi_t2 + 3].v.ob[1] =
                    this->windowContentVtx[phi_t2].v.ob[1] - 0x10;
            }
        } else {
            phi_t2 += 0xA8;
        }
    }

    phi_t0 = this->windowPosX - 6;
    phi_ra = -0xC;

    for (phi_t5 = 0; phi_t5 < 2; phi_t5++, phi_t2 += 4, phi_ra -= 0x10) {
        this->windowContentVtx[phi_t2].v.ob[0] = this->windowContentVtx[phi_t2 + 2].v.ob[0] = phi_t0;
        this->windowContentVtx[phi_t2 + 1].v.ob[0] = this->windowContentVtx[phi_t2 + 3].v.ob[0] =
            this->windowContentVtx[phi_t2].v.ob[0] + 0x40;
        this->windowContentVtx[phi_t2].v.ob[1] = this->windowContentVtx[phi_t2 + 1].v.ob[1] =
            this->buttonYOffsets[phi_t5 + 3] + phi_ra;
        this->windowContentVtx[phi_t2 + 2].v.ob[1] = this->windowContentVtx[phi_t2 + 3].v.ob[1] =
            this->windowContentVtx[phi_t2].v.ob[1] - 0x10;
        this->windowContentVtx[phi_t2 + 1].v.tc[0] = this->windowContentVtx[phi_t2 + 3].v.tc[0] = 0x800;
    }

    this->windowContentVtx[phi_t2].v.ob[0] = this->windowContentVtx[phi_t2 + 2].v.ob[0] = phi_t0;
    this->windowContentVtx[phi_t2 + 1].v.ob[0] = this->windowContentVtx[phi_t2 + 3].v.ob[0] =
        this->windowContentVtx[phi_t2].v.ob[0] + 0x40;
    this->windowContentVtx[phi_t2].v.ob[1] = this->windowContentVtx[phi_t2 + 1].v.ob[1] =
        this->buttonYOffsets[5] - 0x34;
    this->windowContentVtx[phi_t2 + 2].v.ob[1] = this->windowContentVtx[phi_t2 + 3].v.ob[1] =
        this->windowContentVtx[phi_t2].v.ob[1] - 0x10;
    this->windowContentVtx[phi_t2 + 1].v.tc[0] = this->windowContentVtx[phi_t2 + 3].v.tc[0] = 0x800;

    phi_t2 += 4;

    if (((this->menuMode == FS_MENU_MODE_CONFIG) && (this->configMode >= CM_MAIN_MENU)) ||
        ((this->menuMode == FS_MENU_MODE_SELECT) && (this->selectMode == SM_CONFIRM_FILE))) {
        if (this->menuMode == FS_MENU_MODE_CONFIG) {
            if ((this->configMode == CM_SELECT_COPY_SOURCE) || (this->configMode == CM_SELECT_COPY_DEST) ||
                (this->configMode == CM_ERASE_SELECT)) {
                phi_t5 = D_8081283C[this->buttonIndex];
            } else if ((this->configMode == CM_ERASE_CONFIRM) || (this->configMode == CM_COPY_CONFIRM)) {
                phi_t5 = D_80812844[this->buttonIndex];
            } else {
                phi_t5 = D_80812830[this->buttonIndex];
            }
        } else {
            phi_t5 = D_80812848[this->confirmButtonIndex];
        }

        this->windowContentVtx[phi_t2].v.ob[0] = this->windowContentVtx[phi_t2 + 2].v.ob[0] = this->windowPosX - 0xA;
        this->windowContentVtx[phi_t2 + 1].v.ob[0] = this->windowContentVtx[phi_t2 + 3].v.ob[0] =
            this->windowContentVtx[phi_t2].v.ob[0] + 0x48;
        this->windowContentVtx[phi_t2].v.ob[1] = this->windowContentVtx[phi_t2 + 1].v.ob[1] =
            this->windowContentVtx[phi_t5].v.ob[1] + 4;
        this->windowContentVtx[phi_t2 + 2].v.ob[1] = this->windowContentVtx[phi_t2 + 3].v.ob[1] =
            this->windowContentVtx[phi_t2].v.ob[1] - 0x18;
        this->windowContentVtx[phi_t2 + 1].v.tc[0] = this->windowContentVtx[phi_t2 + 3].v.tc[0] = 0x900;
        this->windowContentVtx[phi_t2 + 2].v.tc[1] = this->windowContentVtx[phi_t2 + 3].v.tc[1] = 0x300;
    }

    this->windowContentVtx[phi_t2 + 4].v.ob[0] = this->windowContentVtx[phi_t2 + 6].v.ob[0] = this->windowPosX + 0x3A;
    this->windowContentVtx[phi_t2 + 5].v.ob[0] = this->windowContentVtx[phi_t2 + 7].v.ob[0] =
        this->windowContentVtx[phi_t2 + 4].v.ob[0] + 0x80;
    this->windowContentVtx[phi_t2 + 4].v.ob[1] = this->windowContentVtx[phi_t2 + 5].v.ob[1] =
        this->windowContentVtx[D_80812830[this->warningButtonIndex]].v.ob[1];
    this->windowContentVtx[phi_t2 + 6].v.ob[1] = this->windowContentVtx[phi_t2 + 7].v.ob[1] =
        this->windowContentVtx[phi_t2 + 4].v.ob[1] - 0x10;
    this->windowContentVtx[phi_t2 + 5].v.tc[0] = this->windowContentVtx[phi_t2 + 7].v.tc[0] = 0x1000;
}

static u16 D_8081284C[] = { 0x007C, 0x0124, 0x01CC };

static void* sQuestItemTextures[] = {
    gFileSelKokiriEmeraldTex,   gFileSelGoronRubyTex,       gFileSelZoraSapphireTex,
    gFileSelForestMedallionTex, gFileSelFireMedallionTex,   gFileSelWaterMedallionTex,
    gFileSelSpiritMedallionTex, gFileSelShadowMedallionTex, gFileSelLightMedallionTex,
};

static s16 sQuestItemRed[] = { 255, 255, 255, 0, 255, 0, 255, 200, 200 };
static s16 sQuestItemGreen[] = { 255, 255, 255, 255, 60, 100, 130, 50, 200 };
static s16 sQuestItemBlue[] = { 255, 255, 255, 0, 0, 255, 0, 255, 0 };
static s16 sQuestItemFlags[] = { 0x0012, 0x0013, 0x0014, 0x0000, 0x0001, 0x0002, 0x0003, 0x0004, 0x0005 };
static s16 sNamePrimColors[2][3] = { { 255, 255, 255 }, { 100, 100, 100 } };
static void* sHeartTextures[] = { gHeartFullTex, gDefenseHeartFullTex };

void FileChoose_DrawFileInfo(GameState* thisx, s16 fileIndex, s16 isActive) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    Font* sp54 = &this->font;
    s32 heartType;
    s16 i;
    s16 vtxOffset;
    s16 j;
    s16 deathCountSplit[3];

    Color_RGB8 heartColor = { HEARTS_PRIM_R, HEARTS_PRIM_G, HEARTS_PRIM_B };
    if (CVarGetInteger(CVAR_COSMETIC("Consumable.Hearts.Changed"), 0)) {
        heartColor = CVarGetColor24(CVAR_COSMETIC("Consumable.Hearts.Value"), heartColor);
    }
    Color_RGB8 heartBorder = { HEARTS_ENV_R, HEARTS_ENV_G, HEARTS_ENV_B };
    if (CVarGetInteger(CVAR_COSMETIC("Consumable.HeartBorder.Changed"), 0)) {
        heartBorder = CVarGetColor24(CVAR_COSMETIC("Consumable.HeartBorder.Value"), heartBorder);
    }
    Color_RGB8 ddColor = { HEARTS_DD_ENV_R, HEARTS_DD_ENV_G, HEARTS_DD_ENV_B };
    if (CVarGetInteger(CVAR_COSMETIC("Consumable.DDHearts.Changed"), 0)) {
        ddColor = CVarGetColor24(CVAR_COSMETIC("Consumable.DDHearts.Value"), ddColor);
    }
    Color_RGB8 ddBorder = { HEARTS_DD_PRIM_R, HEARTS_DD_PRIM_G, HEARTS_DD_PRIM_B };
    if (CVarGetInteger(CVAR_COSMETIC("Consumable.DDHeartBorder.Changed"), 0)) {
        ddBorder = CVarGetColor24(CVAR_COSMETIC("Consumable.DDHeartBorder.Value"), ddBorder);
    }

    OPEN_DISPS(this->state.gfxCtx);

    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCombineLERP(POLY_OPA_DISP++, 0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, PRIMITIVE, TEXEL0, 0,
                      PRIMITIVE, 0);

    // draw file name
    if (this->nameAlpha[fileIndex] != 0) {
        gSPVertex(POLY_OPA_DISP++, &this->windowContentVtx[D_8081284C[fileIndex]], 32, 0);
        gDPSetPrimColor(POLY_OPA_DISP++, 0x00, 0x00, sNamePrimColors[isActive][0], sNamePrimColors[isActive][1],
                        sNamePrimColors[isActive][2], this->nameAlpha[fileIndex]);

        // #region SOH [NTSC] - Convert playerName to display appropriately
        u8 filenameLanguage = Save_GetSaveMetaInfo(fileIndex)->filenameLanguage;
        for (i = 0, vtxOffset = 0; vtxOffset < 0x20; i++, vtxOffset += 4) {
            u8 curChar = Save_GetSaveMetaInfo(fileIndex)->playerName[i];
            if (ResourceMgr_GetGameRegion(0) == GAME_REGION_PAL && gSaveContext.language != LANGUAGE_JPN) {
                if (filenameLanguage != NAME_LANGUAGE_PAL) {
                    // Remove JPN Characters from the pool (set them to ' ')
                    if (curChar >= 0x0A && curChar < 0xAB) {
                        curChar = 0xDF;
                    } else if (curChar == 0xE7 || curChar == 0xE8) {
                        curChar = 0xDF;
                    }

                    // Convert NTSC char to PAL
                    if (curChar >= 0xAB && curChar <= 0xDF) {
                        curChar -= 0xA1;
                    } else if (curChar == 0xE4) {
                        curChar -= 0xA5;
                    } else if (curChar == 0xEA) {
                        curChar -= 0xAA;
                    }
                }
            } else { // GAME_REGION_NTSC
                if (filenameLanguage == NAME_LANGUAGE_PAL) {
                    // Convert PAL char to NTSC
                    if (curChar >= 0xA && curChar <= 0x3E) {
                        curChar += 0xA1;
                    } else if (curChar == 0x3F) {
                        curChar += 0xA5;
                    } else if (curChar == 0x40) {
                        curChar += 0xAA;
                    }
                }
            }
            // #endregion
            FileChoose_DrawCharacter(this->state.gfxCtx, sp54->fontBuf + curChar * FONT_CHAR_TEX_SIZE, vtxOffset);
        }
    }

    if ((fileIndex == this->selectedFileIndex) || (fileIndex == this->copyDestFileIndex)) {
        gDPPipeSync(POLY_OPA_DISP++);
        gDPSetCombineLERP(POLY_OPA_DISP++, 1, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, 1, 0, PRIMITIVE, 0, TEXEL0, 0,
                          PRIMITIVE, 0);
        gDPSetPrimColor(POLY_OPA_DISP++, 0x00, 0x00, 255, 255, 255, this->fileInfoAlpha[fileIndex]);
        gSPVertex(POLY_OPA_DISP++, &this->windowContentVtx[D_8081284C[fileIndex]] + 0x24, 12, 0);

        FileChoose_SplitNumber(Save_GetSaveMetaInfo(fileIndex)->deaths, &deathCountSplit[0], &deathCountSplit[1],
                               &deathCountSplit[2]);

        // draw death count
        if (GameInteractor_Should(VB_FILE_SELECT_DRAW_DEATHS, true, this)) {
            for (i = 0, vtxOffset = 0; i < 3; i++, vtxOffset += 4) {
                FileChoose_DrawCharacter(this->state.gfxCtx, sp54->fontBuf + deathCountSplit[i] * FONT_CHAR_TEX_SIZE,
                                         vtxOffset);
            }
        }

        gDPPipeSync(POLY_OPA_DISP++);

        heartType = (Save_GetSaveMetaInfo(fileIndex)->defense == 0) ? 0 : 1;

        gDPPipeSync(POLY_OPA_DISP++);
        gDPSetCombineLERP(POLY_OPA_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0,
                          PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
        if (heartType) {
            gDPSetPrimColor(POLY_OPA_DISP++, 0x00, 0x00, ddColor.r, ddColor.g, ddColor.b,
                            this->fileInfoAlpha[fileIndex]);
            gDPSetEnvColor(POLY_OPA_DISP++, ddBorder.r, ddBorder.g, ddBorder.b, 255);
        } else {
            gDPSetPrimColor(POLY_OPA_DISP++, 0x00, 0x00, heartColor.r, heartColor.g, heartColor.b,
                            this->fileInfoAlpha[fileIndex]);
            gDPSetEnvColor(POLY_OPA_DISP++, heartBorder.r, heartBorder.g, heartBorder.b, 255);
        }

        i = Save_GetSaveMetaInfo(fileIndex)->healthCapacity / FULL_HEART_HEALTH;

        if (GameInteractor_Should(VB_FILE_SELECT_DRAW_HEARTS, true, this)) {
            // draw hearts
            for (vtxOffset = 0, j = 0; j < i; j++, vtxOffset += 4) {
                gSPVertex(POLY_OPA_DISP++, &this->windowContentVtx[D_8081284C[fileIndex] + vtxOffset] + 0x30, 4, 0);

                POLY_OPA_DISP = FileChoose_QuadTextureIA8(POLY_OPA_DISP, sHeartTextures[heartType], 0x10, 0x10, 0);
            }
        }

        gDPPipeSync(POLY_OPA_DISP++);

        // Use file info alpha to match fading
        u8 textAlpha = this->fileInfoAlpha[fileIndex];
        if (textAlpha >= 200) {
            textAlpha = 255;
        }

        if (GameInteractor_Should(VB_FILE_SELECT_DRAW_QUEST_ITEMS, true, this, fileIndex, textAlpha)) {
            // draw quest items
            for (vtxOffset = 0, j = 0; j < 9; j++, vtxOffset += 4) {
                if (Save_GetSaveMetaInfo(fileIndex)->questItems & gBitFlags[sQuestItemFlags[j]]) {
                    gSPVertex(POLY_OPA_DISP++, &this->windowContentVtx[D_8081284C[fileIndex] + vtxOffset] + 0x80, 4, 0);
                    gDPPipeSync(POLY_OPA_DISP++);
                    gDPSetPrimColor(POLY_OPA_DISP++, 0x00, 0x00, sQuestItemRed[j], sQuestItemGreen[j],
                                    sQuestItemBlue[j], this->fileInfoAlpha[fileIndex]);
                    gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);

                    if (j < 3) {
                        gDPLoadTextureBlock(POLY_OPA_DISP++, sQuestItemTextures[j], G_IM_FMT_RGBA, G_IM_SIZ_32b, 16, 16,
                                            0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOLOD,
                                            G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOLOD);
                        gSP1Quadrangle(POLY_OPA_DISP++, 0, 2, 3, 1, 0);

                    } else {
                        POLY_OPA_DISP = FileChoose_QuadTextureIA8(POLY_OPA_DISP, sQuestItemTextures[j], 0x10, 0x10, 0);
                    }
                }
            }
        }
    }

    CLOSE_DISPS(this->state.gfxCtx);
}

static void* sFileInfoBoxTextures[] = {
    gFileSelFileInfoBox1Tex, gFileSelFileInfoBox2Tex, gFileSelFileInfoBox3Tex,
    gFileSelFileInfoBox4Tex, gFileSelFileInfoBox5Tex,
};

static void* sTitleLabels[4][9] = {
    { gFileSelPleaseSelectAFileENGTex, gFileSelOpenThisFileENGTex, gFileSelCopyWhichFileENGTex,
      gFileSelCopyToWhichFileENGTex, gFileSelAreYouSureENGTex, gFileSelFileCopiedENGTex, gFileSelEraseWhichFileENGTex,
      gFileSelAreYouSure2ENGTex, gFileSelFileErasedENGTex },
    { gFileSelPleaseSelectAFileGERTex, gFileSelOpenThisFileGERTex, gFileSelWhichFile1GERTex,
      gFileSelCopyToWhichFileGERTex, gFileSelAreYouSureGERTex, gFileSelFileCopiedGERTex, gFileSelWhichFile2GERTex,
      gFileSelAreYouSure2GERTex, gFileSelFileErasedGERTex },
    { gFileSelPleaseSelectAFileFRATex, gFileSelOpenThisFileFRATex, gFileSelCopyWhichFileFRATex,
      gFileSelCopyToWhichFileFRATex, gFileSelAreYouSureFRATex, gFileSelFileCopiedFRATex, gFileSelEraseWhichFileFRATex,
      gFileSelAreYouSure2FRATex, gFileSelFileErasedFRATex },
    { gFileSelPleaseSelectAFileJPNTex, gFileSelOpenThisFileJPNTex, gFileSelWhichFile1JPNTex,
      gFileSelCopyToWhichFileJPNTex, gFileSelAreYouSureJPNTex, gFileSelFileCopiedJPNTex, gFileSelEraseWhichFileJPNTex,
      gFileSelAreYouSure2JPNTex, gFileSelFileErasedJPNTex },
};

static void* sWarningLabels[4][5] = {
    { gFileSelNoFileToCopyENGTex, gFileSelNoFileToEraseENGTex, gFileSelNoEmptyFileENGTex, gFileSelFileEmptyENGTex,
      gFileSelFileInUseENGTex },
    { gFileSelNoFileToCopyGERTex, gFileSelNoFileToEraseGERTex, gFileSelNoEmptyFileGERTex, gFileSelFileEmptyGERTex,
      gFileSelFileInUseGERTex },
    { gFileSelNoFileToCopyFRATex, gFileSelNoFileToEraseFRATex, gFileSelNoEmptyFileFRATex, gFileSelFileEmptyFRATex,
      gFileSelFileInUseFRATex },
    { gFileSelNoFileToCopyJPNTex, gFileSelNoFileToEraseJPNTex, gFileSelNoEmptyFileJPNTex, gFileSelFileEmptyJPNTex,
      gFileSelFileInUseJPNTex },
};

static void* sFileButtonTextures[4][3] = {
    { gFileSelFile1ButtonENGTex, gFileSelFile2ButtonENGTex, gFileSelFile3ButtonENGTex },
    { gFileSelFile1ButtonGERTex, gFileSelFile2ButtonGERTex, gFileSelFile3ButtonGERTex },
    { gFileSelFile1ButtonFRATex, gFileSelFile2ButtonFRATex, gFileSelFile3ButtonFRATex },
    { gFileSelFile1ButtonJPNTex, gFileSelFile2ButtonJPNTex, gFileSelFile3ButtonJPNTex },
};

static void* sActionButtonTextures[4][4] = {
    { gFileSelCopyButtonENGTex, gFileSelEraseButtonENGTex, gFileSelYesButtonENGTex, gFileSelQuitButtonENGTex },
    { gFileSelCopyButtonGERTex, gFileSelEraseButtonGERTex, gFileSelYesButtonGERTex, gFileSelQuitButtonGERTex },
    { gFileSelCopyButtonFRATex, gFileSelEraseButtonFRATex, gFileSelYesButtonFRATex, gFileSelQuitButtonFRATex },
    { gFileSelCopyButtonJPNTex, gFileSelEraseButtonJPNTex, gFileSelYesButtonJPNTex, gFileSelQuitButtonJPNTex },
};

static void* sOptionsButtonTextures[] = {
    gFileSelOptionsButtonENGTex,
    gFileSelOptionsButtonGERTex,
    gFileSelOptionsButtonENGTex,
    gFileSelOptionsButtonJPNTex,
};

const char* FileChoose_GetQuestChooseTitleTexName(Language lang) {
    switch (lang) {
        case LANGUAGE_ENG:
        default:
            return gFileSelPleaseChooseAQuestENGTex;
        case LANGUAGE_FRA:
            return gFileSelPleaseChooseAQuestFRATex;
        case LANGUAGE_GER:
            return gFileSelPleaseChooseAQuestGERTex;
        case LANGUAGE_JPN:
            return gFileSelPleaseChooseAQuestJPNTex;
    }
}

const char* FileChoose_GetSohOptionsTitleTexName(Language lang) {
    switch (lang) {
        case LANGUAGE_ENG:
        default:
            return gFileSelBossRushSettingsENGText;
        case LANGUAGE_FRA:
            return gFileSelBossRushSettingsFRAText;
        case LANGUAGE_GER:
            return gFileSelBossRushSettingsGERText;
        case LANGUAGE_JPN:
            return gFileSelBossRushSettingsJPNText;
    }
}

/**
 * Draw most window contents including buttons, labels, and icons.
 * Does not include anything from the keyboard and settings windows.
 */
static bool FileChoose_DrawShuffleConfirmation(FileChooseContext* this) {
    if (this->localShuffleConfirmAction == SHUFFLE_CONFIRM_NONE) return false;

    const u8 alpha = this->randomizerUIAlpha;
    Interface_DrawTextLine(this->state.gfxCtx, "Are you sure you want to terminate this seed?",
                           55, 102, 255, 255, 255, alpha, 0.6f, true);
    Interface_DrawTextLine(this->state.gfxCtx, "No", 76, 130, 255, 255,
                           this->localShuffleConfirmYes ? 255 : 80, alpha, 0.8f, true);
    Interface_DrawTextLine(this->state.gfxCtx, "Yes", 76, 150, 255, 255,
                           this->localShuffleConfirmYes ? 80 : 255, alpha, 0.8f, true);
    return true;
}

enum {
    SHUFFLE_CONFIG_LABEL_X = 70,
    SHUFFLE_CONFIG_CHOICE_X = 175,
    SHUFFLE_CONFIG_CHOICE_SPACING = 60,
    SHUFFLE_CONFIG_FIRST_Y = 69,
    SHUFFLE_CONFIG_ROW_SPACING = 16,
    SHUFFLE_CONFIG_FOOTER_Y = 185,
};

const char gFileChooseGregforceTooltip[] = "Restore the Triforce of Courage and help Greg recover his lost memories!";

const char* FileChoose_GetShuffleTooltip(GameState* state, float x, float y) {
    if (state == NULL || state->destroy != FileChoose_Destroy) return NULL;
    const FileChooseContext* this = (const FileChooseContext*)state;
    if (this->configMode != CM_SHUFFLE_CONFIG || this->localShuffleConfirmAction != SHUFFLE_CONFIRM_NONE ||
        this->randomizerUIAlpha == 0 || x < SHUFFLE_CONFIG_LABEL_X || x >= 320 ||
        y < SHUFFLE_CONFIG_FIRST_Y ||
        y >= SHUFFLE_CONFIG_FIRST_Y + SHUFFLE_CONFIG_VISIBLE_ROWS * SHUFFLE_CONFIG_ROW_SPACING) {
        return NULL;
    }

    static const char* tooltips[SHUFFLE_CONFIG_ROW_COUNT] = {
        "Shuffles items within their regions.",
        "Shuffles enemies within their regions.",
        "Shuffles regional entrances while preserving regional identities.",
        "Shuffles nighttime Gold Skulltulas to appear at dusk/dawn.",
        "Enables custom merchandise and progression backups.",
        "Enables rupee storage for wallet surplus.",
        gFileChooseGregforceTooltip,
        "Uses original dungeon layouts.",
    };
    const u8 row = sShuffleConfigFirstVisibleRow +
                   (u8)((y - SHUFFLE_CONFIG_FIRST_Y) / SHUFFLE_CONFIG_ROW_SPACING);
    if (row == SHUFFLE_CONFIG_LAYOUT_ROW) {
        if (x < SHUFFLE_CONFIG_CHOICE_X) {
            x = SHUFFLE_CONFIG_CHOICE_X + this->localShuffleMasterQuest * SHUFFLE_CONFIG_CHOICE_SPACING;
        }
        if (x >= SHUFFLE_CONFIG_CHOICE_X + 2 * SHUFFLE_CONFIG_CHOICE_SPACING)
            return "Randomly selects each dungeon's layout.";
        if (x >= SHUFFLE_CONFIG_CHOICE_X + SHUFFLE_CONFIG_CHOICE_SPACING) {
            return "Uses Master Quest dungeon layouts.";
        }
    }
    return tooltips[row];
}

static void FileChoose_DrawShuffleConfig(FileChooseContext* this) {
    if (FileChoose_DrawShuffleConfirmation(this)) return;
    const u8 alpha = this->randomizerUIAlpha;
    static const char* const choices[] = { "Off", "On", "Mixed" };
    if (this->configMode == CM_SHUFFLE_DRAIN) {
        Interface_DrawTextLine(this->state.gfxCtx, "Finishing cancelled generation...", 65, 105,
                               255, 255, 255, alpha, 0.65f, true);
        Interface_DrawTextLine(this->state.gfxCtx, "Please wait. No save was created.", 65, 124,
                               255, 255, 255, alpha, 0.65f, true);
        return;
    }
    u8* fields[SHUFFLE_CONFIG_ROW_COUNT];
    FileChoose_ShuffleConfigFields(&this->localShuffleConfig, &this->localShuffleMasterQuest, fields);
    const u8 first = sShuffleConfigFirstVisibleRow;
    const u8 end = first + SHUFFLE_CONFIG_VISIBLE_ROWS;
    for (u8 row = first; row < end; ++row) {
        const s16 y = SHUFFLE_CONFIG_FIRST_Y + (row - first) * SHUFFLE_CONFIG_ROW_SPACING;
        Interface_DrawTextLine(this->state.gfxCtx, row == this->localShuffleRow ? ">" : " ",
                               60, y, 255, 255, 80, alpha, 0.6f, true);
        Interface_DrawTextLine(this->state.gfxCtx, sShuffleConfigLabels[row], SHUFFLE_CONFIG_LABEL_X, y,
                               255, 255, 255, alpha, 0.6f, true);
        const bool threeChoices = row == SHUFFLE_CONFIG_LAYOUT_ROW;
        for (u8 choice = 0; choice < (threeChoices ? 3 : 2); ++choice) {
            const u8 value = threeChoices || choice == 0 ? choice : sShuffleConfigOnValues[row];
            const bool enabled = FileChoose_ShuffleChoiceAvailable(this, row, value);
            const bool selected = enabled && *fields[row] == value;
            const s16 spacing = SHUFFLE_CONFIG_CHOICE_SPACING;
            Interface_DrawTextLine(this->state.gfxCtx, choices[choice],
                                   SHUFFLE_CONFIG_CHOICE_X + choice * spacing, y,
                                   255, 255, selected ? 80 : 255, enabled ? alpha : alpha / 3, 0.55f, true);
        }
    }
    const char* validation = FileChoose_ShuffleChoiceAvailable(this, SHUFFLE_CONFIG_LAYOUT_ROW,
                                                               this->localShuffleMasterQuest)
        ? NewGameConfig_ValidateForCreation(&this->localShuffleConfig, QUEST_LOCAL_WORLD_SHUFFLE,
                                            this->localShuffleMasterQuest)
        : "The selected dungeon layout requires its game archive.";
    Interface_DrawTextLine(this->state.gfxCtx, validation ? validation : "A/Start: Seed menu   B: Back",
                           70, SHUFFLE_CONFIG_FOOTER_Y, 255, validation ? 220 : 255,
                           validation ? 100 : 255, alpha, 0.6f, true);
}

static void FileChoose_DrawLocalShuffleMenu(FileChooseContext* this) {
    if (FileChoose_DrawShuffleConfirmation(this)) return;
    const bool review = LocalWorldShuffle_SeedReviewPending();
    const bool ready = LocalWorldShuffle_HasReviewedSeed();
    const bool busy = LocalWorldShuffle_IsGenerating();
    const u8 alpha = this->randomizerUIAlpha;
    const u8 selection = review ? sLocalShuffleReviewIndex : this->randomizerIndex;
    const s16 firstY = review ? 180 : 80;
    char seedText[32];
    char ratingText[48];
    char layoutText[32];
    OPEN_DISPS(this->state.gfxCtx);
    if (review || ready) {
        snprintf(seedText, sizeof(seedText), "Seed: %u", LocalWorldShuffle_ReviewedSeedNumber());
        snprintf(ratingText, sizeof(ratingText), "Rating: %s",
                 LocalWorldShuffle_RatingName(LocalWorldShuffle_ReviewedSeedRating()));
        const char* shopItems = this->localShuffleConfig.customShopItems == NEW_GAME_CONFIG_ON
                                    ? "Custom Shop Items: On"
                                    : "Custom Shop Items: Off";
        Interface_DrawTextLine(this->state.gfxCtx, shopItems, 70, review ? 137 : 175,
                               255, 255, 255, alpha, 0.6f, true);
        const char* gregforce = this->localShuffleConfig.gregforceEnabled ? "Gregforce: On" : "Gregforce: Off";
        Interface_DrawTextLine(this->state.gfxCtx, gregforce, 190, review ? 137 : 175,
                               255, 255, 255, alpha, 0.6f, true);
        if (this->localShuffleConfig.bankHylia == NEW_GAME_CONFIG_ON) {
            Interface_DrawTextLine(this->state.gfxCtx, "Bank Hylia: On", 190, review ? 94 : 160,
                                   255, 255, 255, alpha, 0.6f, true);
        }
        if (this->localShuffleMasterQuest != NEW_GAME_DUNGEON_ORIGINAL) {
            snprintf(layoutText, sizeof(layoutText), "MQ Dungeon Layout: %s",
                     this->localShuffleMasterQuest == NEW_GAME_DUNGEON_MIXED ? "Mixed" : "On");
            Interface_DrawTextLine(this->state.gfxCtx, layoutText, 190, review ? 76 : 145,
                                   255, 255, 255, alpha, 0.6f, true);
        }
        if (this->localShuffleConfig.worldShuffle == NEW_GAME_CONFIG_LOCAL) {
            Interface_DrawTextLine(this->state.gfxCtx, "Local World Shuffle: On", 70, review ? 150 : 190,
                                   255, 255, 255, alpha, 0.6f, true);
        }
    }
    if (review) {
        const u8 rating = LocalWorldShuffle_ReviewedSeedRating();
        Interface_DrawTextLine(this->state.gfxCtx, seedText, 70, 76, 255, 255, 255, alpha, 0.7f, true);
        Interface_DrawTextLine(this->state.gfxCtx, LocalWorldShuffle_RatingName(rating),
                               70, 94, 255, 220, 100, alpha, 0.8f, true);
        if (rating == LOCAL_WORLD_RATING_UNVERIFIED) {
            Interface_DrawTextLine(this->state.gfxCtx, "Warning: This seed may be unbeatable",
                                   70, 114, 255, 255, 255, alpha, 0.6f, true);
            Interface_DrawTextLine(this->state.gfxCtx, "or require advanced glitches to finish.",
                                   70, 126, 255, 255, 255, alpha, 0.6f, true);
        } else {
            Interface_DrawTextLine(this->state.gfxCtx, LocalWorldShuffle_ReviewDescription(rating),
                                   70, 114, 255, 255, 255, alpha, 0.6f, true);
        }
        Interface_DrawTextLine(this->state.gfxCtx, "Do you want to continue?",
                               70, 163, 255, 255, 255, alpha, 0.7f, true);
    } else if (busy) {
        Interface_DrawTextLine(this->state.gfxCtx, "Generating seed...",
                               70, 145, 255, 255, 255, alpha, 0.65f, true);
    } else if (ready) {
        Interface_DrawTextLine(this->state.gfxCtx, seedText, 70, 145, 255, 255, 255, alpha, 0.65f, true);
        Interface_DrawTextLine(this->state.gfxCtx, ratingText, 70, 160, 255, 255, 255, alpha, 0.65f, true);
    } else {
        Interface_DrawTextLine(this->state.gfxCtx, "Generate a seed to begin.",
                               70, 145, 240, 80, 80, alpha, 0.7f, true);
    }
    for (u8 index = 0; index < (review ? 2 : 3); ++index) {
        const char* label = review ? (index == 0 ? "Yes" : "No") :
            (index == 0 ? "Start Shuffle Mode" : index == 1 ? "Generate New Seed" : "Review Seed");
        const bool enabled = !busy && (review || index == 1 || ready);
        Interface_DrawTextLine(this->state.gfxCtx, label, 70, firstY + index * 16,
                               enabled ? 255 : 100, enabled ? 255 : 100,
                               !enabled ? 100 : selection == index ? 80 : 255, alpha, 0.8f, true);
    }
    Gfx_SetupDL_39Opa(this->state.gfxCtx);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
    gDPLoadTextureBlock(POLY_OPA_DISP++, gArrowCursorTex, G_IM_FMT_IA, G_IM_SIZ_8b, 16, 24, 0,
                        G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 4, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    FileChoose_DrawTextRec(this->state.gfxCtx, this->stickRightPrompt.arrowColorR,
                           this->stickRightPrompt.arrowColorG, this->stickRightPrompt.arrowColorB,
                           alpha, 62, firstY + 5 + selection * 16, 0.42f, 0, 0, 1.0f, 1.0f);
    CLOSE_DISPS(this->state.gfxCtx);
}

void FileChoose_DrawWindowContents(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    s16 fileIndex;
    s16 temp;
    s16 i;
    s16 quadVtxIndex;
    s16 isActive;
    s16 pad;
    char* tex;

    switch (this->configMode) {
        case CM_QUEST_MENU:
        case CM_ROTATE_TO_NAME_ENTRY:
        case CM_START_QUEST_MENU:
        case CM_QUEST_TO_MAIN:
        case CM_NAME_ENTRY_TO_QUEST_MENU:
        case CM_ROTATE_TO_BOSS_RUSH_MENU:
        case CM_ROTATE_TO_RANDOMIZER_SETTINGS_MENU:
            tex = FileChoose_GetQuestChooseTitleTexName(gSaveContext.language);
            break;
        case CM_BOSS_RUSH_MENU:
        case CM_START_BOSS_RUSH_MENU:
        case CM_BOSS_RUSH_TO_QUEST:
        case CM_RANDOMIZER_SETTINGS_MENU:
        case CM_START_RANDOMIZER_SETTINGS_MENU:
        case CM_RANDOMIZER_SETTINGS_MENU_TO_QUEST:
        case CM_NAME_ENTRY_TO_RANDOMIZER_SETTINGS_MENU:
        case CM_ROTATE_TO_SHUFFLE_CONFIG:
        case CM_START_SHUFFLE_CONFIG:
        case CM_SHUFFLE_CONFIG:
        case CM_SHUFFLE_DRAIN:
            tex = FileChoose_GetSohOptionsTitleTexName(gSaveContext.language);
            break;
        default:
            tex = sTitleLabels[gSaveContext.language][this->titleLabel];
            break;
    }

    OPEN_DISPS(this->state.gfxCtx);
    DrawSeedHashSprites(this);

    // draw title label
    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCombineLERP(POLY_OPA_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0, PRIMITIVE,
                      ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, this->titleAlpha[0]);
    gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);
    gSPVertex(POLY_OPA_DISP++, this->windowContentVtx, 4, 0);
    gDPLoadTextureBlock(POLY_OPA_DISP++, tex, G_IM_FMT_IA, G_IM_SIZ_8b, 128, 16, 0, G_TX_NOMIRROR | G_TX_WRAP,
                        G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    if (FileChoose_IsShufflePanel(this)) {
        Interface_DrawTextLine(this->state.gfxCtx, "Shuffle Mode", 64, 43,
                               255, 255, 255, this->titleAlpha[0], 0.8f, true);
    } else if (this->configMode == CM_RANDOMIZER_SETTINGS_MENU &&
        this->questType[this->buttonIndex] == QUEST_LOCAL_WORLD_SHUFFLE &&
        LocalWorldShuffle_SeedReviewPending()) {
        Interface_DrawTextLine(this->state.gfxCtx, "Review Seed", 64, 43,
                               255, 255, 255, this->titleAlpha[0], 0.8f, true);
    } else {
        gSP1Quadrangle(POLY_OPA_DISP++, 0, 2, 3, 1, 0);
    }

    // draw next title label
    if ((this->configMode == CM_QUEST_MENU) || (this->configMode == CM_START_QUEST_MENU) ||
        this->configMode == CM_NAME_ENTRY_TO_QUEST_MENU ||
        this->configMode == CM_NAME_ENTRY_TO_RANDOMIZER_SETTINGS_MENU) {
        // #region SOH [Enhancement] - Hide Quest Modes
        // Only draw the control stick prompts and arrows when there's more than one quest to cycle through.
        if (SohFileSelect_CountVisibleQuests() > 1) {
            // #endregion
            // draw control stick prompts.
            Gfx_SetupDL_39Opa(this->state.gfxCtx);
            gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
            gDPLoadTextureBlock(POLY_OPA_DISP++, gArrowCursorTex, G_IM_FMT_IA, G_IM_SIZ_8b, 16, 24, 0,
                                G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 4, G_TX_NOMASK, G_TX_NOLOD,
                                G_TX_NOLOD);
            FileChoose_DrawTextRec(this->state.gfxCtx, this->stickLeftPrompt.arrowColorR,
                                   this->stickLeftPrompt.arrowColorG, this->stickLeftPrompt.arrowColorB,
                                   this->stickLeftPrompt.arrowColorA, this->stickLeftPrompt.arrowTexX,
                                   this->stickLeftPrompt.arrowTexY, this->stickLeftPrompt.z, 0, 0, -1.0f, 1.0f);
            FileChoose_DrawTextRec(this->state.gfxCtx, this->stickRightPrompt.arrowColorR,
                                   this->stickRightPrompt.arrowColorG, this->stickRightPrompt.arrowColorB,
                                   this->stickRightPrompt.arrowColorA, this->stickRightPrompt.arrowTexX,
                                   this->stickRightPrompt.arrowTexY, this->stickRightPrompt.z, 0, 0, 1.0f, 1.0f);
            gDPLoadTextureBlock(POLY_OPA_DISP++, gControlStickTex, G_IM_FMT_IA, G_IM_SIZ_8b, 16, 16, 0,
                                G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 4, G_TX_NOMASK, G_TX_NOLOD,
                                G_TX_NOLOD);
            FileChoose_DrawTextRec(this->state.gfxCtx, this->stickLeftPrompt.stickColorR,
                                   this->stickLeftPrompt.stickColorG, this->stickLeftPrompt.stickColorB,
                                   this->stickLeftPrompt.stickColorA, this->stickLeftPrompt.stickTexX,
                                   this->stickLeftPrompt.stickTexY, this->stickLeftPrompt.z, 0, 0, -1.0f, 1.0f);
            FileChoose_DrawTextRec(this->state.gfxCtx, this->stickRightPrompt.stickColorR,
                                   this->stickRightPrompt.stickColorG, this->stickRightPrompt.stickColorB,
                                   this->stickRightPrompt.stickColorA, this->stickRightPrompt.stickTexX,
                                   this->stickRightPrompt.stickTexY, this->stickRightPrompt.z, 0, 0, 1.0f, 1.0f);
        }

        switch (this->questType[this->buttonIndex]) {
            case QUEST_NORMAL:
            default:
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, this->logoAlpha);
                FileChoose_DrawTextureI8(this->state.gfxCtx, gTitleTheLegendOfTextTex, 72, 8, 156, 108, 72, 8, 1024,
                                         1024);
                FileChoose_DrawTextureI8(this->state.gfxCtx, gTitleOcarinaOfTimeTMTextTex, 96, 8, 154, 163, 96, 8, 1024,
                                         1024);
                FileChoose_DrawImageRGBA32(this->state.gfxCtx, 160, 135, gTitleZeldaShieldLogoTex, 160, 160);
                break;

            case QUEST_MASTER:
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, this->logoAlpha);
                FileChoose_DrawTextureI8(this->state.gfxCtx, gTitleTheLegendOfTextTex, 72, 8, 156, 108, 72, 8, 1024,
                                         1024);
                FileChoose_DrawTextureI8(this->state.gfxCtx, gTitleOcarinaOfTimeTMTextTex, 96, 8, 154, 163, 96, 8, 1024,
                                         1024);
                FileChoose_DrawImageRGBA32(this->state.gfxCtx, 160, 135, gTitleZeldaShieldLogoMQTex, 160, 160);
                if (gSaveContext.language == LANGUAGE_JPN || ResourceMgr_GetGameVersion(0) == OOT_NTSC_JP_MQ) {
                    FileChoose_DrawImageRGBA32(this->state.gfxCtx, 243, 184, gTitleUraLogoTex, 40, 40);
                    gDPPipeSync(POLY_OPA_DISP++);
                    gDPSetCycleType(POLY_OPA_DISP++, G_CYC_2CYCLE);
                    gDPSetRenderMode(POLY_OPA_DISP++, G_RM_PASS, G_RM_XLU_SURF2);
                    gDPSetCombineLERP(POLY_OPA_DISP++, TEXEL1, PRIMITIVE, PRIM_LOD_FRAC, TEXEL0, 0, 0, 0, TEXEL0,
                                      PRIMITIVE, ENVIRONMENT, COMBINED, ENVIRONMENT, COMBINED, 0, PRIMITIVE, 0);

                    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0x80, 170, 255, 255, 255);
                    gDPSetEnvColor(POLY_OPA_DISP++, ZREG(34), 100 + ZREG(35), 255 + ZREG(36), 255);

                    gDPLoadTextureBlock(POLY_OPA_DISP++, gTitleTitleJPNTex, G_IM_FMT_I, G_IM_SIZ_8b, 128, 16, 0,
                                        G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOMIRROR | G_TX_WRAP,
                                        G_TX_NOMASK, G_TX_NOLOD);
                    gDPLoadMultiBlock(POLY_OPA_DISP++, gTitleFlameEffectTex, 0x100, 1, G_IM_FMT_I, G_IM_SIZ_8b, 32, 32,
                                      0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 5, 5, 2, 1);
                    gDPSetTileSize(POLY_OPA_DISP++, 1, 0 & 0x7F, 0 & 0x7F, (0 & 0x7F) + ((32 - 1) << 2),
                                   (0 & 0x7F) + ((32 - 1) << 2));
                    gSPTextureRectangle(POLY_OPA_DISP++, 114 << 2, 179 << 2, (114 + 128) << 2, (179 + 16) << 2,
                                        G_TX_RENDERTILE, 0, 0, 1 << 10, 1 << 10);
                } else {
                    FileChoose_DrawImageRGBA32(this->state.gfxCtx, 182, 180, gTitleMasterQuestSubtitleTex, 128, 32);
                }
                break;

            case QUEST_GREGFORCE:
                FileChoose_DrawImageRGBA32(this->state.gfxCtx, 160, 135, gTitleZeldaShieldLogoTex, 160, 160);
                Interface_DrawTextLine(this->state.gfxCtx, "Gregforce", 112, 190, 255, 220, 100,
                                       this->logoAlpha, 1.0f, true);
                break;

            case QUEST_LOCAL_WORLD_SHUFFLE:
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, this->logoAlpha);
                FileChoose_DrawTextureI8(this->state.gfxCtx, gTitleTheLegendOfTextTex, 72, 8, 156, 108, 72, 8, 1024, 1024);
                FileChoose_DrawTextureI8(this->state.gfxCtx, gTitleOcarinaOfTimeTMTextTex, 96, 8, 154, 163, 96, 8, 1024, 1024);
                FileChoose_DrawImageRGBA32(this->state.gfxCtx, 160, 135,
                    ResourceMgr_GameHasOriginal() ? gTitleZeldaShieldLogoTex : gTitleZeldaShieldLogoMQTex, 160, 160);
                FileChoose_DrawLocalShuffleSubtitle(this->state.gfxCtx, this->logoAlpha);
                break;

            case QUEST_RANDOMIZER:
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, this->logoAlpha);
                FileChoose_DrawTextureI8(this->state.gfxCtx, gTitleTheLegendOfTextTex, 72, 8, 156, 108, 72, 8, 1024,
                                         1024);
                FileChoose_DrawTextureI8(this->state.gfxCtx, gTitleOcarinaOfTimeTMTextTex, 96, 8, 154, 163, 96, 8, 1024,
                                         1024);
                FileChoose_DrawImageRGBA32(
                    this->state.gfxCtx, 160, 135,
                    ResourceMgr_GameHasOriginal() ? gTitleZeldaShieldLogoTex : gTitleZeldaShieldLogoMQTex, 160, 160);
                FileChoose_DrawImageRGBA32(this->state.gfxCtx, 182, 180, gTitleRandomizerSubtitleTex, 128, 32);
                break;

            case QUEST_BOSSRUSH:
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, this->logoAlpha);
                FileChoose_DrawTextureI8(this->state.gfxCtx, gTitleTheLegendOfTextTex, 72, 8, 156, 108, 72, 8, 1024,
                                         1024);
                FileChoose_DrawTextureI8(this->state.gfxCtx, gTitleOcarinaOfTimeTMTextTex, 96, 8, 154, 163, 96, 8, 1024,
                                         1024);
                FileChoose_DrawImageRGBA32(
                    this->state.gfxCtx, 160, 135,
                    ResourceMgr_GameHasOriginal() ? gTitleZeldaShieldLogoTex : gTitleZeldaShieldLogoMQTex, 160, 160);
                FileChoose_DrawImageRGBA32(this->state.gfxCtx, 182, 180, gTitleBossRushSubtitleTex, 128, 32);
                break;
        }
    } else if (this->configMode == CM_BOSS_RUSH_MENU) {
        FileChoose_DrawBossRushMenuWindowContents(this);
    } else if (FileChoose_IsShufflePanel(this)) {
        FileChoose_DrawShuffleConfig(this);
    } else if (this->configMode == CM_RANDOMIZER_SETTINGS_MENU) {
        if (this->questType[this->buttonIndex] == QUEST_LOCAL_WORLD_SHUFFLE) {
            FileChoose_DrawLocalShuffleMenu(this);
        } else {
        uint8_t language = (gSaveContext.language == LANGUAGE_JPN) ? LANGUAGE_ENG : gSaveContext.language;
        uint8_t textAlpha = this->randomizerUIAlpha;

        for (uint8_t index = 0; index <= RSM_OPEN_RANDOMIZER_SETTINGS; index++) {
            uint8_t textColorR = 255;
            uint8_t textColorG = 255;
            uint8_t textColorB = 255;

            // If current index is the selected one, make the text yellow.
            if (this->randomizerIndex == index) {
                textColorB = 80;
            }

            // If no randomizer is loaded and text is "start randomizer" or when a seed is generating, make all options
            // gray.
            if ((index == RSM_START_RANDOMIZER && !Randomizer_IsSeedGenerated() && !Randomizer_IsSpoilerLoaded()) ||
                generating) {
                textColorR = textColorG = textColorB = 100;
            }

            Interface_DrawTextLine(this->state.gfxCtx, SohFileSelect_GetSettingText(index, language), 70,
                                   (80 + (index * 16)), textColorR, textColorG, textColorB, textAlpha, 0.8f, true);
        }

        // Show text to indicate randomizer is being generated.
        if (generating) {
            Interface_DrawTextLine(this->state.gfxCtx, SohFileSelect_GetSettingText(RSM_GENERATING, language), 70,
                                   (80 + 64), 255, 255, 255, textAlpha, 0.8f, true);
        }

        // If no randomizer is generated and "start randomizer" is selected, show text to explain why user can't start
        // the randomizer.
        if (!Randomizer_IsSeedGenerated() && !Randomizer_IsSpoilerLoaded() &&
            this->randomizerIndex == RSM_START_RANDOMIZER) {
            Interface_DrawTextLine(this->state.gfxCtx,
                                   SohFileSelect_GetSettingText(RSM_NO_RANDOMIZER_GENERATED, language), 70, (80 + 64),
                                   240, 80, 80, textAlpha, 0.8f, true);
        }

        uint16_t textOffset = 16 * this->randomizerIndex;
        Gfx_SetupDL_39Opa(this->state.gfxCtx);
        gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
        gDPLoadTextureBlock(POLY_OPA_DISP++, gArrowCursorTex, G_IM_FMT_IA, G_IM_SIZ_8b, 16, 24, 0,
                            G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 4, G_TX_NOMASK, G_TX_NOLOD,
                            G_TX_NOLOD);
        FileChoose_DrawTextRec(this->state.gfxCtx, this->stickRightPrompt.arrowColorR,
                               this->stickRightPrompt.arrowColorG, this->stickRightPrompt.arrowColorB, textAlpha, 62,
                               (85 + textOffset), 0.42f, 0, 0, 1.0f, 1.0f);
        }
    } else if (this->configMode != CM_ROTATE_TO_NAME_ENTRY && this->configMode != CM_START_BOSS_RUSH_MENU &&
               this->configMode != CM_ROTATE_TO_BOSS_RUSH_MENU && this->configMode != CM_BOSS_RUSH_TO_QUEST &&
               this->configMode != CM_START_RANDOMIZER_SETTINGS_MENU &&
               this->configMode != CM_ROTATE_TO_RANDOMIZER_SETTINGS_MENU &&
               this->configMode != CM_RANDOMIZER_SETTINGS_MENU_TO_QUEST &&
               this->configMode != CM_NAME_ENTRY_TO_RANDOMIZER_SETTINGS_MENU) {
        gDPPipeSync(POLY_OPA_DISP++);
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, this->titleAlpha[1]);
        gDPLoadTextureBlock(POLY_OPA_DISP++, sTitleLabels[gSaveContext.language][this->nextTitleLabel], G_IM_FMT_IA,
                            G_IM_SIZ_8b, 128, 16, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK,
                            G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
        gSP1Quadrangle(POLY_OPA_DISP++, 0, 2, 3, 1, 0);

        temp = 4;

        gDPPipeSync(POLY_OPA_DISP++);

        // draw file info box (large box when a file is selected)
        for (fileIndex = 0; fileIndex < 3; fileIndex++, temp += 20) {
            gDPPipeSync(POLY_OPA_DISP++);
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, this->windowColor[0], this->windowColor[1], this->windowColor[2],
                            this->fileInfoAlpha[fileIndex]);

            if (GameInteractor_Should(VB_FILE_SELECT_DRAW_FILE_INFO_BOX, true, this)) {
                gSPVertex(POLY_OPA_DISP++, &this->windowContentVtx[temp], 20, 0);

                for (quadVtxIndex = 0, i = 0; i < 5; i++, quadVtxIndex += 4) {
                    gDPLoadTextureBlock(POLY_OPA_DISP++, sFileInfoBoxTextures[i], G_IM_FMT_IA, G_IM_SIZ_16b,
                                        sFileInfoBoxPartWidths[i], 56, 0, G_TX_NOMIRROR | G_TX_WRAP,
                                        G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
                    gSP1Quadrangle(POLY_OPA_DISP++, quadVtxIndex, quadVtxIndex + 2, quadVtxIndex + 3, quadVtxIndex + 1,
                                   0);
                }
            }
        }

        for (i = 0; i < 3; i++, temp += 20) {
            // draw file button
            gSPVertex(POLY_OPA_DISP++, &this->windowContentVtx[temp], 20, 0);

            isActive = ((this->n64ddFlag == this->n64ddFlags[i]) || (this->nameBoxAlpha[i] == 0)) ? 0 : 1;

            if (!FileChoose_IsSaveCompatible(Save_GetSaveMetaInfo(i)) && Save_GetSaveMetaInfo(i)->valid) {
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, sWindowContentColors[1][0], sWindowContentColors[1][1],
                                sWindowContentColors[1][2], this->fileButtonAlpha[i]);
            } else {
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, sWindowContentColors[isActive][0],
                                sWindowContentColors[isActive][1], sWindowContentColors[isActive][2],
                                this->fileButtonAlpha[i]);
            }

            gDPLoadTextureBlock(POLY_OPA_DISP++, sFileButtonTextures[gSaveContext.language][i], G_IM_FMT_IA,
                                G_IM_SIZ_16b, 64, 16, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP,
                                G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            gSP1Quadrangle(POLY_OPA_DISP++, 0, 2, 3, 1, 0);

            // draw file name box
            if (!FileChoose_IsSaveCompatible(Save_GetSaveMetaInfo(i))) {
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, sWindowContentColors[1][0], sWindowContentColors[1][1],
                                sWindowContentColors[1][2], this->nameBoxAlpha[i]);
            } else {
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, sWindowContentColors[isActive][0],
                                sWindowContentColors[isActive][1], sWindowContentColors[isActive][2],
                                this->nameBoxAlpha[i]);
            }

            gDPLoadTextureBlock(POLY_OPA_DISP++, gFileSelNameBoxTex, G_IM_FMT_IA, G_IM_SIZ_16b, 108, 16, 0,
                                G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                                G_TX_NOLOD, G_TX_NOLOD);
            gSP1Quadrangle(POLY_OPA_DISP++, 4, 6, 7, 5, 0);

            // draw disk label for 64DD
            if (this->n64ddFlags[i]) {
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, sWindowContentColors[isActive][0],
                                sWindowContentColors[isActive][1], sWindowContentColors[isActive][2],
                                this->nameBoxAlpha[i]);
                gDPLoadTextureBlock(POLY_OPA_DISP++, gFileSelDISKButtonTex, G_IM_FMT_IA, G_IM_SIZ_16b, 44, 16, 0,
                                    G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                                    G_TX_NOLOD, G_TX_NOLOD);
                gSP1Quadrangle(POLY_OPA_DISP++, 8, 10, 11, 9, 0);
            }

            // draw rando label
            if (Save_GetSaveMetaInfo(i)->randoSave) {
                if (!FileChoose_IsSaveCompatible(Save_GetSaveMetaInfo(i))) {
                    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, sWindowContentColors[1][0], sWindowContentColors[1][1],
                                    sWindowContentColors[1][2], this->nameBoxAlpha[i]);
                } else {
                    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, sWindowContentColors[isActive][0],
                                    sWindowContentColors[isActive][1], sWindowContentColors[isActive][2],
                                    this->nameAlpha[i]);
                }
                gDPLoadTextureBlock(POLY_OPA_DISP++, gFileSelRANDButtonTex, G_IM_FMT_IA, G_IM_SIZ_16b, 44, 16, 0,
                                    G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                                    G_TX_NOLOD, G_TX_NOLOD);
                gSP1Quadrangle(POLY_OPA_DISP++, 8, 10, 11, 9, 0);
            }
            // Draw MQ label
            if (Save_GetSaveMetaInfo(i)->requiresMasterQuest && !Save_GetSaveMetaInfo(i)->randoSave &&
                Save_GetSaveMetaInfo(i)->valid) {
                if (!FileChoose_IsSaveCompatible(Save_GetSaveMetaInfo(i))) {
                    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, sWindowContentColors[1][0], sWindowContentColors[1][1],
                                    sWindowContentColors[1][2], this->nameBoxAlpha[i]);
                } else {
                    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, sWindowContentColors[isActive][0],
                                    sWindowContentColors[isActive][1], sWindowContentColors[isActive][2],
                                    this->nameAlpha[i]);
                }
                gDPLoadTextureBlock(POLY_OPA_DISP++, gFileSelMQButtonTex, G_IM_FMT_IA, G_IM_SIZ_16b, 44, 16, 0,
                                    G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                                    G_TX_NOLOD, G_TX_NOLOD);
                gSP1Quadrangle(POLY_OPA_DISP++, 8, 10, 11, 9, 0);
            }

            // draw connectors
            if (!FileChoose_IsSaveCompatible(Save_GetSaveMetaInfo(i)) && Save_GetSaveMetaInfo(i)->valid) {
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, sWindowContentColors[1][0], sWindowContentColors[1][1],
                                sWindowContentColors[1][2], this->fileButtonAlpha[i]);
            } else {
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, sWindowContentColors[isActive][0],
                                sWindowContentColors[isActive][1], sWindowContentColors[isActive][2],
                                this->connectorAlpha[i]);
            }
            gDPLoadTextureBlock(POLY_OPA_DISP++, gFileSelConnectorTex, G_IM_FMT_IA, G_IM_SIZ_8b, 24, 16, 0,
                                G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                                G_TX_NOLOD, G_TX_NOLOD);
            gSP1Quadrangle(POLY_OPA_DISP++, 12, 14, 15, 13, 0);

            if (this->n64ddFlags[i] || Save_GetSaveMetaInfo(i)->randoSave ||
                Save_GetSaveMetaInfo(i)->requiresMasterQuest) {
                gSP1Quadrangle(POLY_OPA_DISP++, 16, 18, 19, 17, 0);
            }
        }

        // draw file info
        for (fileIndex = 0; fileIndex < 3; fileIndex++) {
            isActive =
                ((this->n64ddFlag == this->n64ddFlags[fileIndex]) || (this->nameBoxAlpha[fileIndex] == 0)) ? 0 : 1;
            FileChoose_DrawFileInfo(&this->state, fileIndex, isActive);
        }

        gDPPipeSync(POLY_OPA_DISP++);
        gDPSetCombineLERP(POLY_OPA_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0,
                          PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
        gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);
        gSPVertex(POLY_OPA_DISP++, &this->windowContentVtx[0x274], 20, 0);

        // draw primary action buttons (copy/erase)
        for (quadVtxIndex = 0, i = 0; i < 2; i++, quadVtxIndex += 4) {
            gDPPipeSync(POLY_OPA_DISP++);
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, this->windowColor[0], this->windowColor[1], this->windowColor[2],
                            this->actionButtonAlpha[i]);
            gDPLoadTextureBlock(POLY_OPA_DISP++, sActionButtonTextures[gSaveContext.language][i], G_IM_FMT_IA,
                                G_IM_SIZ_16b, 64, 16, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP,
                                G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            gSP1Quadrangle(POLY_OPA_DISP++, quadVtxIndex, quadVtxIndex + 2, quadVtxIndex + 3, quadVtxIndex + 1, 0);
        }

        gDPPipeSync(POLY_OPA_DISP++);

        // draw confirm buttons (yes/quit)
        for (quadVtxIndex = 0, i = 0; i < 2; i++, quadVtxIndex += 4) {
            temp = this->confirmButtonTexIndices[i];

            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, this->windowColor[0], this->windowColor[1], this->windowColor[2],
                            this->confirmButtonAlpha[i]);
            gDPLoadTextureBlock(POLY_OPA_DISP++, sActionButtonTextures[gSaveContext.language][temp], G_IM_FMT_IA,
                                G_IM_SIZ_16b, 64, 16, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP,
                                G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            gSP1Quadrangle(POLY_OPA_DISP++, quadVtxIndex, quadVtxIndex + 2, quadVtxIndex + 3, quadVtxIndex + 1, 0);
        }

        // draw options button
        gDPPipeSync(POLY_OPA_DISP++);
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, this->windowColor[0], this->windowColor[1], this->windowColor[2],
                        this->optionButtonAlpha);
        gDPLoadTextureBlock(POLY_OPA_DISP++, sOptionsButtonTextures[gSaveContext.language], G_IM_FMT_IA, G_IM_SIZ_16b,
                            64, 16, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                            G_TX_NOLOD, G_TX_NOLOD);
        gSP1Quadrangle(POLY_OPA_DISP++, 8, 10, 11, 9, 0);

        // draw highlight over currently selected button
        if (((this->menuMode == FS_MENU_MODE_CONFIG) &&
             ((this->configMode == CM_MAIN_MENU) || (this->configMode == CM_SELECT_COPY_SOURCE) ||
              (this->configMode == CM_SELECT_COPY_DEST) || (this->configMode == CM_COPY_CONFIRM) ||
              (this->configMode == CM_ERASE_SELECT) || (this->configMode == CM_ERASE_CONFIRM))) ||
            ((this->menuMode == FS_MENU_MODE_SELECT) && (this->selectMode == SM_CONFIRM_FILE))) {
            gDPPipeSync(POLY_OPA_DISP++);
            gDPSetCombineLERP(POLY_OPA_DISP++, 1, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, 1, 0, PRIMITIVE, 0, TEXEL0,
                              0, PRIMITIVE, 0);
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, this->highlightColor[0], this->highlightColor[1],
                            this->highlightColor[2], this->highlightColor[3]);
            gDPLoadTextureBlock(POLY_OPA_DISP++, gFileSelBigButtonHighlightTex, G_IM_FMT_I, G_IM_SIZ_8b, 72, 24, 0,
                                G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                                G_TX_NOLOD, G_TX_NOLOD);
            gSP1Quadrangle(POLY_OPA_DISP++, 12, 14, 15, 13, 0);
        }

        // draw warning labels
        if (this->warningLabel > FS_WARNING_NONE) {
            gDPPipeSync(POLY_OPA_DISP++);
            gDPSetCombineLERP(POLY_OPA_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0,
                              PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, this->emptyFileTextAlpha);
            gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);
            gDPLoadTextureBlock(POLY_OPA_DISP++, sWarningLabels[gSaveContext.language][this->warningLabel], G_IM_FMT_IA,
                                G_IM_SIZ_8b, 128, 16, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP,
                                G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            gSP1Quadrangle(POLY_OPA_DISP++, 16, 18, 19, 17, 0);
        }

        gDPPipeSync(POLY_OPA_DISP++);
        gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIDECALA, G_CC_MODULATEIDECALA);

        CLOSE_DISPS(this->state.gfxCtx);
    }
}

void FileChoose_ConfigModeDraw(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    f32 eyeX;
    f32 eyeY;
    f32 eyeZ;

    OPEN_DISPS(this->state.gfxCtx);
    gDPPipeSync(POLY_OPA_DISP++);

    eyeX = 1000.0f * Math_CosS(ZREG(11)) - 1000.0f * Math_SinS(ZREG(11));
    eyeY = ZREG(13);
    eyeZ = 1000.0f * Math_SinS(ZREG(11)) + 1000.0f * Math_CosS(ZREG(11));

    FileChoose_SetView(this, eyeX, eyeY, eyeZ);
    SkyboxDraw_Draw(&this->skyboxCtx, this->state.gfxCtx, 1, this->envCtx.skyboxBlend, eyeX, eyeY, eyeZ);
    gDPSetTextureLUT(POLY_OPA_DISP++, G_TT_NONE);
    ZREG(11) += ZREG(10);
    Environment_UpdateSkybox(NULL, SKYBOX_NORMAL_SKY, &this->envCtx, &this->skyboxCtx);
    gDPPipeSync(POLY_OPA_DISP++);
    Gfx_SetupDL_42Opa(this->state.gfxCtx);
    FileChoose_SetView(this, 0.0f, 0.0f, 64.0f);
    FileChoose_SetWindowVtx(&this->state);
    FileChoose_SetWindowContentVtx(&this->state);

    FrameInterpolation_RecordOpenChild(this, this->configMode);

    if (this->configMode != CM_NAME_ENTRY && this->configMode != CM_START_NAME_ENTRY &&
        this->configMode != CM_QUEST_MENU && this->configMode != CM_NAME_ENTRY_TO_QUEST_MENU &&
        this->configMode != CM_RANDOMIZER_SETTINGS_MENU && !FileChoose_IsShufflePanel(this) &&
        this->configMode != CM_NAME_ENTRY_TO_RANDOMIZER_SETTINGS_MENU) {
        gDPPipeSync(POLY_OPA_DISP++);
        gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, this->windowColor[0], this->windowColor[1], this->windowColor[2],
                        this->windowAlpha);
        gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);

        Matrix_Translate(0.0f, 0.0f, -93.6f, MTXMODE_NEW);
        Matrix_Scale(0.78f, 0.78f, 0.78f, MTXMODE_APPLY);

        if (this->windowRot != 0) {
            if ((this->configMode >= CM_MAIN_TO_OPTIONS && this->configMode <= CM_OPTIONS_TO_MAIN) ||
                this->configMode == CM_ROTATE_TO_QUEST_MENU || this->configMode == CM_QUEST_TO_MAIN) {
                Matrix_RotateX(this->windowRot / 100.0f, MTXMODE_APPLY);
            } else {
                Matrix_RotateX((this->windowRot - 942.0f) / 100.0f, MTXMODE_APPLY);
            }
        }

        gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(this->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

        gSPVertex(POLY_OPA_DISP++, &this->windowVtx[0], 32, 0);
        gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow1DL);

        gSPVertex(POLY_OPA_DISP++, &this->windowVtx[32], 32, 0);
        gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow2DL);

        gSPVertex(POLY_OPA_DISP++, &this->windowVtx[64], 16, 0);
        gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow3DL);

        gDPPipeSync(POLY_OPA_DISP++);

        FileChoose_DrawWindowContents(&this->state);
    }

    // draw name entry menu
    if ((this->configMode >= CM_ROTATE_TO_NAME_ENTRY) && (this->configMode <= CM_NAME_ENTRY_TO_MAIN)) {
        gDPPipeSync(POLY_OPA_DISP++);
        gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, this->windowColor[0], this->windowColor[1], this->windowColor[2],
                        this->windowAlpha);
        gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);

        Matrix_Translate(0.0f, 0.0f, -93.6f, MTXMODE_NEW);
        Matrix_Scale(0.78f, 0.78f, 0.78f, MTXMODE_APPLY);
        // Invert name select when switching from randomizer settings menu to name entry, otherwise
        // it'll show on the backside while rotating to the menu.
        if (this->configMode == CM_ROTATE_TO_NAME_ENTRY && this->prevConfigMode == CM_RANDOMIZER_SETTINGS_MENU) {
            Matrix_RotateX((this->windowRot - 314.0f) / 100.0f, MTXMODE_APPLY);
        } else {
            Matrix_RotateX((this->windowRot - 628.0f) / 100.0f, MTXMODE_APPLY);
        }
        gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(this->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

        gSPVertex(POLY_OPA_DISP++, &this->windowVtx[0], 32, 0);
        gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow1DL);

        gSPVertex(POLY_OPA_DISP++, &this->windowVtx[32], 32, 0);
        gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow2DL);

        gSPVertex(POLY_OPA_DISP++, &this->windowVtx[64], 16, 0);
        gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow3DL);

        gDPPipeSync(POLY_OPA_DISP++);

        if (ResourceMgr_GetGameRegion(0) == GAME_REGION_PAL && gSaveContext.language != LANGUAGE_JPN) {
            FileChoose_DrawNameEntry(&this->state);
        } else { // GAME_REGION_NTSC
            FileChoose_DrawNameEntryNES(&this->state);
        }
    }

    // draw options menu
    if ((this->configMode >= CM_MAIN_TO_OPTIONS) && (this->configMode <= CM_OPTIONS_TO_MAIN)) {
        gDPPipeSync(POLY_OPA_DISP++);
        gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, this->windowColor[0], this->windowColor[1], this->windowColor[2],
                        this->windowAlpha);
        gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);

        Matrix_Translate(0.0f, 0.0f, -93.6f, MTXMODE_NEW);
        Matrix_Scale(0.78f, 0.78f, 0.78f, MTXMODE_APPLY);
        Matrix_RotateX((this->windowRot - 314.0f) / 100.0f, MTXMODE_APPLY);

        gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(this->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

        gSPVertex(POLY_OPA_DISP++, &this->windowVtx[0], 32, 0);
        gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow1DL);

        gSPVertex(POLY_OPA_DISP++, &this->windowVtx[32], 32, 0);
        gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow2DL);

        gSPVertex(POLY_OPA_DISP++, &this->windowVtx[64], 16, 0);
        gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow3DL);

        gDPPipeSync(POLY_OPA_DISP++);

        if (ResourceMgr_GetGameRegion(0) == GAME_REGION_PAL && gSaveContext.language != LANGUAGE_JPN) {
            FileChoose_DrawOptions(&this->state);
        } else { // GAME_REGION_NTSC
            FileChoose_DrawOptionsNES(&this->state);
        }
    }

    // draw quest menu
    if (this->configMode == CM_QUEST_MENU || (this->configMode == CM_ROTATE_TO_QUEST_MENU) ||
        this->configMode == CM_ROTATE_TO_NAME_ENTRY || this->configMode == CM_QUEST_TO_MAIN ||
        this->configMode == CM_NAME_ENTRY_TO_QUEST_MENU || this->configMode == CM_ROTATE_TO_BOSS_RUSH_MENU ||
        this->configMode == CM_ROTATE_TO_RANDOMIZER_SETTINGS_MENU ||
        this->configMode == CM_NAME_ENTRY_TO_RANDOMIZER_SETTINGS_MENU) {
        // window
        gDPPipeSync(POLY_OPA_DISP++);
        gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, this->windowColor[0], this->windowColor[1], this->windowColor[2],
                        this->windowAlpha);
        gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);

        Matrix_Translate(0.0f, 0.0f, -93.6f, MTXMODE_NEW);
        Matrix_Scale(0.78f, 0.78f, 0.78f, MTXMODE_APPLY);
        Matrix_RotateX((this->windowRot - 314.0f) / 100.0f, MTXMODE_APPLY);

        gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(this->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

        gSPVertex(POLY_OPA_DISP++, &this->windowVtx[0], 32, 0);
        gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow1DL);

        gSPVertex(POLY_OPA_DISP++, &this->windowVtx[32], 32, 0);
        gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow2DL);

        gSPVertex(POLY_OPA_DISP++, &this->windowVtx[64], 16, 0);
        gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow3DL);

        gDPPipeSync(POLY_OPA_DISP++);

        FileChoose_DrawWindowContents(&this->state);
    }

    // Draw Boss Rush / Randomizer Options Menu
    if (this->configMode == CM_BOSS_RUSH_MENU || this->configMode == CM_ROTATE_TO_BOSS_RUSH_MENU ||
        this->configMode == CM_START_BOSS_RUSH_MENU || this->configMode == CM_BOSS_RUSH_TO_QUEST ||
        this->configMode == CM_RANDOMIZER_SETTINGS_MENU || this->configMode == CM_ROTATE_TO_RANDOMIZER_SETTINGS_MENU ||
        this->configMode == CM_START_RANDOMIZER_SETTINGS_MENU ||
        this->configMode == CM_RANDOMIZER_SETTINGS_MENU_TO_QUEST || FileChoose_IsShufflePanel(this)) {
        // window
        gDPPipeSync(POLY_OPA_DISP++);
        gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, this->windowColor[0], this->windowColor[1], this->windowColor[2],
                        this->windowAlpha);
        gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);

        Matrix_Translate(0.0f, 0.0f, -93.6f, MTXMODE_NEW);
        Matrix_Scale(0.78f, 0.78f, 0.78f, MTXMODE_APPLY);
        Matrix_RotateX((this->windowRot - 628.0f) / 100.0f, MTXMODE_APPLY);

        gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(this->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

        gSPVertex(POLY_OPA_DISP++, &this->windowVtx[0], 32, 0);
        gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow1DL);

        gSPVertex(POLY_OPA_DISP++, &this->windowVtx[32], 32, 0);
        gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow2DL);

        gSPVertex(POLY_OPA_DISP++, &this->windowVtx[64], 16, 0);
        gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow3DL);

        gDPPipeSync(POLY_OPA_DISP++);

        FileChoose_DrawWindowContents(&this->state);
    }

    gDPPipeSync(POLY_OPA_DISP++);
    FileChoose_SetView(this, 0.0f, 0.0f, 64.0f);

    DrawSeedHashSprites(this);

    FrameInterpolation_RecordCloseChild();

    CLOSE_DISPS(this->state.gfxCtx);
}

/**
 * Fade out the main menu elements to transition to select mode.
 * Update function for `SM_FADE_MAIN_TO_SELECT`
 */
void FileChoose_FadeMainToSelect(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    s16 i;

    for (i = 0; i < 3; i++) {
        if (i != this->buttonIndex) {
            this->fileButtonAlpha[i] -= 25;
            this->actionButtonAlpha[FS_BTN_ACTION_COPY] = this->actionButtonAlpha[FS_BTN_ACTION_ERASE] =
                this->optionButtonAlpha = this->fileButtonAlpha[i];

            if (Save_GetSaveMetaInfo(i)->valid) {
                this->nameAlpha[i] = this->nameBoxAlpha[i] = this->fileButtonAlpha[i];
                this->connectorAlpha[i] -= 31;
            }
        }
    }

    this->titleAlpha[0] -= 31;
    this->titleAlpha[1] += 31;
    this->actionTimer--;

    if (this->actionTimer == 0) {
        this->actionTimer = 8;
        this->selectMode++;
        this->confirmButtonIndex = FS_BTN_CONFIRM_YES;
        sLastFileChooseButtonIndex = -1;
    }
}

/**
 * Moves the selected file to the top of the window.
 * Update function for `SM_MOVE_FILE_TO_TOP`
 */
void FileChoose_MoveSelectedFileToTop(GameState* thisx) {
    static s16 fileYOffsets[] = { 0, 16, 32 }; // amount to move by to reach the top of the screen
    FileChooseContext* this = (FileChooseContext*)thisx;
    s16 yStep;

    yStep = ABS(this->buttonYOffsets[this->buttonIndex] - fileYOffsets[this->buttonIndex]) / this->actionTimer;
    this->buttonYOffsets[this->buttonIndex] += yStep;
    this->actionTimer--;

    if ((this->actionTimer == 0) || (this->buttonYOffsets[this->buttonIndex] == fileYOffsets[this->buttonIndex])) {
        this->buttonYOffsets[FS_BTN_SELECT_YES] = this->buttonYOffsets[FS_BTN_SELECT_QUIT] = -24;
        this->actionTimer = 8;
        this->selectMode++;
    }
}

/**
 * Fade in the file info for the selected file.
 * Update function for `SM_FADE_IN_FILE_INFO`
 */
void FileChoose_FadeInFileInfo(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    this->fileInfoAlpha[this->buttonIndex] += 25;
    this->nameBoxAlpha[this->buttonIndex] -= 50;

    if (this->nameBoxAlpha[this->buttonIndex] <= 0) {
        this->nameBoxAlpha[this->buttonIndex] = 0;
    }

    this->actionTimer--;

    if (this->actionTimer == 0) {
        this->fileInfoAlpha[this->buttonIndex] = 200;
        this->actionTimer = 8;
        this->selectMode++;
    }

    this->confirmButtonAlpha[FS_BTN_CONFIRM_YES] = this->confirmButtonAlpha[FS_BTN_CONFIRM_QUIT] =
        this->fileInfoAlpha[this->buttonIndex];
}

/**
 * Update the cursor and handle the option that the player picks for confirming the selected file.
 * Update function for `SM_CONFIRM_FILE`
 */
void FileChoose_ConfirmFile(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    Input* input = &this->state.input[0];
    bool dpad = CVarGetInteger(CVAR_SETTING("DpadInText"), 0);

    if (CHECK_BTN_ALL(input->press.button, BTN_START) || (CHECK_BTN_ALL(input->press.button, BTN_A))) {
        if (this->confirmButtonIndex == FS_BTN_CONFIRM_YES) {
            Rumble_Request(300.0f, 180, 20, 100);
            Audio_PlaySfxGeneral(NA_SE_SY_FSEL_DECIDE_L, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                 &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
            this->selectMode = SM_FADE_OUT;
            func_800F6964(0xF);
        } else {
            Audio_PlaySfxGeneral(NA_SE_SY_FSEL_CLOSE, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                 &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
            this->selectMode++;
        }
    } else if (CHECK_BTN_ALL(input->press.button, BTN_B)) {
        Audio_PlaySfxGeneral(NA_SE_SY_FSEL_CLOSE, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                             &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
        this->selectMode++;
    } else if ((ABS(this->stickRelY) >= 30) || (dpad && CHECK_BTN_ANY(input->press.button, BTN_DDOWN | BTN_DUP))) {
        Audio_PlaySfxGeneral(NA_SE_SY_FSEL_CURSOR, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                             &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
        this->confirmButtonIndex ^= 1;
    }

    if (sLastFileChooseButtonIndex != this->confirmButtonIndex) {
        GameInteractor_ExecuteOnUpdateFileSelectConfirmationSelection(this->confirmButtonIndex);
        sLastFileChooseButtonIndex = this->confirmButtonIndex;
    }
}

/**
 * Fade out the file info for the selected file before returning to the main menu.
 * Update function for `SM_FADE_OUT_FILE_INFO`
 */
void FileChoose_FadeOutFileInfo(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    this->fileInfoAlpha[this->buttonIndex] -= 25;
    this->nameBoxAlpha[this->buttonIndex] += 25;
    this->actionTimer--;

    if (this->actionTimer == 0) {
        this->buttonYOffsets[FS_BTN_SELECT_YES] = this->buttonYOffsets[FS_BTN_SELECT_QUIT] = 0;
        this->nameBoxAlpha[this->buttonIndex] = 200;
        this->fileInfoAlpha[this->buttonIndex] = 0;
        this->nextTitleLabel = FS_TITLE_SELECT_FILE;
        this->actionTimer = 8;
        this->selectMode++;
        sLastFileChooseButtonIndex = -1;
    }

    this->confirmButtonAlpha[0] = this->confirmButtonAlpha[1] = this->fileInfoAlpha[this->buttonIndex];
}

/**
 * Move the selected file back to the slot position then go to config mode for the main menu.
 * Update function for `SM_MOVE_FILE_TO_SLOT`
 */
void FileChoose_MoveSelectedFileToSlot(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    s16 yStep;
    s16 i;

    yStep = ABS(this->buttonYOffsets[this->buttonIndex]) / this->actionTimer;
    this->buttonYOffsets[this->buttonIndex] -= yStep;

    if (this->buttonYOffsets[this->buttonIndex] <= 0) {
        this->buttonYOffsets[this->buttonIndex] = 0;
    }

    for (i = 0; i < 3; i++) {
        if (i != this->buttonIndex) {
            this->fileButtonAlpha[i] += 25;

            if (this->fileButtonAlpha[i] >= 200) {
                this->fileButtonAlpha[i] = 200;
            }

            this->actionButtonAlpha[FS_BTN_ACTION_COPY] = this->actionButtonAlpha[FS_BTN_ACTION_ERASE] =
                this->optionButtonAlpha = this->fileButtonAlpha[i];

            if (Save_GetSaveMetaInfo(i)->valid) {
                this->nameBoxAlpha[i] = this->nameAlpha[i] = this->fileButtonAlpha[i];
                this->connectorAlpha[i] += 31;
            }
        }
    }

    this->titleAlpha[0] -= 31;
    this->titleAlpha[1] += 31;
    this->actionTimer--;

    if (this->actionTimer == 0) {
        this->titleAlpha[0] = 255;
        this->titleAlpha[1] = 0;
        this->titleLabel = this->nextTitleLabel;
        this->actionTimer = 8;
        this->menuMode = FS_MENU_MODE_CONFIG;
        this->configMode = CM_MAIN_MENU;
        this->nextConfigMode = CM_MAIN_MENU;
        this->selectMode = SM_FADE_MAIN_TO_SELECT;
    }
}

/**
 * Fill the screen with black to fade out.
 * Update function for `SM_FADE_OUT`
 */
void FileChoose_FadeOut(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    sScreenFillAlpha += VREG(10);

    if (sScreenFillAlpha >= 255) {
        sScreenFillAlpha = 255;
        this->selectMode++;
    }
}

/**
 * Load the save for the appropriate file and start the game.
 * Note: On Debug ROM, File 1 will go to Map Select.
 * Update function for `SM_LOAD_GAME`
 */
// Recover via the existing return-to-slot animation; never schedule gameplay.
static void FileChoose_RecoverRefusedLoad(FileChooseContext* this) {
    sScreenFillAlpha = 0;
    this->selectMode = SM_FADE_OUT_FILE_INFO;
    this->actionTimer = 8;
    this->confirmButtonIndex = FS_BTN_CONFIRM_QUIT;
    Audio_PlaySequenceWithSeqPlayerIO(SEQ_PLAYER_BGM_MAIN, NA_BGM_FILE_SELECT, 0, 7, 1);
}

void FileChoose_LoadGame(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    FileChoose_EndShuffleSession(this);
    u16 swordEquipValue;
    s32 pad;

    Audio_PlaySfxGeneral(NA_SE_SY_FSEL_DECIDE_L, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                         &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
    gSaveContext.fileNum = this->buttonIndex;
    gSaveContext.gameMode = GAMEMODE_NORMAL;
    Randomizer_WaitForGeneration();

    if (this->buttonIndex == 0xFF) {
        Sram_InitDebugSave();
    } else if (this->buttonIndex == 0xFE) {
        Sram_InitBossRushSave();
    } else if (!Sram_OpenSave()) {
        FileChoose_RecoverRefusedLoad(this);
        return;
    }

    if (this->buttonIndex == 0xFF ||
        (this->buttonIndex == FS_BTN_SELECT_FILE_1 && MoDebugModeEnabled() && !IS_LOCAL_WORLD_SHUFFLE &&
         !Save_GetSaveMetaInfo(this->buttonIndex)->gregforceSave)) {
        SET_NEXT_GAMESTATE(&this->state, Select_Init, SelectContext);
    } else {
        SET_NEXT_GAMESTATE(&this->state, Play_Init, PlayState);
    }

    this->state.running = false;

    gSaveContext.respawn[0].entranceIndex = ENTR_LOAD_OPENING;
    gSaveContext.respawnFlag = 0;
    gSaveContext.seqId = (u8)NA_BGM_DISABLED;
    gSaveContext.natureAmbienceId = 0xFF;
    gSaveContext.showTitleCard = true;
    if (!CVarGetInteger(CVAR_ENHANCEMENT("DogFollowsEverywhere"), 0)) {
        gSaveContext.dogParams = 0;
    }
    gSaveContext.timerState = TIMER_STATE_OFF;
    gSaveContext.subTimerState = SUBTIMER_STATE_OFF;
    gSaveContext.eventInf[0] = 0;
    gSaveContext.eventInf[1] = 0;
    gSaveContext.eventInf[2] = 0;
    gSaveContext.eventInf[3] = 0;
    gSaveContext.prevHudVisibilityMode = 0x32;
    gSaveContext.nayrusLoveTimer = 0;
    gSaveContext.healthAccumulator = 0;
    gSaveContext.magicState = MAGIC_STATE_IDLE;
    gSaveContext.prevMagicState = MAGIC_STATE_IDLE;
    gSaveContext.forcedSeqId = NA_BGM_GENERAL_SFX;
    gSaveContext.skyboxTime = 0;
    gSaveContext.nextTransitionType = TRANS_NEXT_TYPE_DEFAULT;
    gSaveContext.nextCutsceneIndex = 0xFFEF;
    gSaveContext.cutsceneTrigger = 0;
    gSaveContext.chamberCutsceneNum = 0;
    gSaveContext.nextDayTime = 0xFFFF;
    gSaveContext.retainWeatherMode = 0;

    for (int buttonIndex = 0; buttonIndex < ARRAY_COUNT(gSaveContext.buttonStatus); buttonIndex++) {
        gSaveContext.buttonStatus[buttonIndex] = BTN_ENABLED;
    }

    gSaveContext.forceRisingButtonAlphas = gSaveContext.nextHudVisibilityMode = gSaveContext.hudVisibilityMode =
        gSaveContext.hudVisibilityModeTimer = gSaveContext.magicCapacity = 0;

    gSaveContext.magicFillTarget = gSaveContext.magic;
    gSaveContext.magic = 0;
    gSaveContext.magicLevel = gSaveContext.magic;

    osSyncPrintf(VT_FGCOL(GREEN));
    osSyncPrintf("Z_MAGIC_NOW_NOW=%d  MAGIC_NOW=%d\n", ((void)0, gSaveContext.magicFillTarget), gSaveContext.magic);
    osSyncPrintf(VT_RST);

    gSaveContext.naviTimer = 0;

    GameInteractor_ExecuteOnLoadGame(gSaveContext.fileNum);
}

static void (*gSelectModeUpdateFuncs[])(GameState*) = {
    FileChoose_FadeMainToSelect, FileChoose_MoveSelectedFileToTop,  FileChoose_FadeInFileInfo, FileChoose_ConfirmFile,
    FileChoose_FadeOutFileInfo,  FileChoose_MoveSelectedFileToSlot, FileChoose_FadeOut,        FileChoose_LoadGame,
};

void FileChoose_SelectModeUpdate(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    gSelectModeUpdateFuncs[this->selectMode](&this->state);
}

void FileChoose_SelectModeDraw(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    f32 eyeX;
    f32 eyeY;
    f32 eyeZ;

    OPEN_DISPS(this->state.gfxCtx);

    gDPPipeSync(POLY_OPA_DISP++);

    eyeX = 1000.0f * Math_CosS(ZREG(11)) - 1000.0f * Math_SinS(ZREG(11));
    eyeY = ZREG(13);
    eyeZ = 1000.0f * Math_SinS(ZREG(11)) + 1000.0f * Math_CosS(ZREG(11));

    FileChoose_SetView(this, eyeX, eyeY, eyeZ);
    SkyboxDraw_Draw(&this->skyboxCtx, this->state.gfxCtx, 1, this->envCtx.skyboxBlend, eyeX, eyeY, eyeZ);
    gDPSetTextureLUT(POLY_OPA_DISP++, G_TT_NONE);
    ZREG(11) += ZREG(10);
    Environment_UpdateSkybox(NULL, SKYBOX_NORMAL_SKY, &this->envCtx, &this->skyboxCtx);
    gDPPipeSync(POLY_OPA_DISP++);
    Gfx_SetupDL_42Opa(this->state.gfxCtx);
    FileChoose_SetView(this, 0.0f, 0.0f, 64.0f);
    FileChoose_SetWindowVtx(&this->state);
    FileChoose_SetWindowContentVtx(&this->state);

    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, this->windowColor[0], this->windowColor[1], this->windowColor[2],
                    this->windowAlpha);
    gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);

    Matrix_Translate(0.0f, 0.0f, -93.6f, MTXMODE_NEW);
    Matrix_Scale(0.78f, 0.78f, 0.78f, MTXMODE_APPLY);
    Matrix_RotateX(this->windowRot / 100.0f, MTXMODE_APPLY);
    gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(this->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

    gSPVertex(POLY_OPA_DISP++, &this->windowVtx[0], 32, 0);
    gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow1DL);

    gSPVertex(POLY_OPA_DISP++, &this->windowVtx[32], 32, 0);
    gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow2DL);

    gSPVertex(POLY_OPA_DISP++, &this->windowVtx[64], 16, 0);
    gSPDisplayList(POLY_OPA_DISP++, gFileSelWindow3DL);

    FileChoose_DrawWindowContents(&this->state);
    gDPPipeSync(POLY_OPA_DISP++);
    FileChoose_SetView(this, 0.0f, 0.0f, 64.0f);

    CLOSE_DISPS(this->state.gfxCtx);
}

static void (*gFileSelectDrawFuncs[])(GameState*) = {
    FileChoose_InitModeDraw,
    FileChoose_ConfigModeDraw,
    FileChoose_SelectModeDraw,
};

static void (*gFileSelectUpdateFuncs[])(GameState*) = {
    FileChoose_InitModeUpdate,
    FileChoose_ConfigModeUpdate,
    FileChoose_SelectModeUpdate,
};

static const char* randoVersionWarningText[] = {
    // English
    "This save was created on a different version of SoH.\nThings may be broken. Play at your own risk.",
    // German
    "Dieser Spielstand wurde auf einer anderen Version\nvon SoH erstellt.\nEs könnten Fehler auftreten.",
    // French
    "Cette sauvegarde a été créée sur une version\ndifférente de SoH.\nCertaines fonctionnalités peuvent être "
    "corrompues.",
    // Japanese NTSC TODO:
    "This save was created on a different version of SoH.\nThings may be broken. Play at your own risk.",
};

void FileChoose_DrawRandoSaveVersionWarning(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;

    OPEN_DISPS(this->state.gfxCtx);

    // Draw rando seed warning when build version doesn't match for Major or Minor number
    for (int fileIndex = 0; fileIndex < 3; fileIndex++) {
        if (Save_GetSaveMetaInfo(fileIndex)->randoSave == 1 && this->menuMode == FS_MENU_MODE_SELECT &&
            (gBuildVersionMajor != Save_GetSaveMetaInfo(fileIndex)->buildVersionMajor ||
             gBuildVersionMinor != Save_GetSaveMetaInfo(fileIndex)->buildVersionMinor)) {

            // Use file info alpha to match fading
            u8 textAlpha = this->fileInfoAlpha[fileIndex];
            if (textAlpha >= 200) {
                textAlpha = 225;
            }

            // Compute the height for a "squished" textbox texture
            s16 height = ((gSaveContext.language == LANGUAGE_ENG) || (gSaveContext.language == LANGUAGE_JPN))
                             ? 32
                             : 40; // English is only 2 lines
            // float math to get a S5.10 number that will squish the texture
            f32 texCoordinateHeightF = 512 / ((f32)height / 64);
            s16 texCoordinateHeightScale = texCoordinateHeightF + 0.5f;
            s16 bottomOffset = 4;

            Gfx_SetupDL_39Opa(this->state.gfxCtx);
            gDPSetAlphaDither(POLY_OPA_DISP++, G_AD_DISABLE);
            gSPClearGeometryMode(POLY_OPA_DISP++, G_SHADE);
            gDPSetCombineLERP(POLY_OPA_DISP++, 0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, PRIMITIVE, TEXEL0,
                              0, PRIMITIVE, 0);
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0, 0, 0, textAlpha);
            gDPLoadTextureBlock_4b(POLY_OPA_DISP++, gDefaultMessageBackgroundTex, G_IM_FMT_I, 128, 64, 0, G_TX_MIRROR,
                                   G_TX_MIRROR, 7, 0, G_TX_NOLOD, G_TX_NOLOD);
            gSPTextureRectangle(POLY_OPA_DISP++, 32 << 2, (SCREEN_HEIGHT - height - bottomOffset) << 2,
                                (SCREEN_WIDTH - 32) << 2, (SCREEN_HEIGHT - bottomOffset) << 2, G_TX_RENDERTILE, 0, 0,
                                1 << 10, texCoordinateHeightScale << 1);

            Interface_DrawTextLine(this->state.gfxCtx, randoVersionWarningText[gSaveContext.language], 36,
                                   SCREEN_HEIGHT - height, 255, 255, 255, textAlpha, 0.8f, 1);
        }
    }

    CLOSE_DISPS(this->state.gfxCtx);
}

#ifdef SOH_ENABLE_LAKE_DIAGNOSTICS
static bool FileChoose_RunLakeDiagnostic(FileChooseContext* this) {
    static bool attempted = false;
    static bool generatingCombined = false;
    const s32 diagnosticSlot = NewGameConfig_LakeDiagnosticSlot();
    if ((attempted && !generatingCombined) || diagnosticSlot == 0) return false;
    attempted = true;
    const u8 slot = diagnosticSlot - 1;
    this->buttonIndex = slot;
    bool created = false;
    const s32 diagnosticMode = NewGameConfig_LakeDiagnostic();
    if ((diagnosticMode == 11 || diagnosticMode == 13 || diagnosticMode == 15 || diagnosticMode == 17 ||
         diagnosticMode == 19 || diagnosticMode == 21 || diagnosticMode == 23 || diagnosticMode == 25 ||
         diagnosticMode == 27 || diagnosticMode == 29 || diagnosticMode == 32 || diagnosticMode == 37 || diagnosticMode == 40) &&
        !Save_GetSaveMetaInfo(slot)->valid) {
        const s32 rulesVersion = diagnosticMode == 40 ? NEW_GAME_HYBRID_ENEMY_RULES_V18
            : diagnosticMode == 37 ? NEW_GAME_HYBRID_ENEMY_RULES_V17
            : diagnosticMode == 32 ? NEW_GAME_HYBRID_ENEMY_RULES_V16 : 6 + (diagnosticMode - 11) / 2;
        if (!generatingCombined) {
            this->questType[slot] = QUEST_LOCAL_WORLD_SHUFFLE;
            FileChoose_BeginShuffleSession(this);
            generatingCombined = Sram_StageLocalShuffle(this);
            if (generatingCombined) return true;
        } else {
            const s32 generated = LocalWorldShuffle_PollGeneration();
            if (generated == 0) return true;
            generatingCombined = false;
            if (generated == 1) {
                LocalWorldShuffle_ChooseSeedReview(true);
                if (LocalWorldShuffle_PollSeedReview() == 1) {
                    const u8 name[8] = {10, 62, 62, 62, 62, 62, 62, 62};
                    memcpy(Save_GetSaveMetaInfo(slot)->playerName, name, sizeof(name));
                    created = Sram_InitSave(this);
                }
            }
        }
        if (!created) {
            LUSLOG_INFO("Rules %d combined diagnostic creation failed for slot %d", rulesVersion, slot);
            FileChoose_EndShuffleSession(this);
            return false;
        }
        LUSLOG_INFO("Rules %d combined diagnostic created slot %d", rulesVersion, slot);
    } else if (!Save_GetSaveMetaInfo(slot)->valid &&
        (diagnosticMode == 1 || diagnosticMode == 3 || diagnosticMode == 4 || diagnosticMode == 6 ||
         diagnosticMode == 8 || diagnosticMode == 10 || diagnosticMode == 12 || diagnosticMode == 14 ||
         diagnosticMode == 16 || diagnosticMode == 18 || diagnosticMode == 20 || diagnosticMode == 22 ||
         diagnosticMode == 24 || diagnosticMode == 26 || diagnosticMode == 28 ||
         diagnosticMode == 30 || diagnosticMode == 31 || diagnosticMode == 33 || diagnosticMode == 34 ||
         diagnosticMode == 35 || diagnosticMode == 36 || diagnosticMode == 38 || diagnosticMode == 39)) {
        this->questType[slot] = QUEST_LOCAL_WORLD_SHUFFLE;
        FileChoose_BeginShuffleSession(this);
        if (Sram_StageLocalShuffle(this)) {
            const u64 rejectedToken = this->localShuffleToken;
            LocalWorldShuffle_ChooseSeedReview(false);
            if (LocalWorldShuffle_PollSeedReview() == 2 && !Save_GetSaveMetaInfo(slot)->valid &&
                Sram_StageLocalShuffle(this)) {
                LocalWorldShuffle_ChooseSeedReview(true);
                if (LocalWorldShuffle_PollSeedReview() == 1) {
                    const u8 name[8] = { 10, 62, 62, 62, 62, 62, 62, 62 };
                    const s32 staleAccepted = LocalWorldShuffle_CommitLockedReviewedSeed(
                        slot, rejectedToken, &this->localShuffleConfig, name);
                    if (!staleAccepted) {
                        memcpy(Save_GetSaveMetaInfo(slot)->playerName, name, sizeof(name));
                        created = Sram_InitSave(this);
                    }
                    LUSLOG_INFO("H1 Lake transaction slot=%d staleAccepted=%d created=%d", slot, staleAccepted, created);
                }
            }
        }
        if (!created) {
            LUSLOG_INFO("H1 Lake diagnostic creation failed for slot %d", slot);
            FileChoose_EndShuffleSession(this);
            return false;
        }
    }
    if (!Save_GetSaveMetaInfo(slot)->valid) return false;
    FileChoose_LoadGame(&this->state);
    if (created && !this->state.running && diagnosticMode != 11) {
        gSaveContext.entranceIndex = ENTR_LAKE_HYLIA_NORTH_EXIT;
        gSaveContext.dayTime = 0x8000;
    }
    return !this->state.running;
}

#endif

void FileChoose_Main(GameState* thisx) {
    static void* controlsTextures[] = {
        gFileSelControlsENGTex,
        gFileSelControlsGERTex,
        gFileSelControlsFRATex,
        gFileSelControlsJPNTex,
    };
    FileChooseContext* this = (FileChooseContext*)thisx;
#ifdef SOH_ENABLE_LAKE_DIAGNOSTICS
    if (FileChoose_RunLakeDiagnostic(this)) return;
#endif
    Input* input = &this->state.input[0];

    Color_RGB8 helpTextColor = { 100, 255, 255 };

    GameInteractor_ExecuteOnFileChooseMain(thisx);

    if (CVarGetInteger(CVAR_COSMETIC("Title.FileChoose.Changed"), 0)) {
        Color_RGB8 backgroundColor =
            CVarGetColor24(CVAR_COSMETIC("Title.FileChoose.Value"), (Color_RGB8){ 100, 150, 255 });
        this->windowColor[0] = backgroundColor.r;
        this->windowColor[1] = backgroundColor.g;
        this->windowColor[2] = backgroundColor.b;
        this->highlightColor[0] = MIN(backgroundColor.r + 100, 255);
        this->highlightColor[1] = MIN(backgroundColor.g + 100, 255);
        this->highlightColor[2] = MIN(backgroundColor.b + 100, 255);
        helpTextColor.r = MIN(backgroundColor.r + 100, 255);
        helpTextColor.g = MIN(backgroundColor.g + 100, 255);
        helpTextColor.b = MIN(backgroundColor.b + 100, 255);
        sWindowContentColors[0][0] = backgroundColor.r;
        sWindowContentColors[0][1] = backgroundColor.g;
        sWindowContentColors[0][2] = backgroundColor.b;
    } else {
        this->windowColor[0] = 100;
        this->windowColor[1] = 150;
        this->windowColor[2] = 255;
        this->highlightColor[0] = 155;
        this->highlightColor[1] = 255;
        this->highlightColor[2] = 255;
        sWindowContentColors[0][0] = 100;
        sWindowContentColors[0][1] = 150;
        sWindowContentColors[0][2] = 255;
    }

    OPEN_DISPS(this->state.gfxCtx);

    this->n64ddFlag = 0;

    gSPSegment(POLY_OPA_DISP++, 0x00, NULL);
    gSPSegment(POLY_OPA_DISP++, 0x01, this->staticSegment);
    gSPSegment(POLY_OPA_DISP++, 0x02, this->parameterSegment);

    Gfx_SetupFrame(this->state.gfxCtx, 0, 0, 0);

    this->stickRelX = input->rel.stick_x;
    this->stickRelY = input->rel.stick_y;

    if (CVarGetInteger(CVAR_SETTING("DpadHoldChange"), 1) && CVarGetInteger(CVAR_SETTING("DpadInText"), 0)) {
        if (CHECK_BTN_ALL(input->cur.button, BTN_DLEFT)) {
            if (CHECK_BTN_ALL(input->press.button, BTN_DLEFT)) {
                this->inputTimerX = 10;
                this->stickXDir = -1;
            } else if (--(this->inputTimerX) < 0) {
                this->inputTimerX = XREG(6);
                input->press.button |= BTN_DLEFT;
            }
        } else if (CHECK_BTN_ALL(input->rel.button, BTN_DLEFT)) {
            this->stickXDir = 0;
        } else if (CHECK_BTN_ALL(input->cur.button, BTN_DRIGHT)) {
            if (CHECK_BTN_ALL(input->press.button, BTN_DRIGHT)) {
                this->inputTimerX = 10;
                this->stickXDir = 1;
            } else if (--(this->inputTimerX) < 0) {
                this->inputTimerX = XREG(6);
                input->press.button |= BTN_DRIGHT;
            }
        } else if (CHECK_BTN_ALL(input->rel.button, BTN_DRIGHT)) {
            this->stickXDir = 0;
        }

        if (CHECK_BTN_ALL(input->cur.button, BTN_DDOWN)) {
            if (CHECK_BTN_ALL(input->press.button, BTN_DDOWN)) {
                this->inputTimerY = 10;
                this->stickYDir = -1;
            } else if (--(this->inputTimerY) < 0) {
                this->inputTimerY = XREG(6);
                input->press.button |= BTN_DDOWN;
            }
        } else if (CHECK_BTN_ALL(input->rel.button, BTN_DDOWN)) {
            this->stickYDir = 0;
        } else if (CHECK_BTN_ALL(input->cur.button, BTN_DUP)) {
            if (CHECK_BTN_ALL(input->press.button, BTN_DUP)) {
                this->inputTimerY = 10;
                this->stickYDir = -1;
            } else if (--(this->inputTimerY) < 0) {
                this->inputTimerY = XREG(6);
                input->press.button |= BTN_DUP;
            }
        } else if (CHECK_BTN_ALL(input->rel.button, BTN_DUP)) {
            this->stickYDir = 0;
        }
    }

    if (this->stickRelX < -30) {
        if (this->stickXDir == -1) {
            this->inputTimerX--;
            if (this->inputTimerX < 0) {
                this->inputTimerX = 2;
            } else {
                this->stickRelX = 0;
            }
        } else {
            this->inputTimerX = 10;
            this->stickXDir = -1;
        }
    } else if (this->stickRelX > 30) {
        if (this->stickXDir == 1) {
            this->inputTimerX--;
            if (this->inputTimerX < 0) {
                this->inputTimerX = 2;
            } else {
                this->stickRelX = 0;
            }
        } else {
            this->inputTimerX = 10;
            this->stickXDir = 1;
        }
    } else {
        this->stickXDir = 0;
    }

    if (this->stickRelY < -30) {
        if (this->stickYDir == -1) {
            this->inputTimerY--;
            if (this->inputTimerY < 0) {
                this->inputTimerY = 2;
            } else {
                this->stickRelY = 0;
            }
        } else {
            this->inputTimerY = 10;
            this->stickYDir = -1;
        }
    } else if (this->stickRelY > 30) {
        if (this->stickYDir == 1) {
            this->inputTimerY--;
            if (this->inputTimerY < 0) {
                this->inputTimerY = 2;
            } else {
                this->stickRelY = 0;
            }
        } else {
            this->inputTimerY = 10;
            this->stickYDir = 1;
        }
    } else {
        this->stickYDir = 0;
    }

    this->emptyFileTextAlpha = 0;

    FileChoose_PulsateCursor(&this->state);
    gFileSelectUpdateFuncs[this->menuMode](&this->state);
    FrameInterpolation_StartRecord();
    gFileSelectDrawFuncs[this->menuMode](&this->state);
    FrameInterpolation_StopRecord();

    // do not draw controls text in the options menu
    if ((this->configMode <= CM_NAME_ENTRY_TO_MAIN) || (this->configMode >= CM_UNUSED_DELAY)) {
        Gfx_SetupDL_39Opa(this->state.gfxCtx);

        gDPSetCombineLERP(POLY_OPA_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0,
                          PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, helpTextColor.r, helpTextColor.g, helpTextColor.b, this->controlsAlpha);
        gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);
        gDPLoadTextureBlock(POLY_OPA_DISP++, controlsTextures[gSaveContext.language], G_IM_FMT_IA, G_IM_SIZ_8b, 144, 16,
                            0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                            G_TX_NOLOD, G_TX_NOLOD);
        gSPTextureRectangle(POLY_OPA_DISP++, 0x0168, 0x0330, 0x03A8, 0x0370, G_TX_RENDERTILE, 0, 0, 0x0400, 0x0400);
    }

    // Draw rando save version warning over the controls text, but before the screen fill fade out
    FileChoose_DrawRandoSaveVersionWarning(&this->state);

    gDPPipeSync(POLY_OPA_DISP++);
    gSPDisplayList(POLY_OPA_DISP++, sScreenFillSetupDL);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0, 0, 0, sScreenFillAlpha);
    gDPFillRectangle(POLY_OPA_DISP++, 0, 0, gScreenWidth - 1, gScreenHeight - 1);

    CLOSE_DISPS(this->state.gfxCtx);
}

void FileChoose_InitContext(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    EnvironmentContext* envCtx = &this->envCtx;

    ZREG(7) = 32;
    ZREG(8) = 22;
    ZREG(9) = 20;
    ZREG(10) = -10;
    ZREG(11) = 0;
    ZREG(12) = 1000;
    ZREG(13) = -700;
    ZREG(14) = 164;
    ZREG(15) = 104;
    ZREG(16) = 160;
    ZREG(17) = 100;
    ZREG(18) = 162;
    ZREG(19) = 152;
    ZREG(20) = 214;

    XREG(13) = 580;
    XREG(14) = 400;
    XREG(35) = 20;
    XREG(36) = 20;
    XREG(37) = 20;
    XREG(43) = 8;
    XREG(44) = -78;
    XREG(45) = 0;
    XREG(46) = 0;
    XREG(47) = 0;
    XREG(48) = 0;
    XREG(49) = 3;
    XREG(50) = 8;
    XREG(51) = 8;
    XREG(52) = 10;
    XREG(73) = 0;

    VREG(0) = 14;
    VREG(1) = 5;
    VREG(2) = 4;
    VREG(4) = 1;
    VREG(5) = 6;
    VREG(6) = 2;
    VREG(7) = 6;
    VREG(8) = 80;

    sScreenFillAlpha = 255;

    VREG(10) = 10;
    VREG(11) = 30;
    VREG(12) = -100;
    VREG(13) = -85;
    VREG(14) = 4;
    VREG(16) = 25;
    VREG(17) = 1;
    VREG(18) = 1;
    VREG(20) = 92;
    VREG(21) = 171;
    VREG(22) = 11;
    VREG(23) = 10;
    VREG(24) = 26;
    VREG(25) = 2;
    VREG(26) = 1;
    VREG(27) = 0;
    VREG(28) = 0;
    VREG(29) = 160;
    VREG(30) = 64;
    VREG(31) = 154;
    VREG(32) = 152;
    VREG(33) = 106;

    WREG(38) = 16;
    WREG(39) = 9;
    WREG(40) = 10;
    WREG(41) = 14;
    WREG(42) = 11;
    WREG(43) = 12;

    this->menuMode = FS_MENU_MODE_INIT;

    this->buttonIndex = this->selectMode = this->selectedFileIndex = this->copyDestFileIndex =
        this->confirmButtonIndex = 0;

    this->confirmButtonTexIndices[0] = 2;
    this->confirmButtonTexIndices[1] = 3;
    this->titleLabel = FS_TITLE_SELECT_FILE;
    this->nextTitleLabel = FS_TITLE_OPEN_FILE;
    this->highlightPulseDir = 1;
    this->unk_1CAAC = 0xC;
    this->highlightColor[0] = 155;
    this->highlightColor[1] = 255;
    this->highlightColor[2] = 255;
    this->highlightColor[3] = 70;
    this->configMode = CM_FADE_IN_START;
    this->windowRot = 0.0f;
    this->stickXDir = this->inputTimerX = 0;
    this->stickYDir = this->inputTimerY = 0;
    this->kbdX = this->kbdY = this->charIndex = 0;
    this->kbdButton = FS_KBD_BTN_NONE;

    this->windowColor[0] = 100;
    this->windowColor[1] = 150;
    this->windowColor[2] = 255;

    this->windowAlpha = this->titleAlpha[0] = this->titleAlpha[1] = this->fileButtonAlpha[0] =
        this->fileButtonAlpha[1] = this->fileButtonAlpha[2] = this->nameBoxAlpha[0] = this->nameBoxAlpha[1] =
            this->nameBoxAlpha[2] = this->nameAlpha[0] = this->nameAlpha[1] = this->nameAlpha[2] =
                this->connectorAlpha[0] = this->connectorAlpha[1] = this->connectorAlpha[2] = this->fileInfoAlpha[0] =
                    this->fileInfoAlpha[1] = this->fileInfoAlpha[2] = this->actionButtonAlpha[FS_BTN_ACTION_COPY] =
                        this->actionButtonAlpha[FS_BTN_ACTION_ERASE] = this->confirmButtonAlpha[FS_BTN_CONFIRM_YES] =
                            this->confirmButtonAlpha[FS_BTN_CONFIRM_QUIT] = this->optionButtonAlpha =
                                this->nameEntryBoxAlpha = this->controlsAlpha = this->emptyFileTextAlpha = 0;

    this->windowPosX = 6;
    this->actionTimer = 8;
    this->warningLabel = FS_WARNING_NONE;

    this->warningButtonIndex = this->buttonYOffsets[0] = this->buttonYOffsets[1] = this->buttonYOffsets[2] =
        this->buttonYOffsets[3] = this->buttonYOffsets[4] = this->buttonYOffsets[5] = this->fileNamesY[0] =
            this->fileNamesY[1] = this->fileNamesY[2] = 0;

    this->unk_1CAD6[0] = 0;
    this->unk_1CAD6[1] = 3;
    this->unk_1CAD6[2] = 6;
    this->unk_1CAD6[3] = 8;
    this->unk_1CAD6[4] = 10;

    this->stickLeftPrompt.stickColorR = 200;
    this->stickLeftPrompt.stickColorG = 200;
    this->stickLeftPrompt.stickColorB = 200;
    this->stickLeftPrompt.stickColorA = 180;
    this->stickLeftPrompt.stickTexX = 79;
    this->stickLeftPrompt.stickTexY = 139;
    this->stickLeftPrompt.arrowColorR = 155;
    this->stickLeftPrompt.arrowColorG = 155;
    this->stickLeftPrompt.arrowColorB = 255;
    this->stickLeftPrompt.arrowColorA = 200;
    this->stickLeftPrompt.arrowTexX = 63;
    this->stickLeftPrompt.arrowTexY = 135;
    this->stickLeftPrompt.z = 1;
    this->stickLeftPrompt.isEnabled = false;

    this->stickRightPrompt.stickColorR = 200;
    this->stickRightPrompt.stickColorG = 200;
    this->stickRightPrompt.stickColorB = 200;
    this->stickRightPrompt.stickColorA = 180;
    this->stickRightPrompt.stickTexX = 244;
    this->stickRightPrompt.stickTexY = 139;
    this->stickRightPrompt.arrowColorR = 155;
    this->stickRightPrompt.arrowColorG = 155;
    this->stickRightPrompt.arrowColorB = 255;
    this->stickRightPrompt.arrowColorA = 200;
    this->stickRightPrompt.arrowTexX = 260;
    this->stickRightPrompt.arrowTexY = 135;
    this->stickRightPrompt.z = 1;
    this->stickRightPrompt.isEnabled = false;

    this->arrowAnimState = 0;
    this->stickAnimState = 0;
    this->arrowAnimTween = 0;
    this->stickAnimTween = 0;

    this->bossRushIndex = 0;
    this->bossRushOffset = 0;
    this->randomizerIndex = 0;

    Letterbox_SetSizeTarget(0);

    gSaveContext.skyboxTime = 0;
    gSaveContext.dayTime = 0;

    Skybox_Init(&this->state, &this->skyboxCtx, SKYBOX_NORMAL_SKY);

    gTimeSpeed = 10;

    envCtx->unk_19 = 0;
    envCtx->unk_1A = 0;
    envCtx->unk_21 = 0;
    envCtx->unk_22 = 0;
    envCtx->skyboxDmaState = SKYBOX_DMA_INACTIVE;
    envCtx->skybox1Index = 99;
    envCtx->skybox2Index = 99;
    envCtx->unk_1F = 0;
    envCtx->unk_20 = 0;
    envCtx->unk_BD = 0;
    envCtx->unk_17 = 2;
    envCtx->skyboxDisabled = 0;
    envCtx->skyboxBlend = 0;
    envCtx->unk_84 = 0.0f;
    envCtx->unk_88 = 0.0f;

    Environment_UpdateSkybox(NULL, SKYBOX_NORMAL_SKY, &this->envCtx, &this->skyboxCtx);

    for (int buttonIndex = 0; buttonIndex < ARRAY_COUNT(gSaveContext.buttonStatus); buttonIndex++) {
        gSaveContext.buttonStatus[buttonIndex] = BTN_ENABLED;
    }

    this->n64ddFlags[0] = this->n64ddFlags[1] = this->n64ddFlags[2] = 0;
}

void FileChoose_Destroy(GameState* thisx) {
    FileChoose_EndShuffleSession((FileChooseContext*)thisx);
}

void FileChoose_Init(GameState* thisx) {
    FileChooseContext* this = (FileChooseContext*)thisx;
    FileChoose_EndShuffleSession(this);
    size_t size = (u32)_title_staticSegmentRomEnd - (u32)_title_staticSegmentRomStart;
    s32 pad;
    this->logoAlpha = 0;
    this->questType[0] = MIN_QUEST;
    this->questType[1] = MIN_QUEST;
    this->questType[2] = MIN_QUEST;
    fileSelectSpoilerFileLoaded = false;
    CVarSetInteger(CVAR_GENERAL("OnFileSelectNameEntry"), 0);

    SREG(30) = 1;
    osSyncPrintf("SIZE=%x\n", size);

    this->staticSegment = GAMESTATE_ALLOC_MC(&this->state, size);
    assert(this->staticSegment != NULL);
    DmaMgr_SendRequest1(this->staticSegment, (u32)_title_staticSegmentRomStart, size, __FILE__, __LINE__);

    size = (u32)_parameter_staticSegmentRomEnd - (u32)_parameter_staticSegmentRomStart;
    this->parameterSegment = GAMESTATE_ALLOC_MC(&this->state, size);
    assert(this->parameterSegment != NULL);
    DmaMgr_SendRequest1(this->parameterSegment, (u32)_parameter_staticSegmentRomStart, size, __FILE__, __LINE__);

    // Load some registers used by the dialog system
    Regs_InitData(NULL); // Passing in NULL as we dont have a playstate, and it isn't used in the func

    Matrix_Init(&this->state);
    View_Init(&this->view, this->state.gfxCtx);
    this->state.main = FileChoose_Main;
    this->state.destroy = FileChoose_Destroy;
    FileChoose_InitContext(&this->state);
    if (ResourceMgr_GetGameRegion(0) == GAME_REGION_PAL && gSaveContext.language != LANGUAGE_JPN) {
        Font_LoadOrderedFont(&this->font);
    } else { // GAME_REGION_NTSC
        Font_LoadOrderedFontNTSC(&this->font);
    }
    Audio_QueueSeqCmd(0xF << 28 | SEQ_PLAYER_BGM_MAIN << 24 | 0xA);
    Audio_PlaySequenceWithSeqPlayerIO(SEQ_PLAYER_BGM_MAIN, NA_BGM_FILE_SELECT, 0, 7, 1);
}
