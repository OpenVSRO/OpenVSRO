# Competitor feature source register

This register records evidence for competitor-derived catalog claims. A product
name supplied as project scope is not itself evidence that a specific feature
exists.

## Evidence rules

| Classification | Meaning |
|---|---|
| Publicly documented | Feature is stated in an accessible first-party page, manual, release note, or official post with a stable URL and retrieval date. |
| Supplied source code | Feature is present in source supplied for inspection; record the repository, revision, and file. |
| Supplied database object | Feature is evidenced by a supplied schema/procedure/script; record the object and file. |
| Inferred, unverified | Possible behavior inferred from partial evidence; must not be presented as a verified competitor capability. |
| Proprietary/unavailable | No public or supplied evidence is available; do not claim details. |

## Research status

No competitor-specific feature claims have been verified in this checkout.
Public web search results were blocked, irrelevant, or otherwise did not expose
stable first-party product documentation, and the delegated research attempt
failed before producing sources. GitHub repository searches for the product
names returned no matching repositories. These are limits of this research
pass, not evidence that the products or features do not exist.

## Product leads supplied by the user

| Product lead | Evidence classification | Verified source | Feature claims admitted to catalog |
|---|---|---|---|
| VSROPlus | Proprietary/unavailable pending evidence | None verified | None |
| MaxiGuard | Proprietary/unavailable pending evidence | None verified | None |
| VanguardR | Proprietary/unavailable pending evidence | None verified | None |
| KGuardEDGE | Proprietary/unavailable pending evidence | None verified | None |
| NaviFilter | Proprietary/unavailable pending evidence | None verified | None |
| Legendary Filter | Proprietary/unavailable pending evidence | None verified | None |
| Z-Filter | Proprietary/unavailable pending evidence | None verified | None |
| Other commercial vSRO filters | Proprietary/unavailable pending evidence | None supplied or verified | None |

## Catalog linkage

The current [feature catalog](FEATURE_CATALOG.md) is a native implementation
scope register based on the user's requested domains and repository inspection;
it is not a verified union of commercial product feature claims. Do not
reinterpret a catalog row as competitor parity unless a source is added here
and the row is explicitly linked to that source. No undocumented proprietary
functionality is claimed.

When evidence becomes available, add a stable source ID, exact URL or supplied
file/object, retrieval date or revision, classification, concise paraphrase of
the supported claim, and the feature IDs it supports. Retain conflicting or
uncertain claims as such instead of merging them into a single asserted
capability.
