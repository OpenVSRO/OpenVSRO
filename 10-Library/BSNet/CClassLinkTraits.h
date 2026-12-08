#pragma once

// Whether CClassLink<T>::Unlink asserts that the list has a head (an instantiation with the
// check, e.g. the game server's transactions, specialises this with bAssertHead = 1).
template <class T>
struct CClassLinkTraits
{
    enum { bAssertHead = 0 };
};
