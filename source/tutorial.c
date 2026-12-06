#include "tutorial.h"

// Dialog texts must fit the tip dialog (tests/test_text.c checks them).
const TipInfo g_tips[TIP_COUNT] = {
    [TIP_PLACE] = { "Place an element",
                    "Drag Fire up from the toolbar onto the workspace, or just tap it.", true, 1 },
    [TIP_COMBINE] = { "Combine",
                      "Now drag another element up and drop it right onto the first one. Try Water on Fire!",
                      true, 2 },
    [TIP_AETHER] = { "Aether",
                     "Aether, the gem on the top screen, is your money. Fire, Water, Earth and Air are "
                     "free; anything else costs its price to take out. A new discovery pays back its "
                     "full price.",
                     false, 4 },
    [TIP_FIZZLE] = { "Nothing happened",
                     "Those two don't make anything together. A failed combination costs 1 Aether, "
                     "so think before you drop!",
                     false, 5 },
    [TIP_PALETTE] = { "The Palette",
                      "Your toolbar is full, so new discoveries wait in the Palette. Tap Palette (or "
                      "press R) to see everything you've found.",
                      false, 7 },
    [TIP_CLEAR] = { "Tidying up",
                    "Drag an element onto Clear or the toolbar to take it off the workspace, or tap "
                    "Clear to take everything off. Tidying up is free.",
                    false, 8 },
    [TIP_VISITOR] = { "A visitor!",
                      "They're looking for something. Tap them to hear it again, then drag an element "
                      "onto them; they pay more than it costs. Drop them on Clear to send them away.",
                      false, 10 },
    [TIP_MAP] = { "A new place!",
                  "A path has opened on your map. Tap the map in the top-right corner (or press X) "
                  "to see where it leads.",
                  false, 12 },
    [TIP_POOL] = { "The Scrying Pool",
                   "A ring of old stones has appeared on your map. At the Scrying Pool you can send "
                   "your woven elements to friends, and scry the ones they made.",
                   false, 13 },
};

void tutorial_new(TutorialState* t)
{
    t->seen = 0;
}

void tutorial_loaded(TutorialState* t, int discoveries)
{
    if (discoveries > TUTORIAL_START_COUNT) {
        tutorial_mark(t, TIP_PLACE);
        tutorial_mark(t, TIP_COMBINE);
    }
}

bool tutorial_seen(const TutorialState* t, TipId tip)
{
    return tip >= 0 && tip < TIP_COUNT && (t->seen >> g_tips[tip].bit) & 1u;
}

bool tutorial_scene_seen(const TutorialState* t, int scene)
{
    return scene >= 0 && scene < 32 && (t->seen >> scene) & 1u;
}

void tutorial_scene_mark(TutorialState* t, int scene)
{
    if (scene >= 0 && scene < 32)
        t->seen |= 1u << scene;
}

void tutorial_mark(TutorialState* t, TipId tip)
{
    if (tip >= 0 && tip < TIP_COUNT)
        t->seen |= 1u << g_tips[tip].bit;
}

bool tutorial_action_done(TipId tip, const TutorialFacts* f)
{
    switch (tip) {
    case TIP_PLACE:   return f->ws_items > 0 || f->discoveries > TUTORIAL_START_COUNT;
    case TIP_COMBINE: return f->discoveries > TUTORIAL_START_COUNT;
    default:          return false;
    }
}

static bool wanted(const TutorialState* t, TipId tip, const TutorialFacts* f)
{
    switch (tip) {
    case TIP_PLACE:   return true;  // closes itself once done (a loaded game has it marked)
    case TIP_COMBINE: return tutorial_seen(t, TIP_PLACE);
    case TIP_AETHER:  return f->discoveries > TUTORIAL_START_COUNT;
    case TIP_FIZZLE:  return f->fizzles > 0;
    case TIP_PALETTE: return f->discoveries >= TUTORIAL_PALETTE_COUNT;
    case TIP_CLEAR:   return f->ws_items >= TUTORIAL_CLEAR_ITEMS;
    case TIP_VISITOR: return f->visitor_here;
    case TIP_MAP:     return f->places >= 2;
    case TIP_POOL:    return f->pool_open;
    default:          return false;
    }
}

TipId tutorial_next(TutorialState* t, const TutorialFacts* f)
{
    for (int i = 0; i < TIP_COUNT; i++) {
        TipId tip = (TipId)i;
        if (tutorial_seen(t, tip) || !wanted(t, tip, f))
            continue;
        if (g_tips[tip].action && tutorial_action_done(tip, f)) {
            tutorial_mark(t, tip);  // already done: on to the next
            continue;
        }
        return tip;
    }
    return TIP_NONE;
}
