#define TALENT_PICTURE_REF "gui/gear/tex.Ico_Gear_%s.png"
#define TALENT_TREE_COLOR_FALLBACK ((Color){236, 200, 120, 255})

typedef struct {
    const char *talent;
    const char *gear;
} TalentPicture;

typedef struct {
    const char *ref;
    bool asked;
    Texture2D texture;
} TalentArtSlot;

typedef struct {
    const char *tree;
    Color color;
    TalentArtSlot emblem;
} TalentTreeArt;

typedef enum {
    TALENT_ART_MINUS,
    TALENT_ART_MINUS_ON,
    TALENT_ART_CHOOSE,
    TALENT_ART_CHOOSE_ON,
    TALENT_ART_ROW_LOCKED,
    TALENT_ART_ROW_OPEN,
    TALENT_ART_COUNT,
} TalentArt;

static const TalentPicture TALENT_PICTURES[] = {
    {"thick_plate", "ChestplateOfTheFortress"},
    {"shield_wall", "WardenTowerShield"},
    {"second_wind", "SerumOfAmbition"},
    {"shield_brothers", "StroudsTarge"},
    {"riposte", "InquisitionLongsword"},
    {"spiked_armor", "LegionnairePlate"},
    {"stand_firm", "BloodDragonGreaves"},
    {"heavy_hand", "LegionHammer"},
    {"unyielding", "WardenHelmet"},
    {"last_stand", "EmblazonedKirkwallShield"},

    {"battle_fury", "DusterBattleaxe"},
    {"battle_scars", "ArmsOfTheChampion"},
    {"brutal_blows", "RedIronMaul"},
    {"giant_slayer", "IceGiantsTusk"},
    {"rampage", "SwordOfCharrisAllied"},
    {"blood_frenzy", "VialOfDragonsBlood"},
    {"templar_order", "TemplarBreastplate"},
    {"reavers_hunger", "Voracity"},
    {"relentless", "QunariWaraxe"},
    {"reckless_charge", "QunariHelmet"},

    {"sharp_arrows", "ScoutQuiver"},
    {"light_armor", "CuirassOfTheWinds"},
    {"deadly_aim", "Bianca"},
    {"opportunist", "CutpurseSlicer"},
    {"pinning_shot", "HakkonsWrath"},
    {"draining_shot", "BowOfTheRighteous"},
    {"quick_hands", "DusterLeatherGauntlets"},
    {"from_the_shadows", "HelmOfTheSkies"},
    {"throatcutter", "ChevaliersCutlass"},
    {"ambush", "BowOfCleansingFire"},

    {"arcane_might", "SentinelStaff"},
    {"fade_shield", "FadeWall"},
    {"focused_casting", "ArlathanFocusingCrystal"},
    {"shatter", "FlawlessIceCrystal"},
    {"tevinter_dominion", "CobraCrown"},
    {"fist_of_the_maker", "SpiritMaul"},
    {"blood_magic", "TheEyeThatWeeps"},
    {"melt_armor", "EnchanterFireStaff"},
    {"arcane_echo", "DawnRing"},
    {"walking_bomb", "OrbOfDestruction"},

    {"feral_might", "FeralWolfCharm"},
    {"titans_bulk", "MantleOfTheHoldBeast"},
    {"pack_bond", "StuffedMabari"},
    {"keen_senses", "RitualBreaker"},
    {"avenge_the_pack", "TheGoldenPrincesPauldron"},
    {"titans_fury", "MaferathsMaul"},
    {"fade_touched", "FadeTouchedSilverite"},
    {"the_taint", "JoiningChalice"},
    {"nine_lives", "PhoenixTailFeather"},
    {"feast", "ExpensiveDogTreats"},
};

static TalentTreeArt talent_tree_art[] = {
    {"guardian", {127, 178, 214, 255}, {.ref = CACHE_RESOURCE("tex.Guild_Emblem_16")}},
    {"berserker", {232, 120, 98, 255}, {.ref = CACHE_RESOURCE("tex.Guild_Emblem_23")}},
    {"ranger", {150, 200, 112, 255}, {.ref = CACHE_RESOURCE("tex.Guild_Emblem_09")}},
    {"arcane", {188, 160, 236, 255}, {.ref = CACHE_RESOURCE("tex.Guild_Emblem_11")}},
    {"wilds", {224, 170, 98, 255}, {.ref = CACHE_RESOURCE("tex.Guild_Emblem_19")}},
};

static TalentArtSlot talent_art[TALENT_ART_COUNT] = {
    [TALENT_ART_MINUS] = {.ref = CACHE_BUNDLE_RESOURCE("AllyListSmart", "Btn_Cancel")},
    [TALENT_ART_MINUS_ON] = {.ref = CACHE_BUNDLE_RESOURCE("AllyListSmart", "Btn_Cancel_active")},
    [TALENT_ART_CHOOSE] = {.ref = CACHE_BUNDLE_RESOURCE("AllyListSmart", "Btn_Accept")},
    [TALENT_ART_CHOOSE_ON] = {.ref = CACHE_BUNDLE_RESOURCE("AllyListSmart", "Btn_Accept_active")},
    [TALENT_ART_ROW_LOCKED] = {.ref = CACHE_BUNDLE_RESOURCE("nexus_node_placeholder_pre", "ico_nodelocked")},
    [TALENT_ART_ROW_OPEN] = {.ref = CACHE_BUNDLE_RESOURCE("GalleryPopupV", "Pagination_DiamondActive")},
};

