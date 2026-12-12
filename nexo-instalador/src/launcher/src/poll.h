#pragma once

/* The child handle and window messages always wake the UI immediately.
 * Only the regular log/status poll changes when no one can see its result. */
enum { FOREGROUND_POLL_MS = 1000, HIDDEN_POLL_MS = 5000, BLOCKS_PER_SECOND = 8 };
static inline unsigned pollInterval(int minimized,int waiting){
    return minimized && !waiting ? HIDDEN_POLL_MS : FOREGROUND_POLL_MS;
}
static inline unsigned pollBlocks(unsigned interval){
    return BLOCKS_PER_SECOND * (interval / FOREGROUND_POLL_MS);
}
