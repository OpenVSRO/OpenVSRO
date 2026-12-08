#pragma once

// fast_multi_map<K, V>: a multimap on CAvlTree<K, V> (equal keys allowed). vftable
// ??_7?$fast_multi_map@KPAUSBlockCache@@@@6B@ 0xDE4B04, one slot (the scalar deleting destructor
// 0x9FE9C0: the CAvlTree destructor). SWorld's visibility global 0xEC54E0: the visible blocks by their
// squared block distance from the camera. <unsigned long, unsigned long>: vftable 0xDD2C68 (scalar
// deleting destructor 0x837280), the game's distance indexes (client/World/Navigation/DistanceIndexes.h).

#include "CAvlTree.h"

template <class K, class V>
class fast_multi_map : public CAvlTree<K, V>
{
public:
    fast_multi_map() : CAvlTree<K, V>(TRUE) {}
};