#define TALENT_ART_SLOT_COUNT (TALENT_ART_COUNT + (int)(sizeof(talent_tree_art) / sizeof(talent_tree_art[0])))

static void TalentArtSlotKeep(TalentArtSlot *slot, Texture2D texture) {
    slot->asked = true;
    slot->texture = texture;
    if (!texture.id) return;
    GenTextureMipmaps(&slot->texture);
    SetTextureFilter(slot->texture, TEXTURE_FILTER_TRILINEAR);
}

static Texture2D TalentArtSlotTexture(TalentArtSlot *slot) {
    if (!slot->asked) TalentArtSlotKeep(slot, ResourceLoadTexture(slot->ref));
    return slot->texture;
}

void TalentArtLoadTogether(void) {
    TalentArtSlot *slots[TALENT_ART_SLOT_COUNT];
    const char *refs[TALENT_ART_SLOT_COUNT];
    Image images[TALENT_ART_SLOT_COUNT];
    int count = 0;
    for (int i = 0; i < TALENT_ART_SLOT_COUNT; i++) {
        TalentArtSlot *slot = i < TALENT_ART_COUNT ? &talent_art[i] : &talent_tree_art[i - TALENT_ART_COUNT].emblem;
        if (slot->asked) continue;
        slots[count] = slot;
        refs[count++] = slot->ref;
    }
    ResourceLoadImages(refs, count, images);
    for (int i = 0; i < count; i++) {
        TalentArtSlotKeep(slots[i], images[i].data ? LoadTextureFromImage(images[i]) : (Texture2D){0});
        UnloadImage(images[i]);
    }
}

Texture2D TalentArtTexture(TalentArt art) {
    return TalentArtSlotTexture(&talent_art[art]);
}

static TalentTreeArt *TalentTreeArtOf(int tree) {
    const TalentTree *t = TalentTreeAt(tree);
    for (size_t i = 0; t && i < sizeof(talent_tree_art) / sizeof(talent_tree_art[0]); i++)
        if (!strcmp(talent_tree_art[i].tree, t->id)) return &talent_tree_art[i];
    return NULL;
}

Texture2D TalentTreeIcon(int tree) {
    TalentTreeArt *art = TalentTreeArtOf(tree);
    return art ? TalentArtSlotTexture(&art->emblem) : GuiTex(GUI_MISSION_STAR);
}

Color TalentTreeColor(int tree) {
    const TalentTreeArt *art = TalentTreeArtOf(tree);
    return art ? art->color : TALENT_TREE_COLOR_FALLBACK;
}

static const char *TalentPictureRef(int talent) {
    const TalentDef *def = TalentAt(talent);
    for (size_t i = 0; def && i < sizeof(TALENT_PICTURES) / sizeof(TALENT_PICTURES[0]); i++)
        if (!strcmp(TALENT_PICTURES[i].talent, def->id)) return TextFormat(TALENT_PICTURE_REF, TALENT_PICTURES[i].gear);
    return NULL;
}

static void TalentPictureFileAdd(ResourceFileBatch *files, int talent) {
    const char *ref = TalentPictureRef(talent);
    if (ref) ResourceFileBatchAdd(files, TextFormat(EXTRA_ASSET_DIR "%s", ref));
}

void TalentTreePicturesFetch(int tree) {
    ResourceFileBatch files = {0};
    for (int talent = 0; talent < TalentCount(); talent++)
        if (TalentAt(talent)->tree == tree) TalentPictureFileAdd(&files, talent);
    ResourceFileBatchFetch(&files);
}

void TalentPerkPictureFilesAdd(ResourceFileBatch *files, const TalentBuild *build) {
    for (int talent = 0; talent < TalentCount(); talent++)
        if (TalentIsPerk(talent) && TalentRank(build, talent) > 0) TalentPictureFileAdd(files, talent);
}

static Texture2D TalentIcon(int talent) {
    const char *ref = TalentPictureRef(talent);
    Texture2D picture = ref ? GearTextureLoad(ref) : (Texture2D){0};
    if (picture.id) return picture;
    return TalentIsPerk(talent) ? GuiTex(GUI_MISSION_STAR) : GuiTex(GUI_DETAILS_POWER);
}

void TalentDrawIcon(int talent, Rectangle rect, Color tint) {
    DrawRectangleRec(UiRect(rect, 0.5f, 0.5f, 0.92f, 0.92f), Fade(BLACK, (float)tint.a / 255.0f));
    UiDrawTexture(TalentIcon(talent), UiRect(rect, 0.5f, 0.5f, 0.86f, 0.86f), tint);
    UiDrawTexture(GearRarityFrame(TalentIsPerk(talent) ? RARITY_RARE : RARITY_UNCOMMON), rect, tint);
}
