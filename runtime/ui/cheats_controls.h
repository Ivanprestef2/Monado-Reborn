// [XCDE] Shared launcher and F1 Cheats controls (ported from Monado II, MIT; LINUX-120/129).
#pragma once
#include "imgui.h"
#include <algorithm>
#include "../settings.h"
#include "../cheats_options.h"

static inline bool monado_cheat_exploration(Settings *s, bool english) {
    bool changed = false;
    changed |= ImGui::Checkbox(english ? "No fall damage" : "Sin daño por caídas", &s->cheat_no_fall_damage);
    changed |= ImGui::Checkbox(english ? "High jump (x8)" : "Salto alto (x8)", &s->cheat_high_jump);  // [XCDE] T276
    ImGui::SetItemTooltip("%s", english
        ? "Multiplies jump height by 8 through the game's own jump calculation (the community jump code).\nThe jump impulse, collisions and landing are still the game's."
        : "Multiplica por 8 la altura del salto usando el propio cálculo del juego (el código comunitario).\nEl impulso, las colisiones y el aterrizaje siguen siendo del juego.");
    changed |= ImGui::Checkbox(english ? "Camera follows jumps" : "La cámara sigue los saltos", &s->camera_follow_jump);  // [XCDE] T276
    ImGui::SetItemTooltip("%s", english
        ? "Raises the field camera with the controlled character's jumps, so a high jump stays in view.\nThe camera controls, collisions and cutscenes are unchanged."
        : "Sube la cámara del campo con los saltos del personaje controlado para que el salto alto siga a la vista.\nLos controles, las colisiones y las cinemáticas de la cámara no cambian.");
    changed |= ImGui::Checkbox(english ? "No crystal mining delay" : "Sin pausa al minar cristales", &s->cheat_mine_no_delay);  // [XCDE] GH-401
    ImGui::SetItemTooltip("%s", english
        ? "Crystal deposits can be mined again as soon as the mining action ends, with no cooldown pause between attempts.\nThe mining action, the crystals obtained and the deposit respawn time are unchanged."
        : "Los yacimientos de cristal se pueden minar de nuevo en cuanto termina la acción de minado, sin pausa entre intentos.\nLa acción de minado, los cristales obtenidos y el tiempo de regeneración del yacimiento no cambian.");
    changed |= ImGui::Checkbox(english ? "Auto-loot enemy drops" : "Recoger botín enemigo automáticamente", &s->auto_loot_enemy_drops);  // [XCDE] GH-368
    ImGui::SetItemTooltip("%s", english
        ? "Automatically collects items dropped by defeated enemies without spawning treasure chests on the field.\nChest rarity, drop rates and achievements are unchanged."
        : "Recoge automáticamente los objetos que sueltan los enemigos derrotados sin generar cofres en el campo.\nLa rareza de los cofres, las probabilidades y los logros no cambian.");
    changed |= ImGui::Checkbox(english ? "Suppress loot notifications" : "Ocultar ventanas de botín", &s->suppress_loot_notifications);  // [XCDE] GH-368
    ImGui::SetItemTooltip("%s", english
        ? "Collects enemy chest drops directly into your inventory without interrupting gameplay with the loot window.\nIf an item cannot fit in a full inventory category, the loot window still opens for it."
        : "Añade el botín de cofres enemigos directamente al inventario sin interrumpir la partida con la ventana de botín.\nSi un objeto no cabe porque su categoría está llena, la ventana seguirá abriéndose para ese objeto.");
    changed |= ImGui::Checkbox(english ? "Overflow inventory stash" : "Almacén de inventario desbordado", &s->overflow_inventory_stash);  // [XCDE] GH-379
    ImGui::SetItemTooltip("%s", english
        ? "Stores newly acquired crystals, gems, and equipment in a per-save overflow stash when a category reaches its native 500-slot cap (450 for gems).\nItems automatically move into your bag as space frees up. Native save files remain unchanged."
        : "Guarda cristales, gemas y equipo nuevos en un almacén por partida cuando una categoría alcanza su límite nativo de 500 espacios (450 para gemas).\nLos objetos pasan automáticamente al inventario al liberar espacio. Los archivos de guardado nativos no se modifican.");
    return changed;
}

using CheatSlider = bool (*)(const char *, int *, int, int, const char *, ImGuiSliderFlags);

