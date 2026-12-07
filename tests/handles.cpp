#include "Handles.h"
#include <cstdlib>
#include <iostream>
void check(bool ok) { if (!ok) { std::cerr << "Handle isolation failed\n"; std::exit(1); } }
int main() {
    Handles h;
    check(!h.owns(-1) && !h.owns(1) && !h.owns(0));
    check(!h.add(0) && !h.add(-1));
    auto a=h.add(17), b=h.add(23);
    check(a && b && a!=b && h.owns(*a) && h.get(*a)==17 && h.get(*b)==23);
    h.prune([](int id){ return id==23; });
    check(h.get(*a)==0 && h.owns(*a) && h.get(*b)==23);
    h.clear();
    check(h.get(*b)==0 && h.owns(*b));
    auto c=h.add(17);
    check(c && c!=a && c!=b && h.get(*c)==17);
    check(!h.owns(Handles::limit-1));
    // A skipped breath is handled locally without a live AudioUtil ID. This
    // is the same owns/get dispatch used by both volume and stop hooks.
    check(h.owns(Handles::skipped) && h.get(Handles::skipped)==0);
    for (int i=0; i<10000; ++i) {
        check(h.owns(Handles::skipped) && h.get(Handles::skipped)==0);
    }
    h.prune([](int){return false;});
    h.clear();
    check(h.owns(Handles::skipped) && h.get(Handles::skipped)==0);
    check(!h.owns(-1) && !h.owns(0) && !h.owns(12345));
    auto d=h.add(29);
    check(d && *d!=Handles::skipped && *d==*c-1 && h.get(*d)==29);
    std::cout << "Passed: foreign IDs, failed playback, stale tokens, pruning, load cleanup, no token reuse\n";
}
