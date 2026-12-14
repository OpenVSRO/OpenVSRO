#pragma once
#include <deque>
#include <map>
#include <vector>

namespace ServerRouteSearch
{
struct Edge
{
    WORD from, to;
    DWORD cord;
    Edge(WORD a, WORD b, DWORD id) : from(a), to(b), cord(id) {}
};

// Each destination is visited once in distance order. Independent servers thus
// forward toward a strictly shorter path instead of selecting cyclic DFS paths.
inline std::map<WORD, DWORD> FirstHops(WORD source, const std::vector<Edge>& edges)
{
    std::map<WORD, DWORD> result;
    std::deque<WORD> pending;
    result[source] = 0;
    pending.push_back(source);
    while (!pending.empty())
    {
        const WORD current = pending.front();
        pending.pop_front();
        for (std::vector<Edge>::const_iterator it = edges.begin(); it != edges.end(); ++it)
        {
            WORD next;
            if (it->from == current) next = it->to;
            else if (it->to == current) next = it->from;
            else continue;
            if (result.find(next) != result.end()) continue;
            result[next] = current == source ? it->cord : result[current];
            pending.push_back(next);
        }
    }
    result.erase(source);
    return result;
}
}
