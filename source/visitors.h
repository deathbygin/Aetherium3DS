#pragma once
// Visitor data: generated tables (visitors_data.c, from data/visitors.csv and data/requests.csv).
// Plain C (host-testable).
#include <stddef.h>
#include <stdint.h>

#include "elements.h"

// An answer is an element id, or one of these.
#define VISITOR_ANSWER_CAT   0x8000  // any element (built-in or woven) in category (low bits)
#define VISITOR_ANSWER_WOVEN 0xFFFE  // any woven element
#define VISITOR_ANSWER_TRAITS 0x4000 // any element with every type in g_request_traits[low bits]

typedef struct {
    const char* id;    // stable string id (saves use it)
    const char* name;  // "Farmer"
    ElementId job;     // discovering this element brings them; ELEMENT_NONE for the Wanderer
    uint32_t scarf;    // 0xRRGGBB
} VisitorInfo;

typedef struct {
    const char* id;       // stable string id (saves use it)
    uint8_t visitor;      // index into g_visitors
    int8_t chain;         // index into g_chains, or -1 for a standalone request
    uint8_t step;         // 1.. within its chain
    const char* text;     // what they ask, in the speech bubble
    const char* thanks;   // their own thank-you line, or NULL for a general one
    ElementId best;       // the answer they like best (more Aether), or ELEMENT_NONE
    uint16_t first;       // answers: g_request_answers[first .. first + count)
    uint16_t count;
} RequestInfo;

typedef struct {
    const char* id;
    uint8_t visitor;
    uint8_t steps;
    uint16_t first;  // its steps are g_requests[first .. first + steps), in order
} ChainInfo;

extern const VisitorInfo g_visitors[VISITOR_COUNT];
extern const RequestInfo g_requests[REQUEST_COUNT];
extern const uint16_t g_request_answers[];
extern const uint32_t g_request_traits[];
extern const ChainInfo g_chains[CHAIN_COUNT];
