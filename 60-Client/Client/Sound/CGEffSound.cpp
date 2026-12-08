#include "CGEffSound.h"

// 0xA634B0 (scalar deleting destructor 0xA634C0, slot 2)
CGEffSound::~CGEffSound()
{
    // Installs the CGEffSound vptr (compiler dtor prologue), then the base CGObj::~CGObj runs as the
    // base subobject dtor, which in turn tail-calls CObjChild::~CObjChild and finally restores the
    // CObj vptr. No CGEffSound-specific cleanup (the class owns no field). The scalar deleting thunk
    // the compiler emits for slot 2 performs operator delete (-> MemCacheFree 0xB96130), freeing this
    // when its flags bit 0 is set, and returns the original this.
}
