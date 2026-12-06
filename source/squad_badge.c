#define SQUAD_BADGE_SHIELD_SQUAD 0
#define SQUAD_BADGE_TROPHY_SQUAD 1
#define SQUAD_BADGE_CUP_OF_SLAB 0.72f

void SquadBadgeDrawTrophy(Rectangle slab, bool active, float cup_of_slab, Color cup_tint) {
    if (GuiTexFrom5x(GUI_TAB_TROPHY_SQUAD)) {
        UiDrawTexture(GuiTex(active ? GUI_TAB_TROPHY_SQUAD_ON : GUI_TAB_TROPHY_SQUAD), slab, WHITE);
        return;
    }
    UiDrawTexture(GuiTex(active ? GUI_TAB_SQUAD_ON : GUI_TAB_SQUAD), slab, WHITE);
    float cup = slab.height * cup_of_slab;
    Rectangle cup_rect = {slab.x + (slab.width - cup) * 0.5f, slab.y + (slab.height - cup) * 0.5f, cup, cup};
    UiDrawTexture(GuiTex(active ? GUI_TAB_TROPHY_ON : GUI_TAB_TROPHY), cup_rect, cup_tint);
}

void SquadBadgeDrawTab(int squad, bool active, Rectangle slab) {
    if (squad == SQUAD_BADGE_TROPHY_SQUAD) {
        SquadBadgeDrawTrophy(slab, active, SQUAD_BADGE_CUP_OF_SLAB, WHITE);
    } else if (squad == SQUAD_BADGE_SHIELD_SQUAD) {
        UiDrawTexture(GuiTex(active ? GUI_TAB_DEFENSE_ON : GUI_TAB_DEFENSE), slab, WHITE);
    } else {
        UiDrawTexture(GuiTex(active ? GUI_TAB_SQUAD_ON : GUI_TAB_SQUAD), slab, WHITE);
    }
}
