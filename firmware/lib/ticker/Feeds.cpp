#include "Feeds.h"
#include <initializer_list>

bool nextFetch(const Feed (&feeds)[3], View showing, uint32_t now, View& next) {
  for (const bool emptyOnly : {true, false}) {  // a view with older numbers can wait for one with none
    next = showing;
    for (int i = 0; i < 3; i++, next = nextView(next)) {
      const Feed& f = feeds[static_cast<int>(next)];
      const bool due = !f.asked || now - f.at >= (f.failed ? RETRY_MS : REFRESH_MS);
      if (due && !(emptyOnly && f.filled)) return true;
    }
  }
  return false;
}