static inline bool monado_cheat_controls(Settings *s, bool english, CheatSlider slider = nullptr) {
    bool changed = false;
    if (!slider)
        ImGui::TextWrapped("%s", english ? "Enemy health: 0.1x to 20x. Damage, EXP, AP, SP and gold: 0x to 20x. The other multipliers: 1x to 20x. 1x is unchanged."
            : "Vida enemiga: de 0.1x a 20x. Daño, EXP, AP, SP y dinero: de 0x a 20x. Los demás multiplicadores: de 1x a 20x. 1x no cambia la cantidad.");
    bool *enabled[] = {&s->cheat_damage_dealt, &s->cheat_damage_received, &s->cheat_exp,
                       &s->cheat_ap, &s->cheat_sp, &s->cheat_gold, &s->cheat_enemy_health, &s->cheat_quest_material_drops, &s->cheat_party_affinity,
                       &s->cheat_collectibles, &s->cheat_materials, &s->cheat_collect_range, &s->cheat_affinity_coins,
                       &s->cheat_arts_coins, &s->cheat_valuables, &s->cheat_noponstones};
    int *percent[] = {&s->cheat_damage_dealt_percent, &s->cheat_damage_received_percent, &s->cheat_exp_percent,
                      &s->cheat_ap_percent, &s->cheat_sp_percent, &s->cheat_gold_percent, &s->cheat_enemy_health_percent,
                      &s->cheat_quest_material_drops_percent, &s->cheat_party_affinity_percent,
                      &s->cheat_collectibles_percent, &s->cheat_materials_percent, &s->cheat_collect_range_percent,
                      &s->cheat_affinity_coins_percent, &s->cheat_arts_coins_percent,
                      &s->cheat_valuables_percent, &s->cheat_noponstones_percent};
    const char *labels[] = {english ? "Party damage dealt" : "Daño causado por el grupo",
        english ? "Party damage received" : "Daño recibido por el grupo", english ? "EXP gained" : "EXP obtenida",
        english ? "AP gained" : "AP obtenidos", english ? "SP gained" : "SP obtenidos",
        english ? "Gold gained" : "Dinero obtenido", english ? "Enemy health" : "Vida de los enemigos",
        english ? "Quest material drop rate" : "Probabilidad de obtener materiales de misión",
        english ? "Party affinity gained" : "Afinidad del grupo obtenida",
        english ? "Collectibles per pickup" : "Coleccionables por recogida",
        english ? "Enemy chest materials" : "Materiales de cofres enemigos",
        english ? "Collectible pickup range" : "Alcance para recoger coleccionables",
        english ? "Affinity Coins gained" : "Monedas de afinidad obtenidas",
        english ? "Arts Coins gained (Future Connected)" : "Monedas de artes obtenidas (Future Connected)",
        english ? "Valuables gained" : "Objetos valiosos obtenidos",
        english ? "Time Attack Noponstones gained" : "Piedras Nopon de Contrarreloj obtenidas"};
    const int order[] = {XCDE_CHEAT_DAMAGE_DEALT, XCDE_CHEAT_DAMAGE_RECEIVED, XCDE_CHEAT_ENEMY_HEALTH,
                         XCDE_CHEAT_EXP, XCDE_CHEAT_AP, XCDE_CHEAT_SP, XCDE_CHEAT_GOLD, XCDE_CHEAT_QUEST_MATERIAL_DROPS,
                         XCDE_CHEAT_PARTY_AFFINITY, XCDE_CHEAT_AFFINITY_COINS, XCDE_CHEAT_ARTS_COINS, XCDE_CHEAT_NOPONSTONES,
                         XCDE_CHEAT_COLLECTIBLES, XCDE_CHEAT_MATERIALS, XCDE_CHEAT_VALUABLES, XCDE_CHEAT_COLLECT_RANGE};
    for (int i : order) {
        if (i == 0) ImGui::SeparatorText(english ? "Combat" : "Combate");
        if (i == 2) ImGui::SeparatorText(english ? "Rewards" : "Recompensas");
        if (i == XCDE_CHEAT_COLLECTIBLES) ImGui::SeparatorText(english ? "Items" : "Objetos");  // [XCDE] GH-392
        ImGui::PushID(i);
        changed |= ImGui::Checkbox(labels[i], enabled[i]);
        if (i == 6) ImGui::SetItemTooltip("%s", english
            ? "Live changes preserve the current HP percentage. Small health bars keep a safety minimum for scripted phases."
            : "Los cambios conservan el porcentaje de vida actual. Las barras pequeñas mantienen un mínimo de seguridad para las fases con guion.");
        if (i == XCDE_CHEAT_QUEST_MATERIAL_DROPS) ImGui::SetItemTooltip("%s", english
            ? "Boosts normal enemy chest materials still needed for an active quest. Does not change chest rarity."
            : "Aumenta la probabilidad de obtener de cofres enemigos los materiales que faltan para una misión activa. No cambia la rareza del cofre.");
        if (i == XCDE_CHEAT_PARTY_AFFINITY) ImGui::SetItemTooltip("%s", english
            ? "Boosts new affinity gains between party members. Losses and regional affinity are unchanged."
            : "Aumenta la afinidad ganada entre los miembros del grupo. No cambia las pérdidas ni la afinidad regional.");
        // [XCDE] GH-392
        if (i == XCDE_CHEAT_AFFINITY_COINS) ImGui::SetItemTooltip("%s", english
            ? "Multiplies the Affinity Coins from level-ups and story rewards. The 999 cap still applies; whole coins only, rounded down."
            : "Multiplica las monedas de afinidad de las subidas de nivel y de la historia. Se mantiene el límite de 999; solo monedas enteras, redondeando hacia abajo.");
        if (i == XCDE_CHEAT_ARTS_COINS) ImGui::SetItemTooltip("%s", english
            ? "Multiplies the Arts Coins earned in Future Connected. The 99 cap still applies."
            : "Multiplica las monedas de artes de Future Connected. Se mantiene el límite de 99.");
        if (i == XCDE_CHEAT_COLLECTIBLES) ImGui::SetItemTooltip("%s", english
            ? "Items received from each collection point (the blue orbs). Whole items only: 2x gives 2, 1.5x still gives 1. Stacks still stop at 99."
            : "Objetos recibidos en cada punto de recolección (los orbes azules). Solo objetos enteros: 2x da 2, 1.5x sigue dando 1. Las pilas siguen parando en 99.");
        if (i == XCDE_CHEAT_MATERIALS) ImGui::SetItemTooltip("%s", english
            ? "Materials from each enemy chest material roll. Whole items only; stacks still stop at 99. Drop chances are unchanged."
            : "Materiales de cada tirada de material de los cofres enemigos. Solo objetos enteros; las pilas siguen parando en 99. Las probabilidades no cambian.");
        if (i == XCDE_CHEAT_COLLECT_RANGE) ImGui::SetItemTooltip("%s", english
            ? "Multiplies the distance from which a collection point is picked up (normally 2.3 m)."
            : "Multiplica la distancia desde la que se recoge un punto de recolección (normalmente 2,3 m).");
        // [XCDE] GH-223
        if (i == XCDE_CHEAT_VALUABLES) ImGui::SetItemTooltip("%s", english
            ? "Multiplies valuables received (quest items, ether cylinders, trade goods). Whole items only; stacks still stop at 99."
            : "Multiplica los objetos valiosos recibidos (objetos de misión, cilindros de éter, objetos de intercambio). Solo objetos enteros; las pilas siguen parando en 99.");
        if (i == XCDE_CHEAT_NOPONSTONES) ImGui::SetItemTooltip("%s", english
            ? "Multiplies the Noponstones earned for clearing a Time Attack stage, including its rank bonus. The game's balance cap still applies."
            : "Multiplica las piedras Nopon obtenidas al superar una fase de Contrarreloj, incluido el bonus de rango. Se mantiene el límite del juego.");
        ImGui::BeginDisabled(!*enabled[i]);
        float amount_width = ImGui::CalcTextSize("20.00x").x;
        ImGui::SetNextItemWidth(std::max(40.f, std::min(360.f, ImGui::GetContentRegionAvail().x - amount_width -
                                                                   ImGui::GetStyle().ItemInnerSpacing.x)));
        const int minimum = xcde_cheats_minimum_percent(i);
        const auto draw_slider = slider ? slider : ImGui::SliderInt;
        changed |= draw_slider("##multiplier", percent[i], minimum, 2000, "%d%%", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("%s", english ? "Ctrl-click to type a percentage. Ctrl+arrow adjusts 1%."
            : "Ctrl+clic para escribir un porcentaje. Ctrl+flecha ajusta 1%.");
        ImGui::SameLine(); ImGui::Text("%.2fx", *percent[i] / 100.0);
        ImGui::EndDisabled(); ImGui::PopID();
    }
    // [XCDE] GH-392: forced enemy chest tier
    const char *tiers[] = {english ? "Game's roll" : "Tirada del juego", english ? "Always silver" : "Siempre plata",
                           english ? "Always gold" : "Siempre oro"};
    if (s->cheat_chest_tier < 0 || s->cheat_chest_tier >= XCDE_CHEST_TIER_COUNT) s->cheat_chest_tier = XCDE_CHEST_TIER_NATIVE;
    ImGui::SetNextItemWidth(std::max(40.f, std::min(360.f, ImGui::GetContentRegionAvail().x * 0.6f)));
    changed |= ImGui::Combo(english ? "Enemy chests" : "Cofres enemigos", &s->cheat_chest_tier, tiers, XCDE_CHEST_TIER_COUNT);
    ImGui::SetItemTooltip("%s", english
        ? "Makes every chest a defeated enemy drops silver or gold. Enemies that drop no chest still drop none.\nSilver chests can hold crystals; gold chests can also hold equipment."
        : "Hace que todos los cofres que sueltan los enemigos sean de plata o de oro. Los enemigos que no sueltan cofre siguen sin soltarlo.\nLos de plata pueden tener cristales; los de oro también equipo.");
    if (!slider) {
        ImGui::SeparatorText(english ? "Exploration" : "Exploración");
        changed |= monado_cheat_exploration(s, english);
    }
    ImGui::TextWrapped("%s", english ? "EXP, AP, SP, gold, affinity, coins and items already earned remain in your save after disabling cheats."
        : "La EXP, AP, SP, el dinero, la afinidad, las monedas y los objetos ganados permanecen en la partida al desactivar los trucos.");
    return changed;
}
