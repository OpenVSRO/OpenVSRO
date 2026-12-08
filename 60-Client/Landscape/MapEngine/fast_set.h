#pragma once

// fast_set<K>: a set of keys on CAvlTree<K, unsigned char> (unique keys; the byte value is not used).
// vftables ??_7?$fast_set@K@@6B@ 0xDE4AB8 / ??_7?$fast_set@G@@6B@ 0xDE4AC0, one slot each (a scalar
// deleting destructor: the CAvlTree destructor). SWorld's visibility globals
// 0xEC54BC (the visible block keys), 0xEC5504 (the regions of the sorted blocks) and 0xEC5528 (F4: the
// terrain layer builder).

#include "CAvlTree.h"

template <class K>
class fast_set : public CAvlTree<K, unsigned char>
{
public:
    fast_set() : CAvlTree<K, unsigned char>(FALSE) {}
};
