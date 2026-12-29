static int RarityTileIndex(int rarity, int last_rarity) {
    int clamped = rarity < RARITY_COMMON ? RARITY_COMMON : rarity > last_rarity ? last_rarity : rarity;
    return clamped - RARITY_COMMON;
}

Texture2D HeroRarityTile(int rarity) {
    return GuiTex(GUI_STORE_UNIT_RARITY_COMMON + RarityTileIndex(rarity, RARITY_MYTHIC));
}

Texture2D RuneRarityTile(int rarity) {
    return GuiTex(GUI_STORE_RUNE_RARITY_COMMON + RarityTileIndex(rarity, RUNE_PRESTIGE_RARITY));
}

Texture2D GearRarityTile(int rarity) {
    static const char *const tiles[GEAR_RARITY_COUNT] = {
        "tex.shadow_gear_common",
        "tex.shadow_gear_uncommon",
        "tex.shadow_gear_rare",
        "tex.shadow_gear_epic",
        "tex.shadow_gear_legendary",
        "tex.shadow_gear_mythic",
    };
    Texture2D tile = GearUiTexture(tiles[RarityTileIndex(rarity, GEAR_RARITY_COUNT)]);
    return tile.id != 0 ? tile : HeroRarityTile(rarity);
}
