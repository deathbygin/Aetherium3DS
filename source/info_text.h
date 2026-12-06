#pragma once
// The Info page's text (START -> Info): tabs of topics, each a title and a few short paragraphs.
// Plain data, so tests/test_text.c can check every topic fits its card on the top screen.

#define INFO_TABS       7
#define INFO_TOPICS_MAX 6

typedef struct {
    const char* title;
    const char* text;  // "\n\n" between paragraphs
} InfoTopic;

typedef struct {
    const char* name;
    int count;
    InfoTopic topics[INFO_TOPICS_MAX];
} InfoTab;

extern const InfoTab g_info_tabs[INFO_TABS];

// The tabs along the bottom screen's top (info.c); test_text.c checks the names fit.
#define INFO_TAB_W      43   // seven of them, 2 px apart

// The card's text area (info.c draws it there; the test wraps the text to it).
#define INFO_TEXT_W     336
#define INFO_TEXT_SIZE  13   // pixel font, 13 px per line
#define INFO_TEXT_LINES 8
#define INFO_TITLE_SIZE 24   // drawn at 2x
#define INFO_TITLE_W    290  // leaves room for "1 of 5" at the right
