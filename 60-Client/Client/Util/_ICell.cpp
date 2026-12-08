#include "_ICell.h"

// _ICell is a pure abstract interface (all seven vtable slots are __purecall). It has no concrete
// members to define: G64's only two bodies are dead vptr-init stubs with no callers. This translation
// unit exists so the class has an object file in the build; the compiler emits no code for it.
