#include "PCH.h"

// CommonLibVR ng v11 declares this constructor but its source omits the
// definition. Keep the compatibility shim in the consumer, leaving that shared
// checkout untouched. This is the upstream ng constructor implementation from
// the local 47fdd271887ae41b3e1d78ddbf1368c73a6070a9 checkout, with cached relocation.
// The engine constructor initializes its own vtable and lock; zero-allocation
// or a compiler-default constructor is insufficient on modern AE.
namespace RE {
ExtraDataList::ExtraDataList() {
    using Fn = void(ExtraDataList*);
    static REL::Relocation<Fn> constructor{RELOCATION_ID(11437, 11583)};
    constructor(this);
}
}
