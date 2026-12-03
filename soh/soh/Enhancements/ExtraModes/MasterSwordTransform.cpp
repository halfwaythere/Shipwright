#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/custom-message/CustomMessageManager.h"
#include "soh/Enhancements/custom-message/CustomMessageTypes.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include <functions.h>
#include <variables.h>
#include "overlays/actors/ovl_Bg_Toki_Swd/z_bg_toki_swd.h"
extern PlayState* gPlayState;
}

#define CVAR_MASTER_SWORD_TRANSFORM_NAME CVAR_ENHANCEMENT("MasterSwordTransform")
#define CVAR_MASTER_SWORD_TRANSFORM_VALUE CVarGetInteger(CVAR_MASTER_SWORD_TRANSFORM_NAME, 0)

typedef enum {
    PEDESTAL_CHOICE_REMAIN,
    PEDESTAL_CHOICE_CHANGE_AGE,
    PEDESTAL_CHOICE_CHANGE_GENDER,
} PedestalChoice;

typedef enum {
    LINKS_HOUSE_SIGN_CHOICE_REMAIN,
    LINKS_HOUSE_SIGN_CHOICE_CHANGE_GENDER,
} LinksHouseSignChoice;

static bool sPendingAgeChange = false;
static bool sPendingGenderChange = false;

static void MasterSwordTransform_BuildMenuMessage(uint16_t* textId, bool* loadFromMessageTable) {
    CustomMessage msg = CustomMessage("The Master Sword awaits.&\x1C%gRemain as you are&Change Age&Change Gender%w");
    msg.Format();
    msg.LoadIntoFont();
    *loadFromMessageTable = false;
}

static void MasterSwordTransform_BuildLinksHouseSignMessage(uint16_t* textId, bool* loadFromMessageTable) {
    CustomMessage msg = CustomMessage("Who will you be today?&&" + CustomMessage::TWO_WAY_CHOICE() +
                                      "%gRemain as you are&Change Gender%w");
    msg.Format();
    msg.LoadIntoFont();
    *loadFromMessageTable = false;
}

// Applied once the white fade has covered the screen, so the model never swaps mid-transition
static void MasterSwordTransform_ApplyGenderChange() {
    if (!sPendingGenderChange) {
        return;
    }
    sPendingGenderChange = false;
    gSaveContext.ship.playerForm =
        gSaveContext.ship.playerForm == PLAYER_FORM_LINKLE ? PLAYER_FORM_LINK : PLAYER_FORM_LINKLE;
}

static void MasterSwordTransform_ChangeGender(PlayState* play, s16 entrance) {
    sPendingGenderChange = true;

    play->nextEntranceIndex = entrance;
    play->transitionTrigger = TRANS_TRIGGER_START;
    play->transitionType = TRANS_TYPE_FADE_WHITE;
    gSaveContext.nextTransitionType = TRANS_TYPE_FADE_WHITE;
}

static void MasterSwordTransform_UpdatePedestal(BgTokiSwd* sword, bool facingPlayer) {
    PlayState* play = gPlayState;
    MessageContext* msgCtx = &play->msgCtx;

    Actor_ProcessTalkRequest(&sword->actor, play);

    // Grabbing the sword starts the vanilla time travel cutscene
    if (sPendingAgeChange) {
        if (Message_GetState(msgCtx) == TEXT_STATE_NONE) {
            sPendingAgeChange = false;
            sword->actor.parent = &GET_PLAYER(play)->actor;
        }
        return;
    }

    if (msgCtx->textId == TEXT_MASTER_SWORD_PEDESTAL_MENU && Message_GetState(msgCtx) == TEXT_STATE_CHOICE &&
        Message_ShouldAdvance(play)) {
        switch (msgCtx->choiceIndex) {
            case PEDESTAL_CHOICE_CHANGE_AGE:
                sPendingAgeChange = true;
                break;
            case PEDESTAL_CHOICE_CHANGE_GENDER:
                MasterSwordTransform_ChangeGender(play, ENTR_TEMPLE_OF_TIME_2);
                break;
            default:
                break;
        }
        return;
    }

    if (facingPlayer) {
        sword->actor.textId = TEXT_MASTER_SWORD_PEDESTAL_MENU;
        Actor_OfferTalk(&sword->actor, play, 50.0f);
    }
}

static void MasterSwordTransform_UpdateLinksHouseSign(void* actorRef) {
    PlayState* play = gPlayState;
    MessageContext* msgCtx = &play->msgCtx;

    if (play->sceneNum != SCENE_LINKS_HOUSE) {
        return;
    }

    if (msgCtx->textId == TEXT_LINKS_HOUSE_SIGN_MENU && Message_GetState(msgCtx) == TEXT_STATE_CHOICE &&
        Message_ShouldAdvance(play)) {
        if (msgCtx->choiceIndex == LINKS_HOUSE_SIGN_CHOICE_CHANGE_GENDER) {
            MasterSwordTransform_ChangeGender(play, ENTR_LINKS_HOUSE_1);
        }
        return;
    }

    static_cast<Actor*>(actorRef)->textId = TEXT_LINKS_HOUSE_SIGN_MENU;
}

static void RegisterMasterSwordTransform() {
    sPendingAgeChange = false;
    sPendingGenderChange = false;

    COND_VB_SHOULD(VB_MASTER_SWORD_PEDESTAL_OFFER_CARRY, CVAR_MASTER_SWORD_TRANSFORM_VALUE, {
        BgTokiSwd* sword = va_arg(args, BgTokiSwd*);
        MasterSwordTransform_UpdatePedestal(sword, *should);
        *should = false;
    });

    COND_ID_HOOK(OnOpenText, TEXT_MASTER_SWORD_PEDESTAL_MENU, CVAR_MASTER_SWORD_TRANSFORM_VALUE,
                 MasterSwordTransform_BuildMenuMessage);

    COND_ID_HOOK(OnActorUpdate, ACTOR_EN_WONDER_TALK2, CVAR_MASTER_SWORD_TRANSFORM_VALUE,
                 MasterSwordTransform_UpdateLinksHouseSign);
    COND_ID_HOOK(OnOpenText, TEXT_LINKS_HOUSE_SIGN_MENU, CVAR_MASTER_SWORD_TRANSFORM_VALUE,
                 MasterSwordTransform_BuildLinksHouseSignMessage);

    COND_HOOK(OnSceneInit, CVAR_MASTER_SWORD_TRANSFORM_VALUE, [](int16_t sceneNum) { sPendingAgeChange = false; });
    COND_HOOK(OnPlayDestroy, CVAR_MASTER_SWORD_TRANSFORM_VALUE, MasterSwordTransform_ApplyGenderChange);
}

static RegisterShipInitFunc initFunc(RegisterMasterSwordTransform, { CVAR_MASTER_SWORD_TRANSFORM_NAME });
