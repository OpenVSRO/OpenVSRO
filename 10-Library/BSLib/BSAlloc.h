#pragma once

#include <memory>

// Allocator of the framework's own containers. The servers use std::allocator. A module whose
// original build gave the library containers another allocator (the launcher's pooled node
// allocator) is built with /DBS_CONTAINER_ALLOCATOR_HEADER=<header>; that header defines
// BS_CONTAINER_ALLOCATOR as the name of an std-compatible allocator template. The define has
// to be the same for every object of such a link, the framework libraries included.
#ifdef BS_CONTAINER_ALLOCATOR_HEADER
#include BS_CONTAINER_ALLOCATOR_HEADER
#endif

#ifndef BS_CONTAINER_ALLOCATOR
#define BS_CONTAINER_ALLOCATOR std::allocator
#endif

template <class T>
struct BSAlloc
{
    typedef BS_CONTAINER_ALLOCATOR<T> Type;
};
