#include "tutorial.h"

// Dialog texts must fit the tip dialog (tests/test_text.c checks them).
const TipInfo g_tips[TIP_COUNT] = {
    [TIP_WELCOME] = { "Welcome to Aetherium",
                      "Combine elements to discover new ones. There are 500 to find, and it all starts "
                      "with Fire, Water, Earth and Air.",
                      false },
    [TIP_PLACE] = { "Place an element",
                    "Drag Fire up from the toolbar onto the workspace, or just tap it.", true },
    [TIP_COMBINE] = { "Combine",
                      "Now drag another element up and drop it right onto the first one. Try Water on Fire!",
                      true },
    [TIP_DISCOVERY] = { "A new discovery!",
                        "The top screen shows what you made and how. New elements fill empty toolbar "
                        "slots, and everything you find is kept in the Palette.",
                        false },
    [TIP_AETHER] = { "Aether",
                     "Aether, the gem on the top screen, is your money. Fire, Water, Earth and Air are "
                     "free; anything else costs its price to take out. A new discovery pays back its "
                     "full price.",
                     false },
    [TIP_FIZZLE] = { "Nothing happened",
                     "Those two don't make anything together. A failed combination costs 1 Aether, "
                     "so think before you drop!",
                     false },
    [TIP_HINT] = { "Stuck?",
                   "Tap Hint (or press Y) to see something you can make right now. You have 3 free "
                   "hints; after that, each one costs 100 Aether.",
                   false },
    [TIP_PALETTE] = { "The Palette",
                      "Your toolbar is full, so new discoveries wait in the Palette. Tap Palette (or "
                      "press R) to see everything you've found.",
                      false },
    [TIP_CLEAR] = { "Tidying up",
                    "Drag an element onto Clear or the toolbar to take it off the workspace, or tap "
                    "Clear to take everything off. Tidying up is free.",
                    false },
    [TIP_MENU] = { "The menu",
                   "Press START for the menu: settings, the Guestbook, and Info, which "
                   "explains everything in more detail.",
                   false },
    [TIP_MAP] = { "A new place!",
                  "A path has opened on your map. Tap the map in the top-right corner (or press X) "
                  "to see where it leads.",
                  false },
    [TIP_VISITOR] = { "A visitor!",
                      "They're looking for something. Tap them to hear it again, then drag an element "
                      "onto them; they pay more than it costs. Drop them on Clear to send them away.",
                      false },
    [TIP_WEAVE] = { "Weaving",
                    "These two make nothing, but with 100 Aether you can weave something new from "
                    "them: name it, draw it, and that pair makes it from then on.",
                    false },
};

void tutorial_new(TutorialState* t)
{
    t->seen = 0;
}

void tutorial_loaded(TutorialState* t, int discoveries)
{
    if (discoveries > TUTORIAL_START_COUNT) {
        tutorial_mark(t, TIP_WELCOME);
        tutorial_mark(t, TIP_PLACE);
        tutorial_mark(t, TIP_COMBINE);
    }
}

bool tutorial_seen(const TutorialState* t, TipId tip)
{
    return tip >= 0 && tip < TIP_COUNT && (t->seen >> tip) & 1u;
}

void tutorial_mark(TutorialState* t, TipId tip)
{
    if (tip >= 0 && tip < TIP_COUNT)
        t->seen |= 1u << tip;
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
    case TIP_WELCOME:   return f->discoveries == TUTORIAL_START_COUNT;
    case TIP_PLACE:     return tutorial_seen(t, TIP_WELCOME);
    case TIP_COMBINE:   return tutorial_seen(t, TIP_PLACE);
    case TIP_DISCOVERY: return f->discoveries > TUTORIAL_START_COUNT;
    case TIP_AETHER:    return tutorial_seen(t, TIP_DISCOVERY);
    case TIP_FIZZLE:    return f->fizzles > 0;
    case TIP_HINT:      return f->discoveries >= TUTORIAL_HINT_COUNT || f->fizzles >= TUTORIAL_HINT_FIZZLES;
    case TIP_PALETTE:   return f->discoveries >= TUTORIAL_PALETTE_COUNT;
    case TIP_CLEAR:     return f->ws_items >= TUTORIAL_CLEAR_ITEMS;
    case TIP_MENU:      return f->discoveries >= TUTORIAL_MENU_COUNT;
    case TIP_VISITOR:   return f->visitor_here;
    case TIP_WEAVE:     return f->weave_offer;
    case TIP_MAP:       return f->places >= 2;
    default:            return false;
    }
}

TipId tutorial_next(TutorialState* t, const TutorialFacts* f)
{
    // A weave prompt is waiting on its tip: that one goes first.
    if (!tutorial_seen(t, TIP_WEAVE) && f->weave_offer)
        return TIP_WEAVE;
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
